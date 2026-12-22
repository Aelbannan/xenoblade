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
#include "monolib/effect/code_804CC2B8.hpp"  // EffFxReleaseScene
#include "monolib/effect/code_804DB938.hpp"  // CEVec3LerpPS / CEVec4LerpPS

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/GX.h>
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
CSchedEntry* SchedEntry_PickRandom(u8* base, u32 stride, s32 start, u8* out1, u8* out2) {
    s32 i;
    u16 first = SchedEntryAt(base, stride, start)->mFrame;
    CSchedEntry* result = SchedEntryAt(base, stride, start);
    if (first != 0x4000) {
        s32 count = 1;
        i = start + 1;
        CSchedEntry* p = SchedEntryAt(base, stride, i);
        u16 v;
        while ((v = p->mFrame) != 0x4000 && v == first) {
            i++;
            count++;
            p = SchedEntryAt(base, stride, i);
        }
        if (count > 1) {
            s32 r = ml::math::mtRand(count);
            s32 idx = start + r;
            *out1 = (u8)idx;
            result = SchedEntryAt(base, stride, idx);
            *out2 = (u8)(count - r);
        } else {
            *out1 = (u8)start;
            *out2 = 1;
        }
    }
    return result;
}

// Entry-blob interpreter (retail symbol ResolveElem): resolves the element
// for an anim item by walking the blob with SchedEntry_PickRandom. Guards on the
// item flag byte (bit 7 armed, bit 3 clear). Once the item's frame reaches an
// element's u16 limit, a non-negative branch target in the element's byte 2
// (unless the schedule's channel at +0x59 is masked out by byte 3) restarts the
// run at that target, rebasing the frame onto the target's limit; otherwise,
// with a positive rate, the run advances and byte 3 can set the schedule's
// 0x40 flag (0xFF) or select a new channel (bit 7 set: lowest set bit + 1).
// Advances the frame by `rate` and returns the run's first element.
CSchedEntry* CSchedAnimItem::ResolveElem(u8* entries,
                                     s32 stride, CSchedule* obj, f32 rate) {
    if (!mFlags.mActive) {
        return NULL;
    }
    if (mFlags.mFinished) {
        return NULL;
    }
    for (;;) {
        u8 count = 1;
        CSchedEntry* ret = SchedEntry_PickRandom(entries, stride, (u8)(mField05 + mField07),
                                        &mField06, &count);
        s8 channel;
        bool jump;
        bool open;
        bool masked;
        u16 lim = ret->mFrame;
        u8 mask;
        u8 target;
        if (lim == 0x4000) {
            mFlags.mFinished = 1;
            break;
        }
        if (lim <= mField00) {
            jump = false;
            target = ret->mJump;
            if ((s8)target >= 0) {
                mask = ret->mChannel;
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
                CSchedEntry* dst = SchedEntry_PickRandom(entries, stride, ret->mJump,
                                                         &mField05, &mField07);
                mField00 = (f32)(dst->mFrame + (s32)mField00 % ret->mFrame);
                continue;
            }
        }
        if (lim <= mField00 && 0.0f < rate) {
            mField05 = mField06;
            mField07 = count;
            SchedEntry_PickRandom(entries, stride, (u8)(mField05 + mField07),
                                  &mField06, &count);
            u8 chan = ret->mChannel;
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
    CSchedEntry* elem = SchedEntryAt(entries, stride, mField05);
    mField00 += rate;
    return elem;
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
    u16* lo = &SchedEntryAt(entries, index, mField05)->mFrame;
    u16 hi = SchedEntryAt(entries, index, mField06)->mFrame;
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
        CSchedEntryVec3x3* ret = static_cast<CSchedEntryVec3x3*>(
            SchedEntry_PickRandom(base, 0x28, 0, &mField05, &mField07));
        mVecScale = ret->mV0;
        mVecPos = ret->mV1;
        mVecColor = ret->mV2;
        u8 idx = mField05 + mField07;
        u16 w = SchedEntryAt(base, 0x28, idx)->mFrame;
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
    CSchedEntryVec3x3* ret =
        static_cast<CSchedEntryVec3x3*>(ResolveElem(entries, 0x28, sched, step));
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x28);
    if (rate < 0.0f) {
        return;
    }
    CSchedEntryVec3x3* b = &ret[(mField06 - mField05) & 0xFF];
    CEVec3LerpPS(&mVecScale, &ret->mV0, &b->mV0, rate);
    CEVec3LerpPS(&mVecPos, &ret->mV1, &b->mV1, rate);
    CEVec3LerpPS(&mVecColor, &ret->mV2, &b->mV2, rate);
}

// Retail duplicate of InitVec28.
void CSchedAnimVec3x3::InitVec28B(u8* base) {
    mField00 = 0.0f;
    mFlags.raw = 0;
    mField05 = 0;
    mField07 = 1;
    mField06 = 1;
    if (base != NULL) {
        CSchedEntryVec3x3* ret = static_cast<CSchedEntryVec3x3*>(
            SchedEntry_PickRandom(base, 0x28, 0, &mField05, &mField07));
        mVecScale = ret->mV0;
        mVecPos = ret->mV1;
        mVecColor = ret->mV2;
        u8 idx = mField05 + mField07;
        u16 w = SchedEntryAt(base, 0x28, idx)->mFrame;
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
    CSchedEntryVec3x3* ret =
        static_cast<CSchedEntryVec3x3*>(ResolveElem(entries, 0x28, sched, step));
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x28);
    if (rate < 0.0f) {
        return;
    }
    CSchedEntryVec3x3* b = &ret[(mField06 - mField05) & 0xFF];
    CEVec3LerpPS(&mVecScale, &ret->mV0, &b->mV0, rate);
    CEVec3LerpPS(&mVecPos, &ret->mV1, &b->mV1, rate);
    CEVec3LerpPS(&mVecColor, &ret->mV2, &b->mV2, rate);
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
        CSchedEntryFrame2* first = static_cast<CSchedEntryFrame2*>(SchedEntryAt(base, 8, 0));
        mSlot0E = first->mA;
        mSlot0C = first->mB;
        if ((base != NULL ? SchedEntryParamsOf<CSchedFrame2Params>(base)->mRangeA : 0.0f) != 0.0f ||
            (base != NULL ? SchedEntryParamsOf<CSchedFrame2Params>(base)->mRangeB : 0.0f) != 0.0f) {
            mFlags.mBit04 = 1;
        }
        CSchedEntryFrame2* elem = static_cast<CSchedEntryFrame2*>(SchedEntryAt(base, 8, mField05));

        f32 d = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 scale;
        if (base != NULL) {
            scale = SchedEntryParamsOf<CSchedFrame2Params>(base)->mRangeA;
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
            scale = SchedEntryParamsOf<CSchedFrame2Params>(base)->mRangeB;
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
        if (SchedEntryAt(base, 8, idx)->mFrame != 0x4000) {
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
    CSchedEntryFrame2* ret = static_cast<CSchedEntryFrame2*>(SchedEntryAt(base, 8, mField05));
    s32 rdraw = ml::math::mtRand();
    f32 rnd = (f32)rdraw / 2147483600.0f - 0.5f;
    f32 scale;
    if (base != NULL) {
        scale = SchedEntryParamsOf<CSchedFrame2Params>(base)->mRangeA;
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
        scale = SchedEntryParamsOf<CSchedFrame2Params>(base)->mRangeB;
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
    CSchedEntryFrame2* ret =
        static_cast<CSchedEntryFrame2*>(ResolveElem(entries, 8, sched, step));
    if (ret != NULL) {
        f32 rate = FrameRate(entries, 8);
        if (!(rate < 0.0f)) {
            // Channel A: lerped toward the run-end element and scaled.
            f32 a1 = ret[mField06 - mField05].mA;
            f32 a0 = ret->mA;
            f32 a = rate * (a1 - a0) + a0;
            mSlot0E = __OSf32tou16(a * mRate14);
            // Channel B: lerped, scaled and rounded to 0.1 steps. Retail keeps
            // the quantized value in a stack slot it never reads back.
            f32 b1 = ret[mField06 - mField05].mB;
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
        CSchedEntrySpline* ret = static_cast<CSchedEntrySpline*>(
            SchedEntry_PickRandom(base, 0x14, 0, &mField05, &mField07));
        mPos = ret->mPos;
        // A zero header byte marks a fixed (non-deviating) entry.
        mFlags.mMode = (base != NULL ? SchedEntryParamsOf<CSchedSplineParams>(base)->mVary : 1) == 0;
        mValue = mFlags.mMode ? 0.0f : ret->mValue;
        f32 scale = base != NULL ? SchedEntryParamsOf<CSchedSplineParams>(base)->mDevScale : 0.0f;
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
        if (SchedEntryAt(base, 0x14, idx)->mFrame != 0x4000) {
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

// Spline-mode anim updater (0x14-stride entry blob). Two modes selected by
// the mode word at item+0x0C: modes 9-11 feed a four-point window around the
// resolved element to the spline evaluator EvalSpline; other values run
// the vector-advance path (lerp the +4 vector toward the frame-offset
// element, accumulate the +0x10/+0x14/+0x18 channels, and advance the
// +0x28 scalar channel with clamping against the element value).
void CSchedAnimSpline::UpdateSpline14(u8* entries, f32 step,
                   CSchedule* sched) {
    CSchedEntrySpline* ret =
        static_cast<CSchedEntrySpline*>(ResolveElem(entries, 0x14, sched, step));
    if (mSplineMode - 9 > 2) {
        // standard advance path
        if (ret != NULL) {
            f32 rate = FrameRate(entries, 0x14);
            if (rate < 0.0f) {
                return;
            }
            CEVec3LerpPS(&mPos, &ret->mPos, &ret[(u8)(mField06 - mField05)].mPos, rate);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&mPos,
                                (nw4r::math::VEC3*)&mPos,
                                (nw4r::math::VEC3*)&mDev);
            if (mFlags.mMode == 0) {
                f32 startF = ret->mValue;
                mValue =
                    rate * (ret[mField06 - mField05].mValue - startF) + startF;
            }
        }
        if (mFlags.mMode != 0) {
            CSchedEntrySpline* p = ret;
            if (p == NULL) {
                p = static_cast<CSchedEntrySpline*>(SchedEntryAt(entries, 0x14, mField05));
            }
            if (p[mField06 - mField05].mFrame < 0x4000) {
                f32 rate = FrameRate(entries, 0x14);
                if (rate < 0.0f) {
                    return;
                }
                f32 startF = p->mValue;
                CSchedEntrySpline* end = &p[mField06 - mField05];
                mValue += rate * (end->mValue - startF) + startF;
                if (mValue > end->mValue) {
                    mValue = end->mValue;
                }
            } else {
                mValue = mValue + p->mValue;
            }
        }
        return;
    }
    // spline path (modes 9-11)
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x14);
    CSchedEntrySpline* pts[4] = {ret - 1, ret, ret + 1, ret + 2};
    if (mField05 == 0) {
        pts[0] = ret;
    }
    if (pts[2]->mFrame == 0x4000) {
        pts[2]--;
        pts[3] = pts[2];
    }
    if (pts[3]->mFrame == 0x4000) {
        pts[3]--;
    }
    EvalSpline((ml::CVec3*)&mPos,
                  &mValue, (s32)mSplineMode, pts, rate);
}

// Spline evaluator over a four-point window `pts` at parameter `t`. Mode 9
// is a cubic Hermite blend of points 1..2 with Catmull-Rom tangents for both
// the position and the scalar channel; mode 10 blends the position the same
// way along a straight line (plain lerp of both channels); mode 11 steps
// from point 1 to point 2 at t = 1. `this` is not read in retail.
void CSchedAnimSpline::EvalSpline(ml::CVec3* outPos, f32* outVal,
                   s32 mode, CSchedEntrySpline** pts, f32 t) {
    if (mode == 9) {
        ml::CVec3 m0 = (pts[2]->mPos - pts[0]->mPos) * 0.5f;
        ml::CVec3 m1 = (pts[3]->mPos - pts[1]->mPos) * 0.5f;
        f32 t2 = t * t;
        f32 t3 = t2 * t;
        f32 h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
        f32 h10 = t3 - 2.0f * t2 + t;
        f32 h01 = -2.0f * t3 + 3.0f * t2;
        f32 h11 = t3 - t2;
        f32 dm0 = 0.5f * (pts[2]->mValue - pts[0]->mValue);
        f32 dm1 = 0.5f * (pts[3]->mValue - pts[1]->mValue);
        *outPos = pts[1]->mPos * h00 + m0 * h10 + pts[2]->mPos * h01 + m1 * h11;
        *outVal = pts[1]->mValue * h00 + dm0 * h10 + pts[2]->mValue * h01 + dm1 * h11;
    } else if (mode == 10) {
        *outPos = (pts[2]->mPos - pts[1]->mPos) * t + pts[1]->mPos;
        *outVal = pts[1]->mValue + t * (pts[2]->mValue - pts[1]->mValue);
    } else if (mode == 11) {
        if (t < 1.0f) {
            *outPos = pts[1]->mPos;
            *outVal = pts[1]->mValue;
        } else {
            *outPos = pts[2]->mPos;
            *outVal = pts[2]->mValue;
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
        CSchedEntryScalar* ret =
            static_cast<CSchedEntryScalar*>(SchedEntry_PickRandom(base, 8, 0, &mField05, &mField07));
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 range;
        if (base != NULL) {
            range = SchedEntryParamsOf<CSchedScalarParams>(base)->mRange;
        } else {
            range = 0.0f;
        }
        mScale = 1.0f - rnd * range;
        mValue = ret->mValue * mScale;
        u8 idx = mField05 + mField07;
        if (SchedEntryAt(base, 8, idx)->mFrame != 0x4000) {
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
    CSchedEntryScalar* arr =
        static_cast<CSchedEntryScalar*>(ResolveElem(entries, 8, sched, step));
    if (arr == NULL) {
        return;
    }
    f32 r = FrameRate(entries, 8);
    if (r < 0.0f) {
        return;
    }
    u8 lo = mField05;
    u8 hi = mField06;
    // Lerp between slot 0 and slot (hi-lo) of the float table, then scale
    // by the this's 0x0C factor (named temp keeps retail's fmuls order).
    f32 lerp = r * (arr[(u8)(hi - lo)].mValue - arr[0].mValue) + arr[0].mValue;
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
        CSchedEntrySlots* elem =
            static_cast<CSchedEntrySlots*>(SchedEntry_PickRandom(base, 8, 0, &mField05, &mField07));
        if (elem->mFrame != 0x4000) {
            mSlot0C = elem->mSlotA;
            mSlot0E = elem->mSlotB;
        }
        u8 idx = mField05 + mField07;
        u16 w = SchedEntryAt(base, 8, idx)->mFrame;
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
    CSchedEntrySlots* ret =
        static_cast<CSchedEntrySlots*>(ResolveElem(entries, 8, sched, step));
    if (ret != NULL) {
        if (mSlot0C != ret->mSlotA) {
            mSlot0C = ret->mSlotA;
        }
        if (mSlot0E != ret->mSlotB) {
            mSlot0E = ret->mSlotB;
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
        CSchedEntryVec4* ret = static_cast<CSchedEntryVec4*>(
            SchedEntry_PickRandom(base, 0x14, 0, &mField05, &mField07));
        if (ret->mFrame != 0x4000) {
            mQuad = ret->mVec;
            if (mQuad.x || mQuad.y) {
                mFlags.mMode |= 1;
            }
            if (mQuad.z || mQuad.w) {
                mFlags.mMode |= 2;
            }
            u8 idx = mField05 + mField07;
            u16 w = SchedEntryAt(base, 0x14, idx)->mFrame;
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
    CSchedEntryVec4* wide =
        static_cast<CSchedEntryVec4*>(ResolveElem(entries, 0x14, sched, step));
    if (wide == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x14);
    if (rate < 0.0f) {
        return;
    }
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
        CSchedEntryVec3* ret = static_cast<CSchedEntryVec3*>(
            SchedEntry_PickRandom(base, 0x10, 0, &mField05, &mField07));
        mScale.x = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mBase[0] : 1.0f;
        mScale.y = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mBase[1] : 1.0f;
        mScale.z = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mBase[2] : 1.0f;
        mVec = ret->mVec;
        // channel A
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 range;
        if (base != NULL) {
            range = SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[0];
        } else {
            range = 0.0f;
        }
        mRate.x = 1.0f - rnd * range;
        if ((base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[0] : 0.0f) > 0.0f) {
            mFlags.mBit04 = 1;
        }
        // channel B: reuse channel A's rate while the pre-scale is negative
        if ((base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[1] : -1.0f) < 0.0f) {
            mRate.y = mRate.x;
        } else {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[1];
            } else {
                range = -1.0f;
            }
            mRate.y = 1.0f - rnd * range;
            mFlags.mBit04 = 1;
        }
        // channel C: reuse channel A's rate while the pre-scale is negative
        if ((base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[2] : -1.0f) < 0.0f) {
            mRate.z = mRate.x;
        } else {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[2];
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
        u16 w = SchedEntryAt(base, 0x10, idx & 0xFF)->mFrame;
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
    CSchedEntryVec3* ret =
        static_cast<CSchedEntryVec3*>(ResolveElem(entries, 0x10, sched, step));
    if (ret != NULL) {
        f32 rate = FrameRate(entries, 0x10);
        if (rate < 0.0f) {
            return;
        }
        CEVec3LerpPS(&mVec, &ret->mVec,
                      &ret[(mField06 - mField05) & 0xFF].mVec,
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
        CSchedEntryVec3* ret = static_cast<CSchedEntryVec3*>(
            SchedEntry_PickRandom(base, 0x10, 0, &mField05, &mField07));
        mVel.x = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mBase[0] : 0.0f;
        mVel.y = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mBase[1] : 0.0f;
        mVel.z = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mBase[2] : 0.0f;
        mRange.x = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[0] : 0.0f;
        mRange.y = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[1] : 0.0f;
        mRange.z = base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[2] : 0.0f;
        mPos = ret->mVec;
        mMul = ml::CVec3::unit;
        if ((base != NULL ? SchedEntryParamsOf<CSchedVec3Params>(base)->mMode : 0) == 1) {
            CERand::randSignVec(&mMul);
        }
        if (mRange.x || mRange.y || mRange.z) {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[0];
            } else {
                range = 0.0f;
            }
            mRange.x = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[1];
            } else {
                range = 0.0f;
            }
            mRange.y = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedVec3Params>(base)->mRange[2];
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
        if (SchedEntryAt(base, 0x10, idx)->mFrame != 0x4000) {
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
    CSchedEntryVec3* ret =
        static_cast<CSchedEntryVec3*>(ResolveElem(entries, 0x10, sched, step));
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    switch (entries ? SchedEntryParamsOf<CSchedVec3Params>(entries)->mMode : 0) {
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
    CSchedEntryColor* ret = static_cast<CSchedEntryColor*>(
        SchedEntry_PickRandom(base, 0x10, 0, &mField05, &mField07));
    if ((base != NULL ? SchedEntryParamsOf<CSchedColorParams>(base)->mRange[0] : 0.0f) ||
        (base != NULL ? SchedEntryParamsOf<CSchedColorParams>(base)->mRange[1] : -1.0f) > 0.0f ||
        (base != NULL ? SchedEntryParamsOf<CSchedColorParams>(base)->mRange[2] : -1.0f) > 0.0f ||
        (base != NULL ? SchedEntryParamsOf<CSchedColorParams>(base)->mRange[3] : 0.0f)) {
        if ((base != NULL ? SchedEntryParamsOf<CSchedColorParams>(base)->mRange[1] : -1.0f) < 0.0f &&
            (base != NULL ? SchedEntryParamsOf<CSchedColorParams>(base)->mRange[2] : -1.0f) < 0.0f) {
            mKey.mRate.b = 1.0f;
            mKey.mRate.g = 1.0f;
            mKey.mRate.r = 1.0f;
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedColorParams>(base)->mRange[0];
            } else {
                range = 0.0f;
            }
            mGain = 1.0f - rnd * range;
        } else {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            f32 range;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedColorParams>(base)->mRange[0];
            } else {
                range = 0.0f;
            }
            mKey.mRate.r = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedColorParams>(base)->mRange[1];
            } else {
                range = -1.0f;
            }
            mKey.mRate.g = 1.0f - rnd * range;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
            if (base != NULL) {
                range = SchedEntryParamsOf<CSchedColorParams>(base)->mRange[2];
            } else {
                range = -1.0f;
            }
            mGain = 1.0f;
            mKey.mRate.b = 1.0f - rnd * range;
        }
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 range;
        if (base != NULL) {
            range = SchedEntryParamsOf<CSchedColorParams>(base)->mRange[3];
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
    mKey.mRgba.r = (u8)ret->mColor[0];
    mKey.mRgba.g = (u8)ret->mColor[1];
    mKey.mRgba.b = (u8)ret->mColor[2];
    mKey.mRgba.a = (u8)ret->mColor[3];
    mAlpha = ret->mAlpha;
    u8 idx = mField05 + mField07;
    u16 w = SchedEntryAt(base, 0x10, idx)->mFrame;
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

#include "monolib/core/code_804DEDA8_ps.inl"

// Advance the item's colour bytes at +0x1C and alpha at +0x20: lerp the
// selected 0x10-stride entry's four u16 channels toward the frame-span-th
// element at the current rate, store the bytes, then lerp its alpha float.
void CSchedAnimColor::AdvanceColor10(u8* entries, f32 step,
                   CSchedule* sched) {
    CSchedEntryColor* ret =
        static_cast<CSchedEntryColor*>(ResolveElem(entries, 0x10, sched, step));
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    CSchedEntryColor* b = &ret[mField06 - mField05];
    SchedAnim_AdvanceColor10PS(ret, b, rate, this);
    f32 cb = ret[mField06 - mField05].mAlpha;
    f32 ca = ret->mAlpha;
    mAlpha = ca + rate * (cb - ca);
}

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
        CSchedEntryVec3* elem = static_cast<CSchedEntryVec3*>(
            SchedEntry_PickRandom(base, 0x10, 0, &mField05, &mField07));
        mVecScale = elem->mVec;
        if (mVecScale.x || mVecScale.y || mVecScale.z) {
            mFlags.mMode = 1;
        }
        u8 idx = mField05 + mField07;
        u16 w = SchedEntryAt(base, 0x10, idx)->mFrame;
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
    CSchedEntryVec3* ret =
        static_cast<CSchedEntryVec3*>(ResolveElem(entries, 0x10, sched, step));
    if (ret == NULL) {
        return;
    }
    f32 rate = FrameRate(entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    CEVec3LerpPS(&mVecScale, &ret->mVec,
                  &ret[(mField06 - mField05) & 0xFF].mVec,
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
