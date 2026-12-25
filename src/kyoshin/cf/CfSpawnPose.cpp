#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "monolib/math/MathConstants.hpp"
#include "monolib/scn/code_804BD8E8.hpp"  // ScnColi_* ground-ray queries
#include <nw4r/math/math_triangular.h>

using cf::CfSpawnPose;

CfSpawnPose::CfSpawnPose(const ml::CVec3& pos, f32 angle, int type, int index, f32 spacing, f32 minRadius) {
    mPos = pos;
    mAngle = angle;
    mType = type;
    mIndex = index;
    mSpacing = spacing;
    mMinRadius = minRadius;
    if (index <= 0) {
        mIndex = 1;
    }
    mProbeDepth = 0.0f;
    mOnWater = 0;
    mSettle = 1;
    mCheckSlope = 0;
}

// 0x38: dispatch the pose routine selected by the info record's move-type
// index through the retail ptmf table (r12 = &entry, r3 = info, r4 = arg).
int cf::CfSpawnPose::place(ml::CVec3* poseArg) {
    typedef int (cf::CfSpawnPose::*PoseFn)(ml::CVec3*);
    static PoseFn sPoseFns[] = {
        &CfSpawnPose::placeAtCentre,    &CfSpawnPose::placeRandomly,
        &CfSpawnPose::placeBeside,      &CfSpawnPose::placeBehind,
        &CfSpawnPose::placeBehindRight, &CfSpawnPose::placeBehindLeft,
        &CfSpawnPose::placeInWedge,     &CfSpawnPose::placeInPairs,
        &CfSpawnPose::placeInDiamond,
    };
    return (this->*sPoseFns[mType])(poseArg);
}

// Settle a spawn pose onto the ground: cast a vertical ray down from just
// above the pose and pick the floor hit to stand on -- the highest upward
// floor within reach of the pose height, or failing that the nearest one.
// A hit on a flagged (0x40000) floor wins when nothing else was found, or
// when it lies within 0.1 below the chosen floor; either way the record is
// marked grounded. With slope checking on, a floor whose slope row tilts
// too far rejects the pose. Returns whether the pose is usable.
int cf::CfSpawnPose::settleOnGround(ml::CVec3* pos) {
    if (mSettle != 0) {
    f32 slope[3];
    ml::CVec3 start = *pos + ml::CVec3(0.0f, 4.0f, 0.0f);
    if (ScnColi_QueryVertical(&start, -8.0f - mProbeDepth, 0.7071f, 0x4A05, 0, 1) != 0) {
    f32 bestDist;
    f32 bestY;
    f32 floorY;
    f32 reachY;
    f32 flaggedDist;
    f32 flaggedY;
    int flaggedHit;
    int hit;
    bestDist = 10000.0f;
    flaggedHit = 0;
    bestY = pos->y;
    hit = 0;
    flaggedDist = bestDist;
    flaggedY = bestY;
    floorY = bestY - 100.0f;
    reachY = 2.0f + bestY;
    for (int i = 0; i < ScnColi_GetHitCount(); i++) {
        if (ScnColi_GetHitNormal(i)->y > 0.0f) {
            f32 dist = ml::math::abs(ScnColi_GetHitPos(i)->y - pos->y);
            if (ScnColi_HitHasFlag(0x40000, i) != 0) {
                if (flaggedDist >= dist) {
                    flaggedDist = dist;
                    flaggedY = ScnColi_GetHitPos(i)->y;
                    flaggedHit = i + 1;
                }
            } else if (floorY < ScnColi_GetHitPos(i)->y && ScnColi_GetHitPos(i)->y <= reachY) {
                bestDist = dist;
                bestY = ScnColi_GetHitPos(i)->y;
                hit = i + 1;
                floorY = bestY;
            } else if (bestDist >= dist) {
                bestDist = dist;
                bestY = ScnColi_GetHitPos(i)->y;
                hit = i + 1;
                floorY = bestY;
            }
        }
    }
    pos->y = bestY;
    if (flaggedHit != 0) {
        if (hit == 0) {
            mOnWater = 1;
            hit = flaggedHit;
            pos->y = flaggedY;
            mFloorY = flaggedY - 100.0f;
        } else if (flaggedDist < bestDist) {
            hit = flaggedHit;
            if (bestY - flaggedY <= 0.1f) {
                mOnWater = 1;
                pos->y = flaggedY;
                mFloorY = bestY;
            }
        }
    }
    if (mCheckSlope != 0 && hit != 0) {
        if (ScnColi_GetHitScroll(slope, hit - 1) != 0) {
            if (0.1f * 0.1f <= slope[0] * slope[0] + slope[2] * slope[2]) {
                return 0;
            }
        }
    }
    return 1;
    }
    return 0;
    }
    return 1;
}

// nw4r SinRad/CosRad trig plus the spawn-angle constants (pi/4 offset,
// 2^52+2^31 signed int->double magic).

int cf::CfSpawnPose::placeAtCentre(ml::CVec3* out) {
    *out = mPos;
    return settleOnGround(out);
}

// 0x144: pose variant driven by the 0x14 count: the mod-360 remainder with the
// 0x8066A210 scale feeds the angle, the mod-100 remainder with the 0x80667B4C
// scale scales the radius (plus the 0x20 offset), and the rotated offset is
// accumulated onto the copied dst position x/z.
int cf::CfSpawnPose::placeRandomly(ml::CVec3* out) {
    f32 angle = mAngle + ml::math::degToRad(mIndex % 360);
    f32 rad = 0.01f * (mIndex % 100) * mSpacing + mMinRadius;
    *out = mPos;
    out->x += rad * nw4r::math::SinRad(angle);
    out->z += rad * nw4r::math::CosRad(angle);
    return settleOnGround(out);
}

// 0x120: pose A uses the pi/2 offset and a radius derived from the halved
// (mIndex-1) step; odd mIndex adds the rotated offset, even subtracts it.
int cf::CfSpawnPose::placeBeside(ml::CVec3* out) {
    *out = mPos;
    s32 n = mIndex;
    f32 radius = (f32)((n - 1) >> 1) * mSpacing + mSpacing;
    f32 angle = mAngle + ml::halfpi;
    if ((n & 1) != 0) {
        out->x += radius * nw4r::math::SinRad(angle);
        out->z += radius * nw4r::math::CosRad(angle);
    } else {
        out->x -= radius * nw4r::math::SinRad(angle);
        out->z -= radius * nw4r::math::CosRad(angle);
    }
    return settleOnGround(out);
}

// 0xC8: pose rotation without the angle offset -- the trig argument is just
// the mAngle angle, the radius is mIndex * mSpacing, both
// components subtract, then the party-collision probe.
int cf::CfSpawnPose::placeBehind(ml::CVec3* out) {
    *out = mPos;
    f32 radius = (f32)mIndex * mSpacing;
    out->x -= radius * nw4r::math::SinRad(mAngle);
    out->z -= radius * nw4r::math::CosRad(mAngle);
    return settleOnGround(out);
}

// 0xDC: copy the record, then rotate the copied position about the +0x18
// angle (pi/4 offset) by the mIndex * mSpacing radius, and
// probe the party collision state.
int cf::CfSpawnPose::placeBehindRight(ml::CVec3* out) {
    *out = mPos;  // only the 12-byte position (word moves, second word first)
    f32 radius = (f32)mIndex * mSpacing;
    f32 angle = mAngle + ml::quarterpi;
    out->x -= radius * nw4r::math::SinRad(angle);
    out->z -= radius * nw4r::math::CosRad(angle);
    return settleOnGround(out);
}

// 0xDC: placeBehindRight with the pi/4 offset subtracted instead of added.
int cf::CfSpawnPose::placeBehindLeft(ml::CVec3* out) {
    *out = mPos;
    f32 radius = (f32)mIndex * mSpacing;
    f32 angle = mAngle - ml::quarterpi;
    out->x -= radius * nw4r::math::SinRad(angle);
    out->z -= radius * nw4r::math::CosRad(angle);
    return settleOnGround(out);
}

// 0x12C: pose D keeps the halved (mIndex-1) radius, but the pi/4 offset is
// added for odd (mIndex-1) and subtracted otherwise; both arms subtract.
int cf::CfSpawnPose::placeInWedge(ml::CVec3* out) {
    *out = mPos;
    s32 m = mIndex - 1;
    f32 radius = (f32)(m >> 1) * mSpacing + mSpacing;
    if ((m & 1) != 0) {
        f32 angle = mAngle + ml::quarterpi;
        out->x -= radius * nw4r::math::SinRad(angle);
        out->z -= radius * nw4r::math::CosRad(angle);
    } else {
        f32 angle = mAngle - ml::quarterpi;
        out->x -= radius * nw4r::math::SinRad(angle);
        out->z -= radius * nw4r::math::CosRad(angle);
    }
    return settleOnGround(out);
}

// 0x13C: pose variant that subtracts half the step always and adds the
// pi/2-offset rotation only when mIndex bit 0 is set.
int cf::CfSpawnPose::placeInPairs(ml::CVec3* out) {
    *out = mPos;
    f32 dx = 0.0f;
    f32 dz = 0.0f;
    if ((mIndex & 1) != 0) {
        f32 a = mAngle + ml::halfpi;
        dx += mSpacing * nw4r::math::SinRad(a);
        dz += mSpacing * nw4r::math::CosRad(a);
    }
    f32 rad = (f32)(mIndex >> 1) * mSpacing;
    dx -= rad * nw4r::math::SinRad(mAngle);
    dz -= rad * nw4r::math::CosRad(mAngle);
    out->x += dx;
    out->z += dz;
    return settleOnGround(out);
}

// 0x198: the step-count pose variant. The (mIndex - 1) modulo 3 picks the
// angle nudge (minus pi/4, plus pi/4) and, for the remaining case, normalises
// the radius to its (rad, rad) 2-vector magnitude through the nw4r FrSqrt
// helper. The radius is then scaled by (m / 3) + 1 and the rotated offset is
// subtracted from the destination x/z before the party probe.

int cf::CfSpawnPose::placeInDiamond(ml::CVec3* out) {
    *out = mPos;
    f32 rad, ang;
    ang = mAngle;
    rad = mSpacing;
    s32 m = (mIndex - 1) % 3;
    if (m == 0) {
        ang -= ml::quarterpi;
    } else if (m == 1) {
        ang += ml::quarterpi;
    } else {
        rad = nw4r::math::FSqrt(rad * rad + rad * rad);
    }
    rad = (f32)((mIndex - 1) / 3) * rad + rad;
    out->x -= rad * nw4r::math::SinRad(ang);
    out->z -= rad * nw4r::math::CosRad(ang);
    return settleOnGround(out);
}
