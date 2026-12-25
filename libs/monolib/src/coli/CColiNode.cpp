// Translation unit: monolib/src/coli/CColiNode

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/CColiObject.hpp>
#include <monolib/coli/CColiProc.hpp>
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>

using namespace ml::coli;

// Adds up the pushes in CColiNode::pushOut.
CColiObjCall sColiObjCall;

CColiNode::CColiNode() {
    mRecords = nullptr;
    reset();
}

CColiNode::~CColiNode() {
    if (mRecords != nullptr) {
        if (mRecords != nullptr) {
            mtl::MemManager::deallocate(mRecords);
            mRecords = nullptr;
        }
    }
}

void CColiNode::reset() {
    f32 k = 0.0f;
    mpSpec = nullptr;
    mpModel = nullptr;
    mpPrev = nullptr;
    mpNext = nullptr;
    mSweepMax = k;
    mLevel = 1000;
    mFlags = 0;
    mBodyNode = 0;
    mPos.x = k;
    mPos.y = k;
    mPos.z = k;
    mBodySize.x = k;
    mBodySize.y = k;
    mBodySize.z = k;
    mBox.mMax.x = k;
    mBox.mMax.y = k;
    mBox.mMax.z = k;
    mBox.mMin.x = k;
    mBox.mMin.y = k;
    mBox.mMin.z = k;
    PSMTXIdentity(mBodyMtx);
    PSMTXIdentity(mBodyInvMtx);
    mSweepMax = 0.0f;
    mFilter = 1;
}

void CColiNode::setSpec(CColiProcTarget* spec) {
    mpSpec = spec;
    createShapes();
}

void CColiNode::setModel(CScnItemModel* model) {
    mpModel = static_cast<CScnItemModelNw4r*>(model);
    createShapes();
}

void CColiNode::releaseShapes() {
    u8* buf = mRecords;
    mpModel = nullptr;
    mpSpec = nullptr;
    if (buf != nullptr) {
        if (buf != nullptr) {
            mtl::MemManager::deallocate(buf);
            mRecords = nullptr;
        }
    }
}

void CColiNode::setBodyColumn(int inside, f32 radius, f32 height) {
    u32 flags = mFlags;
    mBodySize.x = radius;
    flags = (flags & ~COLI_NODE_BOX) | COLI_NODE_COLUMN;
    mBodySize.y = height;
    mFlags = flags;
    if (inside != 0) {
        mFlags |= COLI_NODE_INSIDE;
    } else {
        mFlags &= ~COLI_NODE_INSIDE;
    }
}

void CColiNode::setBodyBox(const ml::CVec3* halfSize, int inside) {
    u32 flags = mFlags;
    mBodySize = *halfSize;
    flags = (flags & ~COLI_NODE_COLUMN) | COLI_NODE_BOX;
    mFlags = flags;
    if (inside != 0) {
        mFlags |= COLI_NODE_INSIDE;
    } else {
        mFlags &= ~COLI_NODE_INSIDE;
    }
}

void CColiNode::setPos(const ml::CVec3* pos) {
    mFlags |= COLI_NODE_PLACED;
    mPos = *pos;
    if (mFlags & COLI_NODE_BOX) {
        mBodyMtx.m[0][3] = mPos.x;
        mBodyMtx.m[1][3] = mPos.y;
        mBodyMtx.m[2][3] = mPos.z;
        PSMTXInverse(mBodyMtx, mBodyInvMtx);
    }
    if (mRecords == nullptr && (mFlags & COLI_NODE_ANY_BODY) != 0) {
        mBox.SetEmpty();
    }
    addBodyBounds();
}

void CColiNode::setPosRot(const ml::CVec3* pos, const ml::CVec3* rot) {
    u32 nf = mFlags | COLI_NODE_PLACED;
    mFlags = nf;
    mPos = *pos;
    if (nf & COLI_NODE_BOX) {
        f32 k;
        f32 z = rot->z;
        k = (128.0f / NW4R_MATH_PI);
        f32 y = rot->y;
        f32 x = rot->x;
        MTX34RotXYZFIdx(&mBodyMtx, k * x, k * y, k * z);
        mBodyMtx.m[0][3] = mPos.x;
        mBodyMtx.m[1][3] = mPos.y;
        mBodyMtx.m[2][3] = mPos.z;
        PSMTXInverse(mBodyMtx, mBodyInvMtx);
    }
    if (mRecords == nullptr && (mFlags & COLI_NODE_ANY_BODY) != 0) {
        mBox.SetEmpty();
    }
    addBodyBounds();
}

void CColiNode::update() {
    u32 flags = mFlags;
    if (flags & COLI_NODE_CREATED) {
        mFlags = flags & ~COLI_NODE_CREATED;
        return;
    }
    mFlags = flags & ~COLI_NODE_SHAPES_READY;
    if (mpSpec != nullptr && mpModel != nullptr && mRecords != nullptr) {
        u32 modelFlags = mpModel->mFlags.mFlags;
        if (((modelFlags & SCN_MODEL_VISIBLE) && !(modelFlags & SCN_MODEL_CULLED) &&
         !(modelFlags & SCN_MODEL_TAKEN_OUT)) ||
        (mFlags & COLI_NODE_ALWAYS_UPDATE)) {
            mBox.SetEmpty();
            CColiWork proc;
            proc.setup(mpSpec, mpModel, mRecords);
            proc.updateShapes(&mBox, &mPos, &mBodySize, mBodyNode);
            if (mFlags & (COLI_NODE_SPEC_BODY | COLI_NODE_SPEC_SOLID)) {
                addBodyBounds();
            }
            mFlags |= COLI_NODE_SHAPES_READY | COLI_NODE_PLACED;
        }
    }
    mFlags |= COLI_NODE_ACTIVE;
}

void CColiNode::sort() {
    if (!(mFlags & COLI_NODE_ACTIVE)) return;
    CColiNode* oldNext = mpPrev;
    CColiNode* prev;
    CColiNode* ins = nullptr;
    CColiNode* next = oldNext;
    if (oldNext != nullptr) {
        while (next != nullptr) {
            if (mBox.mMin.x >= next->mBox.mMin.x) break;
            ins = next;
            next = next->mpPrev;
        }
        if (ins != nullptr) {
            prev = mpNext;
            if (prev != nullptr) {
                prev->mpPrev = oldNext;
            }
            mpPrev->mpNext = prev;
            CColiNode* before = ins->mpPrev;
            if (before != nullptr) {
                before->mpNext = this;
            }
            mpPrev = before;
            mpNext = ins;
            ins->mpPrev = this;
        }
    }
    CColiNode* n = mpPrev;
    f32 key = mBox.mMax.x;
    mSweepMax = key;
    if (n != nullptr) {
        f32 nKey = n->mSweepMax;
        if (key < nKey) {
            mSweepMax = nKey;
        }
    }
}

void CColiNode::addBodyBounds() {
    if (mFlags & (COLI_NODE_ANY_COLUMN | COLI_NODE_SPEC_SOLID)) {
        if (mPos.x + mBodySize.x > mBox.mMax.x) {
            mBox.mMax.x = mPos.x + mBodySize.x;
        }
        if (mPos.x - mBodySize.x < mBox.mMin.x) {
            mBox.mMin.x = mPos.x - mBodySize.x;
        }
        if (mPos.z + mBodySize.x > mBox.mMax.z) {
            mBox.mMax.z = mPos.z + mBodySize.x;
        }
        if (mPos.z - mBodySize.x < mBox.mMin.z) {
            mBox.mMin.z = mPos.z - mBodySize.x;
        }
        if (mPos.y + mBodySize.y > mBox.mMax.y) {
            mBox.mMax.y = mPos.y + mBodySize.y;
        }
        if (mPos.y < mBox.mMin.y) {
            mBox.mMin.y = mPos.y;
        }
    }
    if (mFlags & COLI_NODE_BOX) {
        VEC3 out;
        nw4r::math::VEC3TransformNormal(&out, &mBodyMtx, mBodySize);
        f32 mag = PSVECMag(out);
        // max, min and mPos as three rows of floats.
        for (int i = 0; i < 3; i++) {
            f32* base = (f32*)this + i;
            if (base[3] < mag + base[9]) {
                base[3] = mag + base[9];
            }
            if (base[6] > base[9] - mag) {
                base[6] = base[9] - mag;
            }
        }
    }
}

void CColiNode::createShapes() {
    if (mpModel != nullptr && mpSpec != nullptr) {
        if (mRecords != nullptr) {
            if (mRecords != nullptr) {
                mtl::MemManager::deallocate(mRecords);
                mRecords = nullptr;
            }
        }
        mFlags &= ~(COLI_NODE_ACTIVE | COLI_NODE_PLACED | COLI_NODE_SHAPES_READY | COLI_NODE_COLUMN | COLI_NODE_BOX |
                    COLI_NODE_SPEC_BODY | COLI_NODE_SPEC_SOLID | COLI_NODE_INSIDE | COLI_NODE_AREAS);
        CColiWork proc;
        proc.setup(mpSpec, mpModel);
        switch (proc.createShapes(&mBodyNode, &mRecords, &mBodySize)) {
        case 1:
            mFlags |= COLI_NODE_SPEC_SOLID;
            break;
        case 2:
            mFlags |= COLI_NODE_SPEC_BODY;
            break;
        }
        mFlags |= COLI_NODE_CREATED;
        if (proc.receivesShadow()) {
            mFlags |= COLI_NODE_SHADOW;
        }
        if (proc.hasAreas()) {
            mFlags |= COLI_NODE_AREAS;
        }
    }
}

void CColiNode::resolveOverlap(ml::CVec3* out, const ml::CVec3* pos) {
    ml::CVec3 v(0.0f, 0.0f, 0.0f);
    resolveMove(out, pos, &v);
}

bool CColiNode::resolveMove(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* move) {
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    if ((mFlags & COLI_NODE_OFF) || !(mFlags & COLI_NODE_ACTIVE)) {
        return false;
    }

    if (!(mFlags & COLI_NODE_SHAPES_READY)) {
        setPos(&(*pos + *move));
    } else {
        setPos(&(mPos + *move));
    }

    bool result = false;
    if (mFlags & (COLI_NODE_ANY_COLUMN | COLI_NODE_SPEC_SOLID)) {
        CColiObject moved(mPos, mBodySize.x, mBodySize.y);
        if (mFlags & COLI_NODE_SPEC_SOLID) {
            moved.mFlags |= COLI_OBJECT_SHAPES_SOLID;
        }
        CColiAabb box;
        box.SetAsym(mPos, mBodySize.x, mBodySize.y, 0.0f);

        // Include the way back to where the move began.
        CColiAabb bounds;
        bounds = mBox;
        if (move->x || move->z || move->y) {
            f32 back = -1.0f;
            ColiMoveAabbThreshold(&box.mMax.x, (*move * back).v);
            for (int i = 0; i < 3; i++) {
                if (move->v[i] > 0.0f) {
                    (&bounds.mMin.x)[i] -= move->v[i];
                } else {
                    (&bounds.mMax.x)[i] -= move->v[i];
                }
            }
        }

        CColiNode* hits[6];
        ml::CVec3 push;
        int count = 0;

        CColiNode* node = mpNext;
        f32 maxX = bounds.mMax.x;
        for (; node != nullptr; node = node->mpNext) {
            if (!(maxX >= node->mBox.mMin.x)) {
                break;
            }
            if (getLevel() <= node->getLevel() && box.Overlaps(node)) {
                if (node->mFlags & COLI_NODE_INSIDE) {
                    if (count < 6) {
                        hits[count++] = node;
                    }
                } else if (node->pushOut(push, &moved, getLevel() == node->getLevel() ? 0.5f : 1.0f)) {
                    nw4r::math::VEC3Add(*out, *out, push);
                }
            }
        }

        node = mpPrev;
        f32 minX = bounds.mMin.x;
        for (; node != nullptr; node = node->mpPrev) {
            if (minX <= node->mBox.mMax.x) {
                if (getLevel() <= node->getLevel() && box.Overlaps(node)) {
                    if (node->mFlags & COLI_NODE_INSIDE) {
                        if (count < 6) {
                            hits[count++] = node;
                        }
                    } else if (node->pushOut(push, &moved, getLevel() == node->getLevel() ? 0.5f : 1.0f)) {
                        nw4r::math::VEC3Add(*out, *out, push);
                    }
                }
            } else if (minX > node->mSweepMax) {
                break;
            }
        }

        if ((moved.mFlags >> 15) & 1) { // COLI_OBJECT_ON_MOVING_SHAPE
            result = true;
        }

        if (count != 0) {
            ml::CVec3 pushSum(0.0f, 0.0f, 0.0f);
            bool hit = false;
            CColiObject pushed(mPos + *out, mBodySize.x, mBodySize.y);
            pushed.mPrevPos = *pos;
            pushed.mFlags |= COLI_OBJECT_USE_PREV_POS;
            for (int i = 0; i < count; i++) {
                if (hits[i]->pushOut(push, &pushed, getLevel() == hits[i]->getLevel() ? 0.5f : 1.0f)) {
                    pushSum += push;
                    hit = true;
                }
            }
            if (hit) {
                if (out->x || out->y || out->z) {
                    if (ml::CVec3::dot(pushSum, *out) < 0.0f) {
                        // The body pushes the other way: give up what the shapes pushed along it.
                        ml::CVec3 dir(pushSum);
                        dir.normalizeSub();
                        nw4r::math::VEC3Scale(dir, dir, dir.dot(*out));
                        nw4r::math::VEC3Sub(*out, *out, dir);
                        nw4r::math::VEC3Add(*out, *out, pushSum);
                    } else {
                        nw4r::math::VEC3Add(*out, *out, pushSum);
                    }
                } else {
                    *out = pushSum;
                }
            }
        }
    }
    return result;
}

int CColiNode::hitSphere(const VEC3* centre, f32 radius, u32 useBody, CColiProc* proc) {
    CColiAabb box;
    box.SetRadius(centre, radius);
    if (box.Overlaps(this)) {
        CColiObject sphere(centre, radius, proc);
        return hitObject(&sphere, useBody);
    }
    return 0;
}

int CColiNode::isPointInside(const VEC3* point, u32 useBody, u32 areas) {
    CColiWork proc;
    if (areas != 0) {
        if (mFlags & COLI_NODE_AREAS) {
            CColiObject object(point);
            if (isIdle()) return 0;
            object.mUserId = (u32)this;
            if (mRecords != nullptr && (mFlags & COLI_NODE_SHAPES_READY)) {
                proc.setup(mpSpec, mpModel, mRecords);
                if (proc.testAreas(&object) != 0) return 1;
            }
            return 0;
        }
        return 0;
    }
    CColiObject object(point);
    return testPoint(&object, useBody);
}

bool CColiNode::touchesSphere(const VEC3* centre, f32 radius) {
    CColiWork proc;
    CColiAabb box;
    if (mRecords != nullptr) {
        if (isIdle()) return false;
        if (mFlags & COLI_NODE_SHAPES_READY) {
            box.SetRadius(centre, radius);
            if (box.Overlaps(this)) {
                CColiObject object(centre, radius);
                object.mUserId = (u32)this;
                proc.setup(mpSpec, mpModel, mRecords);
                if (proc.testShapes(&object) != 0) return true;
            }
        }
    }
    return false;
}

bool CColiNode::touchesPath(const VEC3* start, const VEC3* end, f32 radius) {
    CColiWork proc; 
    if (mRecords != nullptr) {
        if (isIdle()) return false;
        if (mFlags & COLI_NODE_SHAPES_READY) {
            CColiObject object(start, end, radius);
            object.mUserId = (u32)this;
            proc.setup(mpSpec, mpModel, mRecords);
            if (proc.testShapes(&object) != 0) return true;
        }
    }
    return false;
}

int CColiNode::touchesCone(const VEC3* centre, f32 radius, f32 coneAngle, f32 coneYaw) {
    CColiWork proc;
    CColiAabb box;
    if (mRecords != nullptr) {
        if (isIdle()) return 0;
        if (mFlags & COLI_NODE_SHAPES_READY) {
            box.SetRadius(centre, radius);
            if (box.Overlaps(this)) {
                CColiObject object(centre, radius, coneAngle, coneYaw);
                object.mUserId = (u32)this;
                proc.setup(mpSpec, mpModel, mRecords);
                if (proc.testShapes(&object) != 0) return 1;
            }
        }
    }
    return 0;
}

void CColiNode::setEnabled(int enable) {
    if (enable != 0) {
        mFlags &= ~COLI_NODE_OFF;
    } else {
        mFlags = (mFlags | COLI_NODE_OFF) & ~(COLI_NODE_SHAPES_READY | COLI_NODE_PLACED | COLI_NODE_ACTIVE);
    }
}

int CColiNode::pushOut(VEC3* out, CColiObject* obj, f32 bodyScale) {
    if (isIdle()) return 0;

    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    int result = 0;
    obj->mUserId = (u32)this;

    if (mRecords != nullptr && (mFlags & COLI_NODE_SHAPES_READY)) {
        sColiObjCall.mScale = 1.0f;
        CColiWork proc;
        proc.setup(mpSpec, mpModel, mRecords);
        proc.mFlags |= COLI_WORK_CARRY;
        result = (result | proc.pushOut(out, obj, (mFlags & COLI_NODE_IGNORE_NO_MOVE) != 0)) != 0;
    }

    u32 fl = mFlags;
    if ((fl & COLI_NODE_ANY_COLUMN) || ((fl & COLI_NODE_SPEC_SOLID) && (obj->mFlags & COLI_OBJECT_SHAPES_SOLID))) {
        obj->setProc(&sColiObjCall);
        sColiObjCall.mScale = bodyScale;
        sColiObjCall.mOut = out;
        if (mFlags & COLI_NODE_INSIDE) {
            result = (result | obj->columnInsideBaseColumn(mPos, mBodySize.x, mBodySize.y)) != 0;
        } else {
            sColiObjCall.mFlat = 1;
            result = (result | obj->columnHitsBaseColumn(mPos, mBodySize.x, mBodySize.y)) != 0;
            sColiObjCall.mFlat = 0;
        }
    } else if (fl & COLI_NODE_BOX) {
        obj->setProc(&sColiObjCall);
        sColiObjCall.mScale = 1.0f;
        sColiObjCall.mOut = out;
        if (mFlags & COLI_NODE_INSIDE) {
            result = (result | obj->columnInsideBaseBox(mBodySize, mBodyMtx, mBodyInvMtx)) != 0;
        } else {
            result = (result | obj->columnHitsBaseBox(mBodySize, mBodyMtx, mBodyInvMtx)) != 0;
        }
    }
    return result;
}

int CColiNode::hitObject(CColiObject* sphere, u32 useBody) {
    CColiWork proc;
    if (isIdle()) return 0;
    sphere->mUserId = (u32)this;
    int result = 0;
    if (mRecords != nullptr && (mFlags & COLI_NODE_SHAPES_READY)) {
        proc.setup(mpSpec, mpModel, mRecords);
        if (mFlags & COLI_NODE_IGNORE_NO_QUERY) {
            proc.mFlags |= COLI_WORK_SKIP_NO_QUERY;
        }
        result = (result | proc.hitShapes(sphere)) != 0;
    }
    if (useBody != 0) {
        if (mFlags & COLI_NODE_ANY_COLUMN) {
            result = (result | sphere->sphereHitsBaseColumn(mPos, mBodySize.x, mBodySize.y)) != 0;
        }
        if (mFlags & COLI_NODE_BOX) {
            result = (result | sphere->sphereHitsBaseBox(mBodySize, mBodyMtx, mBodyInvMtx)) != 0;
        }
    }
    return result;
}

int CColiNode::hitSegment(CColiObject* segment, u32 useBody) {
    CColiWork proc;
    if (isIdle()) return 0;
    segment->mUserId = (u32)this;
    int result = 0;
    if (mRecords != nullptr && (mFlags & COLI_NODE_SHAPES_READY)) {
        proc.setup(mpSpec, mpModel, mRecords);
        if (mFlags & COLI_NODE_IGNORE_NO_QUERY) {
            proc.mFlags |= COLI_WORK_SKIP_NO_QUERY;
        }
        result = (result | proc.hitShapes(segment)) != 0;
    }
    if (useBody != 0) {
        u32 fl = mFlags;
        if (fl & COLI_NODE_INSIDE) {
            if (fl & COLI_NODE_ANY_COLUMN) {
                result = (result | segment->segmentHitsBaseColumnWall(mPos, mBodySize.x, mBodySize.y)) != 0;
            }
            if (mFlags & COLI_NODE_BOX) {
                result = (result | segment->segmentHitsBaseBoxWall(mBodySize, mBodyMtx, mBodyInvMtx)) != 0;
            }
        } else {
            if (fl & COLI_NODE_ANY_COLUMN) {
                result = (result | segment->segmentHitsBaseColumn(mPos, mBodySize.x, mBodySize.y)) != 0;
            }
            if (mFlags & COLI_NODE_BOX) {
                result = (result | segment->segmentHitsBaseBox(mBodySize, mBodyMtx, mBodyInvMtx)) != 0;
            }
        }
    }
    return result;
}

int CColiNode::testPoint(CColiObject* point, u32 useBody) {
    CColiWork proc;
    if (isIdle()) return 0;
    point->mUserId = (u32)this;
    if (mRecords != nullptr && (mFlags & COLI_NODE_SHAPES_READY)) {
        proc.setup(mpSpec, mpModel, mRecords);
        if (mFlags & COLI_NODE_IGNORE_NO_QUERY) {
            proc.mFlags |= COLI_WORK_SKIP_NO_QUERY;
        }
        if (proc.testShapes(point) != 0) return 1;
    }
    if (useBody != 0) {
        u32 flags = mFlags;
        if (flags & COLI_NODE_ANY_COLUMN) {
            return point->isPointInBaseColumn(mPos, mBodySize.x, mBodySize.y);
        }
        if (flags & COLI_NODE_BOX) {
            return point->isPointInBaseBox(mBodySize, mBodyInvMtx, mBox.mMax, mBox.mMin);
        }
    }
    return 0;
}

void CColiObjCall::Update(u32) {
    VEC3 v;
    v.x = off.x;
    v.y = off.y;
    v.z = off.z;
    nw4r::math::VEC3Scale(&v, &v, mScale);
    if (mFlat != 0) {
        v.y = 0.0f;
    }
    const VEC3& add = v;
    nw4r::math::VEC3Add(mOut, mOut, &add);
}
