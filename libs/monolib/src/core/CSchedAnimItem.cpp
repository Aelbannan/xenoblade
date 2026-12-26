#include <types.h>

#include <string.h>

#include "monolib/core/CSchedule.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/effect/CERot.hpp"

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/GX.h>

// Picks one of the consecutive elements that share the frame limit of element `start`.
// `*outIndex` is the element picked and `*outCount` the number of elements left from it to the
// next frame limit; both stay as they are at the terminator.
CSchedEntry* CSchedAnimItem::PickRandom(void* base, u32 stride, s32 start, u8* outIndex, u8* outCount) {
    s32 i;
    u16 first = SchedEntryAt(base, stride, start)->mFrame;
    CSchedEntry* result = SchedEntryAt(base, stride, start);
    if (first != SCHED_ENTRY_END) {
        s32 count = 1;
        i = start + 1;
        CSchedEntry* p = SchedEntryAt(base, stride, i);
        u16 v;
        while ((v = p->mFrame) != SCHED_ENTRY_END && v == first) {
            i++;
            count++;
            p = SchedEntryAt(base, stride, i);
        }
        if (count > 1) {
            s32 r = ml::math::mtRand(count);
            s32 idx = start + r;
            *outIndex = (u8)idx;
            result = SchedEntryAt(base, stride, idx);
            *outCount = (u8)(count - r);
        } else {
            *outIndex = (u8)start;
            *outCount = 1;
        }
    }
    return result;
}

// Steps the anim. When its frame reaches the limit of the next element, an element with a
// jump target (unless its channel mask holds the channel of the schedule) restarts the anim
// there. Without a jump the next element becomes the current one, and its channel byte can
// stop the schedule (0xFF) or select the channel of the schedule (bit 7 set: lowest set bit).
CSchedEntry* CSchedAnimItem::ResolveElem(void* entries,
                                     s32 stride, CSchedule* obj, f32 step) {
    if (!mFlags.mActive) {
        return nullptr;
    }
    if (mFlags.mFinished) {
        return nullptr;
    }
    for (;;) {
        u8 count = 1;
        CSchedEntry* ret = PickRandom(entries, stride, (u8)(mElem + mElemCount), &mNextElem, &count);
        s8 channel;
        bool jump;
        bool open;
        bool masked;
        u16 lim = ret->mFrame;
        u8 mask;
        u8 target;
        if (lim == SCHED_ENTRY_END) {
            mFlags.mFinished = 1;
            break;
        }
        if (lim <= mFrame) {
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
                mElem = target;
                CSchedEntry* dst = PickRandom(entries, stride, ret->mJump, &mElem, &mElemCount);
                mFrame = (f32)(dst->mFrame + (s32)mFrame % ret->mFrame);
                continue;
            }
        }
        if (lim <= mFrame && 0.0f < step) {
            mElem = mNextElem;
            mElemCount = count;
            PickRandom(entries, stride, (u8)(mElem + mElemCount), &mNextElem, &count);
            u8 chan = ret->mChannel;
            if (chan == 0xFF) {
                obj->mFlags.mStopped = 1;
            } else if ((chan & 0x80) != 0) {
                u32 i;
                for (i = 0; !((chan >> i) & 1); i++) {
                }
                obj->mChannel = (u8)(i + 1);
            }
        }
        break;
    }
    CSchedEntry* elem = SchedEntryAt(entries, stride, mElem);
    mFrame += step;
    return elem;
}

f32 CSchedAnimItem::BlendRatio(void* entries, s32 stride) {
    f32 result = 0.0f;
    u16* lo = &SchedEntryAt(entries, stride, mElem)->mFrame;
    u16 hi = SchedEntryAt(entries, stride, mNextElem)->mFrame;
    if (hi != SCHED_ENTRY_END) {
        f32 frame = mFrame - *lo;
        f32 span = (s32)(hi - *lo);
        if (result == span) {
            span = 1.0f;
        }
        f32 perFrame = 1.0f / span;
        if (frame) {
            result = frame * perFrame;
            if (result < 0.0f) {
                result = 0.0f;
            } else if (result > 1.0f) {
                result = 1.0f;
            }
        }
    }
    return result;
}

void CSchedAnimSource::init(CSchedEmitterParams* base) {
    reset();
    if (base != nullptr) {
        CSchedEntryEmitter* ret = static_cast<CSchedEntryEmitter*>(
            PickRandom(base, sizeof(CSchedEntryEmitter), 0, &mElem, &mElemCount));
        mPos = ret->mPos;
        mExtent = ret->mExtent;
        mRot = ret->mRot;
        start(base, sizeof(CSchedEntryEmitter));
    } else {
        mPos = mExtent = mRot = ml::CVec3::zero;
    }
}

void CSchedAnimSource::advance(CSchedEmitterParams* entries, f32 step, CSchedule* sched) {
    CSchedEntryEmitter* ret =
        static_cast<CSchedEntryEmitter*>(ResolveElem(entries, sizeof(CSchedEntryEmitter), sched, step));
    if (ret == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntryEmitter));
    if (ratio < 0.0f) {
        return;
    }
    CSchedEntryEmitter* b = &ret[(mNextElem - mElem) & 0xFF];
    CEVec3LerpPS(&mPos, &ret->mPos, &b->mPos, ratio);
    CEVec3LerpPS(&mExtent, &ret->mExtent, &b->mExtent, ratio);
    CEVec3LerpPS(&mRot, &ret->mRot, &b->mRot, ratio);
}

void CSchedAnimTarget::init(CSchedEmitterParams* base) {
    reset();
    if (base != nullptr) {
        CSchedEntryEmitter* ret = static_cast<CSchedEntryEmitter*>(
            PickRandom(base, sizeof(CSchedEntryEmitter), 0, &mElem, &mElemCount));
        mPos = ret->mPos;
        mExtent = ret->mExtent;
        mRot = ret->mRot;
        start(base, sizeof(CSchedEntryEmitter));
    } else {
        mPos = mExtent = mRot = ml::CVec3::zero;
    }
}

void CSchedAnimTarget::advance(CSchedEmitterParams* entries, f32 step, CSchedule* sched) {
    CSchedEntryEmitter* ret =
        static_cast<CSchedEntryEmitter*>(ResolveElem(entries, sizeof(CSchedEntryEmitter), sched, step));
    if (ret == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntryEmitter));
    if (ratio < 0.0f) {
        return;
    }
    CSchedEntryEmitter* b = &ret[(mNextElem - mElem) & 0xFF];
    CEVec3LerpPS(&mPos, &ret->mPos, &b->mPos, ratio);
    CEVec3LerpPS(&mExtent, &ret->mExtent, &b->mExtent, ratio);
    CEVec3LerpPS(&mRot, &ret->mRot, &b->mRot, ratio);
}

void CSchedAnimSpawn::init(CSchedSpawnParams* base) {
    reset();
    mCount = 1;
    mInterval = 1;
    mCountRate = 1.0f;
    mIntervalRate = 1.0f;
    if (base != nullptr) {
        CSchedEntrySpawn* first = static_cast<CSchedEntrySpawn*>(SchedEntryAt(base, sizeof(CSchedEntrySpawn), 0));
        mCount = first->mCount;
        mInterval = first->mInterval;
        if (CSchedSpawnParams::getCountRange(base) || CSchedSpawnParams::getIntervalRange(base)) {
            mFlags.mRandom = 1;
        }
        CSchedEntrySpawn* elem = static_cast<CSchedEntrySpawn*>(SchedEntryAt(base, sizeof(CSchedEntrySpawn), mElem));

        f32 d = ceRandomizer.randFHalf();
        f32 scale = CSchedSpawnParams::getCountRange(base);
        f32 t = 1.0f - d * scale;
        mCountRate = t;
        s32 v = (f32)elem->mCount * t;
        if ((u16)v != 0) {
            mCount = v;
        }

        d = ceRandomizer.randFHalf();
        scale = CSchedSpawnParams::getIntervalRange(base);
        t = 1.0f - d * scale;
        mIntervalRate = t;
        v = (f32)elem->mInterval * t;
        if ((u16)v != 0) {
            mInterval = v;
        }

        start(base, sizeof(CSchedEntrySpawn));
    }
}

// The interval is rounded down to tenths of a frame before it is truncated.
void CSchedAnimSpawn::advance(CSchedSpawnParams* entries, f32 step,
                   CSchedule* sched) {
    CSchedEntrySpawn* ret =
        static_cast<CSchedEntrySpawn*>(ResolveElem(entries, sizeof(CSchedEntrySpawn), sched, step));
    if (ret != nullptr) {
        f32 ratio = BlendRatio(entries, sizeof(CSchedEntrySpawn));
        if (!(ratio < 0.0f)) {
            f32 a = ml::math::lerp(ret->mCount, ret[mNextElem - mElem].mCount, ratio);
            mCount = __OSf32tou16(a * mCountRate);
            f32 v = ml::math::lerp(ret->mInterval, ret[mNextElem - mElem].mInterval, ratio);
            v *= mIntervalRate;
            f32 scaled = 10.0f * (0.001f + v);
            u16 q;
            OSf32tou16(&scaled, &q);
            mInterval = 0.1f * q;
        }
    }
}

void CSchedAnimSpawn::reroll(CSchedSpawnParams* base) {
    if (base == nullptr) {
        return;
    }
    if (!mFlags.mRandom) {
        return;
    }
    CSchedEntrySpawn* ret = static_cast<CSchedEntrySpawn*>(SchedEntryAt(base, sizeof(CSchedEntrySpawn), mElem));
    f32 rnd = ceRandomizer.randFHalf();
    f32 range = CSchedSpawnParams::getCountRange(base);
    mCountRate = 1.0f - rnd * range;
    s32 v = ret->mCount * mCountRate;
    if ((u16)v != 0) {
        mCount = v;
    }
    rnd = ceRandomizer.randFHalf();
    range = CSchedSpawnParams::getIntervalRange(base);
    mIntervalRate = 1.0f - rnd * range;
    v = ret->mInterval * mIntervalRate;
    if ((u16)v != 0) {
        mInterval = v;
    }
}

// The deviation is a random direction of the length given by the blob.
void CSchedAnimSpline::init(CSchedSplineParams* base, u32 mode) {
    reset();
    mSplineMode = mode;
    if (base != nullptr) {
        CSchedEntrySpline* ret = static_cast<CSchedEntrySpline*>(
            PickRandom(base, sizeof(CSchedEntrySpline), 0, &mElem, &mElemCount));
        mPos = ret->mPos;
        mFlags.mMode = CSchedSplineParams::isConstant(base) == 0;
        mValue = mFlags.mMode ? 0.0f : ret->mValue;
        f32 scale = CSchedSplineParams::getDevScale(base);
        if (scale > 0.0f) {
            CERand::randVec(&mDev);
            if (mDev.x * mDev.x + mDev.y * mDev.y + mDev.z * mDev.z == 0.0f) {
                mDev = ml::CVec3::zero;
            } else {
                PSVECNormalize(mDev, mDev);
            }
            mDev *= scale;
        } else {
            mDev = ml::CVec3::zero;
        }
        start(base, sizeof(CSchedEntrySpline));
    } else {
        mPos = mDev = ml::CVec3::zero;
        mValue = 0.0f;
    }
}

// The path types of CEffectObj follow a path through four neighbouring elements (evalSpline); the other types
// blend two elements and add the deviation. With mMode set the value grows by that of the elements, up to the
// next one's.
void CSchedAnimSpline::advance(CSchedSplineParams* entries, f32 step,
                   CSchedule* sched) {
    CSchedEntrySpline* ret =
        static_cast<CSchedEntrySpline*>(ResolveElem(entries, sizeof(CSchedEntrySpline), sched, step));
    if (mSplineMode - CEffectObj::TYPE_PATH_CURVE > 2) {
        if (ret != nullptr) {
            f32 ratio = BlendRatio(entries, sizeof(CSchedEntrySpline));
            if (ratio < 0.0f) {
                return;
            }
            CSchedEntrySpline* next = &ret[(mNextElem - mElem) & 0xFF];
            CEVec3LerpPS(&mPos, &ret->mPos, &next->mPos, ratio);
            nw4r::math::VEC3Add(mPos, mPos, mDev);
            if (mFlags.mMode == 0) {
                mValue = ml::math::lerp(ret->mValue, ret[mNextElem - mElem].mValue, ratio);
            }
        }
        if (mFlags.mMode != 0) {
            CSchedEntrySpline* p = ret;
            if (p == nullptr) {
                p = static_cast<CSchedEntrySpline*>(SchedEntryAt(entries, sizeof(CSchedEntrySpline), mElem));
            }
            if (p[mNextElem - mElem].mFrame < SCHED_ENTRY_END) {
                f32 ratio = BlendRatio(entries, sizeof(CSchedEntrySpline));
                if (ratio < 0.0f) {
                    return;
                }
                CSchedEntrySpline* end = &p[mNextElem - mElem];
                mValue += ml::math::lerp(p->mValue, end->mValue, ratio);
                if (mValue > end->mValue) {
                    mValue = end->mValue;
                }
            } else {
                mValue = mValue + p->mValue;
            }
        }
        return;
    }
    if (ret == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntrySpline));
    CSchedEntrySpline* pts[4] = {ret - 1, ret, ret + 1, ret + 2};
    if (mElem == 0) {
        pts[0] = ret;
    }
    if (pts[2]->mFrame == SCHED_ENTRY_END) {
        pts[2]--;
        pts[3] = pts[2];
    }
    if (pts[3]->mFrame == SCHED_ENTRY_END) {
        pts[3]--;
    }
    evalSpline(&mPos, &mValue, (s32)mSplineMode, pts, ratio);
}

// Point of a path at `t` between pts[1] and pts[2]. TYPE_PATH_CURVE is a Catmull-Rom spline,
// TYPE_PATH_LINES a straight line, TYPE_PATH_STEPS a step at t = 1.
void CSchedAnimSpline::evalSpline(ml::CVec3* outPos, f32* outVal,
                   s32 mode, CSchedEntrySpline** pts, f32 t) {
    if (mode == CEffectObj::TYPE_PATH_CURVE) {
        ml::CVec3 tangentStart = (pts[2]->mPos - pts[0]->mPos) * 0.5f;
        ml::CVec3 tangentEnd = (pts[3]->mPos - pts[1]->mPos) * 0.5f;
        f32 slopeStart = 0.5f * (pts[2]->mValue - pts[0]->mValue);
        f32 slopeEnd = 0.5f * (pts[3]->mValue - pts[1]->mValue);
        f32 tSq = t * t;
        f32 tCube = tSq * t;
        f32 h00 = 2.0f * tCube - 3.0f * tSq + 1.0f;
        f32 h10 = tCube - 2.0f * tSq + t;
        f32 h01 = -2.0f * tCube + 3.0f * tSq;
        f32 h11 = tCube - tSq;
        *outPos = pts[1]->mPos * h00 + tangentStart * h10 + pts[2]->mPos * h01 + tangentEnd * h11;
        *outVal = pts[1]->mValue * h00 + slopeStart * h10 + pts[2]->mValue * h01 + slopeEnd * h11;
    } else if (mode == CEffectObj::TYPE_PATH_LINES) {
        *outPos = (pts[2]->mPos - pts[1]->mPos) * t + pts[1]->mPos;
        *outVal = pts[1]->mValue + t * (pts[2]->mValue - pts[1]->mValue);
    } else if (mode == CEffectObj::TYPE_PATH_STEPS) {
        if (t < 1.0f) {
            *outPos = pts[1]->mPos;
            *outVal = pts[1]->mValue;
        } else {
            *outPos = pts[2]->mPos;
            *outVal = pts[2]->mValue;
        }
    }
}

void CSchedAnimScalar::init(CSchedScalarParams* base) {
    reset();
    if (base != nullptr) {
        CSchedEntryScalar* ret =
            static_cast<CSchedEntryScalar*>(PickRandom(base, sizeof(CSchedEntryScalar), 0, &mElem, &mElemCount));
        f32 rnd = ceRandomizer.randFHalf();
        f32 range = CSchedScalarParams::getRange(base);
        mScale = 1.0f - rnd * range;
        mValue = ret->mValue * mScale;
        start(base, sizeof(CSchedEntryScalar));
    } else {
        mValue = 0.0f;
        mScale = 1.0f;
    }
}

void CSchedAnimScalar::advance(CSchedScalarParams* entries, f32 step, CSchedule* sched) {
    CSchedEntryScalar* arr =
        static_cast<CSchedEntryScalar*>(ResolveElem(entries, sizeof(CSchedEntryScalar), sched, step));
    if (arr == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntryScalar));
    if (ratio < 0.0f) {
        return;
    }
    f32 value = ml::math::lerp(arr->mValue, arr[(u8)(mNextElem - mElem)].mValue, ratio);
    mValue = value * mScale;
}

void CSchedAnimSlots::init(CSchedSlotsParams* base) {
    reset();
    mSlotA = -1;
    mSlotB = -1;
    if (base != nullptr) {
        CSchedEntrySlots* elem =
            static_cast<CSchedEntrySlots*>(PickRandom(base, sizeof(CSchedEntrySlots), 0, &mElem, &mElemCount));
        if (elem->mFrame != SCHED_ENTRY_END) {
            mSlotA = elem->mSlotA;
            mSlotB = elem->mSlotB;
        }
        start(base, sizeof(CSchedEntrySlots));
    }
}

void CSchedAnimSlots::advance(CSchedSlotsParams* entries, f32 step, CSchedule* sched) {
    CSchedEntrySlots* ret =
        static_cast<CSchedEntrySlots*>(ResolveElem(entries, sizeof(CSchedEntrySlots), sched, step));
    if (ret != nullptr) {
        if (mSlotA != ret->mSlotA) {
            mSlotA = ret->mSlotA;
        }
        if (mSlotB != ret->mSlotB) {
            mSlotB = ret->mSlotB;
        }
    }
}

void CSchedAnimQuad::init(CSchedQuadParams* base) {
    reset();
    mQuad = ml::CVec4::zero;
    if (base != nullptr) {
        CSchedEntryVec4* ret = static_cast<CSchedEntryVec4*>(
            PickRandom(base, sizeof(CSchedEntryVec4), 0, &mElem, &mElemCount));
        if (ret->mFrame != SCHED_ENTRY_END) {
            mQuad = ret->mVec;
            if (mQuad.x || mQuad.y) {
                mFlags.mMode |= 1;
            }
            if (mQuad.z || mQuad.w) {
                mFlags.mMode |= 2;
            }
            start(base, sizeof(CSchedEntryVec4));
        } else {
            mFlags.mFinished = 1;
        }
    }
}

void CSchedAnimQuad::advance(CSchedQuadParams* entries, f32 step, CSchedule* sched) {
    CSchedEntryVec4* wide =
        static_cast<CSchedEntryVec4*>(ResolveElem(entries, sizeof(CSchedEntryVec4), sched, step));
    if (wide == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntryVec4));
    if (ratio < 0.0f) {
        return;
    }
    CEVec4LerpPS(&mQuad, &wide->mVec, &wide[mNextElem - mElem].mVec, ratio);
    u8 devXY = 0;
    if (mQuad.x || mQuad.y) {
        devXY = 1;
    }
    u8 modeZW;
    u8 modeXY;
    if (devXY != 0) {
        modeXY = mFlags.mMode | 1;
    } else {
        modeXY = mFlags.mMode & (u8)~1;
    }
    mFlags.mMode = modeXY;
    u8 devZW = (mQuad.z || mQuad.w) ? 1 : 0;
    if (devZW != 0) {
        modeZW = mFlags.mMode | 2;
    } else {
        modeZW = mFlags.mMode & 1;
    }
    mFlags.mMode = modeZW;
}

// A range below zero makes the channel follow the first one.
void CSchedAnimRandVec::init(CSchedRandVecParams* base) {
    reset();
    if (base != nullptr) {
        CSchedEntryVec3* ret = static_cast<CSchedEntryVec3*>(
            PickRandom(base, sizeof(CSchedEntryVec3), 0, &mElem, &mElemCount));
        mScale.x = CSchedRandVecParams::getScaleX(base);
        mScale.y = CSchedRandVecParams::getScaleY(base);
        mScale.z = CSchedRandVecParams::getScaleZ(base);
        mVec = ret->mVec;
        f32 rnd = ceRandomizer.randFHalf();
        f32 range = CSchedRandVecParams::getRangeX(base);
        mRate.x = 1.0f - rnd * range;
        if (CSchedRandVecParams::getRangeX(base) > 0.0f) {
            mFlags.mRandom = 1;
        }
        if (CSchedRandVecParams::getRangeY(base) < 0.0f) {
            mRate.y = mRate.x;
        } else {
            f32 rnd = ceRandomizer.randFHalf();
            f32 range = CSchedRandVecParams::getRangeY(base);
            mRate.y = 1.0f - rnd * range;
            mFlags.mRandom = 1;
        }
        if (CSchedRandVecParams::getRangeZ(base) < 0.0f) {
            mRate.z = mRate.x;
        } else {
            f32 rnd = ceRandomizer.randFHalf();
            f32 range = CSchedRandVecParams::getRangeZ(base);
            mRate.z = 1.0f - rnd * range;
            mFlags.mRandom = 1;
        }
        if (mFlags.mRandom == 1) {
            mScale.x *= mRate.x;
            mScale.y *= mRate.y;
            mScale.z *= mRate.z;
        }
        mVec.x *= mScale.x;
        mVec.y *= mScale.y;
        mVec.z *= mScale.z;
        start(base, sizeof(CSchedEntryVec3));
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

void CSchedAnimRandVec::advance(CSchedRandVecParams* entries, f32 step, CSchedule* sched) {
    CSchedEntryVec3* ret =
        static_cast<CSchedEntryVec3*>(ResolveElem(entries, sizeof(CSchedEntryVec3), sched, step));
    if (ret != nullptr) {
        f32 ratio = BlendRatio(entries, sizeof(CSchedEntryVec3));
        if (ratio < 0.0f) {
            return;
        }
        CEVec3LerpPS(&mVec, &ret->mVec, &ret[(mNextElem - mElem) & 0xFF].mVec, ratio);
        mVec.x = mVec.x * mScale.x;
        mVec.y = mVec.y * mScale.y;
        mVec.z = mVec.z * mScale.z;
    }
}

void CSchedAnimPosDir::init(CSchedPosDirParams* base, u8 negate) {
    reset();
    mNegate = negate;
    if (base != nullptr) {
        CSchedEntryVec3* ret = static_cast<CSchedEntryVec3*>(
            PickRandom(base, sizeof(CSchedEntryVec3), 0, &mElem, &mElemCount));
        mOffset.x = CSchedPosDirParams::getOffsetX(base);
        mOffset.y = CSchedPosDirParams::getOffsetY(base);
        mOffset.z = CSchedPosDirParams::getOffsetZ(base);
        mRate.x = CSchedPosDirParams::getRangeX(base);
        mRate.y = CSchedPosDirParams::getRangeY(base);
        mRate.z = CSchedPosDirParams::getRangeZ(base);
        mRot = ret->mVec;
        mSign = ml::CVec3::unit;
        if (CSchedPosDirParams::getMode(base) == CSchedPosDirParams::MODE_LERP_SIGNED) {
            CERand::randSignVec(&mSign);
        }
        if (mRate.x || mRate.y || mRate.z) {
            f32 rnd = ceRandomizer.randFHalf();
            f32 range = CSchedPosDirParams::getRangeX(base);
            mRate.x = 1.0f - rnd * range;
            rnd = ceRandomizer.randFHalf();
            range = CSchedPosDirParams::getRangeY(base);
            mRate.y = 1.0f - rnd * range;
            rnd = ceRandomizer.randFHalf();
            range = CSchedPosDirParams::getRangeZ(base);
            mRate.z = 1.0f - rnd * range;
            mOffset.x *= mRate.x;
            mOffset.y *= mRate.y;
            mOffset.z *= mRate.z;
            mFlags.mRandom = 1;
        }
        nw4r::math::VEC3Add(mRot, mRot, mOffset);
        if (mNegate != 0) {
            nw4r::math::VEC3Scale(mRot, mRot, -1.0f);
        }
        start(base, sizeof(CSchedEntryVec3));
    } else {
        mRot.z = 0.0f;
        mRot.y = 0.0f;
        mRot.x = 0.0f;
        mOffset.z = 0.0f;
        mOffset.y = 0.0f;
        mOffset.x = 0.0f;
        mRate.z = 1.0f;
        mRate.y = 1.0f;
        mRate.x = 1.0f;
    }
}

void CSchedAnimPosDir::advance(CSchedPosDirParams* entries, f32 step,
                   CSchedule* sched) {
    CSchedEntryVec3* ret =
        static_cast<CSchedEntryVec3*>(ResolveElem(entries, sizeof(CSchedEntryVec3), sched, step));
    if (ret == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntryVec3));
    if (ratio < 0.0f) {
        return;
    }
    switch (CSchedPosDirParams::getMode(entries)) {
    case CSchedPosDirParams::MODE_LERP: {
        CSchedEntryVec3* next = &ret[(mNextElem - mElem) & 0xFF];
        CEVec3LerpPS(&mRot, &ret->mVec, &next->mVec, ratio);
        nw4r::math::VEC3Add(mRot, mRot, mOffset);
        break;
    }
    case CSchedPosDirParams::MODE_LERP_SIGNED: {
        CSchedEntryVec3* next = &ret[(mNextElem - mElem) & 0xFF];
        CEVec3LerpPS(&mRot, &ret->mVec, &next->mVec, ratio);
        mRot.x *= mSign.x;
        mRot.y *= mSign.y;
        mRot.z *= mSign.z;
        nw4r::math::VEC3Add(mRot, mRot, mOffset);
        break;
    }
    case CSchedPosDirParams::MODE_ADD:
        if (mNegate != 0) {
            nw4r::math::VEC3Scale(mRot, mRot, -1.0f);
        }
        mRot += ret[mNextElem - mElem].mVec * step;
        break;
    }
    if (mNegate != 0) {
        nw4r::math::VEC3Scale(mRot, mRot, -1.0f);
    }
}

void CSchedAnimColor::init(CSchedColorParams* base) {
    reset();
    if (base != nullptr) {
    CSchedEntryColor* ret = static_cast<CSchedEntryColor*>(
        PickRandom(base, sizeof(CSchedEntryColor), 0, &mElem, &mElemCount));
    if (CSchedColorParams::getRangeR(base) ||
        CSchedColorParams::getRangeG(base) > 0.0f ||
        CSchedColorParams::getRangeB(base) > 0.0f ||
        CSchedColorParams::getRangeA(base)) {
        if (CSchedColorParams::getRangeG(base) < 0.0f && CSchedColorParams::getRangeB(base) < 0.0f) {
            mKey.mRate.b = 1.0f;
            mKey.mRate.g = 1.0f;
            mKey.mRate.r = 1.0f;
            f32 rnd = ceRandomizer.randFHalf();
            f32 range = CSchedColorParams::getRangeR(base);
            mGain = 1.0f - rnd * range;
        } else {
            f32 rnd = ceRandomizer.randFHalf();
            f32 range = CSchedColorParams::getRangeR(base);
            mKey.mRate.r = 1.0f - rnd * range;
            rnd = ceRandomizer.randFHalf();
            range = CSchedColorParams::getRangeG(base);
            mKey.mRate.g = 1.0f - rnd * range;
            rnd = ceRandomizer.randFHalf();
            range = CSchedColorParams::getRangeB(base);
            mGain = 1.0f;
            mKey.mRate.b = 1.0f - rnd * range;
        }
        f32 rnd = ceRandomizer.randFHalf();
        f32 range = CSchedColorParams::getRangeA(base);
        mKey.mRate.a = 1.0f - rnd * range;
        mFlags.mRandom = 1;
    } else {
        mGain = 1.0f;
        mKey.mRate.a = 1.0f;
        mKey.mRate.b = 1.0f;
        mKey.mRate.g = 1.0f;
        mKey.mRate.r = 1.0f;
    }
    mKey.mRgba.r = (u8)ret->mColor[0];
    mKey.mRgba.g = (u8)ret->mColor[1];
    mKey.mRgba.b = (u8)ret->mColor[2];
    mKey.mRgba.a = (u8)ret->mColor[3];
    mAlpha = ret->mAlpha;
    start(base, sizeof(CSchedEntryColor));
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

#include "monolib/core/CSchedAnimColor_ps.inl"

void CSchedAnimColor::advance(CSchedColorParams* entries, f32 step,
                   CSchedule* sched) {
    CSchedEntryColor* ret =
        static_cast<CSchedEntryColor*>(ResolveElem(entries, sizeof(CSchedEntryColor), sched, step));
    if (ret == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntryColor));
    if (ratio < 0.0f) {
        return;
    }
    SchedAnim_AdvanceColor10PS(ret, &ret[mNextElem - mElem], ratio, this);
    f32 cb = ret[mNextElem - mElem].mAlpha;
    f32 ca = ret->mAlpha;
    mAlpha = ca + ratio * (cb - ca);
}

static inline f32 SchedAnim_Clampf(f32 x, f32 lo, f32 hi) {
    return (x >= lo) ? ((x <= hi) ? x : hi) : lo;
}

// Applies the random rates, the caller's tint and the value gains. The result is a shared
// scratch colour.
GXColor* CSchedAnimColor::getTintedColor(const ml::CCol4* tint) {
    ml::CCol4 col;
    HueSplitOut hsv;
    if (tint != nullptr) {
        SchedAnim_TintMulPS(this, tint, &col);
    } else {
        SchedAnim_RateMulPS(this, &col);
    }
    col.r = SchedAnim_Clampf(col.r, 0.0f, 255.0f);
    col.g = SchedAnim_Clampf(col.g, 0.0f, 255.0f);
    col.b = SchedAnim_Clampf(col.b, 0.0f, 255.0f);
    col.a = SchedAnim_Clampf(col.a, 0.0f, 255.0f);
    RgbToHsv(&hsv, (const ml::CVec3*)&col, 255.0f);
    hsv.mValue = mGain * (hsv.mValue * mAlpha);
    hsv.mValue = SchedAnim_Clampf(hsv.mValue, 0.0f, 1.0f);
    HsvToRgb((ml::CVec3*)&col, (const ml::CVec3*)&hsv, 255.0f);
    OSf32tou8(&col.r, &sSchedScratch.r);
    OSf32tou8(&col.g, &sSchedScratch.g);
    OSf32tou8(&col.b, &sSchedScratch.b);
    OSf32tou8(&col.a, &sSchedScratch.a);
    return &sSchedScratch;
}

void CSchedAnimScale::init(CSchedScaleParams* base) {
    reset();
    if (base != nullptr) {
        CSchedEntryVec3* elem = static_cast<CSchedEntryVec3*>(
            PickRandom(base, sizeof(CSchedEntryVec3), 0, &mElem, &mElemCount));
        mOffset = elem->mVec;
        if (mOffset.x || mOffset.y || mOffset.z) {
            mFlags.mMode = 1;
        }
        start(base, sizeof(CSchedEntryVec3));
    } else {
        mOffset = ml::CVec3::zero;
    }
}

void CSchedAnimScale::advance(CSchedScaleParams* entries, f32 step, CSchedule* sched) {
    CSchedEntryVec3* ret =
        static_cast<CSchedEntryVec3*>(ResolveElem(entries, sizeof(CSchedEntryVec3), sched, step));
    if (ret == nullptr) {
        return;
    }
    f32 ratio = BlendRatio(entries, sizeof(CSchedEntryVec3));
    if (ratio < 0.0f) {
        return;
    }
    CEVec3LerpPS(&mOffset, &ret->mVec, &ret[(mNextElem - mElem) & 0xFF].mVec, ratio);
    u8 flag = false;
    if (mOffset.x || mOffset.y || mOffset.z) {
        flag = true;
    }
    mFlags.mMode = flag;
}

// RGB (0 to `div`) to hue, saturation and value. Hue and saturation are left alone when
// they are undefined.
void CSchedAnimColor::RgbToHsv(HueSplitOut* out, const ml::CVec3* src, f32 div) {
    f32 ch[3];
    ch[0] = src->x / div;
    ch[1] = src->y / div;
    ch[2] = src->z / div;
    f32 mx = (ch[0] <= ch[1]) ? ((ch[1] <= ch[2]) ? ch[2] : ch[1])
                              : ((ch[0] <= ch[2]) ? ch[2] : ch[0]);
    f32 mn = (ch[0] >= ch[1]) ? ((ch[1] >= ch[2]) ? ch[2] : ch[1])
                              : ((ch[0] >= ch[2]) ? ch[2] : ch[0]);
    out->mValue = mx;
    if (0.0f == mx) {
        return;
    }
    out->mSaturation = (mx - mn) / mx;
    if (out->mSaturation == 0.0f) {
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
