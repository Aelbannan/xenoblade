#pragma once

#include <types.h>
#include <revolution/gx/GXTypes.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"

#include "monolib/math/CCol4.hpp"

// Result of CSchedAnimItem::SplitHue: hue sector fraction, delta/max and the
// max channel of a scaled RGB triple.
struct HueSplitOut {
    f32 mHue;   // 0x00
    f32 mDelta; // 0x04
    f32 mMax;   // 0x08
};

// Parameter block stored immediately before an entry blob. The blob pointer
// the anim items take points just past it, at the first entry element; each
// kind has its own block layout (below), read through SchedEntryParamsOf.
template <typename T>
inline const T* SchedEntryParamsOf(const u8* blob) {
    return (const T*)blob - 1;
}

// Every reader goes through a null-checking getter: retail repeats the test
// inside blocks that already know the blob exists. A missing block reads as
// "no deviation"; -1 marks a channel that follows the first one.

// CSchedAnimFrame2: random ranges of the two frame channels.
struct CSchedFrame2Params {
    f32 mRangeA; // blob - 0x08: channel A (mRate14 / mSlot0E)
    f32 mRangeB; // blob - 0x04: channel B (mRate10 / mSlot0C)

    static f32 getRangeA(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedFrame2Params>(blob)->mRangeA : 0.0f;
    }
    static f32 getRangeB(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedFrame2Params>(blob)->mRangeB : 0.0f;
    }
};

// CSchedAnimSpline: fixed flag and random deviation scale.
struct CSchedSplineParams {
    u8 _00[2];     // blob - 0x10
    u8 mVary;      // blob - 0x0E: 0 = fixed entry (no scalar channel)
    u8 _03;        // blob - 0x0D
    f32 mDevScale; // blob - 0x0C: random deviation length
    u8 _08[8];     // blob - 0x08

    static u8 getVary(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedSplineParams>(blob)->mVary : 1;
    }
    static f32 getDevScale(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedSplineParams>(blob)->mDevScale : 0.0f;
    }
};

// CSchedAnimScalar: random range of the scale factor.
struct CSchedScalarParams {
    f32 mRange; // blob - 0x04

    static f32 getRange(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedScalarParams>(blob)->mRange : 0.0f;
    }
};

// CSchedAnimRandVec: per-channel scales and random ranges.
struct CSchedRandVecParams {
    u8 _00;        // blob - 0x1C
    u8 _01;        // blob - 0x1B
    u8 _02[2];     // blob - 0x1A
    f32 mScale[3]; // blob - 0x18: channel scales
    f32 mRange[3]; // blob - 0x0C: random ranges

    static f32 getScaleX(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedRandVecParams>(blob)->mScale[0] : 1.0f;
    }
    static f32 getScaleY(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedRandVecParams>(blob)->mScale[1] : 1.0f;
    }
    static f32 getScaleZ(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedRandVecParams>(blob)->mScale[2] : 1.0f;
    }
    static f32 getRangeX(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedRandVecParams>(blob)->mRange[0] : 0.0f;
    }
    static f32 getRangeY(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedRandVecParams>(blob)->mRange[1] : -1.0f;
    }
    static f32 getRangeZ(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedRandVecParams>(blob)->mRange[2] : -1.0f;
    }
};

// CSchedAnimPosDir: mode byte, velocity and its random ranges.
struct CSchedPosDirParams {
    u8 _00;        // blob - 0x1C
    u8 mMode;      // blob - 0x1B: 0 = lerp, 1 = lerp with random signs, 2 = accumulate
    u8 _02[2];     // blob - 0x1A
    f32 mVel[3];   // blob - 0x18: velocity
    f32 mRange[3]; // blob - 0x0C: random ranges

    static int getMode(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedPosDirParams>(blob)->mMode : 0;
    }
    static f32 getVelX(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedPosDirParams>(blob)->mVel[0] : 0.0f;
    }
    static f32 getVelY(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedPosDirParams>(blob)->mVel[1] : 0.0f;
    }
    static f32 getVelZ(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedPosDirParams>(blob)->mVel[2] : 0.0f;
    }
    static f32 getRangeX(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedPosDirParams>(blob)->mRange[0] : 0.0f;
    }
    static f32 getRangeY(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedPosDirParams>(blob)->mRange[1] : 0.0f;
    }
    static f32 getRangeZ(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedPosDirParams>(blob)->mRange[2] : 0.0f;
    }
};

// CSchedAnimColor: per-channel (RGBA) random ranges.
struct CSchedColorParams {
    f32 mRange[4]; // blob - 0x14
    u8 _10[4];     // blob - 0x04

    static f32 getRangeR(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedColorParams>(blob)->mRange[0] : 0.0f;
    }
    static f32 getRangeG(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedColorParams>(blob)->mRange[1] : -1.0f;
    }
    static f32 getRangeB(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedColorParams>(blob)->mRange[2] : -1.0f;
    }
    static f32 getRangeA(const u8* blob) {
        return blob != NULL ? SchedEntryParamsOf<CSchedColorParams>(blob)->mRange[3] : 0.0f;
    }
};

// Header shared by every entry-blob element: the run's frame limit, a branch
// target and the channel byte. The kind payload follows at +0x04 and the
// element stride is the kind's element size.
struct CSchedEntry {
    u16 mFrame;   // 0x00: frame limit (0x4000 = blob terminator)
    u8 mJump;     // 0x02: branch target element (bit 7 set = none)
    u8 mChannel;  // 0x03: channel mask (jump) / channel select (advance)
};

// Element `i` of a blob whose elements are `stride` bytes apart.
inline CSchedEntry* SchedEntryAt(u8* blob, u32 stride, s32 i) {
    return (CSchedEntry*)(blob + stride * i);
}

// 0x28-stride element: three vectors (CSchedAnimVec3x3).
struct CSchedEntryVec3x3 : CSchedEntry {
    ml::CVec3 mV0; // 0x04
    ml::CVec3 mV1; // 0x10
    ml::CVec3 mV2; // 0x1C
};

// 8-stride element: two u16 frame lengths (CSchedAnimFrame2).
struct CSchedEntryFrame2 : CSchedEntry {
    u16 mA; // 0x04
    u16 mB; // 0x06
};

// 0x14-stride spline control point: position and scalar (CSchedAnimSpline).
struct CSchedEntrySpline : CSchedEntry {
    ml::CVec3 mPos; // 0x04
    f32 mValue;     // 0x10
};

// 8-stride element: one float (CSchedAnimScalar).
struct CSchedEntryScalar : CSchedEntry {
    f32 mValue; // 0x04
};

// 8-stride element: two slot handles (CSchedAnimSlots).
struct CSchedEntrySlots : CSchedEntry {
    s16 mSlotA; // 0x04
    s16 mSlotB; // 0x06
};

// 0x14-stride element: four floats (CSchedAnimQuad).
struct CSchedEntryVec4 : CSchedEntry {
    ml::CVec4 mVec; // 0x04
};

// 0x10-stride element: one vector (CSchedAnimRandVec, CSchedAnimPosDir,
// CSchedAnimScale).
struct CSchedEntryVec3 : CSchedEntry {
    ml::CVec3 mVec; // 0x04
};

// 0x10-stride colour element: four u16 channels and the alpha float
// (CSchedAnimColor).
struct CSchedEntryColor : CSchedEntry {
    u16 mColor[4];   // 0x04..0x0B: RGBA
    f32 mAlpha;      // 0x0C
};


// Anim-item records embedded in the effect object (CEffectObj, 0x11c..0x22c)
// and in the effect node (EffectScene, 0x20c..0x328). Every kind starts with
// the shared 0x0C-byte frame header below (frame counter, flag byte and the
// entry-run window bytes); the kind-specific state follows at +0x0C. The
// record sizes are the gaps between consecutive records in both embedders.
struct CSchedule;


// Flag byte at +0x04 of every anim record (MWCC allocates bitfields MSB-first).
union CSchedAnimFlags {
    u8 raw;
    struct {
        u8 mActive : 1;   // 0x80: run in progress
        u8 mMode : 2;     // 0x60: kind-specific mode (scale/scroll selectors)
        u8 mBit04 : 1;    // 0x10
        u8 mFinished : 1; // 0x08: run reached its end
        u8 mLow : 3;      // 0x07
    };
    bool isActive() const { return mActive; }
    bool isFinished() const { return mFinished; }
};

struct CSchedAnimItem {
    f32 mField00;   // 0x00
    CSchedAnimFlags mFlags; // 0x04
    u8 mField05;    // 0x05: entry-run start (written by SchedEntry_PickRandom)
    u8 mField06;    // 0x06
    u8 mField07;    // 0x07: entry-run tail count (written by SchedEntry_PickRandom)
    u8 _pad08[4];   // 0x08..0x0B

    // Back to the first frame of a one-element run.
    void reset() {
        mField00 = 0.0f;
        mFlags.raw = 0;
        mField05 = 0;
        mField07 = 1;
        mField06 = 1;
    }

    // Entry-blob run interpreter: advances the frame by `rate` and returns
    // the run's first element (NULL while inactive or finished).
    CSchedEntry* ResolveElem(u8* entries, s32 stride, CSchedule* sched, f32 rate);
    // Interpolation factor of the current frame within the run.
    f32 FrameRate(u8* entries, s32 index);
};

// Three-vector anim (0x28-stride entry blob), 0x30 bytes.
struct CSchedAnimVec3x3 : CSchedAnimItem {
    ml::CVec3 mVecScale; // 0x0C
    ml::CVec3 mVecPos;   // 0x18
    ml::CVec3 mVecColor; // 0x24

    void InitVec28(u8* base);
    void InitVec28B(u8* base);
    // Per-frame updaters (advance the run by `step`). The float comes before
    // the schedule: retail callers load step between the r4 and r5 args.
    void AdvanceVec28(u8* entries, f32 step, CSchedule* sched);
    void AdvanceVec28B(u8* entries, f32 step, CSchedule* sched);
};

// Two-channel frame-length anim (8-stride entry blob), 0x18 bytes.
struct CSchedAnimFrame2 : CSchedAnimItem {
    u16 mSlot0C;  // 0x0C: channel B frame length
    u16 mSlot0E;  // 0x0E: channel A frame length
    f32 mRate10;  // 0x10: channel B random rate
    f32 mRate14;  // 0x14: channel A random rate

    void RerollSlots(u8* base);
    void BlendFrameU16(u8* base);
    void AdvanceColor8(u8* entries, f32 step, CSchedule* sched);
};

// Spline-path anim (0x14-stride entry blob), 0x2C bytes.
struct CSchedAnimSpline : CSchedAnimItem {
    u32 mSplineMode;  // 0x0C: effect type (9-11 = spline modes)
    ml::CVec3 mPos;    // 0x10: current position
    ml::CVec3 mDev;    // 0x1C: random deviation added to the position
    f32 mValue;       // 0x28: scalar channel

    void InitRandDir14(u8* base, u32 mode);
    void UpdateSpline14(u8* entries, f32 step, CSchedule* sched);
    // Four-point spline window evaluator (`this` unused).
    void EvalSpline(ml::CVec3* outPos, f32* outVal, s32 mode, CSchedEntrySpline** pts, f32 t);
};

// Random-scaled scalar anim (8-stride entry blob), 0x14 bytes.
struct CSchedAnimScalar : CSchedAnimItem {
    f32 mScale;  // 0x0C: random scale factor
    f32 mValue;  // 0x10: scaled element value

    void InitRand08(u8* base);
    void AdvanceCursor(u8* entries, f32 step, CSchedule* sched);
};

// Slot-handle pair anim (8-stride entry blob), 0x10 bytes.
struct CSchedAnimSlots : CSchedAnimItem {
    s16 mSlot0C;  // 0x0C
    s16 mSlot0E;  // 0x0E

    void InitSlots(u8* base);
    void RefreshSlotHandles(u8* entries, f32 step, CSchedule* sched);
};

// Four-float scale anim (0x14-stride entry blob), 0x1C bytes.
struct CSchedAnimQuad : CSchedAnimItem {
    ml::CVec4 mQuad;  // 0x0C

    void InitQuad14(u8* base);
    void AdvanceScale4(u8* entries, f32 step, CSchedule* sched);
};

// Pre-scaled three-channel vector anim (0x10-stride entry blob), 0x30 bytes.
struct CSchedAnimRandVec : CSchedAnimItem {
    ml::CVec3 mScale; // 0x0C: channel pre-scales (from the blob header)
    ml::CVec3 mRate;  // 0x18: per-channel random rates
    ml::CVec3 mVec;   // 0x24: scaled element vector

    void InitRand3Ch(u8* base);
    void LerpVec24(u8* entries, f32 step, CSchedule* sched);
};

// Position/direction anim (0x10-stride entry blob), 0x40 bytes.
struct CSchedAnimPosDir : CSchedAnimItem {
    u8 mNegate;          // 0x0C: nonzero = mirror the working position
    u8 _pad0D[3];        // 0x0D..0x0F
    ml::CVec3 mVel;      // 0x10: per-frame velocity
    ml::CVec3 mRange;    // 0x1C: random ranges (then rates)
    ml::CVec3 mPos;      // 0x28: working position
    ml::CVec3 mMul;      // 0x34: per-channel multipliers

    void InitPosDir(u8* base, u8 negate);
    void AdvanceQuad(u8* entries, f32 step, CSchedule* sched);
};

// Colour key of a colour anim: per-channel rates and the RGBA bytes. Copied
// as one 0x14-byte block (word copies), e.g. when a node snapshots the
// effect object's colour state.
struct CSchedColorKey {
    ml::CCol4 mRate; // 0x00: per-channel rates (RGBA)
    GXColor mRgba;   // 0x10: RGBA bytes
};

// Colour anim (0x10-stride entry blob), 0x28 bytes.
struct CSchedAnimColor : CSchedAnimItem {
    CSchedColorKey mKey; // 0x0C
    f32 mAlpha;    // 0x20: value gain (lerped entry alpha)
    f32 mGain;     // 0x24: random value gain

    void InitColor10(u8* base);
    void AdvanceColor10(u8* entries, f32 step, CSchedule* sched);
    // Tinted colour of this colour anim item, as bytes in a shared scratch.
    GXColor* TintColor(const ml::CCol4* tint);
    // HSV-style channel decomposition of a scaled RGB triple (`this` unused).
    void SplitHue(HueSplitOut* out, const ml::CVec3* src, f32 div);
    // HSV-like -> RGB conversion scaled by `mul` (`this` unused).
    void HsvToRgb(ml::CVec3* out, const ml::CVec3* hsv, f32 mul);
};

// Scale-vector anim (0x10-stride entry blob), 0x18 bytes.
struct CSchedAnimScale : CSchedAnimItem {
    ml::CVec3 mVecScale;  // 0x0C

    void InitVec10(u8* base);
    void RefreshScaleVec(u8* entries, f32 step, CSchedule* sched);
};
