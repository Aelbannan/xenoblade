// Auto-scaffolded catalog TU for monolib/src/effect/code_804CC2B8
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/scn/CScn.hpp"

#include <math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CMat44.hpp"
#include "monolib/core/code_804F0258.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/effect/CERand.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include <new>
#include "monolib/effect/CETrail.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/effect/code_804D9274.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/core/CResEntry.hpp"

#include "monolib/math/FloatUtils.hpp"


void EffFxAccumNodeWeight(EffectScene* scene);

// Signed, for the class switches.
static inline s32 EffFxSubClass(const CEffectObj* sub) { return (u32)sub->mType; }

// Sub-object flag word (field_0x1c) bit 11: draw in screen space.
static inline bool EffFxSubScreenSpace(const CEffectObj* sub) {
    return sub->mObjFlags.mEmitType;
}

// Sub-object flag word bit 10: the scene binds an animation target
// (mAct) that supplies its matrix, so no camera concat is applied.
static inline bool EffFxSubHasTarget(const CEffectObj* sub) {
    return sub->mObjFlags.mBit10;
}

struct ToneNode {
    s16 field_0x00;
    s16 field_0x02;
    s16 field_0x04;
    u8 field_0x06;
    u8 pad_0x07;
    f32 field_0x08;
};
// Target 5: accumulate a scaled tone/dir vector into field_0xb8.
// name-guess: EffFxAccumToneVec accumulates the scaled ToneNode s16 triple.
// Classes 9..11 aim between two anchor points (see EffFxUpdateSceneAim).
static inline BOOL EffFxIsAimClass(const CEffectObj* sub) {
    s32 cls = sub->mType;
    if (cls == 9 || cls == 10 || cls == 11) {
        return TRUE;
    }
    return FALSE;
}


// Parameter byte stored in the header just before a resource block.
static inline int EffResParam(const u8* res, int ofs, int dflt) {
    return res != NULL ? res[ofs] : dflt;
}

// Boolean flag byte stored in the header just before a resource block
// (false when the block is absent).
static inline bool EffResFlag(const u8* res, int ofs) {
    return res != NULL ? res[ofs] != 0 : false;
}

// Float parameter stored in the header just before a resource block.
static inline f32 EffResParamF(const u8* res, int ofs, f32 dflt) {
    return res != NULL ? *(const f32*)(res + ofs) : dflt;
}

// Tilt to the ground under the node: cast a ray down from `pos` and aim the
// matrix along the hit surface. FALSE when the sub-object has no ground
// alignment set up or the ray hits nothing.
static inline BOOL EffFxAlignToGround(const CEffectObj* sub, const ml::CVec3* pos, ml::CMat34* out) {
    if (sub->mPosDirData == NULL) return FALSE;
    if (sub->mRandVecData == NULL) return FALSE;
    if (EffResParam(sub->mPosDirData, -0x1a, 0) == 0) return FALSE;
    f32 reach = EffResParamF(sub->mRandVecData, -0x18, 1.0f);
    if (!ScnRes_VertRayForward_E398(pos, -reach, 0.0f, 0x4801, 0, 0)) return FALSE;
    ml::CVec3 hit;
    ScnRes_CopyEntryMid(&hit, 0);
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

// Camera-facing basis for billboard types 0/6 (transposed view) and 1/7 (aim).
static inline BOOL EffFxCameraBasis(EffectScene* scene, s32 type, Mtx out) {
    switch (type) {
    case 0:
    case 6:
        cerandTransposeObjCC(out, scene->mSchedule->mScene->findCamera(-1));
        return TRUE;
    case 1:
    case 7:
        cerandAimMatrix(out, scene->mSchedule->mScene->findCamera(-1));
        return TRUE;
    }
    return FALSE;
}

// Types 4, 5 and 10 keep their own orientation in the local frame.
static inline bool EffFxTypeKeepsLocal(s32 type) {
    return type == 4 || type == 5 || type == 10;
}

// Light tint under `pos`: probe the scene's light grid, scale by the
// material's tint strength, double it and clamp to [0, 1]. FALSE when the
// sub-object has no light resource or the probe finds nothing.
static inline bool EffFxSampleLightTint(EffectScene* scene, const ml::CVec3* pos, ml::CVec3* tint) {
    u8* res = scene->mOwner->mRandVecData;
    if (res == NULL) return false;
    if (!ScnRes_VertRayForward_E398(pos, -EffResParamF(res, -0x18, 1.0f), 0.0f, 0x4801, 0, 0)) {
        return false;
    }
    if (ScnRes_ProjThunk_E538(tint)) {
        u8* mat = scene->mOwner->mColorData;
        if (mat != NULL) {
            f32 s = EffResParamF(mat, -4, 0.9f);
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
    if (tr == NULL) return alpha;
    if (EffFxSubClass(sub) == 4) return alpha;
    CScnItemCamera* cam =
        scene->mSchedule->mScene->findCamera(-1);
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

// Draw gate shared by the node-walk renderers: non-type-5 scenes need the
// master (bit 15) and enable (bit 10) flags; every scene then needs bit 11
// and a resolvable layout bind.
static inline bool EffFxSceneCanDraw(EffectScene* scene) {
    s32 type = scene->mOwner->mBlendMode;
    if (type != 5) {
        if (!scene->flags.b15) return false;
        if (!scene->flags.b10) return false;
    }
    if (!scene->flags.b11) return false;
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
    case 0:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
    case 12:
        if (!EffFxSubScreenSpace(scene->mOwner) && !EffFxSubHasTarget(scene->mOwner)) {
            ml::CMat34 world;
            ml::CMat34 view;
            CScnItemCamera* cam = scene->mSchedule->mScene->findCamera(-1);
            PSMTXConcat(cam->mTransform.mLocalMatInv.mtx, node->mtx.mtx, view.mtx);
            world = view;
            node->mtx = world;
        } else if (EffFxSubScreenSpace(scene->mOwner)) {
            if (EffResParam(scene->mOwner->GetAnimAData(), -0x10, 0) == 0x10) {
                f32 ratio = (f32)CDeviceVI::getRenderModeObj()->fbWidth / 854.0f;
                node->mtx.m[0][3] *= ratio;
            } else if (EffResParam(scene->mOwner->GetAnimAData(), -0x10, 0) == 0x11) {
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
    if (scene->mOwner->mQuadData != NULL) {
        src->mWrap = (GXTexWrapMode)EffResParam(scene->mOwner->mQuadData, -7, 0);
        src->setTrans(&scene->mQuad.mQuad.z);
        src->mScale.set((u8)EffResParam(scene->mOwner->mQuadData, -2, 1),
                        (u8)EffResParam(scene->mOwner->mQuadData, -1, 1), 0.0f);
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
extern "C" { s32 sCachedZMode; s32 sCachedTevMode; s32 sCachedMatColor;
              s32 sCachedTexGenCount; }

void EffectScene::clear() {
    mPoolIndex = -1;
    mNextIndex = -1;
    mParentIndex = -1;
    field_0x06 = 0;
    mTrail = 0;
    mAct = 0;
    mLight = 0;
    mRandomizer = 0;
}

void EffectScene::release() {
    IEffectAct* act = mAct;
    if (act != 0) {
        mSchedule->mScene->releaseItem(act);
        mAct = 0;
    }
    if (mTrail) {
        delete mTrail;
        mTrail = 0;
    }
    if (mLight) {
        delete mLight;
        mLight = 0;
    }
    if (mRandomizer) {
        operator delete(mRandomizer);
        mRandomizer = 0;
    }
    mPoolIndex = -1;
    mNextIndex = -1;
    mParentIndex = -1;
    field_0x06 = 0;
}

void EffectScene::init(const EffSrc3* src) {
    s32 type = EffFxSubClass(src->sub);
    mParentIndex = src->field_0x08;
    field_0x06 = 0;
    flags.b15 = 1;
    flags.b14 = 1;
    flags.b13 = src->field_0x0a;
    // one random bit decides the draw parity
    flags.b7 = ml::math::mtRand();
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
    mSpline.init(mOwner->mSplineData,
                  type);
    mScalar.init(mOwner->mScalarData);
    mSlots.init(mOwner->mSlotsData);
    mQuad.init(mOwner->mQuadData);
    mRandVec.init(mOwner->mRandVecData);
    mColor.init(mOwner->mColorData);
    mPosDir.init(mOwner->mPosDirData,
                  EffFxSubScreenSpace(mOwner));
    mScale.init(mOwner->mScaleData);

    if (type == 0xe) {
        // class 0xe never fades
        flags.b14 = 0;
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
                                                       mOwner->GetAnimAData(),
                                                       mOwner->GetAnimAExt(), flags.b13, NULL);
            } else {
                trail = NULL;
            }
            mTrail = trail;
        }
    }
    if (type == 0xd) {
        CETrailLight* light;
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CETrailLight)) {
            light = new (gEffectSystem.allocHandle) CETrailLight(mSchedule->mScene);
        } else {
            light = NULL;
        }
        mLight = light;
    }
    if (type == 4) {
        CERandomizerSimple* rnd;
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CERandomizerSimple)) {
            rnd = new (gEffectSystem.allocHandle) CERandomizerSimple();
        } else {
            rnd = NULL;
        }
        mRandomizer = rnd;
        rnd->create(-1);
    }

    // Tone-scale tail driven by the sub-object's tone table.
    ToneTable* tbl = mOwner->mToneTable;
    if (tbl != NULL) {
        mFadeTime = tbl->mFadeFrames;
        if (0.0f < mFadeTime) {
            flags.b14 = 0;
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

s32 CEffectObj::GetType() const { return mType; }

// Target 10: copy + invert a source matrix, transform several source vectors
// and stash them across the scene, then feed the sub-object helper and zero the
// local dir vector.
void EffectScene::EffFxSetupSceneXforms(const SrcMtx* src) {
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
    u8* pf = sub->mSplineData;
    const char* c = pf ? (const char*)(pf - 8) : 0;
    s32 b = pf ? *(pf - 0x10) : 0;
    this->mBind.setup(this->mSchedule, b, c, false);
    this->mOffset = ml::CVec3::zero;
    this->field_0x06 = (u16)(this->field_0x06 | 0x800);
}

// Target 7: per-node per-frame update. Only the head (visible frame-advance) is
// reconstructed; the sprite/sub-effect emission body is elided from the brief.
// Target 7: per-node per-frame update. Scales the frame delta into the
// node's accumulated weight, refreshes the tone-table state, then drives the
// five light/material processor blocks and the attached virtual applier.
void EffFxUpdateNodeToneLight(EffectScene* node, f32 f) {
    node->mTimeStep = f * node->mTimeScale;

    // Scenes without the live bit only advance their delta.
    if (!node->flags.b15) {
        return;
    }

    // Tone-gate refresh: when the owner's 0x40 flag (restart tone countdown)
    // is set, release the gate and reset the accumulated value.
    bool restart = node->mSchedule->isRestarting();
    if (restart) {
        node->flags.b14 = 0;
        node->mFadeTime = 0.0f;
    }

    // Per-material random-phase reseed: the gate byte selects a bit from the
    // signed shift count in the material object.
    u8 sel;
    CEffectObj* sub = node->mOwner;
    if (sub->mToneTable != 0) {
        sel = sub->mToneTable->mReseedMask;
        if (sel != 0 && !node->flags.b12) {
            s8 cnt = node->mSchedule->mChannel;
            if (cnt > 0 && ((1 << (cnt - 1)) & sel)) {
                node->flags.b14 = 0;
                node->mFadeTime = sub->mToneTable->mReseedFrames;
                node->flags.b12 = 1;
            }
        }
    }

    if (!node->flags.b14) {
        node->mFadeTime -= node->mTimeStep;
    }

    s32 clamped = (node->mTime <= 1.0f);
    f32 val = node->mTimeStep;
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
        CSchedAnimFlags f = node->mSpline.mFlags;
        if (f.isActive() || f.mMode != 0) {
            node->mSpline.advance(node->mOwner->mSplineData,
                                     val, node->mSchedule);
        }
        if (node->mScalar.mFlags.isActive()) {
            node->mScalar.advance(node->mOwner->mScalarData,
                                    val, node->mSchedule);
        }
        if (node->mSlots.mFlags.isActive()) {
            node->mSlots.advance(node->mOwner->mSlotsData,
                                         val, node->mSchedule);
        }
        if (node->mQuad.mFlags.isActive()) {
            node->mQuad.advance(node->mOwner->mQuadData,
                                    val, node->mSchedule);
        }
        if (node->mScale.mFlags.isActive()) {
            node->mScale.advance(node->mOwner->mScaleData,
                                      val, node->mSchedule);
        }
    }

    // First tone block: either run the processor or snapshot the
    // material's tone state into node+0x278..0x2a7.
    if (EffResParam(node->mOwner->mRandVecData, -0x1c, 0) == 0) {
        if (!clamped && node->mRandVec.mFlags.isActive()) {
            node->mRandVec.advance(node->mOwner->mRandVecData,
                                val, node->mSchedule);
        }
    } else {
        CEffectObj* sub = node->mOwner;
        node->mRandVec.mFrame = sub->mRandVec.mFrame;
        node->mRandVec.mFlags = sub->mRandVec.mFlags;
        node->mRandVec.mElem = sub->mRandVec.mElem;
        node->mRandVec.mNextElem = sub->mRandVec.mNextElem;
        node->mRandVec.mElemCount = sub->mRandVec.mElemCount;
        node->mRandVec.mScale = sub->mRandVec.mScale;
        node->mRandVec.mRate = sub->mRandVec.mRate;
        node->mRandVec.mVec = sub->mRandVec.mVec;
    }

    // Second tone block (node+0x2a8..0x2e7), gated by the 0x10c resource.
    if (EffResParam(node->mOwner->mPosDirData, -0x19, 0) == 0) {
        if (!clamped && node->mPosDir.mFlags.isActive()) {
            node->mPosDir.advance(node->mOwner->mPosDirData,
                                  val, node->mSchedule);
        }
    } else {
        CEffectObj* sub = node->mOwner;
        node->mPosDir.mFrame = sub->mPosDir.mFrame;
        node->mPosDir.mFlags = sub->mPosDir.mFlags;
        node->mPosDir.mElem = sub->mPosDir.mElem;
        node->mPosDir.mNextElem = sub->mPosDir.mNextElem;
        node->mPosDir.mElemCount = sub->mPosDir.mElemCount;
        node->mPosDir.mNegate = sub->mPosDir.mNegate;

        node->mPosDir.mVel = sub->mPosDir.mVel;
        node->mPosDir.mRange = sub->mPosDir.mRange;
        node->mPosDir.mPos = sub->mPosDir.mPos;
        node->mPosDir.mMul = sub->mPosDir.mMul;
    }

    // Third tone block (node+0x2e8..0x30f).
    if (EffResParam(node->mOwner->mColorData, -0x18, 0) == 0) {
        if (!clamped && node->mColor.mFlags.isActive()) {
            node->mColor.advance(node->mOwner->mColorData,
                                     val, node->mSchedule);
        }
    } else {
        CEffectObj* sub = node->mOwner;
        node->mColor.mFrame = sub->mColor.mFrame;
        node->mColor.mFlags = sub->mColor.mFlags;
        node->mColor.mElem = sub->mColor.mElem;
        node->mColor.mNextElem = sub->mColor.mNextElem;
        node->mColor.mElemCount = sub->mColor.mElemCount;
        node->mColor.mKey = sub->mColor.mKey;
        node->mColor.mAlpha = sub->mColor.mAlpha;
        node->mColor.mGain = sub->mColor.mGain;
    }

    // Apply the accumulated weight through the attached object's slot-5
    // virtual when the target gate and the object pointer are live.
    if (EffFxSubHasTarget(node->mOwner) && node->mAct != NULL) {
        node->mAct->EffectActNw4rSetLeafDist(node->mTimeStep);
    }
}

// Target 3: process a frame of the firework/placer scene if the b11 flag is set.
void EffectScene::EffFxSceneTickDispatch() {
    if (!this->flags.b11) return;
    s32 type = this->mOwner->GetType();
    ml::CVec3 stackA;
    ml::CVec3 stackB;
    this->flags.b9 = 0;
    this->EffFxTransformStoredDir(&stackB);
    this->EffFxUpdateSceneAim();
    this->EffFxAccumToneVec();
    this->EffFxAccumSubObjDir(stackB);
    this->EffFxTransformStoredDir(&stackA);
    if (1.0f < this->mTime) {
        this->EffFxTestSegmentRegionA(stackB, stackA);
        this->EffFxTestSegmentRegionB(stackB, stackA);
    }
    if (!this->flags.b14) {
        this->EffFxCondClearFlag15();
    }
    this->EffFxNormalizeDirDelta(&stackB, &stackA);
    this->EffFxSetupSceneMatrices(&stackA, &this->mMoveDir);
    if (type == 0xd) this->EffFxDriveAttachedLight(&stackA);
    if (type == 0x8) this->EffFxArmNodeFlag40();
}

void EffFxAccumNodeWeight(EffectScene* scene) {
    u32 flags = scene->field_0x06;
    if (!((flags >> 11) & 1)) return;
    if (!((flags >> 15) & 1)) return;
    scene->mTime += scene->mTimeStep;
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
// either aim along the anchor delta (blend factor field_0x224) or ease toward
// vecB, finally re-expressing field_0xac in the inverse local matrix.
static inline void EffFxAimScene(EffectScene* scene) {
    ml::CVec3 vecA = scene->mPosMtx * scene->mStartPos;
    ml::CVec3 vecB = scene->mTargetMtx * scene->mTargetPos;
    if (scene->mOwner->mSplineData != NULL) {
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
        if (tbl != NULL) {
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

// Non-aim update: accumulate the scaled sub-object direction into field_0xac.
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
void EffectScene::EffFxUpdateSceneAim() {
    CEffectObj* sub = this->mOwner;
    if (!EffFxIsAimClass(sub)) {
        EffFxDriftScene(this);
        return;
    }

    EffFxAimScene(this);
}
inline void EffectScene::EffFxAccumToneVec() {
    CEffectObj* sub = this->mOwner;
    ToneNode* t = (ToneNode*)sub->mSampleData;
    if (t) {
        f32 scale = this->mTimeStep * (t->field_0x08 / 30.0f);
        if (scale) {
            ml::CVec3 v;
            v.x = scale * t->field_0x00;
            v.y = scale * t->field_0x02;
            v.z = scale * t->field_0x04;
            if (t->field_0x06 == 0) {
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&v, (nw4r::math::VEC3*)&v,
                                      this->mTime);
            }
            CSchedule* m = this->mSchedule;
            bool scaled = m->HasScale();
            if (scaled) {
                v.x *= m->mScale.x;
                v.y *= m->mScale.y;
                v.z *= m->mScale.z;
            }
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&this->mOffset,
                                (nw4r::math::VEC3*)&this->mOffset,
                                (nw4r::math::VEC3*)&v);
        }
    }
}

// Refreshes the node's scene bind from the spline entry: the mode byte picks matrix (bit 1) and
// translation (bit 0). A stopped node refreshes nothing, a node in its first frame both.
static inline void EffFxRefreshBind(EffectScene* scene, const u8* spline) {
    u8 mode = spline ? spline[-0xf] : 0;
    if (scene->mTimeStep <= 0.0f) mode = 0;
    if (scene->mTime <= 1.0f) mode = 3;
    scene->mBind.refreshPlayer();
    if (mode != 0) {
        EffectScene* node = SchedNode_FetchByIndex(scene->mParentIndex);
        if (mode & 2) scene->mBind.refreshMatrix(node);
        if (mode & 1) scene->mBind.refreshTrans(node);
    }
}

// Target 9: pull a sub-object's aligned direction, scale it and fold into b8.
inline void EffectScene::EffFxAccumSubObjDir(const ml::CVec3& prev) {
    CEffectObj* sub = this->mOwner;
    if (EffFxIsAimClass(sub)) return;
    u8* pf = sub->mSplineData;
    if (!pf) return;
    EffFxRefreshBind(this, pf);
    f32 gain = this->mSpline.mValue * this->mTimeStep;
    if (!gain) return;
    ml::CVec3 pos = this->mBind.mMtx * this->mSpline.mPos;
    if (pos == prev) return;
    this->mOffset += (pos - prev).normalizeSub() * gain;
}
inline void EffectScene::EffFxTestSegmentRegionA(const ml::CVec3& from, const ml::CVec3& to) {
    if (this->flags.b8) return;
    ml::CVec3 res = this->mTargetMtx * this->mTargetPos;
    if (!EffFxSegmentRegionTest(from, to, res)) return;
    this->field_0x06 = (u16)(this->field_0x06 | 0x300);
    u8* fo = this->mOwner->mAnimBData;
    if (fo == 0) return;
    s32 v = (fo != 0) ? *(fo - 0xa) : 0;
    if (v == 0) return;
    this->flags.b14 = 0;
    this->mFadeTime = 0.0f;
}
inline void EffectScene::EffFxTestSegmentRegionB(const ml::CVec3& from, const ml::CVec3& to) {
    CEffectObj* sub = this->mOwner;
    if (EffFxIsAimClass(sub)) return;
    u8* fo = sub->mSplineData;
    if (fo == 0) return;
    u8 b = fo ? *(fo - 0xd) : 0;
    if (!b) return;
    ml::CVec3 res = this->mBind.mMtx * this->mSpline.mPos;
    if (!EffFxSegmentRegionTest(from, to, res)) return;
    this->flags.b14 = 0;
    this->mFadeTime = 0.0f;
}

// Segment-vs-point containment: when a == b the segment degenerates to the
// point a and the test is a radius check (squared distance vs threshold).
// Otherwise pick the dominant axis of |b - a| and range-test c along it.
s32 EffectScene::EffFxSegmentRegionTest(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& p) {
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

inline void EffectScene::EffFxCondClearFlag15() {
    if (0.0f < this->mFadeTime) return;
    this->flags.b15 = 0;
}

inline void EffectScene::EffFxNormalizeDirDelta(const ml::CVec3* a, const ml::CVec3* b) {
    // Direction b - a. If every component already lies inside [c1, c2] the
    // stored direction is left untouched; otherwise it is renormalized (or
    // zeroed when it has no length) and written to field_0x190.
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

// TK EffFxSetupSceneMatrices: builds a stack matrix + vector, feeds child position/type
// helpers, sets a flag bit from mCurColor.a, then posts updates.
// name-guess: sets up axis rotation, inherit dir, light colour and the matrix pair.
void EffectScene::EffFxSetupSceneMatrices(ml::CVec3* p1, ml::CVec3* p3) {
    u32 type = this->mOwner->GetBlendMode();
    ml::CMat34 stackA;
    ml::CVec3 stackB;
    this->EffFxSetupAxisRotation(&stackA, type, p3);
    this->EffFxComputeInheritDir(&stackB, type);
    this->EffFxUpdateLightColor(&this->mCurColor, p1);
    this->flags.b10 = this->mCurColor.a ? 1 : 0;
    this->EffFxSetupMatrixPair(&this->mNodeMtx, &this->mBindMtx, type, p1,
                  &stackA, &stackB);
    if (this->mAct) {
        this->EffFxApplySceneMatrix(this->mAct, &this->mNodeMtx, &stackB, &this->mCurColor, this->mSchedule->GetField5C() != 0);
    }
}

s32 CEffectObj::GetBlendMode() const {
    return mBlendMode;
}

u32 CSchedule::GetField5C() const { return field_0x5c; }

inline void EffectScene::EffFxDriveAttachedLight(ml::CVec3* p) {
    if (this->mLight != 0 && this->mOwner->mRandVecData != 0) {
        this->mLight->Drive(p, (s32)this->mRandVec.mVec.z, &this->mCurColor, this->mRandVec.mVec.x, this->mRandVec.mVec.y);
    }
}

inline void EffectScene::EffFxArmNodeFlag40() {
    if (this->mTrail == 0) return;
    if (this->mTimeStep <= 0.0f) return;
    this->field_0x06 |= 0x40;
}
inline void EffectScene::EffFxTransformStoredDir(ml::CVec3* out) {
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
inline void EffectScene::EffFxSetupAxisRotation(ml::CMat34* a, u32 type, ml::CVec3* p3) {
    ml::CMat34& out = *a;
    out = ml::CMat34::identity;
    switch (type) {
    case 0:
    case 1:
    case 6:
    case 7:
        if (this->mPosDir.mPos.z) CERotZMatrix(out.mtx, this->mPosDir.mPos.z);
        break;
    case 2:
    case 3:
    case 8:
    case 9:
        CERotEulerOrder(&out, this->mPosDir.mPos, this->mOwner->mRotOrder);
        break;
    case 4:
    case 10: {
        Vec v;
        v.x = this->mPosDir.mPos.x;
        v.y = 1.57f + this->mPosDir.mPos.y;
        v.z = this->mPosDir.mPos.z;
        CERotEulerOrder(&out, &v, this->mOwner->mRotOrder);
        f32 yaw = atan2f(p3->x, p3->z);
        f32 lenSq = p3->x * p3->x + p3->z * p3->z;
        v.y = yaw;
        f32 len = sqrt(lenSq);
        f32 pitch = atan2f(p3->y, len);
        v.z = 0.0f;
        v.x = -pitch;
        ml::CMat34 m2;
        CERotEulerXYZ(&m2, &v);
        EffFxPreConcat(out, m2);
        break;
    }
    case 5: {
        ml::CVec3 v;
        v = this->mPosDir.mPos;
        CERotEulerOrder(&out, v, this->mOwner->mRotOrder);
        f32 yaw = atan2f(p3->x, p3->z);
        f32 lenSq = p3->x * p3->x + p3->z * p3->z;
        v.y = yaw;
        f32 len = sqrt(lenSq);
        f32 pitch = atan2f(p3->y, len);
        v.z = 0.0f;
        v.x = -pitch;
        ml::CMat34 m2;
        CERotEulerXYZ(&m2, v);
        EffFxPreConcat(out, m2);
        break;
    }
    }
}
inline void EffectScene::EffFxComputeInheritDir(ml::CVec3* out, u32 type) {
    *out = this->mRandVec.mVec;
    switch (EffFxSubClass(this->mOwner)) {
    case 0:
    case 9:
    case 10:
    case 11: {
        CEffectObj* sub = this->mOwner;
        if (!sub->mObjFlags.mBit10 && sub->mObjFlags.mEmitType) {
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
    case 8: {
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
        u8* m = this->mOwner->GetAnimAData();
        s32 b = m ? m[-0xe] : 0;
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
inline void EffectScene::EffFxSetupMatrixPair(ml::CMat34* a, ml::CMat34* b, s32 type, ml::CVec3* p1,
                   ml::CMat34* spA, ml::CVec3* spB) {
    // Builds the node's local matrix `a` (basis * scale, parent, ground tilt,
    // camera basis, this-local inverse, offset) and the parent-combined `b`.
    EffObjFlags fb = this->mOwner->mObjFlags;
    if (fb.mEmitType) {
        type = fb.mBit10 ? 8 : 2;
    }
    ml::CMat34 ground;
    BOOL grounded = EffFxAlignToGround(this->mOwner, p1, &ground);
    Mtx camBasis;
    BOOL faceCamera = EffFxCameraBasis(this, type, camBasis);
    BOOL local = TRUE;
    bool keep = EffFxIsOriented(grounded, faceCamera) || EffFxTypeKeepsLocal(type);
    if (!keep && EffFxSubClass(this->mOwner) != 1) {
        local = FALSE;
    }
    // Base orientation: identity for the camera/ground types, a 90-degree X
    // turn for the lying types (signed compare ladder on the s32 type).
    switch (type) {
    case 0:
    case 1:
    case 2:
    case 6:
    case 7:
    case 8:
        cerandIdentity(a);
        break;
    case 3:
    case 4:
    case 5:
    case 9:
    case 10:
        cerandRotateX90Wrapper(a->mtx);
        break;
    }
    PSMTXScaleApply(a->mtx, a->mtx, spB->x, spB->y, spB->z);
    if (this->mScale.mFlags.mMode != 0) {
        Vec ofs;
        ofs.x = this->mScale.mOffset.x;
        ofs.y = this->mScale.mOffset.y;
        ofs.z = this->mScale.mOffset.z;
        if (EffResParam(this->mOwner->mScaleData, -4, 0) == 0) {
            CSchedule* mat = this->mSchedule;
            if (mat->field_0x00.b11 &&
                EffResParam(this->mOwner->GetAnimAData(), -0xe, 0) != 0xb) {
                ofs.x *= mat->mScale.x;
                ofs.y *= mat->mScale.y;
                ofs.z *= mat->mScale.z;
            }
        } else {
            ofs.x *= spB->x;
            ofs.y *= spB->y;
            ofs.z *= spB->z;
        }
        a->mtx[0][3] += ofs.x;
        a->mtx[1][3] += ofs.y;
        a->mtx[2][3] += ofs.z;
    }
    if (!spA->isIdentity()) {
        ml::CMat34 tmp;
        PSMTXConcat(spA->mtx, a->mtx, tmp.mtx);
        *a = tmp;
    }
    if (grounded && !ground.isIdentity()) {
        ml::CMat34 tmp;
        PSMTXConcat(ground.mtx, a->mtx, tmp.mtx);
        *a = tmp;
    }
    if (faceCamera) {
        ml::CMat34 tmp;
        PSMTXConcat(camBasis, a->mtx, tmp.mtx);
        *a = tmp;
    }
    if (local) {
        // Rotate into the this-local frame (inverse of field_0x130's basis).
        ml::CMat34 tmp;
        ml::CMat34 rot;
        rot = this->mPosMtx;
        rot.mtx[0][3] = rot.mtx[1][3] = rot.mtx[2][3] = 0.0f;
        PSMTXInverse(rot.mtx, rot.mtx);
        PSMTXConcat(rot.mtx, a->mtx, tmp.mtx);
        *a = tmp;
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
        PSMTXConcat(this->mPosMtx.mtx, spA->mtx, parent.mtx);
        *b = parent;
    } else {
        *b = *spA;
    }
    b->mtx[0][3] = a->getTranslation().x;
    b->mtx[1][3] = a->getTranslation().y;
    b->mtx[2][3] = a->getTranslation().z;
}
inline void EffectScene::EffFxUpdateLightColor(ml::CCol4* out, const ml::CVec3* pos) {
    // Final RGBA (0..1) for the node: base colour, tinted by the light under
    // the node, run through the colour animation, with a distance fade on alpha.
    CSchedule* obj = this->mSchedule;
    bool gate = obj->field_0x00.b14;
    if (!gate) {
        out->set(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    ml::CCol4 base = obj->mColor;
    u8* mat = this->mOwner->mColorData;
    if (mat != NULL && EffResParam(mat, -0x1b, 0) != 0) {
        ml::CVec3 tint;
        if (EffFxSampleLightTint(this, pos, &tint)) {
            base.r *= tint.x;
            base.g *= tint.y;
            base.b *= tint.z;
        }
    }
    GXColor col ALIGN(4) = *this->mColor.getTintedColor(&base); // word-aligned: see EffFxSetNodeColor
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

inline void EffectScene::EffFxApplySceneMatrix(IEffectAct* act, const ml::CMat34* mtx, const ml::CVec3* scale, const ml::CCol4* color, bool flag) {
    act->EffectActNw4rSetTreeFlag2(color->a ? 1 : 0);
    act->EffectActNw4rSet48(1.0f - color->a);
    act->EffectActNw4rSetB4(flag);

    ml::CVec3 rot;
    ml::CVec3 trans = mtx->getTranslation();
    act->EffectActNw4rGetLeafActData()->mPos = trans;
    EffFxMtxToRot(mtx, rot);
    act->EffectActNw4rGetLeafActData()->mRot = rot;
    act->EffectActNw4rStoreMgrScale(scale);
    act->EffectActNw4rPushXform();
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
        ml::CMat44 m2 = ml::CMat44::identity;
        if (scene->mQuad.mFlags.mMode & 2) {
            m2.m[0][3] = scene->mQuad.mQuad.z;
            m2.m[1][3] = scene->mQuad.mQuad.w;
        }
        GXLoadTexMtxImm(m2.mtx, GX_TEXMTX1, GX_MTX_2x4);
        texgens++;
    }
    return texgens;
}
void EffectScene::EffFxRenderSceneQuad(CResEntry* res) {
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
    f32 c0 = 1.0f;
    f32 c1 = 1.0f;
    f32 c2 = 1.0f;
    f32 c3 = 1.0f;
    texgens = EffFxLoadSceneTextures(this, res);
    if (texgens == 0) return;

    // How often the textures repeat, 1 by default.
    u8* pb = this->mOwner->mQuadData;
    if (pb) {
        u8* q = this->mOwner->mQuadData;
        convA = q ? q[-4] : 1;
        c0 = (f32)(u32)convA;
        q = this->mOwner->mQuadData;
        convB = q ? q[-3] : 1;
        c1 = (f32)(u32)convB;
        q = this->mOwner->mQuadData;
        convA = q ? q[-2] : 1;
        c2 = (f32)(u32)convA;
        q = this->mOwner->mQuadData;
        convB = q ? q[-1] : 1;
        c3 = (f32)(u32)convB;
    }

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
    u32 zbit = this->mOwner->mObjFlags.mBlob0E;
    u32 zb = (u32)(-(s32)zbit | zbit) >> 31;
    if ((s32)zb != sCachedZMode) {
        if (zb) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
        sCachedZMode = (s32)zb;
    }
    if (sCachedTevMode != 1) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        sCachedTevMode = 1;
    }
    if (*(u32*)&node2->col != sCachedMatColor) {
        const GXColor& color = node2->col;
        GXSetChanMatColor(GX_COLOR0A0, color);
        sCachedMatColor = *(u32*)&node2->col;
    }
    GXLoadPosMtxImm(node2->mtx.mtx, 0);
    switch (texgens) {
    case 1:
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition1x8(0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition1x8(1);
        GXTexCoord2f32(c0, 0.0f);
        GXPosition1x8(2);
        GXTexCoord2f32(c0, c1);
        GXPosition1x8(3);
        GXTexCoord2f32(0.0f, c1);
        break;
    case 2:
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition1x8(0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition1x8(1);
        GXTexCoord2f32(c0, 0.0f);
        GXTexCoord2f32(c2, 0.0f);
        GXPosition1x8(2);
        GXTexCoord2f32(c0, c1);
        GXTexCoord2f32(c2, c3);
        GXPosition1x8(3);
        GXTexCoord2f32(0.0f, c1);
        GXTexCoord2f32(0.0f, c3);
        break;
    }
}

static inline RenderNode* EffFxSnapshotRenderNode(EffectScene* scene) {
    RenderNode* node = SchedNode_FetchRenderNode(scene->mPoolIndex);
    node->mtx = scene->mNodeMtx;
    EffFxSetNodeColor(node, EffFxSceneColor(scene));
    return node;
}
void EffectScene::EffFxRenderChainStrip(CResEntry* res) {

    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = EffFxSnapshotRenderNode(this);
    EffFxApplyNodeSpace(this, node);

    SchedNode_FetchRenderNode(this->mPoolIndex);
    u8 texgens = EffFxLoadSceneTextures(this, res);
    if (texgens == 0) return;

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
    bool zb = this->mOwner->mObjFlags.mBlob0E;
    if (zb != sCachedZMode) {
        if (zb) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
        sCachedZMode = (s32)zb;
    }
    if (sCachedTevMode != 1) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        sCachedTevMode = 1;
    }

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
        if (walk == NULL) return;
        EffFxStripEdgeFrom(&edges[1], walk);
        nodeCol = EffFxSceneColor(walk);
        const GXColor& from = prevCol;
        const GXColor& to = nodeCol;
        switch (texgens) {
        case 1:
            this->EffFxBuildScaleMatrix(texA, i, count, 0);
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
            this->EffFxBuildScaleMatrix(texA, i, count, 0);
            this->EffFxBuildScaleMatrix(texB, i, count, 1);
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
void EffectScene::EffFxRenderType8Trail(CResEntry* res) {

    if (!EffFxSceneCanDraw(this)) return;
    if (this->mTrail == 0) return;

    if (this->mTrail != 0 && this->flags.b6) {
        // Rebuild the trail from four tone bytes hanging before the sample
        // table (each converted to float minus one), evaluated last to first.
        f32 w = (f32)(u8)EffResParam(this->mOwner->mQuadData, -1, 1) - 1.0f;
        f32 z = (f32)(u8)EffResParam(this->mOwner->mQuadData, -2, 1) - 1.0f;
        f32 y = (f32)(u8)EffResParam(this->mOwner->mQuadData, -3, 1) - 1.0f;
        f32 x = (f32)(u8)EffResParam(this->mOwner->mQuadData, -4, 1) - 1.0f;
        ml::CVec4 v(x, y, z, w);
        this->mTrail->releaseLinks();
        this->mTrail->updateGeom(&this->mNodeMtx.mtx,
                         &this->mQuad.mQuad, &v, this->mRandVec.mVec.x);
        this->flags.b6 = 0;
    }

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    u8 texgens = EffFxLoadSceneTextures(this, res);

    // Z-mode cache: sub-object bit 0x100 disables the depth compare.
    u32 zbit = this->mOwner->mObjFlags.mBlob0E;
    u32 zb = (u32)(-(s32)zbit | zbit) >> 31;
    if ((s32)zb != sCachedZMode) {
        if (zb) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
        sCachedZMode = (s32)zb;
    }

    switch ((u8)texgens) {
    case 0:
        if (sCachedTevMode != 0) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
            sCachedTevMode = 0;
        }
        if (sCachedTexGenCount != 0) {
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetVtxDesc(GX_VA_TEX0, GX_NONE);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            sCachedTexGenCount = 0;
        }
        break;
    case 1:
        if (sCachedTevMode != 1) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
            sCachedTevMode = 1;
        }
        if (sCachedTexGenCount != 1) {
            GXSetNumTexGens(1);
            GXSetNumTevStages(1);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            sCachedTexGenCount = 1;
        }
        break;
    case 2:
        if (sCachedTevMode != 1) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
            sCachedTevMode = 1;
        }
        if (sCachedTexGenCount != 2) {
            GXSetNumTexGens(2);
            GXSetNumTevStages(2);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
            sCachedTexGenCount = 2;
        }
        break;
    default:
        break;
    }

    RenderNode* node2 = SchedNode_FetchRenderNode(this->mPoolIndex);
    this->mTrail->drawStrip(texgens, &node2->col.r);
}
void EffectScene::EffFxRenderTypeCWalk(CResEntry* res) {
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
        if (!this->EffFxProjectWorldToScreen(&pos, &size)) return;
    }

    // Spin angle from the scene time, wrapped into [0, 360).
    f32 ang;
    if (this->flags.b7) {
        ang = 3.0f * this->mTime;
    } else {
        ang = -3.0f * this->mTime;
    }
    while (ang < 0.0f) ang += 360.0f;
    while (360.0f <= ang) ang -= 360.0f;

    s32 additive = EffResFlag(this->mOwner->mSlotsData, -2);

    TexMtxSrc src;
    EffFxInitTexMtxSrc(this, &src, res);
    CSchedule* mat = this->mSchedule;
    drawScreenMarker(mat->mScene, &pos, &this->mCurColor, &size,
                     !EffFxSubScreenSpace(this->mOwner), additive, &src, ang,
                     this->mRandVec.mVec.z, this->mPosDir.mPos.z);
}
void EffectScene::EffFxRenderType5Walk(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    s32 additive = EffResFlag(this->mOwner->mSlotsData, -2);
    TexMtxSrc src;
    EffFxInitTexMtxSrc(this, &src, res);
    ml::CVec3 pos = this->mNodeMtx.getTranslation();
    drawGradBands(this->mSchedule->mScene, &pos, &this->mRandVec.mVec,
                  &this->mCurColor, additive, &src);
}
void EffectScene::EffFxRenderType6Walk(CResEntry* res) {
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
        if (!this->EffFxProjectWorldToScreen(&pos, NULL)) return;
    }
    s32 additive = EffResFlag(this->mOwner->mSlotsData, -2);

    TexMtxSrc src;
    EffFxInitTexMtxSrc(this, &src, res);
    blitTexQuad(this->mSchedule->mScene, &pos,
                &this->mCurColor, alpha, alphaMax, additive, &src);
}
void EffectScene::EffFxRenderType4Walk(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

    // Drive the attached randomizer with the normalized scene time while a
    // tone table is bound.
    if (this->mRandomizer != NULL && this->mOwner->mRandVecData != NULL) {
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

    if (this->mOwner->mRandVecData != NULL) {
        RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
        f32 alpha = this->mRandVec.mVec.x;
        s32 mode = (s32)this->mRandVec.mVec.y;
        ml::CVec3 pos = drawn->mtx.getTranslation();
        if (!EffFxSubScreenSpace(this->mOwner)) {
            if (!this->EffFxProjectWorldToScreen(&pos, NULL)) return;
        }
        s32 additive = EffResFlag(this->mOwner->mSlotsData, -2);
        TexMtxSrc src;
        EffFxInitTexMtxSrc(this, &src, res);
        drawMarkerEntry(this->mSchedule->mScene, alpha, &pos,
                        &this->mCurColor, (s16)mode,
                        additive, &src, this->mRandomizer);
    }
}
void EffectScene::EffFxRenderType7Walk(CResEntry* res) {
    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = SchedNode_FetchRenderNode(this->mPoolIndex);
    node->mtx = this->mNodeMtx;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->mCurColor.r), (u8)(255.0f * this->mCurColor.g),
                            (u8)(255.0f * this->mCurColor.b), (u8)(255.0f * this->mCurColor.a)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    // Gradient quad: only while a tone table is bound.
    if (this->mOwner->mRandVecData != NULL) {
        RenderNode* drawn = SchedNode_FetchRenderNode(this->mPoolIndex);
        if (drawn != NULL) {
            s32 mode = (s32)this->mRandVec.mVec.x;
            ml::CVec3 pos = drawn->mtx.getTranslation();
            s32 additive = EffResFlag(this->mOwner->mSlotsData, -2);
            TexMtxSrc src;
            EffFxInitTexMtxSrc(this, &src, res);
            drawGradQuad(this->mSchedule->mScene, &this->mCurColor,
                         mode, additive, &src);
        }
    }
}

// Projects a node's view-space point (and optional extent) to screen pixels
// through its scene's camera; takes the node as the walkers receive it.
s32 EffectScene::EffFxProjectWorldToScreen(ml::CVec3* outA, ml::CVec3* outB) {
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

    if (outB != NULL) {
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

void EffectScene::EffFxBuildScaleMatrix(f32* out, s32 i5, s32 i6, s32 i7) {
    u32 cB, cA;
    f32 A = 1.0f;
    f32 B = 1.0f;
    u8* p = this->mOwner->mQuadData;
    if (p != NULL) {
        if (i7 == 0) {
            cA = (u32)(p ? p[-4] : 1);
            A = (f32)(u32)cA;
            cB = (u32)(p ? p[-3] : 1);
            B = (f32)(u32)cB;
        } else {
            cA = (u32)(p ? p[-2] : 1);
            A = (f32)(u32)cA;
            cB = (u32)(p ? p[-1] : 1);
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
