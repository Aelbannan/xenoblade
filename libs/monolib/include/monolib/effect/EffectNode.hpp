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
#include "monolib/effect/EffectNodeList.hpp"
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

// Where a new node begins: made by CEffectObj::placeNode for EffectNode::place.
struct SrcMtx {
    ml::CVec3 mPos;       // 0x00: where it starts
    ml::CVec3 mTarget;    // 0x0c: where it is to go
    ml::CVec3 mDir;       // 0x18: from the emitter to its target, length 1
    ml::CMat34 mPosMtx;   // 0x24: emitter matrix
    ml::CMat34 mTargetMtx; // 0x54: matrix of the target
};

// Bitfield view of the u16 flag word at offset 0x06. The names are guesses.
struct SceneFlagBits {
    u16 mAlive : 1;        // 0x8000 off: the node is removed
    u16 mHold : 1;         // 0x4000 off: mTimeLeft runs down, then the node ends
    u16 mIsSecond : 1;     // 0x2000 EffSrc3::mIsSecond
    u16 mCutShort : 1;     // 0x1000 a channel of the schedule has set mTimeLeft to ToneTable::mCutFrames
    u16 mPlaced : 1;       // 0x0800 place() was called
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
struct EffectNode {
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
    f32 mTime;          // 0x10: frames since the start, from 1
    f32 mTimeScale;     // 0x14: random, see ToneTable::mSpeedRange
    f32 mTimeStep;      // 0x18: frames of this update
    f32 mTimeLeft;      // 0x1c: frames until the end; runs only while mHold is off
    f32 mSpawnTimers[32];    // 0x20: spawn countdown per child effect (CEffectObj::mTimerSlot)
    ml::CVec3 mStartPos;    // 0xa0: in the space of mPosMtx, like mPos and mDir
    ml::CVec3 mPos;         // 0xac
    ml::CVec3 mOffset;      // 0xb8: drift and pull so far, in the world
    ml::CVec3 mTargetPos;   // 0xc4: in the space of mTargetMtx
    ml::CVec3 mDir;         // 0xd0: direction of the start
    CLytBind mBind;         // 0xdc: what the points of the path or of the pull hang on
    ml::CVec3 mCenter;      // 0x124: point of the path, on the line from start to target
    ml::CMat34 mPosMtx;     // 0x130: the emitter
    ml::CMat34 mTargetMtx;  // 0x160: the target of the emitter
    ml::CVec3 mMoveDir;      // 0x190: direction of the last movement
    ml::CMat34 mNodeMtx;  // 0x19c..0x1cc node matrix
    ml::CCol4 mCurColor;     // 0x1cc..0x1dc evaluated color
    ml::CMat34 mBindMtx;  // 0x1dc..0x20c rotation and position without the size, for what hangs on the node (CLytBind type 6)
    // Curves that stepAnims runs; see CSchedAnimItem.hpp.
    CSchedAnimSpline mSpline;   // 0x20c: the path, or the point that pulls
    CSchedAnimScalar mSpeed;   // 0x238: per frame, along mDir
    CSchedAnimSlots mSlots;     // 0x24c: the two textures
    CSchedAnimQuad mTexScroll;       // 0x25c: texture scroll, xy = texgen 0, zw = texgen 1
    CSchedAnimRandVec mSize; // 0x278: size of a quad or model. Trails, lights, markers and the kinds that draw
                                // the view read other settings from its x, y and z
    CSchedAnimPosDir mRotation;   // 0x2a8
    CSchedAnimColor mColor;     // 0x2e8
    CSchedAnimScale mLocalOffset; // 0x310: before the rotation
    CETrail* mTrail;            // trail (type 8)
    IEffectAct* mAct;        // effect act of the model drawn at the node (type bit 10)
    CETrailLight* mLight;       // attached light (type 0xd)
    CERandomizerSimple* mRandomizer; // randomizer (type 4)
    // Per frame: the curves, the movement, then the time.
    void stepAnims(f32 delta);
    void move();
    void stepTime();
    void place(const SrcMtx* src);
    void applyToModel(IEffectAct* act, const ml::CMat34* mtx, const ml::CVec3* scale, const ml::CCol4* color, bool monochrome);

    // Parts of move().
    void stepPos();
    void addDrift(); // name-guess
    void addPull(const ml::CVec3& pos);
    // `from` and `to`: the last and the new position. A node that gets there may end.
    void testTargetReached(const ml::CVec3& from, const ml::CVec3& to);
    void testPullPointReached(const ml::CVec3& from, const ml::CVec3& to);
    // Is `p` on the segment a..b, measured along its longest axis?
    s32 isPointPassed(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& p);
    void endWhenTimeIsUp(); // name-guess
    void updateMoveDir(const ml::CVec3* from, const ml::CVec3* to);
    void updateMatrices(ml::CVec3* pos, ml::CVec3* dir);
    void driveLight(ml::CVec3* p);
    void markTrailDirty(); // name-guess
    void getWorldPos(ml::CVec3* out);
    void calcRotation(ml::CMat34* a, u32 style, ml::CVec3* dir);
    void calcSize(ml::CVec3* out, u32 style);
    // `nodeMtx`: with the size, to draw with. `bindMtx`: without it.
    void calcMatrices(ml::CMat34* nodeMtx, ml::CMat34* bindMtx, s32 style, ml::CVec3* pos, ml::CMat34* rot, ml::CVec3* size);
    void calcColor(ml::CCol4* out, const ml::CVec3* pos);
    // Texture coordinates of the six vertices of one segment of the strip, three floats for each.
    void calcStripTexCoords(f32* out, s32 segment, s32 count, s32 texture);

    // Render-dispatch targets (called from renderDispatch, EffectNodeList).
    void renderSceneQuad(CResEntry* res);
    void renderChainStrip(CResEntry* res);
    // Draw one node of the type (CEffectObj::Type). name-guess
    void renderTrail(CResEntry* res);
    void renderViewWarp(CResEntry* res);
    void renderViewBlur(CResEntry* res);
    void renderViewZoom(CResEntry* res);
    void renderViewStreaks(CResEntry* res);
    void renderScreenTint(CResEntry* res);
    s32 projectToScreen(ml::CVec3* pos, ml::CVec3* size);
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
