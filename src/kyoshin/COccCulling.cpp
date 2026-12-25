#include "kyoshin/COccCulling.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

using namespace ml;

// Retail-owned .bss corner-point table (JP map: COccCulling::sPlaneCoords):
// four corners, each initialized from .sdata2 literals. The inlined CVec3
// ctors are what emit retail's __sinit_\COccCulling_cpp + .ctors entry
// (12 stores, no out-of-line ctor calls).
CVec3 COccCulling::sPlaneCoords[4] = {
    CVec3(-0.5f, 0.0f, 0.0f),
    CVec3(0.5f, 0.0f, 0.0f),
    CVec3(0.5f, 1.0f, 0.0f),
    CVec3(-0.5f, 1.0f, 0.0f),
};

COccCulling::COccCulling() : 
mOccluders(mtl::INVALID_HANDLE),
mRayBlockers(mtl::INVALID_HANDLE),
mCamera(nullptr),
mHeap(mtl::INVALID_HANDLE),
mHasOccluders(false),
unk2D(0),
unk2E(0){
}

COccCulling::~COccCulling(){
    clear();

    //This function gets automatically called later in the dtor for both variables :p
    mOccluders.destroy();
    mRayBlockers.destroy();

    mtl::MemManager::erase(mHeap);
}

void COccCulling::createHeap(mtl::ALLOC_HANDLE handle, int size){
#pragma unused(handle)
    mHeap = mtl::MemManager::create(mtl::MemManager::getHandleMEM2(), size, "OCC_CULL");
    mOccluders.reserve(mHeap, 128);
    mRayBlockers.reserve(mHeap, 128);
}

void COccCulling::clear(){
    mOccluders.clearList();
    mRayBlockers.clearList();
    //Why not put this in destroy??
    mOccluders.resetCount();
    mRayBlockers.resetCount();
}

int COccCulling::addFrustum(const CVec3& pos, const CVec3& rot, const CVec3& scale, u32 flags){
    //TODO: this seems like another type of new operator plus a ctor
    CCullFrustum* frustum = (CCullFrustum*)mtl::MemManager::allocate_head(mHeap, sizeof(CCullFrustum), 4);
    frustum->init(pos, rot, scale, flags);
    setFrustum(frustum);

    if(flags & CCullFrustum::FLAGS_01){
        //Push to the second list
        frustum->mIsCulled = false;
        mRayBlockers.push_back(frustum);
        return mRayBlockers.size() + 255;
    }else{
        //Push to the first list
        mOccluders.push_back(frustum);
        return mOccluders.size() - 1;
    }
}

void COccCulling::setFrustum(CCullFrustum* pFrustum){
    CMat34 rotMat;
    CVec3 scale(pFrustum->mScale);
    scale.z = 1.0f;
    pFrustum->mMat.setScale(scale);
    nw4r::math::MTX34RotXYZRad(rotMat, pFrustum->mRot.x, pFrustum->mRot.y, pFrustum->mRot.z);

    // PSMTXConcat(m2, m1, out) inside CMat34::mul -- retail concats (rot, scale, scale).
    CMat34::mul(pFrustum->mMat, pFrustum->mMat, rotMat);

    pFrustum->mMat.addTranslation(pFrustum->mPos);
    pFrustum->mMat.invert(&pFrustum->mMatInv);

    pFrustum->mDir.x = 0.0f;
    pFrustum->mDir.y = 0.0f;
    pFrustum->mDir.z = 1.0f;
    nw4r::math::VEC3TransformNormal(pFrustum->mDir, pFrustum->mMat, pFrustum->mDir);
    pFrustum->mDir.normalizeSub();

    pFrustum->mDepth = 0.0f;
    pFrustum->mRadius = 0.0f;

    for(u32 i = 0; i < 4; i++){
        pFrustum->mMat.mul(pFrustum->mCorners[i], sPlaneCoords[i]);

        float distSq = (pFrustum->mPos - pFrustum->mCorners[i]).lenSq();
        if(pFrustum->mRadius < distSq){
            pFrustum->mRadius = distSq;
        }
    }

    // nw4r FSqrt inline: warn on out-of-range input, sqrt via FrSqrt, else clamp.
    float maxDistSq = pFrustum->mRadius;
    pFrustum->mRadius = nw4r::math::FSqrt(maxDistSq);

    // The whole plane build is gated on the low flag bits.
    if(pFrustum->mFlags & CCullFrustum::FLAGS_01){
        pFrustum->mPlane0.set(pFrustum->mCorners[0], pFrustum->mCorners[1], pFrustum->mCorners[2]);

        pFrustum->mPlane1.set(pFrustum->mCorners[0], (pFrustum->mCorners[1] - pFrustum->mCorners[0]).normalizeSub());
        pFrustum->mPlane2.set(pFrustum->mCorners[1], (pFrustum->mCorners[2] - pFrustum->mCorners[1]).normalizeSub());
        pFrustum->mPlane3.set(pFrustum->mCorners[2], (pFrustum->mCorners[3] - pFrustum->mCorners[2]).normalizeSub());
        pFrustum->mPlane4.set(pFrustum->mCorners[3], (pFrustum->mCorners[0] - pFrustum->mCorners[3]).normalizeSub());
    }
}

bool COccCulling::update(CScnItemCamera* camera){
    mCamera = camera;

    for(CCullFrustum** it = mOccluders.begin(); it != mOccluders.end(); it++){
        CCullFrustum* frustum = *it;
        COccCulling::updateFrustum(frustum);
    }

    if(mOccluders.size() > 1){
        /* Move the culled entries to the end and sort the others by their depth, from lowest to highest. */
        bool swappedEntry;

        do{
            swappedEntry = false;

            for(int i = 0; i < mOccluders.size() - 1; i++){
                //What are we doing
                if((mOccluders[i]->mIsCulled && !mOccluders[i + 1]->mIsCulled)
                || (!mOccluders[i]->mIsCulled && !mOccluders[i + 1]->mIsCulled && mOccluders[i]->mDepth > mOccluders[i + 1]->mDepth)){
                    swappedEntry = true;
                    //Swap the entries
                    CCullFrustum* temp = mOccluders[i + 1];
                    mOccluders[i + 1] = mOccluders[i];
                    mOccluders[i] = temp;
                }
            }
        }while(swappedEntry);

        for(int i = mOccluders.size() - 1; i > 0; i--){
            CCullFrustum* frustum = mOccluders[i]; //r8

            if(!frustum->mIsCulled){
                mHasOccluders = true;

                for(int j = i - 1; j >= 0; j--){
                    CCullFrustum* frustum2 = mOccluders[j];
                    //TODO: this seems like an inline?
                    if(!frustum2->mPlane1.isWithinDistance(frustum->mPos, frustum->mRadius) && !frustum2->mPlane2.isWithinDistance(frustum->mPos, frustum->mRadius)
                    && !frustum2->mPlane3.isWithinDistance(frustum->mPos, frustum->mRadius) && !frustum2->mPlane4.isWithinDistance(frustum->mPos, frustum->mRadius)
                    && !frustum2->mPlane0.isWithinDistance(frustum->mPos, frustum->mRadius)){
                        frustum->mIsCulled = true;
                        break;
                    }
                }
            }
        }
    }

    //Is any occluder left?
    mHasOccluders = false;

    for(CCullFrustum** it = mOccluders.begin(); it != mOccluders.end(); it++){
        CCullFrustum* frustum = *it;
        if(!frustum->mIsCulled){
            mHasOccluders = true;
            break;
        }
    }

    return mHasOccluders;
}

void COccCulling::updateFrustum(CCullFrustum* pFrustum){
    pFrustum->mIsCulled = true;

    if(!(pFrustum->mFlags & CCullFrustum::FLAGS_01)){
        for(int i = 1; i < 6; i++){
            CScnItemCamera* camera = mCamera;
            CPlane* plane = &camera->mPlanes[i];

            bool b = true;

            for(int j = 0; j < 4; j++){
                if(plane->isOnPositiveSide(pFrustum->mCorners[j])){
                    b = false;
                    break;
                }
            }

            if(b) return;

        }
    }

    pFrustum->mIsCulled = false;

    CVec3 r1_20;
    mCamera->mTransform.mLocalMatInv.mul(r1_20, pFrustum->mPos);
    pFrustum->mDepth = -r1_20.z;

    CScnItemCamera* view = mCamera;
    float dot = CVec3::dot(pFrustum->mDir, view->mTransform.mPrevPos - pFrustum->mPos);

    if(dot < 0.0f){
        pFrustum->mPlane0.set(pFrustum->mCorners[0], pFrustum->mCorners[1], pFrustum->mCorners[2]);
        pFrustum->mPlane1.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[0], pFrustum->mCorners[1]);
        pFrustum->mPlane2.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[1], pFrustum->mCorners[2]);
        pFrustum->mPlane3.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[2], pFrustum->mCorners[3]);
        pFrustum->mPlane4.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[3], pFrustum->mCorners[0]);
    }else{
        pFrustum->mPlane0.set(pFrustum->mCorners[2], pFrustum->mCorners[1], pFrustum->mCorners[0]);
        pFrustum->mPlane1.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[1], pFrustum->mCorners[0]);
        pFrustum->mPlane2.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[2], pFrustum->mCorners[1]);
        pFrustum->mPlane3.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[3], pFrustum->mCorners[2]);
        pFrustum->mPlane4.set(mCamera->mTransform.mPrevPos, pFrustum->mCorners[0], pFrustum->mCorners[3]);
    }
}

bool COccCulling::isOccluded(const ml::CVec3& intersectPoint, float distance){
    CCullFrustum* frustum;
    
    for(CCullFrustum** it = mOccluders.begin(); it != mOccluders.end(); it++){
        frustum = *it;

        if(frustum->mIsCulled) continue;

        if(!frustum->mPlane1.isWithinDistance(intersectPoint, distance) && !frustum->mPlane2.isWithinDistance(intersectPoint, distance)
        && !frustum->mPlane3.isWithinDistance(intersectPoint, distance) && !frustum->mPlane4.isWithinDistance(intersectPoint, distance)
        && !frustum->mPlane0.isWithinDistance(intersectPoint, distance)){
            return true;
        }
    }

    return false;
}

bool COccCulling::isRayOccluded(const CVec3& rayStartPos, const CVec3& rayEndPos, UNKWORD flagBits){
    CVec3 rayDir = rayEndPos - rayStartPos;
    
    if(rayDir.isZero()) return false;
    rayDir.normalizeSub();
    
    //Iterate through all entries of the second list
    for(CCullFrustum** it = mRayBlockers.begin(); it != mRayBlockers.end(); it++){
        CCullFrustum* frustum = *it;
        if(frustum->mFlags & flagBits){
            //Check if the ray intersects the plane (start/end point are on opposide sides)
            if(frustum->mPlane0.isDifferentSide(rayStartPos, rayEndPos)){
                //Find the intersection point of the first plane
                CVec3 intersectPoint;
                intersectPoint = frustum->mPlane0.getCross(rayStartPos, rayDir);

                //If the point is in front of all four other planes of the current entry, return true?
                if(frustum->mPlane1.isOnNegativeSide(intersectPoint) || frustum->mPlane2.isOnNegativeSide(intersectPoint)
                || frustum->mPlane3.isOnNegativeSide(intersectPoint) || frustum->mPlane4.isOnNegativeSide(intersectPoint)){
                    continue;
                }

                return true;
            }      
        }
    }
    
    return false;
}
