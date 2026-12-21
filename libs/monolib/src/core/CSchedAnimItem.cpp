// Auto-scaffolded catalog TU for monolib/src/core/code_804DEDA8
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

#include <string.h>

#include "monolib/core/CSchedule.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/effect/code_804CC2B8.hpp"  // EffFxInitStructLinks / EffFxReleaseScene
#include "monolib/effect/code_804DB938.hpp"  // CEVec3LerpPS / CEVec4LerpPS

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/GX.h>
// 0x14-stride entry element: type tag followed by a 16-byte vector.
struct CEntryWide4Elem {
    u16 mType;      // 0x00 (0x4000 = terminator)
    u8 _pad02[2];
    ml::CVec4 mVec;  // 0x04
};

// 0x10-stride entry element: type tag followed by a vector.
struct CEntryVecElem {
    u16 mType;      // 0x00 (0x4000 = terminator)
    u8 _pad02[2];
    ml::CVec3 mVec;  // 0x04
};

// 0x28-stride entry element: type tag followed by three vectors.
struct CEntryWideElem {
    u16 mType;      // 0x00 (0x4000 = terminator)
    u8 _pad02[2];
    ml::CVec3 mV0;   // 0x04 -> item + 0x0C
    ml::CVec3 mV1;   // 0x10 -> item + 0x18
    ml::CVec3 mV2;   // 0x1C -> item + 0x24
};

// 8-byte element of the entry array returned by ResolveElem (f32 at +4).
struct CEntryFloatElem {
    u8 mPad[4];   // 0x00
    f32 mF32;     // 0x04
};

// 8-byte entry element carrying two u16 frame values (read by BlendFrameU16
// and the channel lerp in AdvanceColor8).
struct CEntryU16PairElem {
    u8 mPad[4];  // 0x00
    u16 mA;      // 0x04
    u16 mB;      // 0x06
};


// The float constants used by the schedule anim helpers are written as
// literals at their use sites; MWCC emits the retail .sdata2 pool entries.

// Signed integer to float conversion for the random-unit helpers.
static inline f32 s32ToF32(s32 v) {
    return (f32)v;
}
// Pick a random entry from a run of equal u16 values in a schedule entry
// blob. `base` holds u16 items `stride` bytes apart; the scan starts at
// `start` and continues while items equal the first (0x4000 is the
// terminator that ends the scan). When the run is longer than one item a
// random item is chosen: *out1 = start + rand, *out2 = run len - rand, and
// that item's pointer is returned; a single-item run stores start / 1.
u8* SchedEntry_PickRandom(u8* base, u32 stride, s32 start, u8* out1, u8* out2) {
    s32 i;
    u16 first = *(u16*)(base + stride * start);
    u8* result = base + stride * start;
    if (first != 0x4000) {
        s32 count = 1;
        i = start + 1;
        u8* p = base + stride * i;
        u16 v;
        while ((v = *(u16*)p) != 0x4000 && v == first) {
            i++;
            count++;
            p = base + stride * i;
        }
        if (count > 1) {
            s32 r = ml::math::mtRand(count);
            s32 idx = start + r;
            *out1 = (u8)idx;
            result = base + stride * idx;
            *out2 = (u8)(count - r);
        } else {
            *out1 = (u8)start;
            *out2 = 1;
        }
    }
    return result;
}

// Entry-blob element accessed by ResolveElem (s16 fields at +4/+6).
struct CEntryElem {
    u16 mField00;    // 0x00: element type (0x4000 = terminator)
    s16 mField02;    // 0x02
    s16 mField04;    // 0x04
    s16 mField06;    // 0x06
    u8 mBytes08[4];  // 0x08: four channel bytes (0x10-stride elements)
    f32 mField0C;    // 0x0C: scalar channel (0x10-stride elements)
    f32 mField10;    // 0x10: scalar channel (0x14-stride elements)
};                   // stride 0x14 for spline-mode entry blobs

// 0x10-stride element kind with a vec3 at +0x04 (LerpVec24 /
// RefreshScaleVec): 4 + 12 = 16 = the caller stride.
struct CEntryVec10 {
    u8 _00[4];       // 0x00
    ml::CVec3 mVec;  // 0x04 lerped triple
};

// 0x14-stride spline element seen as its vec3 at +0x04 (UpdateSpline14's
// vector-advance lerp; the trailing +0x10 scalar is CEntryElem::mField10).
struct CEntryVec14 {
    u8 _00[4];       // 0x00
    ml::CVec3 mVec;  // 0x04 lerped triple
    f32 mField10;    // 0x10
};

// Entry-blob interpreter (retail symbol ResolveElem): resolves the element
// for an anim item by walking the blob with SchedEntry_PickRandom. Guards on the
// item flag byte (bit 7 armed, bit 3 clear). Once the item's frame reaches an
// element's u16 limit, a non-negative branch target in the element's byte 2
// (unless the schedule's channel at +0x59 is masked out by byte 3) restarts the
// run at that target, rebasing the frame onto the target's limit; otherwise,
// with a positive rate, the run advances and byte 3 can set the schedule's
// 0x40 flag (0xFF) or select a new channel (bit 7 set: lowest set bit + 1).
// Advances the frame by `rate` and returns the run's first element.
CEntryElem* CSchedAnimItem::ResolveElem(u8* entries,
                                     s32 stride, CSchedule* obj, f32 rate) {
    if (!mFlags.mActive) {
        return NULL;
    }
    if (mFlags.mFinished) {
        return NULL;
    }
    for (;;) {
        u8 count = 1;
        u8* ret = SchedEntry_PickRandom(entries, stride, (u8)(mField05 + mField07),
                                        &mField06, &count);
        s8 channel;
        bool jump;
        bool open;
        bool masked;
        u16 lim = *(u16*)ret;
        u8 mask;
        u8 target;
        if (lim == 0x4000) {
            mFlags.mFinished = 1;
            break;
        }
        if (lim <= mField00) {
            jump = false;
            target = ret[2];
            if ((s8)target >= 0) {
                mask = ret[3];
                open = true;
                if (mask != 0) {
                    masked = false;
                    channel = (s8)obj->mChannel;
                    if (channel != 0 && (mask & (1 << (channel - 1))) != 0) {
                        masked = true;
                    }
                    if (masked) {
                        open = false;
                    }
                }
                if (open) {
                    jump = true;
                }
            }
            if (jump) {
                mField05 = target;
                u8* dst = SchedEntry_PickRandom(entries, stride, ret[2], &mField05,
                                                &mField07);
                mField00 = (f32)(*(u16*)dst + (s32)mField00 % *(u16*)ret);
                continue;
            }
        }
        if (lim <= mField00 && 0.0f < rate) {
            mField05 = mField06;
            mField07 = count;
            SchedEntry_PickRandom(entries, stride, (u8)(mField05 + mField07),
                                  &mField06, &count);
            u8 chan = ret[3];
            if (chan == 0xFF) {
                obj->field_0x00.b6 = 1;
            } else if ((chan & 0x80) != 0) {
                u32 i;
                for (i = 0; !((chan >> i) & 1); i++) {
                }
                obj->mChannel = (u8)(i + 1);
            }
        }
        break;
    }
    u32 off = stride * mField05;
    mField00 += rate;
    return (CEntryElem*)(entries + off);
}

// Paired-single vector lerp kernel (monolib/src/effect/code_804DB938.cpp,
// retail symbol CEVec3LerpPS): out = a + (b - a) * t for three f32s.

// Frame-span rate helper: reads the u16 frame values at entries[index*span],
// converts them to float (via the 0x43300000 magic-double bit pattern so the
// 2^52 adjustors reference the retail pool labels, docs/MWCC_CASES.md §7i),
// and clamps the result to 1.0. A 0x4000 entry
// (terminator) yields rate 1.0.
f32 CSchedAnimItem::FrameRate(u8* entries, s32 index) {
    f32 result = 0.0f;
    u16* lo = (u16*)(entries + index * mField05);
    u16 hi = *(u16*)(entries + index * mField06);
    if (hi != 0x4000) {
        f32 frame = mField00 - *lo;
        f32 span = (s32)(hi - *lo);
        if (result == span) {
            span = 1.0f;
        }
        f32 rate = 1.0f / span;
        if (frame) {
            result = frame * rate;
            if (result < 0.0f) {
                result = 0.0f;
            } else if (result > 1.0f) {
                result = 1.0f;
            }
        }
    }
    return result;
}

// Initialize one anim item from a 0x28-stride entry blob: reset the frame
// state and copy the selected element's three vectors into item+0x0C/0x18/0x24
// (all zeros when no blob), then run the usual terminator flag check.
void CSchedAnimVec3x3::InitVec28(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    if (base != NULL) {
        CEntryWideElem* ret = (CEntryWideElem*)SchedEntry_PickRandom(base, 0x28, 0,
                                                             &mField05,
                                                             &mField07);
        mVecScale = ret->mV0;
        mVecPos = ret->mV1;
        mVecColor = ret->mV2;
        u8 idx = mField05 + mField07;
        u16 w = *(u16*)(base + idx * 0x28);
        if (w != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    } else {
        mVecScale = mVecPos = mVecColor = ml::CVec3::zero;
    }
}

// Advance the item's three anim vectors: look up entry element 0x28, then
// lerp each of the element's +0x04 / +0x10 / +0x1C vectors toward the
// (frame span & 0xFF)-th element (0x28-byte stride) at `step`, writing into
// the item's +0x0C / +0x18 / +0x24 vectors.
void CSchedAnimVec3x3::AdvanceVec28(u8* entries, f32 step, CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 0x28, sched, step);
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x28);
    if (rate < 0.0f) {
        return;
    }
    CEntryWideElem* wide = (CEntryWideElem*)ret;
    CEntryWideElem* b = (CEntryWideElem*)((u8*)ret +
                          ((mField06 - mField05) & 0xFF) * 0x28);
    CEVec3LerpPS(&mVecScale, &wide->mV0, &b->mV0, rate);
    CEVec3LerpPS(&mVecPos, &wide->mV1, &b->mV1, rate);
    CEVec3LerpPS(&mVecColor, &wide->mV2, &b->mV2, rate);
}

// Retail duplicate of InitVec28.
void CSchedAnimVec3x3::InitVec28B(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    if (base != NULL) {
        CEntryWideElem* ret = (CEntryWideElem*)SchedEntry_PickRandom(base, 0x28, 0,
                                                             &mField05,
                                                             &mField07);
        mVecScale = ret->mV0;
        mVecPos = ret->mV1;
        mVecColor = ret->mV2;
        u8 idx = mField05 + mField07;
        u16 w = *(u16*)(base + idx * 0x28);
        if (w != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    } else {
        mVecScale = mVecPos = mVecColor = ml::CVec3::zero;
    }
}

// Same anim-vector refresh as AdvanceVec28 (retail duplicate body).
void CSchedAnimVec3x3::AdvanceVec28B(u8* entries, f32 step, CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 0x28, sched, step);
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x28);
    if (rate < 0.0f) {
        return;
    }
    CEntryWideElem* wide = (CEntryWideElem*)ret;
    CEntryWideElem* b = (CEntryWideElem*)((u8*)ret +
                          ((mField06 - mField05) & 0xFF) * 0x28);
    CEVec3LerpPS(&mVecScale, &wide->mV0, &b->mV0, rate);
    CEVec3LerpPS(&mVecPos, &wide->mV1, &b->mV1, rate);
    CEVec3LerpPS(&mVecColor, &wide->mV2, &b->mV2, rate);
}

// Re-roll the two slot frame lengths of an anim item: for each channel draw
// mtRand, blend it with the float preceding the blob (or 1.0 when absent)
// into the channel rate (+0x14 / +0x10), then quantize the selected entry
// element's u16 frame count against the new rate into the slot pair
// (+0x0E / +0x0C). Finally run the usual terminator flag check.
void CSchedAnimFrame2::RerollSlots(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    mSlot0E = 1;
    mSlot0C = 1;
    mRate14 = 1.0f;
    mRate10 = 1.0f;
    if (base != NULL) {
        CEntryU16PairElem* first = (CEntryU16PairElem*)base;
        mSlot0E = first->mA;
        mSlot0C = first->mB;
        if ((base != NULL ? *(f32*)(base - 8) : 0.0f) != 0.0f ||
            (base != NULL ? *(f32*)(base - 4) : 0.0f) != 0.0f) {
            mFlags.mBit04 = 1;
        }
        CEntryU16PairElem* elem = (CEntryU16PairElem*)(base + mField05 * 8);

        f32 d = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 scale;
        if (base != NULL) {
            scale = *(f32*)(base - 8);
        } else {
            scale = 0.0f;
        }
        f32 t = 1.0f - d * scale;
        mRate14 = t;
        s32 v = (f32)elem->mA * t;
        if ((u16)v != 0) {
            mSlot0E = v;
        }

        d = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        if (base != NULL) {
            scale = *(f32*)(base - 4);
        } else {
            scale = 0.0f;
        }
        t = 1.0f - d * scale;
        mRate10 = t;
        v = (f32)elem->mB * t;
        if ((u16)v != 0) {
            mSlot0C = v;
        }

        u8 idx = mField05 + mField07;
        if (*(u16*)(base + idx * 8) != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    }
}

// Blend the two u16 frame values of an 8-stride entry element toward their
// run-end targets using random factors derived from two mtRand draws scaled
// by the floats preceding the blob (-8 / -4); results land in the item's rate
// floats (+0x10/+0x14) and slot handle pair (+0x0E/+0x0C).
void CSchedAnimFrame2::BlendFrameU16(u8* base) {
    if (base == NULL) {
        return;
    }
    if (!mFlags.mBit04) {
        return;
    }
    CEntryU16PairElem* ret = (CEntryU16PairElem*)(base + mField05 * 8);
    s32 rdraw = ml::math::mtRand();
    f32 rnd = (f32)rdraw / 2147483600.0f - 0.5f;
    f32 scale;
    if (base != NULL) {
        scale = *(f32*)(base - 8);
    } else {
        scale = 0.0f;
    }
    f32 t = 1.0f - rnd * scale;
    mRate14 = t;
    u16 aw = ret->mA;
    f32 fha = aw;
    s32 v = (s32)(fha * t);
    if ((v & 0xFFFF) != 0) {
        mSlot0E = (s16)v;
    }
    rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
    if (base != NULL) {
        scale = *(f32*)(base - 4);
    } else {
        scale = 0.0f;
    }
    t = 1.0f - rnd * scale;
    mRate10 = t;
    u16 bw = ret->mB;
    f32 fhb = bw;
    v = (s32)(fhb * t);
    if ((v & 0xFFFF) != 0) {
        mSlot0C = (s16)v;
    }
}

// Advance the item's two color channels: lerp the selected 8-stride entry
// element's two u16 values toward their run-end targets at the current rate,
// scaling channel A by the item's 0x14 factor (stored to slot +0x0E) and
// channel B by its 0x10 factor, rounded to 0.1 steps (stored to slot +0x0C).
void CSchedAnimFrame2::AdvanceColor8(u8* entries, f32 step,
                   CSchedule* sched) {
    CEntryU16PairElem* ret =
        (CEntryU16PairElem*)ResolveElem(entries, 8, sched, step);
    if (ret != NULL) {
        f32 rate = FrameRate(entries, 8);
        if (!(rate < 0.0f)) {
            // Channel A: lerped toward the run-end element and scaled.
            f32 a1 = ((CEntryU16PairElem*)((u8*)ret + (mField06 - mField05) * 8))->mA;
            f32 a0 = ret->mA;
            f32 a = rate * (a1 - a0) + a0;
            mSlot0E = __OSf32tou16(a * mRate14);
            // Channel B: lerped, scaled and rounded to 0.1 steps. Retail keeps
            // the quantized value in a stack slot it never reads back.
            f32 b1 = ((CEntryU16PairElem*)((u8*)ret + (mField06 - mField05) * 8))->mB;
            f32 b0 = ret->mB;
            f32 v = rate * (b1 - b0) + b0;
            v *= mRate10;
            volatile u16 q;
            mSlot0C = 0.1f * (q = __OSf32tou16(10.0f * (0.001f + v)));
        }
    }
}

// Initialize one anim item from a 0x14-stride entry blob with a random
// direction vector: reset the frame state, copy the selected element's first
// vector into item+0x10, clear the 2-bit deviation field based on the blob
// header byte, then (when the scale factor preceding the blob exceeds 1.0)
// fill item+0x1C with a random vector, normalize it and scale everything by
// that factor; otherwise zero it.
void CSchedAnimSpline::InitRandDir14(u8* base, u32 mode) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    mSplineMode = mode;
    if (base != NULL) {
        CEntryWideElem* ret =
            (CEntryWideElem*)SchedEntry_PickRandom(base, 0x14, 0, &mField05,
                                                   &mField07);
        mPos = ret->mV0;
        // A zero header byte marks a fixed (non-deviating) entry.
        mFlags.mMode = (base != NULL ? base[-0xE] : 1) == 0;
        mValue = mFlags.mMode ? 0.0f : ret->mV1.x;
        f32 scale = base != NULL ? *(f32*)(base - 0xC) : 0.0f;
        if (scale > 0.0f) {
            CERand::randVec((ml::CVec3*)&mDev);
            if (mDev.x * mDev.x + mDev.y * mDev.y +
                    mDev.z * mDev.z == 0.0f) {
                mDev = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)&mDev, (Vec*)&mDev);
            }
            *(nw4r::math::VEC3*)&mDev *= scale;
        } else {
            mDev = ml::CVec3::zero;
        }
        u8 idx = mField05 + mField07;
        if (*(u16*)(base + idx * 0x14) != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    } else {
        mPos = mDev = ml::CVec3::zero;
        mValue = 0.0f;
    }
}

// Point record consumed by the spline evaluator EvalSpline (the
// 0x14-stride entry element): ml::CVec3 position at +0x04, scalar at +0x10.
struct SplinePt {
    u8 _00[4];
    ml::CVec3 mPos;
    f32 mVal;
};

// Spline-mode anim updater (0x14-stride entry blob). Two modes selected by
// the mode word at item+0x0C: modes 9-11 feed a four-point window around the
// resolved element to the spline evaluator EvalSpline; other values run
// the vector-advance path (lerp the +4 vector toward the frame-offset
// element, accumulate the +0x10/+0x14/+0x18 channels, and advance the
// +0x28 scalar channel with clamping against the element value).
void CSchedAnimSpline::UpdateSpline14(u8* entries, f32 step,
                   CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 0x14,
                                    sched, step);
    if (mSplineMode - 9 > 2) {
        // standard advance path
        if (ret != NULL) {
            f32 rate = FrameRate(entries, 0x14);
            if (rate < 0.0f) {
                return;
            }
            CEVec3LerpPS(&mPos, &((CEntryVec14*)ret)->mVec,
                          &((CEntryVec14*)ret + (u8)(mField06 - mField05))->mVec, rate);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&mPos,
                                (nw4r::math::VEC3*)&mPos,
                                (nw4r::math::VEC3*)&mDev);
            if (mFlags.mMode == 0) {
                f32 startF = ret->mField10;
                mValue =
                    rate * (ret[mField06 - mField05].mField10 - startF) + startF;
            }
        }
        if (mFlags.mMode != 0) {
            CEntryElem* p = ret;
            if (p == NULL) {
                p = (CEntryElem*)entries + mField05;
            }
            if (p[mField06 - mField05].mField00 < 0x4000) {
                f32 rate = FrameRate(entries, 0x14);
                if (rate < 0.0f) {
                    return;
                }
                f32 startF = p->mField10;
                CEntryElem* end = &p[mField06 - mField05];
                mValue += rate * (end->mField10 - startF) + startF;
                if (mValue > end->mField10) {
                    mValue = end->mField10;
                }
            } else {
                mValue = mValue + p->mField10;
            }
        }
        return;
    }
    // spline path (modes 9-11)
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x14);
    CEntryElem* pts[4] = {ret - 1, ret, ret + 1, ret + 2};
    if (mField05 == 0) {
        pts[0] = ret;
    }
    if (pts[2]->mField00 == 0x4000) {
        pts[2]--;
        pts[3] = pts[2];
    }
    if (pts[3]->mField00 == 0x4000) {
        pts[3]--;
    }
    EvalSpline((ml::CVec3*)&mPos,
                  &mValue, (s32)mSplineMode, (SplinePt**)pts, rate);
}

// Spline evaluator over a four-point window `pts` at parameter `t`. Mode 9
// is a cubic Hermite blend of points 1..2 with Catmull-Rom tangents for both
// the position and the scalar channel; mode 10 blends the position the same
// way along a straight line (plain lerp of both channels); mode 11 steps
// from point 1 to point 2 at t = 1. `this` is not read in retail.
void CSchedAnimSpline::EvalSpline(ml::CVec3* outPos, f32* outVal,
                   s32 mode, SplinePt** pts, f32 t) {
    if (mode == 9) {
        ml::CVec3 m0 = (pts[2]->mPos - pts[0]->mPos) * 0.5f;
        ml::CVec3 m1 = (pts[3]->mPos - pts[1]->mPos) * 0.5f;
        f32 t2 = t * t;
        f32 t3 = t2 * t;
        f32 h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
        f32 h10 = t3 - 2.0f * t2 + t;
        f32 h01 = -2.0f * t3 + 3.0f * t2;
        f32 h11 = t3 - t2;
        f32 dm0 = 0.5f * (pts[2]->mVal - pts[0]->mVal);
        f32 dm1 = 0.5f * (pts[3]->mVal - pts[1]->mVal);
        *outPos = pts[1]->mPos * h00 + m0 * h10 + pts[2]->mPos * h01 + m1 * h11;
        *outVal = pts[1]->mVal * h00 + dm0 * h10 + pts[2]->mVal * h01 + dm1 * h11;
    } else if (mode == 10) {
        *outPos = (pts[2]->mPos - pts[1]->mPos) * t + pts[1]->mPos;
        *outVal = pts[1]->mVal + t * (pts[2]->mVal - pts[1]->mVal);
    } else if (mode == 11) {
        if (t < 1.0f) {
            *outPos = pts[1]->mPos;
            *outVal = pts[1]->mVal;
        } else {
            *outPos = pts[2]->mPos;
            *outVal = pts[2]->mVal;
        }
    }
}

// Initialize one anim item from an 8-stride entry blob with a random factor:
// reset the frame state, draw mtRand scaled via the sdata2 pool constants,
// blend it with the float preceding the blob (or 1.0 when absent) into
// item+0x0C, scale the selected element's float by the random factor into
// item+0x10, then run the usual terminator flag check.
void CSchedAnimScalar::InitRand08(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    if (base != NULL) {
        CEntryFloatElem* ret = (CEntryFloatElem*)SchedEntry_PickRandom(base, 8, 0, &mField05, &mField07);
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 range;
        if (base != NULL) {
            range = *(f32*)(base - 4);
        } else {
            range = 0.0f;
        }
        mScale = 1.0f - rnd * range;
        mValue = ret->mF32 * mScale;
        u8 idx = mField05 + mField07;
        if (*(u16*)(base + idx * 8) != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    } else {
        mValue = 0.0f;
        mScale = 1.0f;
    }
}

// Advance the item's animation cursor: look up the entry element at index 8,
// then interpolate the element's float table between slot 0 and the
// (span & 0x1F)-th entry, scaled by the item's 0x0C factor.
void CSchedAnimScalar::AdvanceCursor(u8* entries, f32 step, CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 8, sched, step);
    if (ret == NULL) {
        return;
    }
    f32 r = FrameRate(entries, 8);
    if (r < 0.0f) {
        return;
    }
    CEntryFloatElem* arr = (CEntryFloatElem*)ret;
    u8 lo = mField05;
    u8 hi = mField06;
    // Lerp between slot 0 and slot (hi-lo) of the float table, then scale
    // by the this's 0x0C factor (named temp keeps retail's fmuls order).
    f32 lerp = r * (arr[(u8)(hi - lo)].mF32 - arr[0].mF32) + arr[0].mF32;
    mValue = lerp * mScale;
}

// Initialize one schedule item's anim/entry state: set the base frame
// factor, reset the run-window bytes and slot handles, then (when an entry
// blob is present) load the run's slot handles and set the 0x04 flag bits
// according to whether the run extends to the blob terminator.
void CSchedAnimSlots::InitSlots(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    mSlot0C = -1;
    mSlot0E = -1;
    if (base != NULL) {
        u8* ret = SchedEntry_PickRandom(base, 8, 0, &mField05, &mField07);
        CEntryElem* elem = (CEntryElem*)ret;
        if (elem->mField00 != 0x4000) {
            mSlot0C = elem->mField04;
            mSlot0E = elem->mField06;
        }
        u8 idx = mField05 + mField07;
        u16 w = *(u16*)(base + idx * 8);
        if (w != 0x4000) {
            mFlags.mActive = 1;
        } else {
            // Set the run-tail bit through the named bit-field views: MWCC
            // combines the bit-3 insert and the bit-7 clear into the retail
            // wide-mask rlwinm (25,23) and keeps the saved param colors.
            // The equivalent single byte expression narrows to rlwinm 25,31.
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    }
}

// Refresh slot handles 2/3 from the entry-blob element selected by
// ResolveElem at index 8.
void CSchedAnimSlots::RefreshSlotHandles(u8* entries, f32 step, CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 8, sched, step);
    if (ret != NULL) {
        if (mSlot0C != ret->mField04) {
            mSlot0C = ret->mField04;
        }
        if (mSlot0E != ret->mField06) {
            mSlot0E = ret->mField06;
        }
    }
}

// Initialize one anim item from a 0x14-stride entry blob: reset the frame
// state, zero the item's 0x0C..0x1C vector pair, then (when an entry blob is
// present) copy the selected element's vector and set the 0x04 flag bits:
// scale-deviation bits when the copied vector deviates from (1,1,1,1), plus
// the usual run-tail terminator check.
void CSchedAnimQuad::InitQuad14(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    mQuad = ml::CVec4::zero;
    if (base != NULL) {
        CEntryWide4Elem* ret =
            (CEntryWide4Elem*)SchedEntry_PickRandom(base, 0x14, 0, &mField05,
                                            &mField07);
        if (ret->mType != 0x4000) {
            mQuad = ret->mVec;
            if (mQuad.x || mQuad.y) {
                mFlags.mMode |= 1;
            }
            if (mQuad.z || mQuad.w) {
                mFlags.mMode |= 2;
            }
            u8 idx = mField05 + mField07;
            u16 w = *(u16*)(base + idx * 0x14);
            if (w != 0x4000) {
                mFlags.mActive = 1;
            } else {
                mFlags.mFinished = 1;
                mFlags.mActive = 0;
            }
        } else {
            mFlags.mFinished = 1;
        }
    }
}

// 4-float paired lerp kernel (monolib/src/effect/code_804DB938.cpp,
// retail symbol CEVec4LerpPS): out = a + (b - a) * t for four f32s.

// Advance the item's 4-float scale channel (+0x0C..+0x18): lerp the selected
// element's +4 vector toward the (frame span & 0xFF)-th element (0x14 stride)
// at the current rate, then update the two deviate bits of the 0x04 flag
// byte's 2-bit field (bits 5-6): bit5 = x/y left the 1.0 identity, bit6 = z/w.
void CSchedAnimQuad::AdvanceScale4(u8* entries, f32 step, CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 0x14, sched, step);
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x14);
    if (rate < 0.0f) {
        return;
    }
    CEntryWide4Elem* wide = (CEntryWide4Elem*)ret;
    CEVec4LerpPS(&mQuad, &wide->mVec,
                  &wide[mField06 - mField05].mVec,
                  rate);
    // deviate bit 5: x/y
    u8 devXY = 0;
    if (mQuad.x || mQuad.y) {
        devXY = 1;
    }
    u8 sf2;
    u8 sf;
    if (devXY != 0) {
        sf = mFlags.mMode | 1;
    } else {
        sf = mFlags.mMode & (u8)~1;
    }
    mFlags.mMode = sf;
    // deviate bit 6: z/w
    u8 devZW = (mQuad.z || mQuad.w) ? 1 : 0;
    if (devZW != 0) {
        sf2 = mFlags.mMode | 2;
    } else {
        sf2 = mFlags.mMode & 1;
    }
    mFlags.mMode = sf2;
}

// Re-initialize a schedule item from a 0x10-stride entry blob with three
// pre-scaled random channels: reset the frame state, run the terminator scan
// (SchedEntry_PickRandom), read the three floats preceding the blob into the rate
// slots (+0x0C/+0x10/+0x14), then draw three mtRand rates (+0x18/+0x1C/+0x20)
// - channels B and C reuse channel A's rate while their pre-scale is negative,
// and every drawn channel with a positive pre-scale sets flag 0x10. When flag
// 0x10 was set the rates are folded into the pre-scales; the element's +4
// vector (copied to +0x24..+0x2C) is then scaled by the pre-scales, and the
// usual terminator check runs. All slots are 1.0 when no blob is present.
void CSchedAnimRandVec::InitRand3Ch(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    if (base != NULL) {
        u8* ret = SchedEntry_PickRandom(base, 0x10, 0, &mField05, &mField07);
        mScale.x = base != NULL ? *(f32*)(base - 0x18) : 1.0f;
        mScale.y = base != NULL ? *(f32*)(base - 0x14) : 1.0f;
        mScale.z = base != NULL ? *(f32*)(base - 0x10) : 1.0f;
        mVec = ((CEntryVecElem*)ret)->mVec;
        // channel A
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 range;
        if (base != NULL) {
            range = *(f32*)(base - 0xc);
        } else {
            range = 0.0f;
        }
        mRate.x = 1.0f - rnd * range;
        if ((base != NULL ? *(f32*)(base - 0xc) : 0.0f) > 0.0f) {
            mFlags.mBit04 = 1;
        }
        // channel B: reuse channel A's rate while the pre-scale is negative
        if ((base != NULL ? *(f32*)(base - 8) : -1.0f) < 0.0f) {
            mRate.y = mRate.x;
        } else {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = *(f32*)(base - 8);
            } else {
                range = -1.0f;
            }
            mRate.y = 1.0f - rnd * range;
            mFlags.mBit04 = 1;
        }
        // channel C: reuse channel A's rate while the pre-scale is negative
        if ((base != NULL ? *(f32*)(base - 4) : -1.0f) < 0.0f) {
            mRate.z = mRate.x;
        } else {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = *(f32*)(base - 4);
            } else {
                range = -1.0f;
            }
            mRate.z = 1.0f - rnd * range;
            mFlags.mBit04 = 1;
        }
        if (mFlags.mBit04 == 1) {
            mScale.x *= mRate.x;
            mScale.y *= mRate.y;
            mScale.z *= mRate.z;
        }
        mVec.x *= mScale.x;
        mVec.y *= mScale.y;
        mVec.z *= mScale.z;
        u8 idx = mField05 + mField07;
        u16 w = *(u16*)(base + ((idx & 0xFF) * 0x10));
        if (w != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    } else {
        mScale.z = 1.0f;
        mScale.y = 1.0f;
        mScale.x = 1.0f;
        mRate.z = 1.0f;
        mRate.y = 1.0f;
        mRate.x = 1.0f;
        mVec.z = 1.0f;
        mVec.y = 1.0f;
        mVec.x = 1.0f;
    }
}


// Advance the item's anim vector at +0x24: lerp it from entry element
// 0x10's +4 vector toward the (frame span & 0xFF)-th element (0x10-byte
// stride) at the current rate, then scale it by the item's 0x0C..0x14
// vector.
void CSchedAnimRandVec::LerpVec24(u8* entries, f32 step, CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 0x10, sched, step);
    if (ret != NULL) {
        f32 rate = FrameRate(entries, 0x10);
        if (rate < 0.0f) {
            return;
        }
        CEVec3LerpPS(&mVec, &((CEntryVec10*)ret)->mVec,
                      &((CEntryVec10*)ret + ((mField06 - mField05) & 0xFF))->mVec,
                      rate);
        mVec.x = mVec.x * mScale.x;
        mVec.y = mVec.y * mScale.y;
        mVec.z = mVec.z * mScale.z;
    }
}

// Initialize one anim item from a 0x10-stride entry blob with a position
// vector and a random-sign direction: reset the frame state, copy the
// selected element's vector into item+0x28 and ml::CVec3::unit into
// item+0x34 (re-randomized when the blob mode byte is set), rescale the
// +0x10..+0x18 factors by fresh random rates whenever any of the three
// random ranges (+0x1C..+0x24) is nonzero, advance item+0x28 by the item
// velocity (+0x10), negate it while the 0x0C byte is nonzero, then run the
// terminator check.
void CSchedAnimPosDir::InitPosDir(u8* base, u8 negate) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    mNegate = negate;
    if (base != NULL) {
        CEntryVecElem* ret = (CEntryVecElem*)SchedEntry_PickRandom(
            base, 0x10, 0, &mField05, &mField07);
        mVel.x = base != NULL ? *(f32*)(base - 0x18) : 0.0f;
        mVel.y = base != NULL ? *(f32*)(base - 0x14) : 0.0f;
        mVel.z = base != NULL ? *(f32*)(base - 0x10) : 0.0f;
        mRange.x = base != NULL ? *(f32*)(base - 0xC) : 0.0f;
        mRange.y = base != NULL ? *(f32*)(base - 8) : 0.0f;
        mRange.z = base != NULL ? *(f32*)(base - 4) : 0.0f;
        mPos = ret->mVec;
        mMul = ml::CVec3::unit;
        if ((base != NULL ? *(base - 0x1B) : 0) == 1) {
            CERand::randSignVec(&mMul);
        }
        if (mRange.x || mRange.y || mRange.z) {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = *(f32*)(base - 0xC);
            } else {
                range = 0.0f;
            }
            mRange.x = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = *(f32*)(base - 8);
            } else {
                range = 0.0f;
            }
            mRange.y = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = *(f32*)(base - 4);
            } else {
                range = 0.0f;
            }
            mRange.z = 1.0f - rnd * range;
            mVel.x *= mRange.x;
            mVel.y *= mRange.y;
            mVel.z *= mRange.z;
            mFlags.mBit04 = 1;
        }
        nw4r::math::VEC3Add(mPos, mPos, mVel);
        if (mNegate != 0) {
            nw4r::math::VEC3Scale(mPos, mPos, -1.0f);
        }
        u8 idx = mField05 + mField07;
        if (*(u16*)(base + idx * 0x10) != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    } else {
        mPos.z = 0.0f;
        mPos.y = 0.0f;
        mPos.x = 0.0f;
        mVel.z = 0.0f;
        mVel.y = 0.0f;
        mVel.x = 0.0f;
        mRange.z = 1.0f;
        mRange.y = 1.0f;
        mRange.x = 1.0f;
    }
}

// Advance the item's working quad at +0x28 according to the blob's mode
// byte: mode 0 lerps it toward the frame-span-th element and adds the
// item's velocity (+0x10); mode 1 additionally scales it by the factors at
// +0x34..+0x3C first; mode 2 scales it down by the +0x0C amount, then adds
// the span element scaled by the caller's factor. The final +0x0C decay is
// applied whenever it is nonzero.
void CSchedAnimPosDir::AdvanceQuad(u8* entries, f32 step,
                   CSchedule* sched) {
    CEntryVec10* ret = (CEntryVec10*)ResolveElem(entries, 0x10,
                                    sched, step);
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    switch (entries ? *(entries - 0x1B) : 0) {
    case 0:
        CEVec3LerpPS(&mPos, &ret->mVec,
                     &ret[(u8)(mField06 - mField05)].mVec, rate);
        nw4r::math::VEC3Add(mPos, mPos, mVel);
        break;
    case 1:
        CEVec3LerpPS(&mPos, &ret->mVec,
                     &ret[(u8)(mField06 - mField05)].mVec, rate);
        mPos.x *= mMul.x;
        mPos.y *= mMul.y;
        mPos.z *= mMul.z;
        nw4r::math::VEC3Add(mPos, mPos, mVel);
        break;
    case 2:
        if (mNegate != 0) {
            nw4r::math::VEC3Scale(mPos, mPos, -1.0f);
        }
        nw4r::math::VEC3Add(mPos, mPos,
                            ret[mField06 - mField05].mVec * step);
        break;
    }
    if (mNegate != 0) {
        nw4r::math::VEC3Scale(mPos, mPos, -1.0f);
    }
}

// Initialize one anim item from a 0x10-stride entry blob (color variant):
// reset the frame state, pick the entry run, then either set the rate slots
// (+0x0C..+0x18, +0x24) to 1.0 when all four floats preceding the blob are
// neutral, or rebuild them from mtRand draws scaled by those floats (setting
// the 0x10 rate flag). Copy the selected element's color halfwords/float into
// item+0x1C..+0x20 and run the usual terminator check.
void CSchedAnimColor::InitColor10(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    if (base != NULL) {
    CEntryVecElem* ret =
        (CEntryVecElem*)SchedEntry_PickRandom(base, 0x10, 0, &mField05,
                                      &mField07);
    if ((base != NULL ? *(f32*)(base - 0x14) : 0.0f) ||
        (base != NULL ? *(f32*)(base - 0x10) : -1.0f) > 0.0f ||
        (base != NULL ? *(f32*)(base - 0xC) : -1.0f) > 0.0f ||
        (base != NULL ? *(f32*)(base - 8) : 0.0f)) {
        if ((base != NULL ? *(f32*)(base - 0x10) : -1.0f) < 0.0f &&
            (base != NULL ? *(f32*)(base - 0xC) : -1.0f) < 0.0f) {
            mKey.mRate.b = 1.0f;
            mKey.mRate.g = 1.0f;
            mKey.mRate.r = 1.0f;
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = *(f32*)(base - 0x14);
            } else {
                range = 0.0f;
            }
            mGain = 1.0f - rnd * range;
        } else {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = *(f32*)(base - 0x14);
            } else {
                range = 0.0f;
            }
            mKey.mRate.r = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = *(f32*)(base - 0x10);
            } else {
                range = -1.0f;
            }
            mKey.mRate.g = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = *(f32*)(base - 0xC);
            } else {
                range = -1.0f;
            }
            mGain = 1.0f;
            mKey.mRate.b = 1.0f - rnd * range;
        }
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 range;
        if (base != NULL) {
            range = *(f32*)(base - 8);
        } else {
            range = 0.0f;
        }
        mKey.mRate.a = 1.0f - rnd * range;
        mFlags.mBit04 = 1;
    } else {
        mGain = 1.0f;
        mKey.mRate.a = 1.0f;
        mKey.mRate.b = 1.0f;
        mKey.mRate.g = 1.0f;
        mKey.mRate.r = 1.0f;
    }
    // Color bytes arrive as u16 halves; the truncating stores emit lhz/stb.
    u16* cw = (u16*)((u8*)ret + 4);
    mKey.mRgba.r = (u8)cw[0];
    mKey.mRgba.g = (u8)cw[1];
    mKey.mRgba.b = (u8)cw[2];
    mKey.mRgba.a = (u8)cw[3];
    mAlpha = ret->mVec.z;
    u8 idx = mField05 + mField07;
    u16 w = *(u16*)(base + ((u32)idx << 4));
    if (w != 0x4000) {
        mFlags.mActive = 1;
    } else {
        mFlags.mFinished = 1;
        mFlags.mActive = 0;
    }
    } else {
        mKey.mRate.a = 1.0f;
        mKey.mRate.b = 1.0f;
        mKey.mRate.g = 1.0f;
        mKey.mRate.r = 1.0f;
        mKey.mRgba.a = 0xFF;
        mKey.mRgba.b = 0xFF;
        mKey.mRgba.g = 0xFF;
        mKey.mRgba.r = 0xFF;
        mGain = 1.0f;
        mAlpha = 1.0f;
    }
}

// 0x10-stride colour entry: four u16 channels at +0x04 and alpha at +0x0C.
struct CEntryColor10 {
    u16 mType;       // 0x00
    u16 mPad02;      // 0x02
    u16 mChannel[4]; // 0x04..0x0B
    f32 mAlpha;      // 0x0C
};

#include "monolib/core/code_804DEDA8_ps.inl"

// Advance the item's colour bytes at +0x1C and alpha at +0x20: lerp the
// selected 0x10-stride entry's four u16 channels toward the frame-span-th
// element at the current rate, store the bytes, then lerp its alpha float.
void CSchedAnimColor::AdvanceColor10(u8* entries, f32 step,
                   CSchedule* sched) {
    CEntryColor10* ret = (CEntryColor10*)ResolveElem(entries, 0x10, sched, step);
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    CEntryColor10* b = &ret[mField06 - mField05];
    SchedAnim_AdvanceColor10PS(ret, b, rate, this);
    f32 cb = ret[mField06 - mField05].mAlpha;
    f32 ca = ret->mAlpha;
    mAlpha = ca + rate * (cb - ca);
}

extern u8 sSchedScratch[8]; // [.sbss] defined with the TU's work areas below

// Clamp used by the tint step: below `lo` snaps to `lo`, above `hi` to `hi`.
static inline f32 SchedAnim_Clampf(f32 x, f32 lo, f32 hi) {
    return (x >= lo) ? ((x <= hi) ? x : hi) : lo;
}

// Colour-tint step for a colour anim item: scale the item's RGBA bytes by its
// rate quad (and the caller's tint when given), clamp to [0, 255], scale the
// HSV value by the item's two gain floats (+0x20, +0x24), convert back to RGB
// and return the result as bytes in the shared scratch colour.
// name-guess: CSchedAnimItem::TintColor (retail had no symbol; the old stub was a
// placeholder named SchedAnim_NoOp)
GXColor* CSchedAnimColor::TintColor(const ml::CCol4* tint) {
    ml::CCol4 col;
    HueSplitOut hsv;
    if (tint != NULL) {
        SchedAnim_TintMulPS(this, tint, &col);
    } else {
        SchedAnim_RateMulPS(this, &col);
    }
    col.r = SchedAnim_Clampf(col.r, 0.0f, 255.0f);
    col.g = SchedAnim_Clampf(col.g, 0.0f, 255.0f);
    col.b = SchedAnim_Clampf(col.b, 0.0f, 255.0f);
    col.a = SchedAnim_Clampf(col.a, 0.0f, 255.0f);
    SplitHue(&hsv, (const ml::CVec3*)&col, 255.0f);
    hsv.mMax = mGain * (hsv.mMax * mAlpha);
    hsv.mMax = SchedAnim_Clampf(hsv.mMax, 0.0f, 1.0f);
    HsvToRgb((ml::CVec3*)&col, (const ml::CVec3*)&hsv, 255.0f);
    sSchedScratch[0] = __OSf32tou8(col.r);
    sSchedScratch[1] = __OSf32tou8(col.g);
    sSchedScratch[2] = __OSf32tou8(col.b);
    sSchedScratch[3] = __OSf32tou8(col.a);
    return (GXColor*)sSchedScratch;
}

// Initialize one anim item from a 0x10-stride entry blob: reset the frame
// state, copy the selected element's three component references into
// item+0x0C..0x18, flag bit 0x60 when the referenced components deviate from
// 1.0, then check the run tail for the blob terminator (0x80 / 0x08 flags).
void CSchedAnimScale::InitVec10(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    if (base != NULL) {
        u8* ret = SchedEntry_PickRandom(base, 0x10, 0, &mField05, &mField07);
        CEntryVecElem* elem = (CEntryVecElem*)ret;
        mVecScale = elem->mVec;
        if (mVecScale.x || mVecScale.y || mVecScale.z) {
            mFlags.mMode = 1;
        }
        u8 idx = mField05 + mField07;
        u16 w = *(u16*)(base + idx * 0x10);
        if (w != 0x4000) {
            mFlags.mActive = 1;
        } else {
            mFlags.mFinished = 1;
            mFlags.mActive = 0;
        }
    } else {
        mVecScale = ml::CVec3::zero;
    }
}

// Refresh the item's scale vector at +0x0C: lerp it from entry element
// 0x10's +4 vector toward the (frame span & 0xFF)-th element (0x10-byte
// stride) at the current rate, then set bit 0x20 of the 0x04 flag byte when
// the vector is not (1,1,1).
void CSchedAnimScale::RefreshScaleVec(u8* entries, f32 step, CSchedule* sched) {
    CEntryElem* ret = ResolveElem(entries, 0x10, sched, step);
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    CEVec3LerpPS(&mVecScale, &((CEntryVec10*)ret)->mVec,
                  &((CEntryVec10*)ret + ((mField06 - mField05) & 0xFF))->mVec,
                  rate);
    // flag starts cleared and is set only when the vector deviates from 1.0
    u8 flag = false;
    if (mVecScale.x || mVecScale.y || mVecScale.z) {
        flag = true;
    }
    mFlags.mMode = flag;
}


// HSV-style channel decomposition of a scaled RGB triple into `out`:
// out+8 = max channel, out+4 = delta/max, out+0 = hue sector fraction
// normalized to [-1, 1) via the sdata2 constants. `this` is unused in retail.
void CSchedAnimColor::SplitHue(HueSplitOut* out, const ml::CVec3* src, f32 div) {
    // Scaled channels kept in a local array (retail spills them to the stack).
    f32 ch[3];
    ch[0] = src->x / div;
    ch[1] = src->y / div;
    ch[2] = src->z / div;
    f32 mx = (ch[0] <= ch[1]) ? ((ch[1] <= ch[2]) ? ch[2] : ch[1])
                              : ((ch[0] <= ch[2]) ? ch[2] : ch[0]);
    f32 mn = (ch[0] >= ch[1]) ? ((ch[1] >= ch[2]) ? ch[2] : ch[1])
                              : ((ch[0] >= ch[2]) ? ch[2] : ch[0]);
    out->mMax = mx;
    if (0.0f == mx) {
        return;
    }
    out->mDelta = (mx - mn) / mx;
    if (out->mDelta == 0.0f) {
        return;
    }
    // Hue sector from whichever channel equals the max (later tests win).
    if (ch[0] == mx) {
        out->mHue = (ch[1] - ch[2]) / (mx - mn);
    }
    if (ch[1] == mx) {
        out->mHue = 2.0f + (ch[2] - ch[0]) / (mx - mn);
    }
    if (ch[2] == mx) {
        out->mHue = 4.0f + (ch[0] - ch[1]) / (mx - mn);
    }
    f32 h = out->mHue / 6.0f;
    out->mHue = h;
    if (h < 0.0f) {
        out->mHue = 1.0f + h;
    }
}

// HSV-like -> RGB conversion: `hsv` holds (hue, saturation, value); the hue
// is scaled by the pool constant and truncated to pick one of six sector
// permutations of (v, q, t, p) with q = v*(1-s*f), t = v*(1-s*(1-f)) and
// p = v*(1-s), each clamped to 1; all three results are finally scaled by `mul`.
// A hue of 1 or more wraps to the last sector (0.9999).
// `this` is unused in retail.
void CSchedAnimColor::HsvToRgb(ml::CVec3* out, const ml::CVec3* hsv, f32 mul) {
    f32 hf;
    f32 p;
    f32 h = hsv->x;
    f32 s = hsv->y;
    if (h >= 1.0f) {
        h = 0.9999f;
    }
    hf = 6.0f * h;
    s32 sector = (s32)hf;
    if (hsv->y == 0.0f) {
        out->x = hsv->z;
        out->y = hsv->z;
        out->z = hsv->z;
    } else {
        f32 frac = hf - (s32)hf;
        p = hsv->z * (1.0f - s);
        f32 q = hsv->z * (1.0f - s * frac);
        f32 t = hsv->z * (1.0f - s * (1.0f - frac));
        if (p > 1.0f) {
            p = 1.0f;
        }
        if (q > 1.0f) {
            q = 1.0f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        switch (sector) {
        case 0:
            out->x = hsv->z;
            out->y = t;
            out->z = p;
            break;
        case 1:
            out->x = q;
            out->y = hsv->z;
            out->z = p;
            break;
        case 2:
            out->x = p;
            out->y = hsv->z;
            out->z = t;
            break;
        case 3:
            out->x = p;
            out->y = q;
            out->z = hsv->z;
            break;
        case 4:
            out->x = t;
            out->y = p;
            out->z = hsv->z;
            break;
        case 5:
            out->x = hsv->z;
            out->y = p;
            out->z = q;
            break;
        }
    }
    out->x *= mul;
    out->y *= mul;
    out->z *= mul;
}
