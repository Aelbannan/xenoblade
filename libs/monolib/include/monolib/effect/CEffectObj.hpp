#pragma once

#include <types.h>
#include "monolib/core/CLytBind.hpp"
#include "monolib/core/CSchedAnimItem.hpp"
#include "monolib/effect/EffectNode.hpp"
#include "monolib/effect/EffResType.hpp"

struct CSchedule;
struct CItemEntry;
struct ScheduleEntry;

// Effect-object state word at +0x1c (PPC bitfields allocate from the MSB).
struct EffObjFlags {
    u16 mAlive:1;     // 0x8000
    u16 mActive:1;    // 0x4000
    u16 mBit13:1;     // 0x2000
    u16 mSigned:1;    // 0x1000 arg7 >= 0
    u16 mEmitType:1;  // 0x0800 emitter type 0x10..0x14 (direct-priority path)
    u16 mIsModel:1;   // 0x0400 the nodes are models, NODE_MODEL_*
    u16 mSelect:2;    // 0x0300 blob +0x08
    u16 mOnTop:1;    // 0x0080 blob +0x0e
    u16 mNoFog:1;     // 0x0040 blob +0x0f
    u16 mDrawsView:1;   // 0x0020 TYPE_VIEW_*, TYPE_SCREEN_TINT, TYPE_MARKER
    u16 mLow:5;
};

// Alpha fade distances (CEffectObj::mFadeTable): alpha rises over the near band
// and falls over the far band.
struct EffFadeTable {
    EffResU16 mNearEnd;   // 0x00
    EffResU16 mNearStart; // 0x02
    EffResU16 mFarStart;  // 0x04
    EffResU16 mFarEnd;    // 0x06
};

// Spawn-count falloff by camera distance (CEffectObj::mRangeTable).
struct EffRangeTable {
    EffResU16 mPercent; // 0x00: count left at mFar, in percent
    EffResU16 mNear;    // 0x02
    EffResU16 mFar;     // 0x04
};

// Drift given by CEffectObj::mSampleData. (name-guess)
struct ToneNode {
    s16 mDirX;
    s16 mDirY;
    s16 mDirZ;
    u8 mIsConstant; // 0: grows with the time
    u8 pad_0x07;
    f32 mSpeed;     // per second
};

// Tone/fade table bound at CEffectObj::mToneTable: a frame count, the reseed
// gate byte, the reseed frame count and a random scale spread.
struct ToneTable {
    EffResU16 mFadeFrames;   // 0x00: fade frame count
    u8 mReseedMask;    // 0x02: reseed gate bits (bit n-1 selects material shift n)
    u8 pad_0x03;
    EffResU16 mReseedFrames; // 0x04: reseed frame count
    u8 pad_0x06[0x08 - 0x06];
    f32 mScaleSpread;  // 0x08: random scale spread
};

// Effect object: emits nodes (EffectScene) and draws them. Kept in a pool, see
// SchedFx_FetchByHandle.
struct CEffectObj {
    // name-guess: values of mType, what the object emits. The nodes of TYPE_NODES_UPRIGHT always stand, those of
    // TYPE_NODES_ABOVE start above the emitter only. The TYPE_VIEW_ kinds draw the picture of the view again: as copies
    // along a path, as tinted bands, as fans around a point. The nodes of the TYPE_PATH_ kinds follow a path
    // from the emitter to its target, which runs through its points as a curve, in straight lines or in jumps
    // (CSchedAnimSpline::evalSpline). What 2 and 3 are is not known.
    enum Type {
        TYPE_NODES = 0,
        TYPE_NODES_UPRIGHT = 1,
        TYPE_VIEW_COPIES = 4,
        TYPE_VIEW_BANDS = 5,
        TYPE_VIEW_FAN = 6,
        TYPE_SCREEN_TINT = 7,
        TYPE_TRAIL = 8,
        TYPE_PATH_CURVE = 9,
        TYPE_PATH_LINES = 10,
        TYPE_PATH_STEPS = 11,
        TYPE_MARKER = 12,
        TYPE_LIGHT = 13,
        TYPE_NODES_ABOVE = 14
    };

    // name-guess: how a node is shown. Quads and models face the view, turn about y to the camera,
    // stand or lie by their own angles, or lie along their direction; the strip joins all nodes.
    enum NodeStyle {
        NODE_QUAD_VIEW,
        NODE_QUAD_YAW,
        NODE_QUAD_UPRIGHT,
        NODE_QUAD_LYING,
        NODE_QUAD_DIRECTION,
        NODE_STRIP,
        NODE_MODEL_VIEW,
        NODE_MODEL_YAW,
        NODE_MODEL_UPRIGHT,
        NODE_MODEL_LYING,
        NODE_MODEL_DIRECTION
    };

    s32 mType;               // 0x00: Type
    s32 mNodeStyle;          // 0x04: NodeStyle
    CSchedule* mSchedule;    // 0x08: owning schedule
    f32 mTime;               // 0x0c: elapsed frames
    s16 mStartFrame;         // 0x10: first spawn frame (<= 0: immediate)
    s16 mEndFrame;           // 0x12: last spawn frame (<= 0: unlimited)
    f32 mFrameDelta;         // 0x14: frame fraction passed to the node-chain step
    f32 mSpawnTimer;         // 0x18: spawn countdown
    union {
        u16 flags1;          // 0x1c
        EffObjFlags mObjFlags;
    };
    s16 mPoolIndex;          // 0x1e: index in the pool (negative = free)
    s16 mParentHandle;            // 0x20: parent slot handle
    u8 mTimerSlot;           // 0x22: per-node spawn-timer slot (f32 index into the node)
    s8 mPriority;            // 0x23: signed draw priority
    EffectNode mNodeHead;    // 0x24: embedded node-chain head; field_0x0a is at 0x2E
    u32 mTexWrap0;           // 0x40: texmap 0 wrap mode
    u32 mTexWrap1;           // 0x44: texmap 1 wrap mode
    s32 mRotOrder;           // 0x48: euler rotation order
    CLytBind mLink0;         // 0x4c: scene bind for anim A
    CLytBind mLink1;         // 0x94: scene bind for anim B
    EffFadeTable* mFadeTable; // 0xdc
    EffRangeTable* mRangeTable; // 0xe0
    // The mXxxData point at the first entry of a blob, just past its parameter block ([-1]).
    CSchedEmitterParams* mAnimAData;     // 0xe4: entry blob of mAnimA
    u8* mAnimAExt;           // 0xe8: blob referenced from the mAnimA header
    CSchedEmitterParams* mAnimBData;     // 0xec: entry blob of mAnimB
    CSchedSpawnParams* mSpawnData;       // 0xf0: entry blob of mSpawn
    ToneTable* mToneTable;   // 0xf4
    CSchedSplineParams* mSplineData;     // 0xf8: node CSchedAnimSpline blob
    CSchedScalarParams* mScalarData;     // 0xfc: node CSchedAnimScalar blob
    ToneNode* mSampleData;   // 0x100
    CSchedSlotsParams* mSlotsData;       // 0x104: node CSchedAnimSlots blob
    CSchedQuadParams* mQuadData;         // 0x108: node CSchedAnimQuad blob
    CSchedPosDirParams* mPosDirData;     // 0x10c: entry blob of mPosDir
    CSchedRandVecParams* mRandVecData;   // 0x110: entry blob of mRandVec
    CSchedColorParams* mColorData;       // 0x114: entry blob of mColor
    CSchedScaleParams* mScaleData;       // 0x118: node CSchedAnimScale blob
    CSchedAnimSource mAnimA; // 0x11c: the emitter
    CSchedAnimTarget mAnimB; // 0x14c: the point its nodes head for
    CSchedAnimSpawn mSpawn;  // 0x17c: nodes per spawn and frames between spawns
    CSchedAnimRandVec mRandVec; // 0x194
    CSchedAnimPosDir mPosDir;   // 0x1c4
    CSchedAnimColor mColor;     // 0x204

    // Has the spawn window opened / not yet closed at `time`?
    static bool isStarted(s16 startFrame, f32 time) {
        if (startFrame > 0 && time < startFrame) return false;
        return true;
    }
    static bool isNotEnded(s16 endFrame, f32 time) {
        if (endFrame > 0 && endFrame <= time) return false;
        return true;
    }
    // Counts a spawn timer down; true once it has run out.
    bool stepSpawnTimer(f32& timer) const {
        if (0.0f < timer) {
            timer -= mFrameDelta;
            if (0.0f < timer) return false;
        }
        return true;
    }

    CSchedEmitterParams* getAnimAData() const { return mAnimAData; }
    u8* getAnimAExt() const { return mAnimAExt; }
    bool isAlive() const { return mObjFlags.mAlive; }
    bool isOnTop() const { return mObjFlags.mOnTop; }
    bool isEmitType() const { return mObjFlags.mEmitType; }
    bool hasNoFog() const { return mObjFlags.mNoFog; }
    // CSchedColorParams::mBlendMode of the nodes.
    int getColorBlendMode() const {
        return mColorData != nullptr ? mColorData[-1].mBlendMode : 0;
    }
    f32 getDistanceFactor(const ml::CVec3& pos);
    f32 getSpawnFactor();
    void spawnNodes(s16 parentNode);
    void buildEmitMtx(ml::CMat34& mtx, ml::CMat34& scaled, const ml::CMat34& link, const ml::CVec3& rot,
                      const ml::CVec3& pos);
    void updateNodes();
    bool updateEmitMtx(s32 parentNode, ml::CMat34& pos, ml::CMat34& posScaled, ml::CMat34& target,
                       ml::CMat34& targetScaled);

    // Out-of-line accessors (EffectScene).
    s32 getType() const;
    s32 getNodeStyle() const;

    s32 init(ScheduleEntry* entries, const CItemEntry* data, CSchedule* sched, s32 parent, u8 timerSlot);
    void renderInScene();
    void renderOnTop();
    s32 rebindSceneLinks(u32 force, EffectScene* node);
    // Lifecycle / render passes (CEffectObj).
    void clear();
    void release();
    void advanceChain();
    void renderBase();
    void renderViewEffects();
    s32 getPriority();
    void update(f32 delta);
    void updateFrame();
    void stepNode();
    void pickEmitVec(ml::CVec3* out, s32 mode, s32 fill, const ml::CVec3* in, const ml::CVec3* refPos);
    void emitUpdate(EffectScene* node, const ml::CMat34& posScaled,
                           const ml::CMat34& targetScaled, const ml::CMat34& posMtx, const ml::CMat34& targetMtx);
};                           // size 0x22C
