#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/core/CSchedAnimItem.hpp"
#include "monolib/core/CLytBind.hpp"
#include "monolib/core/CEffectPool.hpp"
#include <nw4r/math/math_types.h>
#include "monolib/effect/EffectNode.hpp"
#include "monolib/effect/CERot.hpp"
#include "monolib/effect/CETrail.hpp"

struct CEffectObj;
struct CSchedule;
struct CResEntry;
class IEffectAct;
class CETrail;
struct CETrailLight;
class CERandomizerSimple;
struct EffSrc3;

// Emission packet: built by emitUpdate, applied to a node by
// EffectScene::setupSceneXforms.
struct SrcMtx {
    ml::CVec3 mPos;       // 0x00: emit position
    ml::CVec3 mTarget;    // 0x0c: aim position
    ml::CVec3 mDir;       // 0x18: emit direction
    ml::CMat34 mPosMtx;   // 0x24: emitter matrix
    ml::CMat34 mTargetMtx; // 0x54: aim matrix
};

// Bitfield view of the u16 flag word at offset 0x06. The names are guesses.
struct SceneFlagBits {
    u16 mAlive : 1;        // 0x8000 off: the node is removed
    u16 mHold : 1;         // 0x4000 off: mFadeTime runs down, then the node dies
    u16 mIsSecond : 1;     // 0x2000 EffSrc3::mIsSecond
    u16 mReseeded : 1;     // 0x1000 the channel of the schedule has ended mHold once
    u16 mPlaced : 1;       // 0x0800 setupSceneXforms was called
    u16 mVisible : 1;      // 0x0400 the alpha of mCurColor is not 0
    u16 mReachedNow : 1;   // 0x0200 has reached the target in this frame (starts child effects)
    u16 mReached : 1;      // 0x0100 has reached the target
    u16 mSpinPositive : 1; // 0x0080 random: direction of the turn
    u16 mTrailDirty : 1;   // 0x0040 the trail gets the position when it is drawn
    u16 : 4;       // bits 5..2
    u16 b1 : 1;    // 0x0002
    u16 : 1;       // bit 0

    bool isAlive() const { return mAlive; }
    bool isReachedNow() const { return mReachedNow; }
};


// Node of an effect: one particle, model, trail or light. Kept in a pool, see
// SchedNode_FetchByIndex. The names of the fields are guesses from their use.
struct EffectScene {
    // Bits of mStateFlags that are set without SceneFlagBits.
    enum StateFlag {
        STATE_TRAIL_DIRTY = 0x40,
        STATE_REACHED = 0x100,
        STATE_REACHED_NOW = 0x200,
        STATE_PLACED = 0x800
    };

    s16 mPoolIndex;          // 0x00: index in the pool (-1 = free)
    s16 mNextIndex;
    union {
        struct {
            s16 mParentIndex;
            union {
                u16 mStateFlags;      // flags bitfield
                SceneFlagBits flags;
            };
        };
        struct {
            u32 : 16;
            u32 : 1;
            u32 b17 : 1;         // 0x06 bit 1, in a 0x04-based u32 container
            u32 : 14;
        };
    };
    CSchedule* mSchedule;    // 0x08: owning schedule
    CEffectObj* mOwner; // effect object the node was spawned from
    f32 mTime;          // 0x10 scene time
    f32 mTimeScale;          // 0x14 time scale (randomized by the tone table)
    f32 mTimeStep;
    f32 mFadeTime;          // 0x1c fade countdown
    f32 mSpawnTimers[32];    // 0x20: spawn countdown per child effect (CEffectObj::mTimerSlot)
    ml::CVec3 mStartPos;    // 0xa0,0xa4,0xa8
    ml::CVec3 mPos;    // 0xac,0xb0,0xb4
    ml::CVec3 mOffset;    // 0xb8,0xbc,0xc0 (CVec3: PS-vector accumulate target)
    ml::CVec3 mTargetPos;    // 0xc4,0xc8,0xcc
    ml::CVec3 mDir;    // 0xd0,0xd4,0xd8
    CLytBind mBind;          // 0xdc: spline-path bind (mMtx = bind transform)
    ml::CVec3 mCenter;   // 0x124,0x128,0x12c
    ml::CMat34 mPosMtx;  // 0x130..0x160 local matrix
    ml::CMat34 mTargetMtx;  // 0x160..0x190 target matrix
    ml::CVec3 mMoveDir;      // 0x190: direction of the last movement
    ml::CMat34 mNodeMtx;  // 0x19c..0x1cc node matrix
    ml::CCol4 mCurColor;     // 0x1cc..0x1dc evaluated color
    ml::CMat34 mBindMtx;  // 0x1dc..0x20c explicit bind matrix (CLytBind type 6)
    // Anim records driven by the node tick (accumNodeWeight); see
    // CSchedAnimItem.hpp for the record layouts.
    CSchedAnimSpline mSpline;   // 0x20c: emitter path (mSplineData)
    CSchedAnimScalar mScalar;   // 0x238: scalar channel (mScalarData)
    CSchedAnimSlots mSlots;     // 0x24c: texture slots A/B (mSlotsData)
    CSchedAnimQuad mQuad;       // 0x25c: texture scroll, xy = texgen 0, zw = texgen 1
    CSchedAnimRandVec mRandVec; // 0x278: copied from the effect object when its blob is static
    CSchedAnimPosDir mPosDir;   // 0x2a8: mPos = rotation (radians) for setupAxisRotation
    CSchedAnimColor mColor;     // 0x2e8
    CSchedAnimScale mScale;     // 0x310
    CETrail* mTrail;            // trail (type 8)
    IEffectAct* mAct;        // effect act of the model drawn at the node (type bit 10)
    CETrailLight* mLight;       // attached light (type 0xd)
    CERandomizerSimple* mRandomizer; // randomizer (type 4)
    void sceneTickDispatch();
    void accumNodeWeight();
    void updateNodeToneLight(f32 f);
    void setupSceneXforms(const SrcMtx* src);
    void applySceneMatrix(IEffectAct* act, const ml::CMat34* mtx, const ml::CVec3* scale, const ml::CCol4* color, bool flag);

    // Per-frame scene helpers (EffectScene).
    void updateSceneAim();
    void accumToneVec();
    void accumSubObjDir(const ml::CVec3& prev);
    void testSegmentRegionA(const ml::CVec3& from, const ml::CVec3& to);
    void testSegmentRegionB(const ml::CVec3& from, const ml::CVec3& to);
    // Is `p` on the segment a..b, measured along its longest axis?
    s32 segmentRegionTest(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& p);
    void endWhenFaded(); // name-guess
    void normalizeDirDelta(const ml::CVec3* a, const ml::CVec3* b);
    void setupSceneMatrices(ml::CVec3* pos, ml::CVec3* dir);
    void driveAttachedLight(ml::CVec3* p);
    void markTrailDirty(); // name-guess
    void transformStoredDir(ml::CVec3* out);
    void setupAxisRotation(ml::CMat34* a, u32 type, ml::CVec3* dir);
    void computeInheritDir(ml::CVec3* out, u32 type);
    void setupMatrixPair(ml::CMat34* a, ml::CMat34* b, s32 type, ml::CVec3* pos, ml::CMat34* rot, ml::CVec3* scale);
    void updateLightColor(ml::CCol4* out, const ml::CVec3* pos);
    void buildScaleMatrix(f32* out, s32 i5, s32 i6, s32 i7);

    // Render-dispatch targets (called from renderDispatch, EffectNode).
    void renderSceneQuad(CResEntry* res);
    void renderChainStrip(CResEntry* res);
    // Per-render-type node draws (EffectScene), called per chain element.
    void renderType8Trail(CResEntry* res);
    void renderTypeCWalk(CResEntry* res);
    void renderType5Walk(CResEntry* res);
    void renderType6Walk(CResEntry* res);
    void renderType4Walk(CResEntry* res);
    void renderType7Walk(CResEntry* res);
    s32 projectWorldToScreen(ml::CVec3* outA, ml::CVec3* outB);
    void clear();
    // Deletes what the node owns and frees its place in the pool.
    void release();
    void init(const EffSrc3* src);
};

void EffFxEmptyStub();

extern const s8 sEffectPosPalette0[];
extern const s8 sEffectPosPalette1[];
extern s32 sCachedZMode;
extern s32 sCachedTevMode;
extern s32 sCachedMatColor;
extern s32 sCachedTexGenCount;
