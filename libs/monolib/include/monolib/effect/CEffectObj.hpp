#pragma once

#include <types.h>
#include "monolib/core/CLytBind.hpp"
#include "monolib/core/CSchedAnimItem.hpp"
#include "monolib/effect/EffectNodeList.hpp"
#include "monolib/effect/EffResType.hpp"

struct CSchedule;
struct CItemEntry;
struct ScheduleEntry;

// Effect-object state word at +0x1c (PPC bitfields allocate from the MSB).
struct EffObjFlags {
    u16 mAlive:1;     // 0x8000
    u16 mSpawning:1;  // 0x4000 more nodes may come
    u16 mHasChildren:1; // 0x2000 other effects spawn from its nodes
    u16 mIsChild:1;   // 0x1000 spawns from the nodes of mParentHandle
    u16 mScreenSpace:1; // 0x0800 CSchedEmitterParams::mBindType is 0x10 to 0x14
    u16 mIsModel:1;   // 0x0400 the nodes are models, NODE_MODEL_*
    u16 mFollow:2;    // 0x0300 nodes move along with the emitter: 1 its position, 2 its axes; those of the
                      // path types: 1 with the emitter, 2 with its target
    u16 mOnTop:1;     // 0x0080
    u16 mNoFog:1;     // 0x0040
    u16 mDrawsView:1;   // 0x0020 TYPE_VIEW_*, TYPE_SCREEN_TINT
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

// Drift given by CEffectObj::mDriftData. (name-guess)
struct EffDriftTable {
    s16 mDirX;
    s16 mDirY;
    s16 mDirZ;
    u8 mIsConstant; // 0: grows with the time
    u8 pad_0x07;
    f32 mSpeed;     // per second
};

// How long the nodes last (CEffectObj::mLifeData). (name-guess)
struct EffLifeTable {
    EffResU16 mLifeFrames;   // 0x00: 0 = no end
    u8 mCutChannels;    // 0x02: bit n-1: a node has mCutFrames left once CSchedule::mChannel is n
    u8 pad_0x03;
    EffResU16 mCutFrames; // 0x04
    u8 pad_0x06[0x08 - 0x06];
    f32 mSpeedRange;  // 0x08: random part of the speed of the time, half of it up and half down
};

// Effect object: emits nodes (EffectNode) and draws them. Kept in a pool, see
// SchedFx_FetchByHandle.
struct CEffectObj {
    // name-guess: values of mType, what the object emits. The nodes of TYPE_NODES_UPRIGHT always stand, those of
    // TYPE_NODES_ABOVE start above the emitter only. The TYPE_VIEW_ kinds draw the picture of the view again: stretched
    // outwards by random amounts, blurred, enlarged, shifted within a small octagon. The nodes of the TYPE_PATH_ kinds follow a path
    // from the emitter to its target, which runs through its points as a curve, in straight lines or in jumps
    // (CSchedAnimPath::evalPath). What 2 and 3 are is not known.
    enum Type {
        TYPE_NODES = 0,
        TYPE_NODES_UPRIGHT = 1,
        TYPE_VIEW_STREAKS = 4,
        TYPE_VIEW_BLUR = 5,
        TYPE_VIEW_ZOOM = 6,
        TYPE_SCREEN_TINT = 7,
        TYPE_TRAIL = 8,
        TYPE_PATH_CURVE = 9,
        TYPE_PATH_LINES = 10,
        TYPE_PATH_STEPS = 11,
        TYPE_VIEW_WARP = 12,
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
    f32 mFrameDelta;         // 0x14: frames of this update
    f32 mSpawnTimer;         // 0x18: spawn countdown
    union {
        u16 flags1;          // 0x1c
        EffObjFlags mObjFlags;
    };
    s16 mPoolIndex;          // 0x1e: index in the pool (negative = free)
    s16 mParentHandle;            // 0x20: effect object whose nodes spawn this one's (-1 = none)
    u8 mTimerSlot;           // 0x22: index in EffectNode::mSpawnTimers of the parent's nodes
    s8 mPriority;            // 0x23: signed draw priority
    EffectNodeList mNodeHead;    // 0x24: the nodes
    u32 mTexWrap0;           // 0x40: texmap 0 wrap mode
    u32 mTexWrap1;           // 0x44: texmap 1 wrap mode
    s32 mRotOrder;           // 0x48: euler rotation order
    CLytBind mSourceBind;         // 0x4c: what the emitter hangs on
    CLytBind mTargetBind;         // 0x94: what its target hangs on
    EffFadeTable* mFadeTable; // 0xdc
    EffRangeTable* mRangeTable; // 0xe0
    // The mXxxData point at the first entry of a blob, just past its parameter block ([-1]).
    CSchedEmitterParams* mSourceData;     // 0xe4
    u8* mTrailEndData;           // 0xe8: what the other end of a trail hangs on, see CETrail
    CSchedEmitterParams* mTargetData;     // 0xec
    CSchedSpawnParams* mSpawnData;       // 0xf0
    EffLifeTable* mLifeData;   // 0xf4
    CSchedPathParams* mPathData;     // 0xf8: the rest are those of the nodes
    CSchedSpeedParams* mSpeedData;     // 0xfc
    EffDriftTable* mDriftData;   // 0x100
    CSchedSlotsParams* mSlotsData;       // 0x104
    CSchedTexScrollParams* mTexScrollData;         // 0x108
    CSchedRotationParams* mRotationData;     // 0x10c
    CSchedSizeParams* mSizeData;   // 0x110
    CSchedColorParams* mColorData;       // 0x114
    CSchedOffsetParams* mLocalOffsetData;       // 0x118
    CSchedAnimSource mSource; // 0x11c: the emitter
    CSchedAnimTarget mTarget; // 0x14c: the point its nodes head for
    CSchedAnimSpawn mSpawn;  // 0x17c: nodes per spawn and frames between spawns
    // Nodes that share one curve take it from these (CSchedSizeParams::isShared and the like).
    CSchedAnimSize mSize;    // 0x194
    CSchedAnimRotation mRotation;   // 0x1c4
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

    CSchedEmitterParams* getSourceData() const { return mSourceData; }
    u8* getTrailEndData() const { return mTrailEndData; }
    bool isAlive() const { return mObjFlags.mAlive; }
    bool isOnTop() const { return mObjFlags.mOnTop; }
    bool isScreenSpace() const { return mObjFlags.mScreenSpace; }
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

    // Out-of-line accessors (EffectNode).
    s32 getType() const;
    s32 getNodeStyle() const;

    s32 init(ScheduleEntry* entries, const CItemEntry* data, CSchedule* sched, s32 parent, u8 timerSlot);
    void renderInScene();
    void renderOnTop();
    s32 refreshBinds(u32 force, EffectNode* node);
    // Lifecycle / render passes (CEffectObj).
    void clear();
    void release();
    void stepNodeAnims();
    void renderBase();
    void renderViewEffects();
    s32 getPriority();
    void update(f32 delta);
    void updateFrame();
    void stepNodeTimes();
    void pickEmitVec(ml::CVec3* out, s32 mode, s32 fill, const ml::CVec3* in, const ml::CVec3* refPos);
    void placeNode(EffectNode* node, const ml::CMat34& posScaled,
                           const ml::CMat34& targetScaled, const ml::CMat34& posMtx, const ml::CMat34& targetMtx);
};                           // size 0x22C
