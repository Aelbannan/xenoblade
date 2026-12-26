
#include <harness_catalog.h>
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
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/effect/EffectDrawCtx.hpp"
#include "monolib/effect/CERandMtx.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/core/CResEntry.hpp"

#include "monolib/math/FloatUtils.hpp"



// Signed, for the class switches.
static inline s32 EffFxSubClass(const CEffectObj* sub) { return (u32)sub->mType; }

// Sub-object flag word (mObjFlags) bit 11: draw in screen space.
static inline bool EffFxSubScreenSpace(const CEffectObj* sub) {
    return sub->mObjFlags.mEmitType;
}

// The nodes are models (mAct): these take the matrix without the camera.
static inline bool EffFxSubHasTarget(const CEffectObj* sub) {
    return sub->mObjFlags.mIsModel;
}

// Target 5: accumulate a scaled tone/dir vector into mOffset.
// name-guess: accumToneVec accumulates the scaled ToneNode s16 triple.
// The path types aim between two anchor points (see updateSceneAim).
static inline BOOL EffFxIsAimClass(const CEffectObj* sub) {
    s32 cls = sub->mType;
    if (cls == CEffectObj::TYPE_PATH_CURVE || cls == CEffectObj::TYPE_PATH_LINES ||
        cls == CEffectObj::TYPE_PATH_STEPS) {
        return TRUE;
    }
    return FALSE;
}


// Tilt to the ground under the node: cast a ray down from `pos` and aim the
// matrix along the hit surface. FALSE when the sub-object has no ground
// alignment set up or the ray hits nothing.
static inline BOOL EffFxAlignToGround(const CEffectObj* sub, const ml::CVec3* pos, ml::CMat34* out) {
    if (sub->mPosDirData == nullptr) return FALSE;
    if (sub->mRandVecData == nullptr) return FALSE;
    if (!CSchedPosDirParams::isOnGround(sub->mPosDirData)) return FALSE;
    f32 reach = CSchedRandVecParams::getScaleX(sub->mRandVecData);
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
static inline BOOL EffFxCameraBasis(EffectScene* scene, s32 type, Mtx out) {
    switch (type) {
    case CEffectObj::NODE_QUAD_VIEW:
    case CEffectObj::NODE_MODEL_VIEW:
        cerandTransposeObjCC(out, scene->mSchedule->mScene->findCamera(-1));
        return TRUE;
    case CEffectObj::NODE_QUAD_YAW:
    case CEffectObj::NODE_MODEL_YAW:
        cerandAimMatrix(out, scene->mSchedule->mScene->findCamera(-1));
        return TRUE;
    }
    return FALSE;
}

// These keep their own orientation in the local frame.
static inline bool EffFxTypeKeepsLocal(s32 type) {
    return type == CEffectObj::NODE_QUAD_DIRECTION || type == CEffectObj::NODE_STRIP ||
           type == CEffectObj::NODE_MODEL_DIRECTION;
}

// Light tint under `pos`: probe the scene's light grid, scale by the
// material's tint strength, double it and clamp to [0, 1]. FALSE when the
// sub-object has no light resource or the probe finds nothing.
static inline bool EffFxSampleLightTint(EffectScene* scene, const ml::CVec3* pos, ml::CVec3* tint) {
    CSchedRandVecParams* res = scene->mOwner->mRandVecData;
    if (res == nullptr) return false;
    if (!ScnColi_QueryVertical(pos, -CSchedRandVecParams::getScaleX(res), 0.0f, 0x4801, 0, 0)) {
        return false;
    }
    if (ScnColi_GetHitColor(tint)) {
        CSchedColorParams* mat = scene->mOwner->mColorData;
        if (mat != nullptr) {
            f32 s = CSchedColorParams::getAmbientFactor(mat);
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

// Distance fade on alpha: it rises over the near band and falls over the far
// band of the sub-object's tone-range table. Screen-space and class-4
// effects, and effects without a table, don't fade.
static inline s32 EffFxFadeAlpha(EffectScene* scene, const ml::CVec3* pos, s32 alpha) {
    EffFadeTable* tr;
    CEffectObj* sub = scene->mOwner;
    tr = sub->mFadeTable;
    if (EffFxSubScreenSpace(sub)) return alpha;
    if (tr == nullptr) return alpha;
    if (EffFxSubClass(sub) == CEffectObj::TYPE_VIEW_COPIES) return alpha;
    CScnItemCamera* cam = scene->mSchedule->mScene->findCamera(-1);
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
static inline bool EffFxSceneCanDraw(EffectScene* scene) {
    s32 type = scene->mOwner->mNodeStyle;
    if (type != CEffectObj::NODE_STRIP) {
        if (!scene->flags.mAlive) return false;
        if (!scene->flags.mVisible) return false;
    }
    if (!scene->flags.mPlaced) return false;
    if (!scene->mBind.canResolveTarget()) return false;
    return true;
}

// Sets the colour of the node. The callers build the colour in a word-aligned local; the alignment
// is inferred from the code of the original, the source it came from is not known.
static inline void EffFxSetNodeColor(RenderNode* node, GXColor col) { node->col = col; }

// Scene color (mCurColor RGBA floats) as a byte color, built in a
// word-aligned local like the walks' own color (see EffFxSetNodeColor).
static inline GXColor EffFxSceneColor(const EffectScene* scene) {
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->mCurColor.r), (u8)(255.0f * scene->mCurColor.g),
                   (u8)(255.0f * scene->mCurColor.b), (u8)(255.0f * scene->mCurColor.a)};
    return col;
}


// Moves the freshly copied node matrix into its draw space: world-space
// classes are concatenated with the camera view; screen-space ones get the
// framebuffer aspect correction their resource asks for.
static inline void EffFxApplyNodeSpace(EffectScene* scene, RenderNode* node) {
    switch (EffFxSubClass(scene->mOwner)) {
    case CEffectObj::TYPE_NODES:
    case CEffectObj::TYPE_VIEW_COPIES:
    case CEffectObj::TYPE_VIEW_BANDS:
    case CEffectObj::TYPE_VIEW_FAN:
    case CEffectObj::TYPE_SCREEN_TINT:
    case CEffectObj::TYPE_PATH_CURVE:
    case CEffectObj::TYPE_PATH_LINES:
    case CEffectObj::TYPE_PATH_STEPS:
    case CEffectObj::TYPE_MARKER:
        if (!EffFxSubScreenSpace(scene->mOwner) && !EffFxSubHasTarget(scene->mOwner)) {
            ml::CMat34 world;
            ml::CMat34 view;
            CScnItemCamera* cam = scene->mSchedule->mScene->findCamera(-1);
            PSMTXConcat(cam->mTransform.mLocalMatInv.mtx, node->mtx.mtx, view.mtx);
            world = view;
            node->mtx = world;
        } else if (EffFxSubScreenSpace(scene->mOwner)) {
            if (CSchedEmitterParams::getBindType(scene->mOwner->getAnimAData()) == CLytBind::BIND_SCREEN_POS) {
                f32 ratio = (f32)CDeviceVI::getRenderModeObj()->fbWidth / 854.0f;
                node->mtx.m[0][3] *= ratio;
            } else if (CSchedEmitterParams::getBindType(scene->mOwner->getAnimAData()) == CLytBind::BIND_SCREEN) {
                f32 ratio = (f32)CDeviceVI::getRenderModeObj()->fbWidth / 854.0f;
                ml::CVec3 scale(ratio, 1.0f, 1.0f);
                ml::CMat34& out = node->mtx;
                PSMTXScaleApply(node->mtx.mtx, out.mtx, scale.x, scale.y, scale.z);
            }
        }
        break;
    }
}

// Texture-matrix source for a scene's resource: identity scroll/scale unless
// the sub-object carries a texture-animation block.
static inline void EffFxInitTexMtxSrc(EffectScene* scene, TexMtxSrc* src, CResEntry* res) {
    src->init(res, scene->mSlots.mSlotB);
    if (scene->mOwner->mQuadData != nullptr) {
        src->mWrap = (GXTexWrapMode)CSchedQuadParams::getWrapB(scene->mOwner->mQuadData);
        src->setTrans(&scene->mQuad.mQuad.z);
        src->mScale.set((u8)CSchedQuadParams::getRepeatBX(scene->mOwner->mQuadData),
                        (u8)CSchedQuadParams::getRepeatBY(scene->mOwner->mQuadData), 0.0f);
    }
}


// Edge of a chain strip at one node: the two sides and the centre.
struct EffStripEdge {
    ml::CVec3 left;
    ml::CVec3 center;
    ml::CVec3 right;
};

static inline void EffFxStripEdgeFrom(EffStripEdge* edge, EffectScene* scene) {
    edge->left = scene->mNodeMtx * ml::CVec3(-0.5f, 0.0f, 0.0f);
    edge->center = scene->mNodeMtx.getTranslation();
    edge->right = scene->mNodeMtx * ml::CVec3(0.5f, 0.0f, 0.0f);
}

// Project a world position to screen space: transform by the camera matrix,
// apply the perspective divide (1/-z) to x/y, then scale by the framebuffer
// dimensions. Returns 0 when the depth is negative. Note the asymmetric
// mapping: outA gets the centered (*half + half) viewport map while outB is
// only scaled by the raw framebuffer size.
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

void EffectScene::clear() {
    mPoolIndex = -1;
    mNextIndex = -1;
    mParentIndex = -1;
    mStateFlags = 0;
    mTrail = nullptr;
    mAct = nullptr;
    mLight = nullptr;
    mRandomizer = nullptr;
}

void EffectScene::release() {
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

void EffectScene::init(const EffSrc3* src) {
    s32 type = EffFxSubClass(src->sub);
    mParentIndex = src->mParentIndex;
    mStateFlags = 0;
    flags.mAlive = 1;
    flags.mHold = 1;
    flags.mIsSecond = src->mIsSecond;
    // one random bit decides the draw parity
    flags.mSpinPositive = ml::math::mtRand();
    mSchedule = src->mSchedule;
    mOwner = src->sub;
    mTime = 1.0f;
    mTimeScale = 1.0f;
    mTimeStep = 0.0f;
    mFadeTime = 0.0f;
    memset(mSpawnTimers, 0, sizeof(mSpawnTimers));

    mNodeMtx = ml::CMat34::identity;
    mCurColor = ml::CCol4::white;
    mMoveDir.x = 0.0f;
    mMoveDir.y = 0.0f;
    mMoveDir.z = 1.0f;
    mBindMtx = ml::CMat34::identity;

    // Eight anim blocks built from the sub-object's resource pointers.
    mSpline.init(mOwner->mSplineData, type);
    mScalar.init(mOwner->mScalarData);
    mSlots.init(mOwner->mSlotsData);
    mQuad.init(mOwner->mQuadData);
    mRandVec.init(mOwner->mRandVecData);
    mColor.init(mOwner->mColorData);
    mPosDir.init(mOwner->mPosDirData, EffFxSubScreenSpace(mOwner));
    mScale.init(mOwner->mScaleData);

    if (type == CEffectObj::TYPE_NODES_ABOVE) {
        // These end once faded.
        flags.mHold = 0;
    }
    bool hasTarget = EffFxSubHasTarget(mOwner);
    if (hasTarget) {
        CSchedule* obj = mSchedule;
        CScn* scn = obj->mScene;
        mAct = obj->mResource->createModel(scn, (s32)mSlots.mSlotA);
    }

    if (type == 8) {
        // Trail allocation: only when the effect heap can hold both the
        // arena guard (0x8000) and the trail block itself.
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) > 0x8000) {
            CETrail* trail;
            if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CETrail)) {
                trail = new (gEffectSystem.allocHandle) CETrail((s32)mRandVec.mVec.y,
                                                       (s32)mRandVec.mVec.z, mSchedule,
                                                       mOwner->getAnimAData(),
                                                       mOwner->getAnimAExt(), flags.mIsSecond, nullptr);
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
    if (type == 4) {
        CERandomizerSimple* rnd;
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CERandomizerSimple)) {
            rnd = new (gEffectSystem.allocHandle) CERandomizerSimple();
        } else {
            rnd = nullptr;
        }
        mRandomizer = rnd;
        rnd->create(-1);
    }

    // Tone-scale tail driven by the sub-object's tone table.
    ToneTable* tbl = mOwner->mToneTable;
    if (tbl != nullptr) {
        mFadeTime = tbl->mFadeFrames;
        if (0.0f < mFadeTime) {
            flags.mHold = 0;
        }
        ToneTable* tb = mOwner->mToneTable;
        f32 rnd = (f32)(s32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        mTimeScale = rnd * tb->mScaleSpread + 1.0f;
        // a non-positive scale falls back to 1
        if (mTimeScale <= 0.0f) {
            mTimeScale = 1.0f;
        }
    }
}

s32 CEffectObj::getType() const { return mType; }

// Target 10: copy + invert a source matrix, transform several source vectors
// and stash them across the scene, then feed the sub-object helper and zero the
// local dir vector.
void EffectScene::setupSceneXforms(const SrcMtx* src) {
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
    CEffectObj* sub = this->mOwner;
    CSchedSplineParams* pf = sub->mSplineData;
    const char* name = CSchedSplineParams::getName(pf);
    s32 type = CSchedSplineParams::getBindType(pf);
    this->mBind.setup(this->mSchedule, type, name, false);
    this->mOffset = ml::CVec3::zero;
    this->mStateFlags = (u16)(this->mStateFlags | STATE_PLACED);
}

// Target 7: per-node per-frame update. Only the head (visible frame-advance) is
// reconstructed; the sprite/sub-effect emission body is elided from the brief.
// Target 7: per-node per-frame update. Scales the frame delta into the
// node's accumulated weight, refreshes the tone-table state, then drives the
// five light/material processor blocks and the attached virtual applier.
void EffectScene::updateNodeToneLight(f32 f) {
    mTimeStep = f * mTimeScale;

    // Scenes without the live bit only advance their delta.
    if (!flags.mAlive) {
        return;
    }

    // Tone-gate refresh: when the owner's 0x40 flag (restart tone countdown)
    // is set, release the gate and reset the accumulated value.
    bool restart = mSchedule->isRestarting();
    if (restart) {
        flags.mHold = 0;
        mFadeTime = 0.0f;
    }

    // Per-material random-phase reseed: the gate byte selects a bit from the
    // signed shift count in the material object.
    u8 sel;
    CEffectObj* sub = mOwner;
    if (sub->mToneTable != nullptr) {
        sel = sub->mToneTable->mReseedMask;
        if (sel != 0 && !flags.mReseeded) {
            s8 cnt = mSchedule->mChannel;
            if (cnt > 0 && ((1 << (cnt - 1)) & sel)) {
                flags.mHold = 0;
                mFadeTime = sub->mToneTable->mReseedFrames;
                flags.mReseeded = 1;
            }
        }
    }

    if (!flags.mHold) {
        mFadeTime -= mTimeStep;
    }

    s32 clamped = (mTime <= 1.0f);
    f32 val = mTimeStep;
    f32 lim = CDeviceVI::isTvFormatPal() ? 1.2f : 1.0f;
    if (lim < val) {
        if (clamped) {
            clamped = 0;
            val -= lim;
        }
    }

    if (!clamped) {
        // Five guarded processor blocks; each fires while its active bit is
        // set, passing its own storage block and the current weight.
        CSchedAnimFlags f = mSpline.mFlags;
        if (f.isActive() || f.mMode != 0) {
            mSpline.advance(mOwner->mSplineData, val, mSchedule);
        }
        if (mScalar.mFlags.isActive()) {
            mScalar.advance(mOwner->mScalarData, val, mSchedule);
        }
        if (mSlots.mFlags.isActive()) {
            mSlots.advance(mOwner->mSlotsData, val, mSchedule);
        }
        if (mQuad.mFlags.isActive()) {
            mQuad.advance(mOwner->mQuadData, val, mSchedule);
        }
        if (mScale.mFlags.isActive()) {
            mScale.advance(mOwner->mScaleData, val, mSchedule);
        }
    }

    // Random vector: a shared one follows the anim of the effect object, else the node runs its own.
    if (!CSchedRandVecParams::isShared(mOwner->mRandVecData)) {
        if (!clamped && mRandVec.mFlags.isActive()) {
            mRandVec.advance(mOwner->mRandVecData, val, mSchedule);
        }
    } else {
        CEffectObj* sub = mOwner;
        mRandVec.mFrame = sub->mRandVec.mFrame;
        mRandVec.mFlags = sub->mRandVec.mFlags;
        mRandVec.mElem = sub->mRandVec.mElem;
        mRandVec.mNextElem = sub->mRandVec.mNextElem;
        mRandVec.mElemCount = sub->mRandVec.mElemCount;
        mRandVec.mScale = sub->mRandVec.mScale;
        mRandVec.mRate = sub->mRandVec.mRate;
        mRandVec.mVec = sub->mRandVec.mVec;
    }

    // Rotation, likewise.
    if (!CSchedPosDirParams::isShared(mOwner->mPosDirData)) {
        if (!clamped && mPosDir.mFlags.isActive()) {
            mPosDir.advance(mOwner->mPosDirData, val, mSchedule);
        }
    } else {
        CEffectObj* sub = mOwner;
        mPosDir.mFrame = sub->mPosDir.mFrame;
        mPosDir.mFlags = sub->mPosDir.mFlags;
        mPosDir.mElem = sub->mPosDir.mElem;
        mPosDir.mNextElem = sub->mPosDir.mNextElem;
        mPosDir.mElemCount = sub->mPosDir.mElemCount;
        mPosDir.mNegate = sub->mPosDir.mNegate;

        mPosDir.mVel = sub->mPosDir.mVel;
        mPosDir.mRange = sub->mPosDir.mRange;
        mPosDir.mPos = sub->mPosDir.mPos;
        mPosDir.mMul = sub->mPosDir.mMul;
    }

    // Colour, likewise.
    if (!CSchedColorParams::isShared(mOwner->mColorData)) {
        if (!clamped && mColor.mFlags.isActive()) {
            mColor.advance(mOwner->mColorData, val, mSchedule);
        }
    } else {
        CEffectObj* sub = mOwner;
        mColor.mFrame = sub->mColor.mFrame;
        mColor.mFlags = sub->mColor.mFlags;
        mColor.mElem = sub->mColor.mElem;
        mColor.mNextElem = sub->mColor.mNextElem;
        mColor.mElemCount = sub->mColor.mElemCount;
        mColor.mKey = sub->mColor.mKey;
        mColor.mAlpha = sub->mColor.mAlpha;
        mColor.mGain = sub->mColor.mGain;
    }

    // Apply the accumulated weight through the attached object's slot-5
    // virtual when the target gate and the object pointer are live.
    if (EffFxSubHasTarget(mOwner) && mAct != nullptr) {
        mAct->setAnimSpeed(mTimeStep);
    }
}

// Target 3: process a frame of the firework/placer scene once the node is placed.
void EffectScene::sceneTickDispatch() {
    if (!this->flags.mPlaced) return;
    s32 type = this->mOwner->getType();
    ml::CVec3 stackA;
    ml::CVec3 stackB;
    this->flags.mReachedNow = 0;
    this->transformStoredDir(&stackB);
    this->updateSceneAim();
    this->accumToneVec();
    this->accumSubObjDir(stackB);
    this->transformStoredDir(&stackA);
    if (1.0f < this->mTime) {
        this->testSegmentRegionA(stackB, stackA);
        this->testSegmentRegionB(stackB, stackA);
    }
    if (!this->flags.mHold) {
        this->endWhenFaded();
    }
    this->normalizeDirDelta(&stackB, &stackA);
    this->setupSceneMatrices(&stackA, &this->mMoveDir);
    if (type == CEffectObj::TYPE_LIGHT) this->driveAttachedLight(&stackA);
    if (type == CEffectObj::TYPE_TRAIL) this->markTrailDirty();
}

void EffectScene::accumNodeWeight() {
    u32 flags = mStateFlags;
    if (!((flags >> 11) & 1)) return;
    if (!((flags >> 15) & 1)) return;
    mTime += mTimeStep;
}

// Pull the nearer anchor onto the far anchor's distance from the current
// center, so the center splits the span by `blend`.
static inline void EffFxPullAnchors(EffectScene* scene, ml::CVec3& vecA, ml::CVec3& vecB, f32 blend) {
    ml::CVec3 toA = scene->mCenter - vecA;
    ml::CVec3 toB = vecB - scene->mCenter;
    f32 lenA = PSVECMag(toA);
    f32 lenB = PSVECMag(toB);
    if (blend * (lenA + lenB) < lenA) {
        if (!toA.isZero()) {
            toA.normalizeSub();
            vecB = scene->mCenter + toA * lenB;
        }
    } else {
        if (!toB.isZero()) {
            toB.normalizeSub();
            vecA = scene->mCenter - toB * lenA;
        }
    }
}

// Aim-class update: transform the two anchors through the scene matrices, then
// either aim along the anchor delta (blend factor mSpline.mValue) or ease toward
// vecB, finally re-expressing mPos in the inverse local matrix.
static inline void EffFxAimScene(EffectScene* scene) {
    ml::CVec3 vecA = scene->mPosMtx * scene->mStartPos;
    ml::CVec3 vecB = scene->mTargetMtx * scene->mTargetPos;
    if (scene->mOwner->mSplineData != nullptr) {
        ml::CVec3 diff = vecB - vecA;
        f32 blend = scene->mSpline.mPos.z;
        if (!(blend <= 0.0f || 1.0f <= blend)) {
            EffFxPullAnchors(scene, vecA, vecB, blend);
        }
        scene->mCenter = (vecB - vecA) * blend + vecA;
        ml::CVec3 ofs;
        ofs.x = scene->mSpline.mPos.x * scene->mSpline.mValue;
        ofs.y = scene->mSpline.mPos.y * scene->mSpline.mValue;
        ofs.z = 0.0f;
        ml::CVec3 ang;
        ang.y = -ml::math::atan2Rad(diff.x, -diff.z);
        ang.x = ml::math::atan2Rad(diff.y, diff.getLengthXZ());
        ml::CMat34 rot;
        CERotXMatrix(rot.mtx, ang.x);
        CERotYConcat(&rot, ang.y);
        ofs = rot * ofs;
        scene->mPos = scene->mCenter + ofs;
    } else {
        // No aim object: ease from vecA to vecB over the table's frame count.
        ToneTable* tbl = scene->mOwner->mToneTable;
        if (tbl != nullptr) {
            if (0.0f < scene->mFadeTime && tbl->mFadeFrames != 0) {
                f32 t = 1.0f - scene->mFadeTime / tbl->mFadeFrames;
                scene->mPos = (vecB - vecA) * t + vecA;
            } else {
                scene->mPos = vecB;
            }
        } else {
            scene->mPos = vecB;
        }
    }

    // Re-express the result in the inverse of the local matrix.
    ml::CMat34 inv;
    scene->mPosMtx.invert(&inv);
    scene->mPos = inv * scene->mPos;
}

// Non-aim update: accumulate the scaled sub-object direction into mPos.
static inline void EffFxDriftScene(EffectScene* scene) {
    f32 scale = scene->mScalar.mValue * scene->mTimeStep;
    if (scale) {
        ml::CVec3 v = scene->mDir * scale;
        if (scene->mSchedule->HasScale()) {
            v.x *= scene->mSchedule->mScale.x;
            v.y *= scene->mSchedule->mScale.y;
            v.z *= scene->mSchedule->mScale.z;
        }
        nw4r::math::VEC3Add(scene->mPos, scene->mPos, v);
    }
}

// Moves the node by its path, its speed, the pull towards the target and the ground.
void EffectScene::updateSceneAim() {
    CEffectObj* sub = this->mOwner;
    if (!EffFxIsAimClass(sub)) {
        EffFxDriftScene(this);
        return;
    }

    EffFxAimScene(this);
}
inline void EffectScene::accumToneVec() {
    CEffectObj* sub = this->mOwner;
    ToneNode* t = sub->mSampleData;
    if (t) {
        f32 scale = this->mTimeStep * (t->mSpeed / 30.0f);
        if (scale) {
            ml::CVec3 v;
            v.x = scale * t->mDirX;
            v.y = scale * t->mDirY;
            v.z = scale * t->mDirZ;
            if (t->mIsConstant == 0) {
                nw4r::math::VEC3Scale(v, v, this->mTime);
            }
            CSchedule* m = this->mSchedule;
            bool scaled = m->HasScale();
            if (scaled) {
                v.x *= m->mScale.x;
                v.y *= m->mScale.y;
                v.z *= m->mScale.z;
            }
            nw4r::math::VEC3Add(this->mOffset, this->mOffset, v);
        }
    }
}

// Refreshes the node's scene bind as its path asks for (SCHED_REFRESH_). A stopped node refreshes
// nothing, a node in its first frame both.
static inline void EffFxRefreshBind(EffectScene* scene, const CSchedSplineParams* spline) {
    u8 mode = spline != nullptr ? spline[-1].mRefresh : 0;
    if (scene->mTimeStep <= 0.0f) mode = 0;
    if (scene->mTime <= 1.0f) mode = SCHED_REFRESH_ALL;
    scene->mBind.refreshPlayer();
    if (mode != 0) {
        EffectScene* node = SchedNode_FetchByIndex(scene->mParentIndex);
        if (mode & SCHED_REFRESH_MATRIX) scene->mBind.refreshMatrix(node);
        if (mode & SCHED_REFRESH_TRANS) scene->mBind.refreshTrans(node);
    }
}

// Target 9: pull a sub-object's aligned direction, scale it and fold into mOffset.
inline void EffectScene::accumSubObjDir(const ml::CVec3& prev) {
    CEffectObj* sub = this->mOwner;
    if (EffFxIsAimClass(sub)) return;
    CSchedSplineParams* pf = sub->mSplineData;
    if (!pf) return;
    EffFxRefreshBind(this, pf);
    f32 gain = this->mSpline.mValue * this->mTimeStep;
    if (!gain) return;
    ml::CVec3 pos = this->mBind.mMtx * this->mSpline.mPos;
    if (pos == prev) return;
    this->mOffset += (pos - prev).normalizeSub() * gain;
}
inline void EffectScene::testSegmentRegionA(const ml::CVec3& from, const ml::CVec3& to) {
    if (this->flags.mReached) return;
    ml::CVec3 res = this->mTargetMtx * this->mTargetPos;
    if (!segmentRegionTest(from, to, res)) return;
    this->mStateFlags = (u16)(this->mStateFlags | STATE_REACHED | STATE_REACHED_NOW);
    CSchedEmitterParams* fo = this->mOwner->mAnimBData;
    if (fo == nullptr) return;
    s32 v = CSchedEmitterParams::getEndNode(fo);
    if (v == 0) return;
    this->flags.mHold = 0;
    this->mFadeTime = 0.0f;
}
inline void EffectScene::testSegmentRegionB(const ml::CVec3& from, const ml::CVec3& to) {
    CEffectObj* sub = this->mOwner;
    if (EffFxIsAimClass(sub)) return;
    CSchedSplineParams* fo = sub->mSplineData;
    if (fo == nullptr) return;
    u8 b = CSchedSplineParams::getEndNode(fo);
    if (!b) return;
    ml::CVec3 res = this->mBind.mMtx * this->mSpline.mPos;
    if (!segmentRegionTest(from, to, res)) return;
    this->flags.mHold = 0;
    this->mFadeTime = 0.0f;
}

// Segment-vs-point containment: when a == b the segment degenerates to the
// point a and the test is a radius check (squared distance vs threshold).
// Otherwise pick the dominant axis of |b - a| and range-test c along it.
s32 EffectScene::segmentRegionTest(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& p) {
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

inline void EffectScene::endWhenFaded() {
    if (0.0f < this->mFadeTime) return;
    this->flags.mAlive = 0;
}

inline void EffectScene::normalizeDirDelta(const ml::CVec3* a, const ml::CVec3* b) {
    // Direction b - a. If every component already lies inside [c1, c2] the
    // stored direction is left untouched; otherwise it is renormalized (or
    // zeroed when it has no length) and written to mMoveDir.
    ml::CVec3 out = *b - *a;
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

// name-guess: sets up axis rotation, inherit dir, light colour and the matrix pair.
void EffectScene::setupSceneMatrices(ml::CVec3* pos, ml::CVec3* dir) {
    u32 type = this->mOwner->getNodeStyle();
    ml::CMat34 stackA;
    ml::CVec3 stackB;
    this->setupAxisRotation(&stackA, type, dir);
    this->computeInheritDir(&stackB, type);
    this->updateLightColor(&this->mCurColor, pos);
    this->flags.mVisible = this->mCurColor.a ? 1 : 0;
    this->setupMatrixPair(&this->mNodeMtx, &this->mBindMtx, type, pos, &stackA, &stackB);
    if (this->mAct) {
        this->applySceneMatrix(this->mAct, &this->mNodeMtx, &stackB, &this->mCurColor, this->mSchedule->getColorChannel() != 0);
    }
}

s32 CEffectObj::getNodeStyle() const {
    return mNodeStyle;
}

u32 CSchedule::getColorChannel() const { return mColorChannel; }

inline void EffectScene::driveAttachedLight(ml::CVec3* p) {
    if (this->mLight != nullptr && this->mOwner->mRandVecData != nullptr) {
        this->mLight->Drive(p, (s32)this->mRandVec.mVec.z, &this->mCurColor, this->mRandVec.mVec.x, this->mRandVec.mVec.y);
    }
}

inline void EffectScene::markTrailDirty() {
    if (this->mTrail == nullptr) return;
    if (this->mTimeStep <= 0.0f) return;
    this->mStateFlags |= STATE_TRAIL_DIRTY;
}
inline void EffectScene::transformStoredDir(ml::CVec3* out) {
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

// Target 2: identity-fill then per-type axis/rotation setup from the sub-object.
inline void EffectScene::setupAxisRotation(ml::CMat34* a, u32 type, ml::CVec3* dir) {
    ml::CMat34& out = *a;
    out = ml::CMat34::identity;
    switch (type) {
    case CEffectObj::NODE_QUAD_VIEW:
    case CEffectObj::NODE_QUAD_YAW:
    case CEffectObj::NODE_MODEL_VIEW:
    case CEffectObj::NODE_MODEL_YAW:
        if (this->mPosDir.mPos.z) CERotZMatrix(out.mtx, this->mPosDir.mPos.z);
        break;
    case CEffectObj::NODE_QUAD_UPRIGHT:
    case CEffectObj::NODE_QUAD_LYING:
    case CEffectObj::NODE_MODEL_UPRIGHT:
    case CEffectObj::NODE_MODEL_LYING:
        CERotEulerOrder(&out, this->mPosDir.mPos, this->mOwner->mRotOrder);
        break;
    case CEffectObj::NODE_QUAD_DIRECTION:
    case CEffectObj::NODE_MODEL_DIRECTION: {
        Vec v;
        v.x = this->mPosDir.mPos.x;
        v.y = 1.57f + this->mPosDir.mPos.y;
        v.z = this->mPosDir.mPos.z;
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
        v = this->mPosDir.mPos;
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
inline void EffectScene::computeInheritDir(ml::CVec3* out, u32 type) {
    *out = this->mRandVec.mVec;
    switch (EffFxSubClass(this->mOwner)) {
    case CEffectObj::TYPE_NODES:
    case CEffectObj::TYPE_PATH_CURVE:
    case CEffectObj::TYPE_PATH_LINES:
    case CEffectObj::TYPE_PATH_STEPS: {
        CEffectObj* sub = this->mOwner;
        if (!sub->mObjFlags.mIsModel && sub->mObjFlags.mEmitType) {
            if (this->mSlots.mSlotA >= 0) {
                TPLHeader* tex = this->mSchedule->mResource->getTexture(this->mSlots.mSlotA);
                s32 ib = tex->width;
                s32 ia = tex->height;
                out->x = out->x * (f32)ib;
                out->y = out->y * (f32)ia;
            } else if (this->mSlots.mSlotB >= 0) {
                TPLHeader* tex = this->mSchedule->mResource->getTexture(this->mSlots.mSlotB);
                s32 ib = tex->width;
                s32 ia = tex->height;
                out->x = out->x * (f32)ib;
                out->y = out->y * (f32)ia;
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
    if ((u32)(type - 3) <= 2 || (u32)(type - 9) <= 1) {
        f32 fy = out->y;
        out->y = out->z;
        out->z = fy;
    }
    CSchedule* mat = this->mSchedule;
    if (mat->HasScale()) {
        CSchedEmitterParams* m = this->mOwner->getAnimAData();
        s32 b = CSchedEmitterParams::getShape(m);
        if (b != 0xb) {
            out->x *= mat->mScale.x;
            out->y *= mat->mScale.y;
            out->z *= mat->mScale.z;
        }
    }
}

static inline bool EffFxIsOriented(BOOL grounded, BOOL faceCamera) {
    return grounded || faceCamera;
}
inline void EffectScene::setupMatrixPair(ml::CMat34* a, ml::CMat34* b, s32 type, ml::CVec3* pos,
                   ml::CMat34* rot, ml::CVec3* scale) {
    // Builds the node's local matrix `a` (basis * scale, parent, ground tilt,
    // camera basis, this-local inverse, offset) and the parent-combined `b`.
    EffObjFlags fb = this->mOwner->mObjFlags;
    if (fb.mEmitType) {
        type = fb.mIsModel ? CEffectObj::NODE_MODEL_UPRIGHT : CEffectObj::NODE_QUAD_UPRIGHT;
    }
    ml::CMat34 ground;
    BOOL grounded = EffFxAlignToGround(this->mOwner, pos, &ground);
    Mtx camBasis;
    BOOL faceCamera = EffFxCameraBasis(this, type, camBasis);
    BOOL local = TRUE;
    bool keep = EffFxIsOriented(grounded, faceCamera) || EffFxTypeKeepsLocal(type);
    if (!keep && EffFxSubClass(this->mOwner) != CEffectObj::TYPE_NODES_UPRIGHT) {
        local = FALSE;
    }
    // Base orientation: identity, or a 90-degree x turn for what lies.
    switch (type) {
    case CEffectObj::NODE_QUAD_VIEW:
    case CEffectObj::NODE_QUAD_YAW:
    case CEffectObj::NODE_QUAD_UPRIGHT:
    case CEffectObj::NODE_MODEL_VIEW:
    case CEffectObj::NODE_MODEL_YAW:
    case CEffectObj::NODE_MODEL_UPRIGHT:
        cerandIdentity(a);
        break;
    case CEffectObj::NODE_QUAD_LYING:
    case CEffectObj::NODE_QUAD_DIRECTION:
    case CEffectObj::NODE_STRIP:
    case CEffectObj::NODE_MODEL_LYING:
    case CEffectObj::NODE_MODEL_DIRECTION:
        cerandRotateX90Wrapper(a->mtx);
        break;
    }
    PSMTXScaleApply(a->mtx, a->mtx, scale->x, scale->y, scale->z);
    if (this->mScale.mFlags.mMode != 0) {
        Vec ofs;
        ofs.x = this->mScale.mOffset.x;
        ofs.y = this->mScale.mOffset.y;
        ofs.z = this->mScale.mOffset.z;
        if (!CSchedScaleParams::isNodeScale(this->mOwner->mScaleData)) {
            CSchedule* mat = this->mSchedule;
            if (mat->mFlags.mHasScale && CSchedEmitterParams::getShape(this->mOwner->getAnimAData()) != 0xb) {
                ofs.x *= mat->mScale.x;
                ofs.y *= mat->mScale.y;
                ofs.z *= mat->mScale.z;
            }
        } else {
            ofs.x *= scale->x;
            ofs.y *= scale->y;
            ofs.z *= scale->z;
        }
        a->mtx[0][3] += ofs.x;
        a->mtx[1][3] += ofs.y;
        a->mtx[2][3] += ofs.z;
    }
    if (!rot->isIdentity()) {
        ml::CMat34 product;
        PSMTXConcat(rot->mtx, a->mtx, product.mtx);
        *a = product;
    }
    if (grounded && !ground.isIdentity()) {
        ml::CMat34 product;
        PSMTXConcat(ground.mtx, a->mtx, product.mtx);
        *a = product;
    }
    if (faceCamera) {
        ml::CMat34 product;
        PSMTXConcat(camBasis, a->mtx, product.mtx);
        *a = product;
    }
    if (local) {
        // Rotate into the this-local frame (inverse of mPosMtx's basis).
        ml::CMat34 product;
        ml::CMat34 nodeRot;
        nodeRot = this->mPosMtx;
        nodeRot.mtx[0][3] = nodeRot.mtx[1][3] = nodeRot.mtx[2][3] = 0.0f;
        PSMTXInverse(nodeRot.mtx, nodeRot.mtx);
        PSMTXConcat(nodeRot.mtx, a->mtx, product.mtx);
        *a = product;
    }
    a->mtx[0][3] += this->mPos.x;
    a->mtx[1][3] += this->mPos.y;
    a->mtx[2][3] += this->mPos.z;
    ml::CMat34 world;
    PSMTXConcat(this->mPosMtx.mtx, a->mtx, world.mtx);
    *a = world;
    a->mtx[0][3] += this->mOffset.x;
    a->mtx[1][3] += this->mOffset.y;
    a->mtx[2][3] += this->mOffset.z;
    // A this-local node already carries the this basis in `a`, so the parent
    // matrix is taken as is; otherwise it is moved into the this frame.
    if (!local) {
        ml::CMat34 parent;
        PSMTXConcat(this->mPosMtx.mtx, rot->mtx, parent.mtx);
        *b = parent;
    } else {
        *b = *rot;
    }
    b->mtx[0][3] = a->getTranslation().x;
    b->mtx[1][3] = a->getTranslation().y;
    b->mtx[2][3] = a->getTranslation().z;
}
inline void EffectScene::updateLightColor(ml::CCol4* out, const ml::CVec3* pos) {
    // Final RGBA (0..1) for the node: base colour, tinted by the light under
    // the node, run through the colour animation, with a distance fade on alpha.
    CSchedule* obj = this->mSchedule;
    bool gate = obj->mFlags.mVisible;
    if (!gate) {
        out->set(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    ml::CCol4 base = obj->mColor;
    CSchedColorParams* mat = this->mOwner->mColorData;
    if (mat != nullptr && CSchedColorParams::isGroundTint(mat)) {
        ml::CVec3 tint;
        if (EffFxSampleLightTint(this, pos, &tint)) {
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

// Applies the scene matrix `a` to the target: pushes color/alpha/flag state,
// decomposes the matrix (translation + normalized columns + euler rotation)
// and feeds each piece to the target through its virtual interface.
// Rotation of a placement matrix: strip scale from a non-identity matrix by
// normalizing each basis column, clamp the asin input of the decomposition into
// [-1, 1] and read the XYZ euler angles.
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

inline void EffectScene::applySceneMatrix(IEffectAct* act, const ml::CMat34* mtx, const ml::CVec3* scale, const ml::CCol4* color, bool flag) {
    act->setVisible(color->a ? 1 : 0);
    act->setTransparency(1.0f - color->a);
    act->setMonochrome(flag);

    ml::CVec3 rot;
    ml::CVec3 trans = mtx->getTranslation();
    act->getTransform()->mPos = trans;
    EffFxMtxToRot(mtx, rot);
    act->getTransform()->mRot = rot;
    act->setScale(scale);
    act->applyTransform();
}

void EffFxResetPlacerColors() {
    GXColor white = {0xff, 0xff, 0xff, 0xff};
    sCachedZMode = -1;
    sCachedTevMode = -1;
    GXSetChanMatColor(GX_COLOR0A0, white);
    sCachedMatColor = -1;
    sCachedTexGenCount = -1;
}

// Binds the textures of the node with their scroll matrices; returns the number of texture
// coordinates in use.
static inline u8 EffFxLoadSceneTextures(EffectScene* scene, CResEntry* res) {
    u8 texgens = 0;
    if (scene->mSlots.mSlotA >= 0) {
        res->loadTexture(scene->mSlots.mSlotA, GX_TEXMAP0, (GXTexWrapMode)scene->mOwner->mTexWrap0);
        ml::CMat44 m = ml::CMat44::identity;
        if (scene->mQuad.mFlags.mMode & 1) {
            m.m[0][3] = scene->mQuad.mQuad.x;
            m.m[1][3] = scene->mQuad.mQuad.y;
        }
        GXLoadTexMtxImm(m.mtx, GX_TEXMTX0, GX_MTX_2x4);
        texgens = 1;
    }
    if (scene->mSlots.mSlotB >= 0) {
        res->loadTexture(scene->mSlots.mSlotB, GX_TEXMAP1, (GXTexWrapMode)scene->mOwner->mTexWrap1);
        ml::CMat44 mtxB = ml::CMat44::identity;
        if (scene->mQuad.mFlags.mMode & 2) {
            mtxB.m[0][3] = scene->mQuad.mQuad.z;
            mtxB.m[1][3] = scene->mQuad.mQuad.w;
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

void EffectScene::renderSceneQuad(CResEntry* res) {
    u32 convA;
    u32 convB;
    u8 texgens;

    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    RenderNode* node2 = SchedNode_FetchRenderNode(this->mPoolIndex);
    f32 repeatAX = 1.0f;
    f32 repeatAY = 1.0f;
    f32 repeatBX = 1.0f;
    f32 repeatBY = 1.0f;
    texgens = EffFxLoadSceneTextures(this, res);
    if (texgens == 0) return;

    // How often the textures repeat, 1 by default.
    CSchedQuadParams* pb = this->mOwner->mQuadData;
    if (pb) {
        CSchedQuadParams* q = this->mOwner->mQuadData;
        convA = CSchedQuadParams::getRepeatAX(q);
        repeatAX = (f32)(u32)convA;
        q = this->mOwner->mQuadData;
        convB = CSchedQuadParams::getRepeatAY(q);
        repeatAY = (f32)(u32)convB;
        q = this->mOwner->mQuadData;
        convA = CSchedQuadParams::getRepeatBX(q);
        repeatBX = (f32)(u32)convA;
        q = this->mOwner->mQuadData;
        convB = CSchedQuadParams::getRepeatBY(q);
        repeatBY = (f32)(u32)convB;
    }

    EffFxSetTexGenCount(texgens);
    EffFxSetZMode(this->mOwner->isOnTop());
    EffFxSetTevMode(true);
    if (*(u32*)&node2->col != sCachedMatColor) {
        const GXColor& color = node2->col;
        GXSetChanMatColor(GX_COLOR0A0, color);
        sCachedMatColor = *(u32*)&node2->col;
    }
    GXLoadPosMtxImm(node2->mtx.mtx, GX_PNMTX0);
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

static inline RenderNode* EffFxSnapshotRenderNode(EffectScene* scene) {
    RenderNode* node = SchedNode_FetchRenderNode(scene->mPoolIndex);
    node->mtx = scene->mNodeMtx;
    EffFxSetNodeColor(node, EffFxSceneColor(scene));
    return node;
}
void EffectScene::renderChainStrip(CResEntry* res) {

    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = EffFxSnapshotRenderNode(this);
    EffFxApplyNodeSpace(this, node);

    SchedNode_FetchRenderNode(this->mPoolIndex);
    u8 texgens = EffFxLoadSceneTextures(this, res);
    if (texgens == 0) return;

    EffFxSetTexGenCount(texgens);
    EffFxSetZMode(this->mOwner->isOnTop());
    EffFxSetTevMode(true);

    // Walk the chain: each node adds one strip segment from the previous
    // edge to the node's edge, with texture coordinates from the scale
    // matrices.
    s16 count = this->mOwner->mNodeHead.mCount;
    EffectScene* walk = this;
    EffStripEdge edges[2]; // [0] previous node, [1] current node
    GXColor prevCol;
    GXColor nodeCol;
    f32 texA[18];
    f32 texB[18];
    EffFxStripEdgeFrom(&edges[0], this);
    prevCol = EffFxSceneColor(this);
    for (s16 i = 0; i < count; i++) {
        walk = SchedNode_FetchByIndex(walk->mNextIndex);
        if (walk == nullptr) return;
        EffFxStripEdgeFrom(&edges[1], walk);
        nodeCol = EffFxSceneColor(walk);
        const GXColor& from = prevCol;
        const GXColor& to = nodeCol;
        switch (texgens) {
        case 1:
            this->buildScaleMatrix(texA, i, count, 0);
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
            this->buildScaleMatrix(texA, i, count, 0);
            this->buildScaleMatrix(texB, i, count, 1);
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
void EffectScene::renderTrail(CResEntry* res) {

    if (!EffFxSceneCanDraw(this)) return;
    if (this->mTrail == nullptr) return;

    if (this->mTrail != nullptr && this->flags.mTrailDirty) {
        // Repeats beyond the first of the two textures.
        f32 w = (f32)(u8)CSchedQuadParams::getRepeatBY(this->mOwner->mQuadData) - 1.0f;
        f32 z = (f32)(u8)CSchedQuadParams::getRepeatBX(this->mOwner->mQuadData) - 1.0f;
        f32 y = (f32)(u8)CSchedQuadParams::getRepeatAY(this->mOwner->mQuadData) - 1.0f;
        f32 x = (f32)(u8)CSchedQuadParams::getRepeatAX(this->mOwner->mQuadData) - 1.0f;
        ml::CVec4 v(x, y, z, w);
        this->mTrail->releaseLinks();
        this->mTrail->updateGeom(&this->mNodeMtx.mtx, &this->mQuad.mQuad, &v, this->mRandVec.mVec.x);
        this->flags.mTrailDirty = 0;
    }

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    u8 texgens = EffFxLoadSceneTextures(this, res);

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

    RenderNode* node2 = SchedNode_FetchRenderNode(this->mPoolIndex);
    this->mTrail->drawStrip(texgens, &node2->col.r);
}
void EffectScene::renderMarker(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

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
    size.x = this->mRandVec.mVec.x;
    size.y = this->mRandVec.mVec.y;
    size.z = this->mRandVec.mVec.z;
    if (!EffFxSubScreenSpace(this->mOwner)) {
        if (!this->projectWorldToScreen(&pos, &size)) return;
    }

    // Spin angle from the scene time, wrapped into [0, 360).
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
    CSchedule* mat = this->mSchedule;
    drawScreenMarker(mat->mScene, &pos, &this->mCurColor, &size,
                     !EffFxSubScreenSpace(this->mOwner), halfRes, &src, ang,
                     this->mRandVec.mVec.z, this->mPosDir.mPos.z);
}
void EffectScene::renderViewBands(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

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
    drawGradBands(this->mSchedule->mScene, &pos, &this->mRandVec.mVec, &this->mCurColor, halfRes, &src);
}
void EffectScene::renderViewFan(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);

    EffFxApplyNodeSpace(this, node);

    RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
    f32 alpha = this->mRandVec.mVec.x;
    f32 alphaMax = this->mRandVec.mVec.y;
    ml::CVec3 pos = drawn->mtx.getTranslation();
    if (!EffFxSubScreenSpace(this->mOwner)) {
        if (!this->projectWorldToScreen(&pos, nullptr)) return;
    }
    bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);

    TexMtxSrc src;
    EffFxInitTexMtxSrc(this, &src, res);
    blitTexQuad(this->mSchedule->mScene, &pos, &this->mCurColor, alpha, alphaMax, halfRes, &src);
}
void EffectScene::renderViewCopies(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

    // Drive the attached randomizer with the normalized scene time while a
    // tone table is bound.
    if (this->mRandomizer != nullptr && this->mOwner->mRandVecData != nullptr) {
        f32 t = this->mTimeStep;
        if (0.0f < this->mRandVec.mVec.z) {
            t = t / this->mRandVec.mVec.z;
        }
        this->mRandomizer->execute(t);
    }

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    if (this->mOwner->mRandVecData != nullptr) {
        RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
        f32 alpha = this->mRandVec.mVec.x;
        s32 mode = (s32)this->mRandVec.mVec.y;
        ml::CVec3 pos = drawn->mtx.getTranslation();
        if (!EffFxSubScreenSpace(this->mOwner)) {
            if (!this->projectWorldToScreen(&pos, nullptr)) return;
        }
        bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);
        TexMtxSrc src;
        EffFxInitTexMtxSrc(this, &src, res);
        drawMarkerEntry(this->mSchedule->mScene, alpha, &pos,
                        &this->mCurColor, (s16)mode,
                        halfRes, &src, this->mRandomizer);
    }
}
void EffectScene::renderScreenTint(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    // Gradient quad: only while a tone table is bound.
    if (this->mOwner->mRandVecData != nullptr) {
        RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
        if (drawn != nullptr) {
            s32 mode = (s32)this->mRandVec.mVec.x;
            ml::CVec3 pos = drawn->mtx.getTranslation(); // not used, but retail reads it
            bool halfRes = CSchedSlotsParams::isHalfRes(this->mOwner->mSlotsData);
            TexMtxSrc src;
            EffFxInitTexMtxSrc(this, &src, res);
            drawGradQuad(this->mSchedule->mScene, &this->mCurColor, mode, halfRes, &src);
        }
    }
}

// Projects a node's view-space point (and optional extent) to screen pixels
// through its scene's camera; takes the node as the walkers receive it.
s32 EffectScene::projectWorldToScreen(ml::CVec3* outA, ml::CVec3* outB) {
    // Points at or behind the camera plane (z >= 0 in view space) are culled.
    if (0.0f <= outA->z) return 0;
    f32 s = 1.0f / -outA->z;
    ml::CMat44 m;
    this->mSchedule->mScene->copyProjMtx(m, -1);

    EffFxXformPoint(m.mtx, outA);
    outA->x *= s;
    outA->y *= s;
    f32 w = CDeviceVI::getRenderModeObj()->fbWidth;
    outA->x = (outA->x * 0.5f + 0.5f) * w;
    f32 y = (outA->y * -0.5f + 0.5f) * (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    outA->z = 0.0f;
    outA->y = y;

    if (outB != nullptr) {
        EffFxXformPoint(m.mtx, outB);
        outB->x *= s;
        outB->y *= s;
        f32 w2 = CDeviceVI::getRenderModeObj()->fbWidth;
        outB->x = outB->x * w2;
        f32 y2 = outB->y * (f32)CDeviceVI::getRenderModeObj()->efbHeight;
        outB->z = 0.0f;
        outB->y = y2;
    }
    return 1;
}

void EffectScene::buildScaleMatrix(f32* out, s32 i5, s32 i6, s32 i7) {
    u32 cB, cA;
    f32 A = 1.0f;
    f32 B = 1.0f;
    CSchedQuadParams* p = this->mOwner->mQuadData;
    if (p != nullptr) {
        if (i7 == 0) {
            cA = CSchedQuadParams::getRepeatAX(p);
            A = (f32)(u32)cA;
            cB = CSchedQuadParams::getRepeatAY(p);
            B = (f32)(u32)cB;
        } else {
            cA = CSchedQuadParams::getRepeatBX(p);
            A = (f32)(u32)cA;
            cB = CSchedQuadParams::getRepeatBY(p);
            B = (f32)(u32)cB;
        }
    }
    f32 inv = 1.0f / (f32)i6;
    out[0] = 0.0f;
    out[1] = B * ((f32)i5 * inv);
    out[2] = 0.0f;
    out[3] = 0.5f * A;
    out[4] = B * ((f32)i5 * inv);
    out[5] = 0.0f;
    out[6] = A;
    out[7] = B * ((f32)i5 * inv);
    out[8] = 0.0f;
    out[9] = 0.0f;
    out[10] = B * ((f32)i5 * inv + inv);
    out[11] = 0.0f;
    out[12] = 0.5f * A;
    out[13] = B * ((f32)i5 * inv + inv);
    out[14] = 0.0f;
    out[15] = A;
    out[16] = B * ((f32)i5 * inv + inv);
    out[17] = 0.0f;
}
