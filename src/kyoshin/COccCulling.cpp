#include "kyoshin/COccCulling.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/math/FloatUtils.hpp"

using namespace ml;

// The four corners of a rectangle of size 1.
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
    mOccluders.resetCount();
    mRayBlockers.resetCount();
}

int COccCulling::addFrustum(const CVec3& pos, const CVec3& rot, const CVec3& scale, u32 flags){
    CCullFrustum* frustum = (CCullFrustum*)mtl::MemManager::allocate_head(mHeap, sizeof(CCullFrustum), 4);
    frustum->init(pos, rot, scale, flags);
    setFrustum(frustum);

    if(flags & CCullFrustum::FLAGS_RAY_BLOCKER){
        //Ray blockers are numbered from 256
        frustum->mIsCulled = false;
        mRayBlockers.push_back(frustum);
        return mRayBlockers.size() + 255;
    }else{
        mOccluders.push_back(frustum);
        return mOccluders.size() - 1;
    }
}

void COccCulling::setFrustum(CCullFrustum* pFrustum){
    CVec3 scale(pFrustum->mScale);
    scale.z = 1.0f;
    pFrustum->mMat.setScale(scale);
    CMat34 rotMat;
    nw4r::math::MTX34RotXYZRad(rotMat, pFrustum->mRot.x, pFrustum->mRot.y, pFrustum->mRot.z);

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

    pFrustum->mRadius = nw4r::math::FSqrt(pFrustum->mRadius);

    // The planes of a ray blocker do not depend on the camera.
    if(pFrustum->mFlags & CCullFrustum::FLAGS_RAY_BLOCKER){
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
        updateFrustum(frustum);
    }

    if(mOccluders.size() > 1){
        /* Move the culled entries to the end and sort the others by their depth, from lowest to highest. */
        bool swappedEntry;

        do{
            swappedEntry = false;

            for(int i = 0; i < mOccluders.size() - 1; i++){
                if((mOccluders[i]->mIsCulled && !mOccluders[i + 1]->mIsCulled)
                || (!mOccluders[i]->mIsCulled && !mOccluders[i + 1]->mIsCulled && mOccluders[i]->mDepth > mOccluders[i + 1]->mDepth)){
                    swappedEntry = true;
                    //Swap the entries
                    CCullFrustum* next = mOccluders[i + 1];
                    mOccluders[i + 1] = mOccluders[i];
                    mOccluders[i] = next;
                }
            }
        }while(swappedEntry);

        for(int i = mOccluders.size() - 1; i > 0; i--){
            CCullFrustum* frustum = mOccluders[i];

            if(!frustum->mIsCulled){
                mHasOccluders = true;

                for(int j = i - 1; j >= 0; j--){
                    CCullFrustum* nearer = mOccluders[j];
                    if(nearer->mPlane1.getPointDistance(frustum->mPos) < frustum->mRadius || nearer->mPlane2.getPointDistance(frustum->mPos) < frustum->mRadius
                    || nearer->mPlane3.getPointDistance(frustum->mPos) < frustum->mRadius || nearer->mPlane4.getPointDistance(frustum->mPos) < frustum->mRadius
                    || nearer->mPlane0.getPointDistance(frustum->mPos) < frustum->mRadius){
                        continue;
                    }
                    frustum->mIsCulled = true;
                    break;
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

    if(!(pFrustum->mFlags & CCullFrustum::FLAGS_RAY_BLOCKER)){
        for(int i = 1; i < 6; i++){
            CScnItemCamera* camera = mCamera;
            CPlane* plane = &camera->mPlanes[i];

            bool isOutside = true;

            for(int j = 0; j < 4; j++){
                if(plane->getPointDistance(pFrustum->mCorners[j]) >= 0.0f){
                    isOutside = false;
                    break;
                }
            }

            if(isOutside) return;

        }
    }

    pFrustum->mIsCulled = false;

    CVec3 viewPos;
    mCamera->mTransform.mLocalMatInv.mul(viewPos, pFrustum->mPos);
    pFrustum->mDepth = -viewPos.z;

    CScnItemCamera* view = mCamera;
    float side = CVec3::dot(pFrustum->mDir, view->mTransform.mPrevPos - pFrustum->mPos);

    if(side < 0.0f){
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

        if(frustum->mPlane1.getPointDistance(intersectPoint) < distance || frustum->mPlane2.getPointDistance(intersectPoint) < distance
        || frustum->mPlane3.getPointDistance(intersectPoint) < distance || frustum->mPlane4.getPointDistance(intersectPoint) < distance
        || frustum->mPlane0.getPointDistance(intersectPoint) < distance){
            continue;
        }
        return true;
    }

    return false;
}

bool COccCulling::isRayOccluded(const CVec3& rayStartPos, const CVec3& rayEndPos, UNKWORD flagBits){
    CVec3 rayDir = rayEndPos - rayStartPos;
    
    if(rayDir.isZero()) return false;
    rayDir.normalizeSub();
    
    //Any ray blocker of the wanted kind?
    for(CCullFrustum** it = mRayBlockers.begin(); it != mRayBlockers.end(); it++){
        CCullFrustum* frustum = *it;
        if(frustum->mFlags & flagBits){
            CPlane* plane = &frustum->mPlane0;
            //Check if the ray intersects the plane (start/end point are on opposite sides)
            if((plane->getPointDistance(rayStartPos) >= 0.0f) ^ (plane->getPointDistance(rayEndPos) >= 0.0f)){
                //Find the intersection point of the first plane
                CVec3 intersectPoint;
                intersectPoint = plane->getCross(rayStartPos, rayDir);

                //If the point is behind one of the four other planes, the ray misses this occluder
                if(frustum->mPlane1.getPointDistance(intersectPoint) < 0.0f || frustum->mPlane2.getPointDistance(intersectPoint) < 0.0f
                || frustum->mPlane3.getPointDistance(intersectPoint) < 0.0f || frustum->mPlane4.getPointDistance(intersectPoint) < 0.0f){
                    continue;
                }

                return true;
            }      
        }
    }
    
    return false;
}
