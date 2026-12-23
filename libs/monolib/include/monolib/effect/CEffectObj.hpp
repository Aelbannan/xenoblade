#pragma once

#include <types.h>
#include "monolib/core/CLytBind.hpp"
#include "monolib/core/CSchedAnimItem.hpp"
#include "monolib/effect/EffectNode.hpp"

struct CSchedule;
struct EffInitBlob;

// Effect-object state word at +0x1c (PPC bitfields allocate from the MSB).
struct EffObjFlags {
    u16 mAlive:1;     // 0x8000
    u16 mActive:1;    // 0x4000
    u16 mBit13:1;     // 0x2000
    u16 mSigned:1;    // 0x1000 arg7 >= 0
    u16 mEmitType:1;  // 0x0800 emitter type 0x10..0x14 (direct-priority path)
    u16 mBit10:1;     // 0x0400
    u16 mSelect:2;    // 0x0300 blob +0x08
    u16 mBlob0E:1;    // 0x0080 blob +0x0e
    u16 mBlob0F:1;    // 0x0040 blob +0x0f
    u16 mTypeSet:1;   // 0x0020 type 4..7 / 0xc
    u16 mLow:5;
};

// Halfword of the effect resource tables. The alignment is inferred: exactly the
// functions that read these tables are compiled without the IR optimizer in retail
// (EffObj_Update, Obj_Construct, EffFxUpdateNodeToneLight, EffFxInitSceneFromSrc,
// EffFxUpdateSceneAim), which an aligned type in the expression causes.
typedef u16 EffResU16 ALIGN(2);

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

// Effect object (pool at lbl_eu_80661728, stride 0x22C), looked up via
// SchedFx_FetchByHandle(handle). Built by Obj_Construct from an effect entry
// blob: the u16 offsets of the blob resolve into the entry pointers at 0xdc,
// each of which drives one of the embedded anim records from 0x11c on.
struct CEffectObj {
    s32 mType;               // 0x00: effect type
    s32 mBlendMode;          // 0x04: blend mode (6..10 = additive, mBit10)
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
    s16 mPoolSlot;           // 0x1e: pool index of the claimed effect slot (negative = free)
    s16 mField20;            // 0x20: parent slot handle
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
    u8* mAnimAData;          // 0xe4: entry blob of mAnimA
    u8* mAnimAExt;           // 0xe8: blob referenced from the mAnimA header
    u8* mAnimBData;          // 0xec: entry blob of mAnimB
    u8* mSpawnData;          // 0xf0: entry blob of mSpawn
    ToneTable* mToneTable;   // 0xf4
    u8* mSplineData;         // 0xf8: node CSchedAnimSpline blob
    u8* mScalarData;         // 0xfc: node CSchedAnimScalar blob
    u8* mSampleData;         // 0x100
    u8* mSlotsData;          // 0x104: node CSchedAnimSlots blob
    u8* mQuadData;           // 0x108: node CSchedAnimQuad blob
    u8* mPosDirData;         // 0x10c: entry blob of mPosDir
    u8* mRandVecData;        // 0x110: entry blob of mRandVec
    u8* mColorData;          // 0x114: entry blob of mColor
    u8* mScaleData;          // 0x118: node CSchedAnimScale blob
    CSchedAnimVec3x3 mAnimA; // 0x11c: translation / emit extent / rotation
    CSchedAnimVec3x3 mAnimB; // 0x14c: second emitter vectors
    CSchedAnimFrame2 mSpawn; // 0x17c: spawn counts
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

    u8* GetAnimAData() const { return mAnimAData; }
    u8* GetAnimAExt() const { return mAnimAExt; }
    bool isAlive() const { return mObjFlags.mAlive; }
    bool isEmitType() const { return mObjFlags.mEmitType; }
    bool isBlob0F() const { return mObjFlags.mBlob0F; }
    f32 getDistanceFactor(const ml::CVec3& pos);
    f32 getSpawnFactor();
    void spawnNodes(s16 parentNode);
    void buildEmitMtx(ml::CMat34& mtx, ml::CMat34& scaled, const ml::CMat34& link, const ml::CVec3& rot,
                      const ml::CVec3& pos);
    void updateNodes();
    bool updateEmitMtx(s32 parentNode, ml::CMat34& pos, ml::CMat34& posScaled, ml::CMat34& target,
                       ml::CMat34& targetScaled);

    // Out-of-line accessors (code_804CC2B8).
    s32 GetType() const;
    s32 GetBlendMode() const;

    s32 Obj_Construct(u8* base, const EffInitBlob* data, CSchedule* sched, s32 parent, u8 timerSlot);
    void EffRender_PassNoHide();
    void EffRender_PassHideSet();
    s32 EffSys_RebindSceneLinks(u32 force, EffectScene* node);
    // Lifecycle / render passes (code_804C8718).
    void EffSys_InitRoot();
    void EffRoot_InitDefaults();
    void EffSys_AdvanceChain();
    void EffRender_PassBase();
    void EffRender_PassFlag5();
    s32 EffObj_GetPriority();
    void EffObj_Update(f32 delta);
    void EffFrame_Update();
    void EffObj_StepNode();
    void PickEmitVec(ml::CVec3* out, s32 mode, s32 emitScale, const ml::CVec3* in, const ml::CVec3* refPos);
};                           // size 0x22C
