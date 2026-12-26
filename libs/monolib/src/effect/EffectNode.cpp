
#include <types.h>
#include "monolib/scn/ScnColi.hpp"
#include "monolib/scn/CScn.hpp"

#include <math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CMat44.hpp"
#include "monolib/core/TexMtxSrc.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/effect/CERand.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include <new>
#include "monolib/effect/CETrail.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/effect/EffectNode.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/effect/EffectDrawCtx.hpp"
#include "monolib/effect/CERandMtx.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/core/CResEntry.hpp"

#include "monolib/math/FloatUtils.hpp"



static inline s32 EffFxType(const CEffectObj* owner) { return (u32)owner->mType; }

// Drawn on the screen, not in the scene.
static inline bool EffFxIsScreenSpace(const CEffectObj* owner) {
    return owner->mObjFlags.mScreenSpace;
}

// The nodes are models (mAct): these take the matrix without the camera.
static inline bool EffFxIsModel(const CEffectObj* owner) {
    return owner->mObjFlags.mIsModel;
}

// The nodes run on a path from the emitter to its target (EffFxMoveOnPath).
static inline BOOL EffFxIsPathType(const CEffectObj* owner) {
    s32 type = owner->mType;
    if (type == CEffectObj::TYPE_PATH_CURVE || type == CEffectObj::TYPE_PATH_LINES ||
        type == CEffectObj::TYPE_PATH_STEPS) {
        return TRUE;
    }
    return FALSE;
}


// Rotation that lays a node on the ground below it. FALSE when its data does not ask for that
// or there is no ground within the x size.
static inline BOOL EffFxAlignToGround(const CEffectObj* owner, const ml::CVec3* pos, ml::CMat34* out) {
    if (owner->mRotationData == nullptr) return FALSE;
    if (owner->mSizeData == nullptr) return FALSE;
    if (!CSchedRotationParams::isOnGround(owner->mRotationData)) return FALSE;
    f32 reach = CSchedSizeParams::getScaleX(owner->mSizeData);
    if (!ScnColi_QueryVertical(pos, -reach, 0.0f, 0x4801, 0, 0)) return FALSE;
    ml::CVec3 hit;
    ScnColi_CopyHitNormal(&hit, 0);
    Vec ang;
    f32 yaw = atan2f(hit.x, hit.z);
    f32 lenSq = hit.x * hit.x + hit.z * hit.z;
    ang.y = yaw;
    f32 len = sqrt(lenSq);
    f32 pitch = atan2f(hit.y, len);
    ang.x = 1.57f + -pitch;
    ang.z = 0.0f;
    CERotEulerXYZ(out, &ang);
    return TRUE;
}

// Basis of the node styles that face the view or turn to the camera.
static inline BOOL EffFxCameraBasis(EffectNode* node, s32 style, Mtx out) {
    switch (style) {
    case CEffectObj::NODE_QUAD_VIEW:
    case CEffectObj::NODE_MODEL_VIEW:
        cerandFaceView(out, node->mSchedule->mScene->findCamera(-1));
        return TRUE;
    case CEffectObj::NODE_QUAD_YAW:
    case CEffectObj::NODE_MODEL_YAW:
        cerandFaceCamera(out, node->mSchedule->mScene->findCamera(-1));
        return TRUE;
    }
    return FALSE;
}

// The styles that lie along the direction of the node, which is one of the world.
static inline bool EffFxIsAlongDirection(s32 style) {
    return style == CEffectObj::NODE_QUAD_DIRECTION || style == CEffectObj::NODE_STRIP ||
           style == CEffectObj::NODE_MODEL_DIRECTION;
}

// Colour of the ground below `pos`, times the ambient factor and doubled, from 0 to 1. False when the node
// has no size data or there is no coloured ground within the x size.
static inline bool EffFxSampleGroundColor(EffectNode* node, const ml::CVec3* pos, ml::CVec3* tint) {
    CSchedSizeParams* size = node->mOwner->mSizeData;
    if (size == nullptr) return false;
    if (!ScnColi_QueryVertical(pos, -CSchedSizeParams::getScaleX(size), 0.0f, 0x4801, 0, 0)) {
        return false;
    }
    if (ScnColi_GetHitColor(tint)) {
        CSchedColorParams* color = node->mOwner->mColorData;
        if (color != nullptr) {
            f32 s = CSchedColorParams::getAmbientFactor(color);
            tint->x *= s;
            tint->y *= s;
            tint->z *= s;
        }
        tint->x *= 2.0f;
        tint->y *= 2.0f;
        tint->z *= 2.0f;
        if (tint->x > 1.0f) tint->x = 1.0f;
        if (tint->y > 1.0f) tint->y = 1.0f;
        if (tint->z > 1.0f) tint->z = 1.0f;
        if (tint->x < 0.0f) tint->x = 0.0f;
        if (tint->y < 0.0f) tint->y = 0.0f;
        if (tint->z < 0.0f) tint->z = 0.0f;
        return true;
    }
    return false;
}

// Alpha by the distance from the camera, see EffFadeTable. Effects on the screen, copies of the view and
// effects without a table don't fade.
static inline s32 EffFxFadeAlpha(EffectNode* node, const ml::CVec3* pos, s32 alpha) {
    EffFadeTable* tr;
    CEffectObj* owner = node->mOwner;
    tr = owner->mFadeTable;
    if (EffFxIsScreenSpace(owner)) return alpha;
    if (tr == nullptr) return alpha;
    if (EffFxType(owner) == CEffectObj::TYPE_VIEW_STREAKS) return alpha;
    CScnItemCamera* cam = node->mSchedule->mScene->findCamera(-1);
    ml::CVec3 diff = *pos - cam->mTransform.mPrevPos;
    f32 dist = PSVECMag(diff);
    f32 range = (s32)(tr->mNearEnd - tr->mNearStart);
    if (0.0f < range && dist <= tr->mNearEnd) {
        f32 t = (dist - tr->mNearStart) / range;
        t = t > 0.0f ? t : 0.0f;
        return (u8)alpha * t;
    }
    range = (s32)(tr->mFarEnd - tr->mFarStart);
    if (0.0f < range && tr->mFarStart <= dist) {
        f32 t = 1.0f - (dist - tr->mFarStart) / range;
        t = t > 0.0f ? t : 0.0f;
        return (u8)alpha * t;
    }
    return alpha;
}

// Draw gate shared by the node-walk renderers: every style but the strip needs a living node
// with an alpha above 0; every node must be placed and have a resolvable layout bind.
static inline bool EffFxCanDraw(EffectNode* node) {
    s32 type = node->mOwner->mNodeStyle;
    if (type != CEffectObj::NODE_STRIP) {
        if (!node->flags.mAlive) return false;
        if (!node->flags.mVisible) return false;
    }
    if (!node->flags.mPlaced) return false;
    if (!node->mBind.canResolveTarget()) return false;
    return true;
}

// Sets the colour of the node. The callers build the colour in a word-aligned local; the alignment
// is inferred from the code of the original, the source it came from is not known.
static inline void EffFxSetNodeColor(RenderNode* node, GXColor col) { node->col = col; }

// Colour of the node (mCurColor RGBA floats) as a byte color, built in a
// word-aligned local like the walks' own color (see EffFxSetNodeColor).
static inline GXColor EffFxNodeColor(const EffectNode* node) {
    GXColor col ALIGN(4) = {(u8)(255.0f * node->mCurColor.r), (u8)(255.0f * node->mCurColor.g),
                   (u8)(255.0f * node->mCurColor.b), (u8)(255.0f * node->mCurColor.a)};
    return col;
}


// Brings the matrix to draw with into view space, or fits it to the width of the screen, which data
// takes as 854.
static inline void EffFxApplyNodeSpace(EffectNode* node, RenderNode* drawn) {
    switch (EffFxType(node->mOwner)) {
    case CEffectObj::TYPE_NODES:
    case CEffectObj::TYPE_VIEW_STREAKS:
    case CEffectObj::TYPE_VIEW_BLUR:
    case CEffectObj::TYPE_VIEW_ZOOM:
    case CEffectObj::TYPE_SCREEN_TINT:
    case CEffectObj::TYPE_PATH_CURVE:
    case CEffectObj::TYPE_PATH_LINES:
    case CEffectObj::TYPE_PATH_STEPS:
    case CEffectObj::TYPE_VIEW_WARP:
        if (!EffFxIsScreenSpace(node->mOwner) && !EffFxIsModel(node->mOwner)) {
            ml::CMat34 world;
            ml::CMat34 view;
            CScnItemCamera* cam = node->mSchedule->mScene->findCamera(-1);
            PSMTXConcat(cam->mTransform.mLocalMatInv.mtx, drawn->mtx.mtx, view.mtx);
            world = view;
            drawn->mtx = world;
        } else if (EffFxIsScreenSpace(node->mOwner)) {
            if (CSchedEmitterParams::getBindType(node->mOwner->getSourceData()) == CLytBind::BIND_SCREEN_POS) {
                f32 ratio = (f32)CDeviceVI::getRenderModeObj()->fbWidth / 854.0f;
                drawn->mtx.m[0][3] *= ratio;
            } else if (CSchedEmitterParams::getBindType(node->mOwner->getSourceData()) == CLytBind::BIND_SCREEN) {
                f32 ratio = (f32)CDeviceVI::getRenderModeObj()->fbWidth / 854.0f;
                ml::CVec3 scale(ratio, 1.0f, 1.0f);
                ml::CMat34& out = drawn->mtx;
                PSMTXScaleApply(drawn->mtx.mtx, out.mtx, scale.x, scale.y, scale.z);
            }
        }
        break;
    }
}

// The second texture for the kinds that draw the view: still and not repeated unless the effect scrolls it.
static inline void EffFxInitTexMtxSrc(EffectNode* node, TexMtxSrc* src, CResEntry* res) {
    src->init(res, node->mSlots.mSlotB);
    if (node->mOwner->mTexScrollData != nullptr) {
        src->mWrap = (GXTexWrapMode)CSchedTexScrollParams::getWrapB(node->mOwner->mTexScrollData);
        src->setTrans(&node->mTexScroll.mScroll.z);
        src->mScale.set((u8)CSchedTexScrollParams::getRepeatBX(node->mOwner->mTexScrollData),
                        (u8)CSchedTexScrollParams::getRepeatBY(node->mOwner->mTexScrollData), 0.0f);
    }
}


// Edge of a chain strip at one node: the two sides and the centre.
struct EffStripEdge {
    ml::CVec3 left;
    ml::CVec3 center;
    ml::CVec3 right;
};

static inline void EffFxStripEdgeFrom(EffStripEdge* edge, EffectNode* node) {
    edge->left = node->mNodeMtx * ml::CVec3(-0.5f, 0.0f, 0.0f);
    edge->center = node->mNodeMtx.getTranslation();
    edge->right = node->mNodeMtx * ml::CVec3(0.5f, 0.0f, 0.0f);
}

// p = m * p (affine 3x4 transform, written back word-wise).
static inline void EffFxXformPoint(const Mtx m, ml::CVec3* p) {
    ml::CVec3 v(p->x * m[0][0] + p->y * m[0][1] + p->z * m[0][2] + m[0][3],
                p->x * m[1][0] + p->y * m[1][1] + p->z * m[1][2] + m[1][3],
                p->x * m[2][0] + p->y * m[2][1] + p->z * m[2][2] + m[2][3]);
    *p = v;
}


// GX state set by the last draw, -1 when unknown.
s32 sCachedZMode;
s32 sCachedTevMode;
s32 sCachedMatColor;
s32 sCachedTexGenCount;

void EffectNode::clear() {
    mPoolIndex = -1;
    mNextIndex = -1;
    mParentIndex = -1;
    mStateFlags = 0;
    mTrail = nullptr;
    mAct = nullptr;
    mLight = nullptr;
    mRandomizer = nullptr;
}

void EffectNode::release() {
    IEffectAct* act = mAct;
    if (act != nullptr) {
        mSchedule->mScene->releaseItem(act);
        mAct = nullptr;
    }
    if (mTrail) {
        delete mTrail;
        mTrail = nullptr;
    }
    if (mLight) {
        delete mLight;
        mLight = nullptr;
    }
    if (mRandomizer) {
        operator delete(mRandomizer);
        mRandomizer = nullptr;
    }
    mPoolIndex = -1;
    mNextIndex = -1;
    mParentIndex = -1;
    mStateFlags = 0;
}

void EffectNode::init(const EffectNodeInit* src) {
    s32 type = EffFxType(src->mOwner);
    mParentIndex = src->mParentIndex;
    mStateFlags = 0;
    flags.mAlive = 1;
    flags.mHold = 1;
    flags.mIsSecond = src->mIsSecond;
    flags.mSpinPositive = ml::math::mtRand();
    mSchedule = src->mSchedule;
    mOwner = src->mOwner;
    mTime = 1.0f;
    mTimeScale = 1.0f;
    mTimeStep = 0.0f;
    mTimeLeft = 0.0f;
    memset(mSpawnTimers, 0, sizeof(mSpawnTimers));

    mNodeMtx = ml::CMat34::identity;
    mCurColor = ml::CCol4::white;
    mMoveDir.x = 0.0f;
    mMoveDir.y = 0.0f;
    mMoveDir.z = 1.0f;
    mBindMtx = ml::CMat34::identity;

    mPath.init(mOwner->mPathData, type);
    mSpeed.init(mOwner->mSpeedData);
    mSlots.init(mOwner->mSlotsData);
    mTexScroll.init(mOwner->mTexScrollData);
    mSize.init(mOwner->mSizeData);
    mColor.init(mOwner->mColorData);
    mRotation.init(mOwner->mRotationData, EffFxIsScreenSpace(mOwner));
    mLocalOffset.init(mOwner->mLocalOffsetData);

    if (type == CEffectObj::TYPE_NODES_ABOVE) {
        // Ends in its first frame unless its life data says otherwise.
        flags.mHold = 0;
    }
    bool isModel = EffFxIsModel(mOwner);
    if (isModel) {
        CSchedule* sched = mSchedule;
        CScn* scn = sched->mScene;
        mAct = sched->mResource->createModel(scn, (s32)mSlots.mSlotA);
    }

    if (type == CEffectObj::TYPE_TRAIL) {
        // Trails need a heap that has some room left.
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) > 0x8000) {
            CETrail* trail;
            if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CETrail)) {
                trail = new (gEffectSystem.allocHandle) CETrail((s32)mSize.mVec.y,
                                                       (s32)mSize.mVec.z, mSchedule,
                                                       mOwner->getSourceData(),
                                                       mOwner->getTrailEndData(), flags.mIsSecond, nullptr);
            } else {
                trail = nullptr;
            }
            mTrail = trail;
        }
    }
    if (type == CEffectObj::TYPE_LIGHT) {
        CETrailLight* light;
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CETrailLight)) {
            light = new (gEffectSystem.allocHandle) CETrailLight(mSchedule->mScene);
        } else {
            light = nullptr;
        }
        mLight = light;
    }
    if (type == CEffectObj::TYPE_VIEW_STREAKS) {
        CERandomizerSimple* rnd;
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CERandomizerSimple)) {
            rnd = new (gEffectSystem.allocHandle) CERandomizerSimple();
        } else {
            rnd = nullptr;
        }
        mRandomizer = rnd;
        rnd->create(-1);
    }

    EffLifeTable* life = mOwner->mLifeData;
    if (life != nullptr) {
        mTimeLeft = life->mLifeFrames;
        if (0.0f < mTimeLeft) {
            flags.mHold = 0;
        }
        EffLifeTable* speed = mOwner->mLifeData;
        f32 rnd = (f32)(s32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        mTimeScale = rnd * speed->mSpeedRange + 1.0f;
        if (mTimeScale <= 0.0f) {
            mTimeScale = 1.0f;
        }
    }
}

s32 CEffectObj::getType() const { return mType; }

// Places a new node: the matrices of the emitter and of its target, and the start, the direction and
// the target of the node in their spaces.
void EffectNode::place(const EffectNodeStart* src) {
    this->mPosMtx = src->mPosMtx;
    this->mTargetMtx = src->mTargetMtx;
    ml::CMat34 inv;
    this->mPosMtx.invert(&inv);
    ml::CVec3 pos = inv * src->mPos;
    this->mStartPos = pos;
    this->mPos = pos;
    this->mCenter = pos;
    // Direction: rotate only.
    inv.m[0][3] = inv.m[1][3] = inv.m[2][3] = 0.0f;
    this->mDir = inv * src->mDir;
    this->mTargetMtx.invert(&inv);
    this->mTargetPos = inv * src->mTarget;
    CEffectObj* owner = this->mOwner;
    CSchedPathParams* path = owner->mPathData;
    const char* name = CSchedPathParams::getName(path);
    s32 type = CSchedPathParams::getBindType(path);
    this->mBind.setup(this->mSchedule, type, name, false);
    this->mOffset = ml::CVec3::zero;
    this->mStateFlags = (u16)(this->mStateFlags | STATE_PLACED);
}

// Steps the curves of the node, and the time it has left.
void EffectNode::stepAnims(f32 delta) {
    mTimeStep = delta * mTimeScale;

    if (!flags.mAlive) {
        return;
    }

    // A stopped schedule ends its nodes.
    bool stopped = mSchedule->isStopped();
    if (stopped) {
        flags.mHold = 0;
        mTimeLeft = 0.0f;
    }

    // The channel of the schedule may cut the life of the node short.
    u8 channels;
    CEffectObj* owner = mOwner;
    if (owner->mLifeData != nullptr) {
        channels = owner->mLifeData->mCutChannels;
        if (channels != 0 && !flags.mCutShort) {
            s8 channel = mSchedule->mChannel;
            if (channel > 0 && ((1 << (channel - 1)) & channels)) {
                flags.mHold = 0;
                mTimeLeft = owner->mLifeData->mCutFrames;
                flags.mCutShort = 1;
            }
        }
    }

    if (!flags.mHold) {
        mTimeLeft -= mTimeStep;
    }

    // The curves stand still for the first frame of the node.
    s32 isFirst = (mTime <= 1.0f);
    f32 step = mTimeStep;
    f32 frame = CDeviceVI::isTvFormatPal() ? 1.2f : 1.0f;
    if (frame < step) {
        if (isFirst) {
            isFirst = 0;
            step -= frame;
        }
    }

    if (!isFirst) {
        CSchedAnimFlags f = mPath.mFlags;
        if (f.isActive() || f.mMode != 0) {
            mPath.advance(mOwner->mPathData, step, mSchedule);
        }
        if (mSpeed.mFlags.isActive()) {
            mSpeed.advance(mOwner->mSpeedData, step, mSchedule);
        }
        if (mSlots.mFlags.isActive()) {
            mSlots.advance(mOwner->mSlotsData, step, mSchedule);
        }
        if (mTexScroll.mFlags.isActive()) {
            mTexScroll.advance(mOwner->mTexScrollData, step, mSchedule);
        }
        if (mLocalOffset.mFlags.isActive()) {
            mLocalOffset.advance(mOwner->mLocalOffsetData, step, mSchedule);
        }
    }

    // Size: a shared one follows the anim of the effect object, else the node runs its own.
    if (!CSchedSizeParams::isShared(mOwner->mSizeData)) {
        if (!isFirst && mSize.mFlags.isActive()) {
            mSize.advance(mOwner->mSizeData, step, mSchedule);
        }
    } else {
        CEffectObj* owner = mOwner;
        mSize.mFrame = owner->mSize.mFrame;
        mSize.mFlags = owner->mSize.mFlags;
        mSize.mElem = owner->mSize.mElem;
        mSize.mNextElem = owner->mSize.mNextElem;
        mSize.mElemCount = owner->mSize.mElemCount;
        mSize.mScale = owner->mSize.mScale;
        mSize.mRate = owner->mSize.mRate;
        mSize.mVec = owner->mSize.mVec;
    }

    // Rotation, likewise.
    if (!CSchedRotationParams::isShared(mOwner->mRotationData)) {
        if (!isFirst && mRotation.mFlags.isActive()) {
            mRotation.advance(mOwner->mRotationData, step, mSchedule);
        }
    } else {
        CEffectObj* owner = mOwner;
        mRotation.mFrame = owner->mRotation.mFrame;
        mRotation.mFlags = owner->mRotation.mFlags;
        mRotation.mElem = owner->mRotation.mElem;
        mRotation.mNextElem = owner->mRotation.mNextElem;
        mRotation.mElemCount = owner->mRotation.mElemCount;
        mRotation.mNegate = owner->mRotation.mNegate;

        mRotation.mOffset = owner->mRotation.mOffset;
        mRotation.mRate = owner->mRotation.mRate;
        mRotation.mRot = owner->mRotation.mRot;
        mRotation.mSign = owner->mRotation.mSign;
    }

    // Colour, likewise.
    if (!CSchedColorParams::isShared(mOwner->mColorData)) {
        if (!isFirst && mColor.mFlags.isActive()) {
            mColor.advance(mOwner->mColorData, step, mSchedule);
        }
    } else {
        CEffectObj* owner = mOwner;
        mColor.mFrame = owner->mColor.mFrame;
        mColor.mFlags = owner->mColor.mFlags;
        mColor.mElem = owner->mColor.mElem;
        mColor.mNextElem = owner->mColor.mNextElem;
        mColor.mElemCount = owner->mColor.mElemCount;
        mColor.mKey = owner->mColor.mKey;
        mColor.mAlpha = owner->mColor.mAlpha;
        mColor.mGain = owner->mColor.mGain;
    }

    // A model runs its own animation at the same speed.
    if (EffFxIsModel(mOwner) && mAct != nullptr) {
        mAct->setAnimSpeed(mTimeStep);
    }
}

// Moves a placed node for one frame and lets its light or trail follow.
void EffectNode::move() {
    if (!this->flags.mPlaced) return;
    s32 type = this->mOwner->getType();
    ml::CVec3 pos;
    ml::CVec3 prev;
    this->flags.mReachedNow = 0;
    this->getWorldPos(&prev);
    this->stepPos();
    this->addDrift();
    this->addPull(prev);
    this->getWorldPos(&pos);
    if (1.0f < this->mTime) {
        this->testTargetReached(prev, pos);
        this->testPullPointReached(prev, pos);
    }
    if (!this->flags.mHold) {
        this->endWhenTimeIsUp();
    }
    this->updateMoveDir(&prev, &pos);
    this->updateMatrices(&pos, &this->mMoveDir);
    if (type == CEffectObj::TYPE_LIGHT) this->driveLight(&pos);
    if (type == CEffectObj::TYPE_TRAIL) this->markTrailDirty();
}

void EffectNode::stepTime() {
    u32 flags = mStateFlags;
    if (!((flags >> 11) & 1)) return;
    if (!((flags >> 15) & 1)) return;
    mTime += mTimeStep;
}

// Turns one end of the line about the point where the node was last, so that the line runs through that
// point again after an end has moved.
static inline void EffFxTurnLine(EffectNode* node, ml::CVec3& start, ml::CVec3& target, f32 ratio) { // name-guess
    ml::CVec3 toA = node->mCenter - start;
    ml::CVec3 toB = target - node->mCenter;
    f32 lenA = PSVECMag(toA);
    f32 lenB = PSVECMag(toB);
    if (ratio * (lenA + lenB) < lenA) {
        if (!toA.isZero()) {
            toA.normalizeSub();
            target = node->mCenter + toA * lenB;
        }
    } else {
        if (!toB.isZero()) {
            toB.normalizeSub();
            start = node->mCenter - toB * lenA;
        }
    }
}

// Moves a node of a path type. The path data gives how far it is from start to target (z) and how far it is
// off that line (x and y, times mValue); without it the node goes straight, in its life time.
static inline void EffFxMoveOnPath(EffectNode* node) {
    ml::CVec3 start = node->mPosMtx * node->mStartPos;
    ml::CVec3 target = node->mTargetMtx * node->mTargetPos;
    if (node->mOwner->mPathData != nullptr) {
        ml::CVec3 diff = target - start;
        f32 ratio = node->mPath.mPos.z;
        if (!(ratio <= 0.0f || 1.0f <= ratio)) {
            EffFxTurnLine(node, start, target, ratio);
        }
        node->mCenter = (target - start) * ratio + start;
        ml::CVec3 ofs;
        ofs.x = node->mPath.mPos.x * node->mPath.mValue;
        ofs.y = node->mPath.mPos.y * node->mPath.mValue;
        ofs.z = 0.0f;
        ml::CVec3 ang;
        ang.y = -ml::math::atan2Rad(diff.x, -diff.z);
        ang.x = ml::math::atan2Rad(diff.y, diff.getLengthXZ());
        ml::CMat34 rot;
        CERotXMatrix(rot.mtx, ang.x);
        CERotYConcat(&rot, ang.y);
        ofs = rot * ofs;
        node->mPos = node->mCenter + ofs;
    } else {
        EffLifeTable* life = node->mOwner->mLifeData;
        if (life != nullptr) {
            if (0.0f < node->mTimeLeft && life->mLifeFrames != 0) {
                f32 t = 1.0f - node->mTimeLeft / life->mLifeFrames;
                node->mPos = (target - start) * t + start;
            } else {
                node->mPos = target;
            }
        } else {
            node->mPos = target;
        }
    }

    // Back into the space of the emitter.
    ml::CMat34 inv;
    node->mPosMtx.invert(&inv);
    node->mPos = inv * node->mPos;
}

// Moves a node of the other types along its direction.
static inline void EffFxMoveBySpeed(EffectNode* node) {
    f32 dist = node->mSpeed.mValue * node->mTimeStep;
    if (dist) {
        ml::CVec3 v = node->mDir * dist;
        if (node->mSchedule->HasScale()) {
            v.x *= node->mSchedule->mScale.x;
            v.y *= node->mSchedule->mScale.y;
            v.z *= node->mSchedule->mScale.z;
        }
        nw4r::math::VEC3Add(node->mPos, node->mPos, v);
    }
}

// Moves the node on its path or by its speed.
void EffectNode::stepPos() {
    CEffectObj* owner = this->mOwner;
    if (!EffFxIsPathType(owner)) {
        EffFxMoveBySpeed(this);
        return;
    }

    EffFxMoveOnPath(this);
}
// Adds the drift, which for instance makes the nodes fall.
inline void EffectNode::addDrift() {
    CEffectObj* owner = this->mOwner;
    EffDriftTable* drift = owner->mDriftData;
    if (drift) {
        f32 dist = this->mTimeStep * (drift->mSpeed / 30.0f);
        if (dist) {
            ml::CVec3 v;
            v.x = dist * drift->mDirX;
            v.y = dist * drift->mDirY;
            v.z = dist * drift->mDirZ;
            if (drift->mIsConstant == 0) {
                nw4r::math::VEC3Scale(v, v, this->mTime);
            }
            CSchedule* sched = this->mSchedule;
            bool scaled = sched->HasScale();
            if (scaled) {
                v.x *= sched->mScale.x;
                v.y *= sched->mScale.y;
                v.z *= sched->mScale.z;
            }
            nw4r::math::VEC3Add(this->mOffset, this->mOffset, v);
        }
    }
}

// Refreshes what the path or the pull of the node hangs on, as its data asks for (SCHED_REFRESH_). A stopped node
// refreshes nothing, a node in its first frame both.
static inline void EffFxRefreshBind(EffectNode* node, const CSchedPathParams* path) {
    u8 mode = path != nullptr ? path[-1].mRefresh : 0;
    if (node->mTimeStep <= 0.0f) mode = 0;
    if (node->mTime <= 1.0f) mode = SCHED_REFRESH_ALL;
    node->mBind.refreshPlayer();
    if (mode != 0) {
        EffectNode* parent = SchedNode_FetchByIndex(node->mParentIndex);
        if (mode & SCHED_REFRESH_MATRIX) node->mBind.refreshMatrix(parent);
        if (mode & SCHED_REFRESH_TRANS) node->mBind.refreshTrans(parent);
    }
}

// Adds the pull towards a point to the offset; the path types have none.
inline void EffectNode::addPull(const ml::CVec3& pos) {
    CEffectObj* owner = this->mOwner;
    if (EffFxIsPathType(owner)) return;
    CSchedPathParams* path = owner->mPathData;
    if (!path) return;
    EffFxRefreshBind(this, path);
    f32 dist = this->mPath.mValue * this->mTimeStep;
    if (!dist) return;
    ml::CVec3 point = this->mBind.mMtx * this->mPath.mPos;
    if (point == pos) return;
    this->mOffset += (point - pos).normalizeSub() * dist;
}
inline void EffectNode::testTargetReached(const ml::CVec3& from, const ml::CVec3& to) {
    if (this->flags.mReached) return;
    ml::CVec3 target = this->mTargetMtx * this->mTargetPos;
    if (!isPointPassed(from, to, target)) return;
    this->mStateFlags = (u16)(this->mStateFlags | STATE_REACHED | STATE_REACHED_NOW);
    CSchedEmitterParams* params = this->mOwner->mTargetData;
    if (params == nullptr) return;
    s32 endNode = CSchedEmitterParams::getEndNode(params);
    if (endNode == 0) return;
    this->flags.mHold = 0;
    this->mTimeLeft = 0.0f;
}
inline void EffectNode::testPullPointReached(const ml::CVec3& from, const ml::CVec3& to) {
    CEffectObj* owner = this->mOwner;
    if (EffFxIsPathType(owner)) return;
    CSchedPathParams* path = owner->mPathData;
    if (path == nullptr) return;
    u8 endNode = CSchedPathParams::getEndNode(path);
    if (!endNode) return;
    ml::CVec3 point = this->mBind.mMtx * this->mPath.mPos;
    if (!isPointPassed(from, to, point)) return;
    this->flags.mHold = 0;
    this->mTimeLeft = 0.0f;
}

// Only the longest axis of a..b is looked at, so a point beside the segment counts too. When a and b are the same,
// p has to be close to it.
s32 EffectNode::isPointPassed(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& p) {
    ml::CVec3 len;
    if (a == b) {
        return ml::CVec3::distSq(a, p) <= 0.05f;
    }
    len.x = ml::math::abs(b.x - a.x);
    len.y = ml::math::abs(b.y - a.y);
    len.z = ml::math::abs(b.z - a.z);
    if (len.y < len.x) {
        if (len.z < len.x) {
            // X dominant
            if (a.x <= p.x && p.x <= b.x) return 1;
            if (b.x <= p.x && p.x <= a.x) return 1;
            return 0;
        }
    } else if (len.z < len.y) {
        // Y dominant
        if (a.y <= p.y && p.y <= b.y) return 1;
        if (b.y <= p.y && p.y <= a.y) return 1;
        return 0;
    }
    // Z dominant
    if (a.z <= p.z && p.z <= b.z) return 1;
    if (b.z <= p.z && p.z <= a.z) return 1;
    return 0;
}

inline void EffectNode::endWhenTimeIsUp() {
    if (0.0f < this->mTimeLeft) return;
    this->flags.mAlive = 0;
}

inline void EffectNode::updateMoveDir(const ml::CVec3* from, const ml::CVec3* to) {
    // A node that has hardly moved keeps its direction.
    ml::CVec3 out = *to - *from;
    if (out.x < -0.0001f || 0.0001f < out.x ||
        out.y < -0.0001f || 0.0001f < out.y ||
        out.z < -0.0001f || 0.0001f < out.z) {
        if (out.x * out.x + out.y * out.y + out.z * out.z == 0.0f) {
            out = ml::CVec3::zero;
        } else {
            PSVECNormalize(out, out);
        }
        this->mMoveDir = out;
    }
}

// Matrices and colour to draw the node with; a model gets them at once.
void EffectNode::updateMatrices(ml::CVec3* pos, ml::CVec3* dir) {
    u32 style = this->mOwner->getNodeStyle();
    ml::CMat34 rot;
    ml::CVec3 size;
    this->calcRotation(&rot, style, dir);
    this->calcSize(&size, style);
    this->calcColor(&this->mCurColor, pos);
    this->flags.mVisible = this->mCurColor.a ? 1 : 0;
    this->calcMatrices(&this->mNodeMtx, &this->mBindMtx, style, pos, &rot, &size);
    if (this->mAct) {
        this->applyToModel(this->mAct, &this->mNodeMtx, &size, &this->mCurColor, this->mSchedule->getColorChannel() != 0);
    }
}

s32 CEffectObj::getNodeStyle() const {
    return mNodeStyle;
}

u32 CSchedule::getColorChannel() const { return mColorChannel; }

inline void EffectNode::driveLight(ml::CVec3* p) {
    if (this->mLight != nullptr && this->mOwner->mSizeData != nullptr) {
        this->mLight->Drive(p, (s32)this->mSize.mVec.z, &this->mCurColor, this->mSize.mVec.x, this->mSize.mVec.y);
    }
}

inline void EffectNode::markTrailDirty() {
    if (this->mTrail == nullptr) return;
    if (this->mTimeStep <= 0.0f) return;
    this->mStateFlags |= STATE_TRAIL_DIRTY;
}
inline void EffectNode::getWorldPos(ml::CVec3* out) {
    *out = this->mPos;
    ml::CVec3 moved;
    ml::CVec3 res;
    this->mPosMtx.mul(res, *out);
    moved.set(res);
    *out = moved;
    *out += this->mOffset;
}

// out = m * out, through a temporary (PSMTXConcat cannot write its input).
static inline void EffFxPreConcat(ml::CMat34& out, const ml::CMat34& m) {
    ml::CMat34 conc;
    PSMTXConcat(m.mtx, out.mtx, conc.mtx);
    out = conc;
}

// The node's own rotation, by the way its kind of node is shown.
inline void EffectNode::calcRotation(ml::CMat34* a, u32 style, ml::CVec3* dir) {
    ml::CMat34& out = *a;
    out = ml::CMat34::identity;
    switch (style) {
    case CEffectObj::NODE_QUAD_VIEW:
    case CEffectObj::NODE_QUAD_YAW:
    case CEffectObj::NODE_MODEL_VIEW:
    case CEffectObj::NODE_MODEL_YAW:
        if (this->mRotation.mRot.z) CERotZMatrix(out.mtx, this->mRotation.mRot.z);
        break;
    case CEffectObj::NODE_QUAD_UPRIGHT:
    case CEffectObj::NODE_QUAD_LYING:
    case CEffectObj::NODE_MODEL_UPRIGHT:
    case CEffectObj::NODE_MODEL_LYING:
        CERotEulerOrder(&out, this->mRotation.mRot, this->mOwner->mRotOrder);
        break;
    case CEffectObj::NODE_QUAD_DIRECTION:
    case CEffectObj::NODE_MODEL_DIRECTION: {
        Vec v;
        v.x = this->mRotation.mRot.x;
        v.y = 1.57f + this->mRotation.mRot.y;
        v.z = this->mRotation.mRot.z;
        CERotEulerOrder(&out, &v, this->mOwner->mRotOrder);
        f32 yaw = atan2f(dir->x, dir->z);
        f32 lenSq = dir->x * dir->x + dir->z * dir->z;
        v.y = yaw;
        f32 len = sqrt(lenSq);
        f32 pitch = atan2f(dir->y, len);
        v.z = 0.0f;
        v.x = -pitch;
        ml::CMat34 aimMtx;
        CERotEulerXYZ(&aimMtx, &v);
        EffFxPreConcat(out, aimMtx);
        break;
    }
    case CEffectObj::NODE_STRIP: {
        ml::CVec3 v;
        v = this->mRotation.mRot;
        CERotEulerOrder(&out, v, this->mOwner->mRotOrder);
        f32 yaw = atan2f(dir->x, dir->z);
        f32 lenSq = dir->x * dir->x + dir->z * dir->z;
        v.y = yaw;
        f32 len = sqrt(lenSq);
        f32 pitch = atan2f(dir->y, len);
        v.z = 0.0f;
        v.x = -pitch;
        ml::CMat34 aimMtx;
        CERotEulerXYZ(&aimMtx, v);
        EffFxPreConcat(out, aimMtx);
        break;
    }
    }
}
// Size of the node: on the screen in pixels of its texture, else scaled with the schedule.
inline void EffectNode::calcSize(ml::CVec3* out, u32 style) {
    *out = this->mSize.mVec;
    switch (EffFxType(this->mOwner)) {
    case CEffectObj::TYPE_NODES:
    case CEffectObj::TYPE_PATH_CURVE:
    case CEffectObj::TYPE_PATH_LINES:
    case CEffectObj::TYPE_PATH_STEPS: {
        CEffectObj* owner = this->mOwner;
        if (!owner->mObjFlags.mIsModel && owner->mObjFlags.mScreenSpace) {
            if (this->mSlots.mSlotA >= 0) {
                TPLHeader* tex = this->mSchedule->mResource->getTexture(this->mSlots.mSlotA);
                s32 width = tex->width;
                s32 height = tex->height;
                out->x = out->x * (f32)width;
                out->y = out->y * (f32)height;
            } else if (this->mSlots.mSlotB >= 0) {
                TPLHeader* tex = this->mSchedule->mResource->getTexture(this->mSlots.mSlotB);
                s32 width = tex->width;
                s32 height = tex->height;
                out->x = out->x * (f32)width;
                out->y = out->y * (f32)height;
            }
            out->z = 0.0f;
        }
        break;
    }
    case CEffectObj::TYPE_TRAIL: {
        f32 v = 1.0f;
        out->x = v;
        out->y = v;
        out->z = v;
        break;
    }
    }
    // What lies has its second side along z.
    if ((u32)(style - CEffectObj::NODE_QUAD_LYING) <= CEffectObj::NODE_STRIP - CEffectObj::NODE_QUAD_LYING ||
        (u32)(style - CEffectObj::NODE_MODEL_LYING) <= CEffectObj::NODE_MODEL_DIRECTION - CEffectObj::NODE_MODEL_LYING) {
        f32 y = out->y;
        out->y = out->z;
        out->z = y;
    }
    CSchedule* sched = this->mSchedule;
    if (sched->HasScale()) {
        CSchedEmitterParams* source = this->mOwner->getSourceData();
        s32 shape = CSchedEmitterParams::getShape(source);
        if (shape != CSchedEmitterParams::SHAPE_UNSCALED) {
            out->x *= sched->mScale.x;
            out->y *= sched->mScale.y;
            out->z *= sched->mScale.z;
        }
    }
}

static inline bool EffFxIsOriented(BOOL grounded, BOOL faceCamera) {
    return grounded || faceCamera;
}
inline void EffectNode::calcMatrices(ml::CMat34* nodeMtx, ml::CMat34* bindMtx, s32 style, ml::CVec3* pos,
                   ml::CMat34* rot, ml::CVec3* size) {
    EffObjFlags fb = this->mOwner->mObjFlags;
    if (fb.mScreenSpace) {
        style = fb.mIsModel ? CEffectObj::NODE_MODEL_UPRIGHT : CEffectObj::NODE_QUAD_UPRIGHT;
    }
    ml::CMat34 ground;
    BOOL grounded = EffFxAlignToGround(this->mOwner, pos, &ground);
    Mtx camBasis;
    BOOL faceCamera = EffFxCameraBasis(this, style, camBasis);
    // Is the rotation one of the world, not one of the emitter?
    BOOL inWorld = TRUE;
    bool turned = EffFxIsOriented(grounded, faceCamera) || EffFxIsAlongDirection(style);
    if (!turned && EffFxType(this->mOwner) != CEffectObj::TYPE_NODES_UPRIGHT) {
        inWorld = FALSE;
    }
    // A quarter turn about x for what lies.
    switch (style) {
    case CEffectObj::NODE_QUAD_VIEW:
    case CEffectObj::NODE_QUAD_YAW:
    case CEffectObj::NODE_QUAD_UPRIGHT:
    case CEffectObj::NODE_MODEL_VIEW:
    case CEffectObj::NODE_MODEL_YAW:
    case CEffectObj::NODE_MODEL_UPRIGHT:
        cerandIdentity(nodeMtx);
        break;
    case CEffectObj::NODE_QUAD_LYING:
    case CEffectObj::NODE_QUAD_DIRECTION:
    case CEffectObj::NODE_STRIP:
    case CEffectObj::NODE_MODEL_LYING:
    case CEffectObj::NODE_MODEL_DIRECTION:
        cerandRotateX90(nodeMtx->mtx);
        break;
    }
    PSMTXScaleApply(nodeMtx->mtx, nodeMtx->mtx, size->x, size->y, size->z);
    if (this->mLocalOffset.mFlags.mMode != 0) {
        Vec ofs;
        ofs.x = this->mLocalOffset.mOffset.x;
        ofs.y = this->mLocalOffset.mOffset.y;
        ofs.z = this->mLocalOffset.mOffset.z;
        if (!CSchedOffsetParams::isNodeScale(this->mOwner->mLocalOffsetData)) {
            CSchedule* sched = this->mSchedule;
            if (sched->mFlags.mHasScale &&
                CSchedEmitterParams::getShape(this->mOwner->getSourceData()) != CSchedEmitterParams::SHAPE_UNSCALED) {
                ofs.x *= sched->mScale.x;
                ofs.y *= sched->mScale.y;
                ofs.z *= sched->mScale.z;
            }
        } else {
            ofs.x *= size->x;
            ofs.y *= size->y;
            ofs.z *= size->z;
        }
        nodeMtx->mtx[0][3] += ofs.x;
        nodeMtx->mtx[1][3] += ofs.y;
        nodeMtx->mtx[2][3] += ofs.z;
    }
    if (!rot->isIdentity()) {
        ml::CMat34 product;
        PSMTXConcat(rot->mtx, nodeMtx->mtx, product.mtx);
        *nodeMtx = product;
    }
    if (grounded && !ground.isIdentity()) {
        ml::CMat34 product;
        PSMTXConcat(ground.mtx, nodeMtx->mtx, product.mtx);
        *nodeMtx = product;
    }
    if (faceCamera) {
        ml::CMat34 product;
        PSMTXConcat(camBasis, nodeMtx->mtx, product.mtx);
        *nodeMtx = product;
    }
    if (inWorld) {
        // Takes the axes of the emitter back out, which mPosMtx brings in below.
        ml::CMat34 product;
        ml::CMat34 nodeRot;
        nodeRot = this->mPosMtx;
        nodeRot.mtx[0][3] = nodeRot.mtx[1][3] = nodeRot.mtx[2][3] = 0.0f;
        PSMTXInverse(nodeRot.mtx, nodeRot.mtx);
        PSMTXConcat(nodeRot.mtx, nodeMtx->mtx, product.mtx);
        *nodeMtx = product;
    }
    nodeMtx->mtx[0][3] += this->mPos.x;
    nodeMtx->mtx[1][3] += this->mPos.y;
    nodeMtx->mtx[2][3] += this->mPos.z;
    ml::CMat34 world;
    PSMTXConcat(this->mPosMtx.mtx, nodeMtx->mtx, world.mtx);
    *nodeMtx = world;
    nodeMtx->mtx[0][3] += this->mOffset.x;
    nodeMtx->mtx[1][3] += this->mOffset.y;
    nodeMtx->mtx[2][3] += this->mOffset.z;
    if (!inWorld) {
        ml::CMat34 product;
        PSMTXConcat(this->mPosMtx.mtx, rot->mtx, product.mtx);
        *bindMtx = product;
    } else {
        *bindMtx = *rot;
    }
    bindMtx->mtx[0][3] = nodeMtx->getTranslation().x;
    bindMtx->mtx[1][3] = nodeMtx->getTranslation().y;
    bindMtx->mtx[2][3] = nodeMtx->getTranslation().z;
}
// Colour of the node, from 0 to 1: that of the schedule, tinted by the ground, times the curve of the node, with
// the alpha for its distance.
inline void EffectNode::calcColor(ml::CCol4* out, const ml::CVec3* pos) {
    CSchedule* sched = this->mSchedule;
    bool visible = sched->mFlags.mVisible;
    if (!visible) {
        out->set(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    ml::CCol4 base = sched->mColor;
    CSchedColorParams* params = this->mOwner->mColorData;
    if (params != nullptr && CSchedColorParams::isGroundTint(params)) {
        ml::CVec3 tint;
        if (EffFxSampleGroundColor(this, pos, &tint)) {
            base.r *= tint.x;
            base.g *= tint.y;
            base.b *= tint.z;
        }
    }
    GXColor col = *this->mColor.getTintedColor(&base);
    base.set(col.r, col.g, col.b, col.a);
    s32 alpha = base.a;

    alpha = EffFxFadeAlpha(this, pos, alpha);
    base.a = (u8)alpha;
    out->set(base.r / 255.0f, base.g / 255.0f, base.b / 255.0f, base.a / 255.0f);
}

// The angles of a matrix that may have a scale.
static inline void EffFxMtxToRot(const ml::CMat34* a, ml::CVec3& rot) {
    ml::CMat34 m = *a;
    if (!m.isIdentity()) {
        m.normalizeAxes();
    }
    if (m.m[2][0] > 1.0f || m.m[2][0] < -1.0f) {
        m.m[2][0] = (1.0f - ml::epsilon) * (f32)(s32)m.m[2][0];
    }
    m.getRotXYZ(rot);
}

inline void EffectNode::applyToModel(IEffectAct* act, const ml::CMat34* mtx, const ml::CVec3* scale, const ml::CCol4* color, bool monochrome) {
    act->setVisible(color->a ? 1 : 0);
    act->setTransparency(1.0f - color->a);
    act->setMonochrome(monochrome);

    ml::CVec3 rot;
    ml::CVec3 trans = mtx->getTranslation();
    act->getTransform()->mPos = trans;
    EffFxMtxToRot(mtx, rot);
    act->getTransform()->mRot = rot;
    act->setScale(scale);
    act->applyTransform();
}

// Forgets the cached GX state, so that the next node sets all of it. The material colour starts as white.
void EffFxResetGXCache() {
    GXColor white = {0xff, 0xff, 0xff, 0xff};
    sCachedZMode = -1;
    sCachedTevMode = -1;
    GXSetChanMatColor(GX_COLOR0A0, white);
    sCachedMatColor = -1;
    sCachedTexGenCount = -1;
}

// Binds the textures of the node with their scroll matrices; returns the number of texture
// coordinates in use.
static inline u8 EffFxLoadTextures(EffectNode* node, CResEntry* res) {
    u8 texgens = 0;
    if (node->mSlots.mSlotA >= 0) {
        res->loadTexture(node->mSlots.mSlotA, GX_TEXMAP0, (GXTexWrapMode)node->mOwner->mTexWrap0);
        ml::CMat44 m = ml::CMat44::identity;
        if (node->mTexScroll.mFlags.mMode & 1) {
            m.m[0][3] = node->mTexScroll.mScroll.x;
            m.m[1][3] = node->mTexScroll.mScroll.y;
        }
        GXLoadTexMtxImm(m.mtx, GX_TEXMTX0, GX_MTX_2x4);
        texgens = 1;
    }
    if (node->mSlots.mSlotB >= 0) {
        res->loadTexture(node->mSlots.mSlotB, GX_TEXMAP1, (GXTexWrapMode)node->mOwner->mTexWrap1);
        ml::CMat44 mtxB = ml::CMat44::identity;
        if (node->mTexScroll.mFlags.mMode & 2) {
            mtxB.m[0][3] = node->mTexScroll.mScroll.z;
            mtxB.m[1][3] = node->mTexScroll.mScroll.w;
        }
        GXLoadTexMtxImm(mtxB.mtx, GX_TEXMTX1, GX_MTX_2x4);
        texgens++;
    }
    return texgens;
}

// How many textures are drawn with.
static inline void EffFxSetTexGenCount(u8 texgens) { // name-guess
    if (sCachedTexGenCount != (s32)texgens) {
        GXSetNumTexGens(texgens);
        GXSetNumTevStages(texgens ? texgens : 1);
        switch (texgens) {
        case 0:
            GXSetVtxDesc(GX_VA_TEX0, GX_NONE);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            break;
        case 1:
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            break;
        case 2:
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
            break;
        }
        sCachedTexGenCount = (s32)texgens;
    }
}

// Texture times vertex colour, or the vertex colour alone.
static inline void EffFxSetTevMode(bool textured) { // name-guess
    if (sCachedTevMode != textured) {
        if (textured) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        } else {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        }
        sCachedTevMode = textured;
    }
}

// Drawn over everything, or behind what is nearer.
static inline void EffFxSetZMode(bool onTop) { // name-guess
    if (onTop != sCachedZMode) {
        if (onTop) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
        sCachedZMode = (s32)onTop;
    }
}

void EffectNode::renderQuad(CResEntry* res) {
    u32 convA;
    u32 convB;
    u8 texgens;

    if (!EffFxCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
    f32 repeatAX = 1.0f;
    f32 repeatAY = 1.0f;
    f32 repeatBX = 1.0f;
    f32 repeatBY = 1.0f;
    texgens = EffFxLoadTextures(this, res);
    if (texgens == 0) return;

    // How often the textures repeat, 1 by default.
    CSchedTexScrollParams* pb = this->mOwner->mTexScrollData;
    if (pb) {
        CSchedTexScrollParams* q = this->mOwner->mTexScrollData;
        convA = CSchedTexScrollParams::getRepeatAX(q);
        repeatAX = (f32)(u32)convA;
        q = this->mOwner->mTexScrollData;
        convB = CSchedTexScrollParams::getRepeatAY(q);
        repeatAY = (f32)(u32)convB;
        q = this->mOwner->mTexScrollData;
        convA = CSchedTexScrollParams::getRepeatBX(q);
        repeatBX = (f32)(u32)convA;
        q = this->mOwner->mTexScrollData;
        convB = CSchedTexScrollParams::getRepeatBY(q);
        repeatBY = (f32)(u32)convB;
    }

    EffFxSetTexGenCount(texgens);
    EffFxSetZMode(this->mOwner->isOnTop());
    EffFxSetTevMode(true);
    if (*(u32*)&drawn->col != sCachedMatColor) {
        const GXColor& color = drawn->col;
        GXSetChanMatColor(GX_COLOR0A0, color);
        sCachedMatColor = *(u32*)&drawn->col;
    }
    GXLoadPosMtxImm(drawn->mtx.mtx, GX_PNMTX0);
    switch (texgens) {
    case 1:
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition1x8(0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition1x8(1);
        GXTexCoord2f32(repeatAX, 0.0f);
        GXPosition1x8(2);
        GXTexCoord2f32(repeatAX, repeatAY);
        GXPosition1x8(3);
        GXTexCoord2f32(0.0f, repeatAY);
        break;
    case 2:
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition1x8(0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition1x8(1);
        GXTexCoord2f32(repeatAX, 0.0f);
        GXTexCoord2f32(repeatBX, 0.0f);
        GXPosition1x8(2);
        GXTexCoord2f32(repeatAX, repeatAY);
        GXTexCoord2f32(repeatBX, repeatBY);
        GXPosition1x8(3);
        GXTexCoord2f32(0.0f, repeatAY);
        GXTexCoord2f32(0.0f, repeatBY);
        break;
    }
}

static inline RenderNode* EffFxSnapshotRenderNode(EffectNode* node) {
    RenderNode* drawn = SchedNode_FetchRenderNode(node->mPoolIndex);
    drawn->mtx = node->mNodeMtx;
    EffFxSetNodeColor(drawn, EffFxNodeColor(node));
    return drawn;
}
void EffectNode::renderChainStrip(CResEntry* res) {

    if (!EffFxCanDraw(this)) return;

    RenderNode* node = EffFxSnapshotRenderNode(this);
    EffFxApplyNodeSpace(this, node);

    SchedNode_FetchRenderNode(this->mPoolIndex);
    u8 texgens = EffFxLoadTextures(this, res);
    if (texgens == 0) return;

    EffFxSetTexGenCount(texgens);
    EffFxSetZMode(this->mOwner->isOnTop());
    EffFxSetTevMode(true);

    // Each node after the first adds a segment from the edge of the one before to its own.
    s16 count = this->mOwner->mNodeHead.mCount;
    EffectNode* walk = this;
    EffStripEdge edges[2]; // [0] previous node, [1] current node
    GXColor prevCol;
    GXColor nodeCol;
    f32 texA[18];
    f32 texB[18];
    EffFxStripEdgeFrom(&edges[0], this);
    prevCol = EffFxNodeColor(this);
    for (s16 i = 0; i < count; i++) {
        walk = SchedNode_FetchByIndex(walk->mNextIndex);
        if (walk == nullptr) return;
        EffFxStripEdgeFrom(&edges[1], walk);
        nodeCol = EffFxNodeColor(walk);
        const GXColor& from = prevCol;
        const GXColor& to = nodeCol;
        switch (texgens) {
        case 1:
            this->calcStripTexCoords(texA, i, count, 0);
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT1, 6);
            GXPosition3f32(edges[0].left.x, edges[0].left.y, edges[0].left.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[0], texA[1]);
            GXPosition3f32(edges[1].left.x, edges[1].left.y, edges[1].left.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[9], texA[10]);
            GXPosition3f32(edges[0].center.x, edges[0].center.y, edges[0].center.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[3], texA[4]);
            GXPosition3f32(edges[1].center.x, edges[1].center.y, edges[1].center.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[12], texA[13]);
            GXPosition3f32(edges[0].right.x, edges[0].right.y, edges[0].right.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[6], texA[7]);
            GXPosition3f32(edges[1].right.x, edges[1].right.y, edges[1].right.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[15], texA[16]);
            break;
        case 2:
            this->calcStripTexCoords(texA, i, count, 0);
            this->calcStripTexCoords(texB, i, count, 1);
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT1, 6);
            GXPosition3f32(edges[0].left.x, edges[0].left.y, edges[0].left.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[0], texA[1]);
            GXTexCoord2f32(texB[0], texB[1]);
            GXPosition3f32(edges[1].left.x, edges[1].left.y, edges[1].left.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[9], texA[10]);
            GXTexCoord2f32(texB[9], texB[10]);
            GXPosition3f32(edges[0].center.x, edges[0].center.y, edges[0].center.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[3], texA[4]);
            GXTexCoord2f32(texB[3], texB[4]);
            GXPosition3f32(edges[1].center.x, edges[1].center.y, edges[1].center.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[12], texA[13]);
            GXTexCoord2f32(texB[12], texB[13]);
            GXPosition3f32(edges[0].right.x, edges[0].right.y, edges[0].right.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[6], texA[7]);
            GXTexCoord2f32(texB[6], texB[7]);
            GXPosition3f32(edges[1].right.x, edges[1].right.y, edges[1].right.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[15], texA[16]);
            GXTexCoord2f32(texB[15], texB[16]);
            break;
        }
        edges[0] = edges[1];
        prevCol = nodeCol;
    }
}

// Trails: feeds the trail with the position of the node, then draws it.
void EffectNode::renderTrail(CResEntry* res) {

    if (!EffFxCanDraw(this)) return;
    if (this->mTrail == nullptr) return;

    if (this->mTrail != nullptr && this->flags.mTrailDirty) {
        // Trails take the repeats less one as lengths, see CETrail::addPoints.
        f32 w = (f32)(u8)CSchedTexScrollParams::getRepeatBY(this->mOwner->mTexScrollData) - 1.0f;
        f32 z = (f32)(u8)CSchedTexScrollParams::getRepeatBX(this->mOwner->mTexScrollData) - 1.0f;
        f32 y = (f32)(u8)CSchedTexScrollParams::getRepeatAY(this->mOwner->mTexScrollData) - 1.0f;
        f32 x = (f32)(u8)CSchedTexScrollParams::getRepeatAX(this->mOwner->mTexScrollData) - 1.0f;
        ml::CVec4 v(x, y, z, w);
        this->mTrail->refreshBinds();
        this->mTrail->addPoints(&this->mNodeMtx.mtx, &this->mTexScroll.mScroll, &v, this->mSize.mVec.x);
        this->flags.mTrailDirty = 0;
    }

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    u8 texgens = EffFxLoadTextures(this, res);

    EffFxSetZMode(this->mOwner->isOnTop());

    switch ((u8)texgens) {
    case 0:
        EffFxSetTevMode(false);
        EffFxSetTexGenCount(0);
        break;
    case 1:
        EffFxSetTevMode(true);
        EffFxSetTexGenCount(1);
        break;
    case 2:
        EffFxSetTevMode(true);
        EffFxSetTexGenCount(2);
        break;
    default:
        break;
    }

    RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
    this->mTrail->drawStrip(texgens, &drawn->col.r);
}
void EffectNode::renderViewWarp(CResEntry* res) {
    if (!EffFxCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
    ml::CVec3 pos = drawn->mtx.getTranslation();
    ml::CVec3 size;
    size.x = this->mSize.mVec.x;
    size.y = this->mSize.mVec.y;
    size.z = this->mSize.mVec.z;
    if (!EffFxIsScreenSpace(this->mOwner)) {
        if (!this->projectToScreen(&pos, &size)) return;
    }

    // The direction of the shift goes round.
    f32 ang;
    if (this->flags.mSpinPositive) {
        ang = 3.0f * this->mTime;
    } else {
        ang = -3.0f * this->mTime;
    }
    while (ang < 0.0f) ang += 360.0f;
    while (360.0f <= ang) ang -= 360.0f;

    bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);

    TexMtxSrc src;
    EffFxInitTexMtxSrc(this, &src, res);
    CSchedule* sched = this->mSchedule;
    drawViewWarp(sched->mScene, &pos, &this->mCurColor, &size,
                 !EffFxIsScreenSpace(this->mOwner), halfRes, &src, ang,
                 this->mSize.mVec.z, this->mRotation.mRot.z);
}
void EffectNode::renderViewBlur(CResEntry* res) {
    if (!EffFxCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);
    TexMtxSrc src;
    EffFxInitTexMtxSrc(this, &src, res);
    ml::CVec3 pos = this->mNodeMtx.getTranslation();
    drawViewBlur(this->mSchedule->mScene, &pos, &this->mSize.mVec, &this->mCurColor, halfRes, &src);
}
void EffectNode::renderViewZoom(CResEntry* res) {
    if (!EffFxCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);

    EffFxApplyNodeSpace(this, node);

    RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
    f32 width = this->mSize.mVec.x;
    f32 step = this->mSize.mVec.y;
    ml::CVec3 pos = drawn->mtx.getTranslation();
    if (!EffFxIsScreenSpace(this->mOwner)) {
        if (!this->projectToScreen(&pos, nullptr)) return;
    }
    bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);

    TexMtxSrc src;
    EffFxInitTexMtxSrc(this, &src, res);
    drawViewZoom(this->mSchedule->mScene, &pos, &this->mCurColor, width, step, halfRes, &src);
}
void EffectNode::renderViewStreaks(CResEntry* res) {
    if (!EffFxCanDraw(this)) return;

    // The streaks change with time; the z size is how many frames they stay.
    if (this->mRandomizer != nullptr && this->mOwner->mSizeData != nullptr) {
        f32 step = this->mTimeStep;
        if (0.0f < this->mSize.mVec.z) {
            step = step / this->mSize.mVec.z;
        }
        this->mRandomizer->execute(step);
    }

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    if (this->mOwner->mSizeData != nullptr) {
        RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
        f32 reach = this->mSize.mVec.x;
        s32 density = (s32)this->mSize.mVec.y;
        ml::CVec3 pos = drawn->mtx.getTranslation();
        if (!EffFxIsScreenSpace(this->mOwner)) {
            if (!this->projectToScreen(&pos, nullptr)) return;
        }
        bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);
        TexMtxSrc src;
        EffFxInitTexMtxSrc(this, &src, res);
        drawViewStreaks(this->mSchedule->mScene, reach, &pos,
                        &this->mCurColor, (s16)density,
                        halfRes, &src, this->mRandomizer);
    }
}
void EffectNode::renderScreenTint(CResEntry* res) {
    if (!EffFxCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    if (this->mOwner->mSizeData != nullptr) {
        RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
        if (drawn != nullptr) {
            s32 channel = (s32)this->mSize.mVec.x;
            ml::CVec3 pos = drawn->mtx.getTranslation(); // not used, but retail reads it
            bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);
            TexMtxSrc src;
            EffFxInitTexMtxSrc(this, &src, res);
            drawScreenTint(this->mSchedule->mScene, &this->mCurColor, channel, halfRes, &src);
        }
    }
}

// Turns a point of the view, and a size there if given, into pixels of the screen. Returns 0 for a point that is
// not in front of the camera.
s32 EffectNode::projectToScreen(ml::CVec3* pos, ml::CVec3* size) {
    if (0.0f <= pos->z) return 0;
    f32 s = 1.0f / -pos->z;
    ml::CMat44 m;
    this->mSchedule->mScene->copyProjMtx(m, -1);

    EffFxXformPoint(m.mtx, pos);
    pos->x *= s;
    pos->y *= s;
    f32 w = CDeviceVI::getRenderModeObj()->fbWidth;
    pos->x = (pos->x * 0.5f + 0.5f) * w;
    f32 y = (pos->y * -0.5f + 0.5f) * (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    pos->z = 0.0f;
    pos->y = y;

    if (size != nullptr) {
        EffFxXformPoint(m.mtx, size);
        size->x *= s;
        size->y *= s;
        f32 w2 = CDeviceVI::getRenderModeObj()->fbWidth;
        size->x = size->x * w2;
        f32 y2 = size->y * (f32)CDeviceVI::getRenderModeObj()->efbHeight;
        size->z = 0.0f;
        size->y = y2;
    }
    return 1;
}

void EffectNode::calcStripTexCoords(f32* out, s32 segment, s32 count, s32 texture) {
    u32 y, x;
    f32 repeatX = 1.0f;
    f32 repeatY = 1.0f;
    CSchedTexScrollParams* p = this->mOwner->mTexScrollData;
    if (p != nullptr) {
        if (texture == 0) {
            x = CSchedTexScrollParams::getRepeatAX(p);
            repeatX = (f32)(u32)x;
            y = CSchedTexScrollParams::getRepeatAY(p);
            repeatY = (f32)(u32)y;
        } else {
            x = CSchedTexScrollParams::getRepeatBX(p);
            repeatX = (f32)(u32)x;
            y = CSchedTexScrollParams::getRepeatBY(p);
            repeatY = (f32)(u32)y;
        }
    }
    f32 inv = 1.0f / (f32)count;
    out[0] = 0.0f;
    out[1] = repeatY * ((f32)segment * inv);
    out[2] = 0.0f;
    out[3] = 0.5f * repeatX;
    out[4] = repeatY * ((f32)segment * inv);
    out[5] = 0.0f;
    out[6] = repeatX;
    out[7] = repeatY * ((f32)segment * inv);
    out[8] = 0.0f;
    out[9] = 0.0f;
    out[10] = repeatY * ((f32)segment * inv + inv);
    out[11] = 0.0f;
    out[12] = 0.5f * repeatX;
    out[13] = repeatY * ((f32)segment * inv + inv);
    out[14] = 0.0f;
    out[15] = repeatX;
    out[16] = repeatY * ((f32)segment * inv + inv);
    out[17] = 0.0f;
}
