#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "monolib/math/MathConstants.hpp"
#include "monolib/scn/code_804BD8E8.hpp"  // ScnRes_* ground-ray queries
#include <nw4r/math/math_triangular.h>

using cf::CfSpawnPose;

void CfSpawnPose::InitRecord(const ml::CVec3* pos, float f1, int poseIdx, int count, float f2, float f3) {
    mPos = *pos;
    field_18 = f1;
    field_0C = poseIdx;
    field_14 = count;
    field_1C = f2;
    field_20 = f3;
    if (count <= 0) {
        field_14 = 1;
    }
    field_28 = 0.0f;
    field_2C = 0;
    field_2D = 1;
    field_2E = 0;
}

// 0x38: dispatch the pose routine selected by the info record's move-type
// index through the retail ptmf table (r12 = &entry, r3 = info, r4 = arg).
int cf::CfSpawnPose::ComputeSpawnPose(ml::CVec3* poseArg) {
    typedef int (cf::CfSpawnPose::*PoseFn)(ml::CVec3*);
    static PoseFn sPoseFns[] = {
        &CfSpawnPose::CopyHeaderAndLoad,        &CfSpawnPose::ComputeSpawnPoseModulo,
        &CfSpawnPose::ComputeSpawnPoseA,        &CfSpawnPose::ComputeSpawnPoseDirect,
        &CfSpawnPose::ComputeSpawnPoseB,        &CfSpawnPose::ComputeSpawnPoseC,
        &CfSpawnPose::ComputeSpawnPoseD,        &CfSpawnPose::ComputeSpawnPoseStaggered,
        &CfSpawnPose::ComputeSpawnPoseFull,
    };
    return (this->*sPoseFns[field_0C])(poseArg);
}

// Settle a spawn pose onto the ground: cast a vertical ray down from just
// above the pose and pick the floor hit to stand on -- the highest upward
// floor within reach of the pose height, or failing that the nearest one.
// A hit on a flagged (0x40000) floor wins when nothing else was found, or
// when it lies within 0.1 below the chosen floor; either way the record is
// marked grounded. With slope checking on, a floor whose slope row tilts
// too far rejects the pose. Returns whether the pose is usable.
int cf::CfSpawnPose::ProbePartyCollisions(ml::CVec3* pos) {
    if (field_2D != 0) {
    f32 slope[3];
    ml::CVec3 start = *pos + ml::CVec3(0.0f, 4.0f, 0.0f);
    if (ScnRes_VertRayForward_E398(&start, -8.0f - field_28, 0.7071f, 0x4A05, 0, 1) != 0) {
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
    for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
        if (ScnRes_GetEntryHead2_E520(i)->y > 0.0f) {
            f32 dist = ml::math::abs(ScnRes_GetEntryPtr_E50C(i)->y - pos->y);
            if (ScnRes_EntryFlagThunk_E5A4(0x40000, i) != 0) {
                if (flaggedDist >= dist) {
                    flaggedDist = dist;
                    flaggedY = ScnRes_GetEntryPtr_E50C(i)->y;
                    flaggedHit = i + 1;
                }
            } else if (floorY < ScnRes_GetEntryPtr_E50C(i)->y && ScnRes_GetEntryPtr_E50C(i)->y <= reachY) {
                bestDist = dist;
                bestY = ScnRes_GetEntryPtr_E50C(i)->y;
                hit = i + 1;
                floorY = bestY;
            } else if (bestDist >= dist) {
                bestDist = dist;
                bestY = ScnRes_GetEntryPtr_E50C(i)->y;
                hit = i + 1;
                floorY = bestY;
            }
        }
    }
    pos->y = bestY;
    if (flaggedHit != 0) {
        if (hit == 0) {
            field_2C = 1;
            hit = flaggedHit;
            pos->y = flaggedY;
            field_24 = flaggedY - 100.0f;
        } else if (flaggedDist < bestDist) {
            hit = flaggedHit;
            if (bestY - flaggedY <= 0.1f) {
                field_2C = 1;
                pos->y = flaggedY;
                field_24 = bestY;
            }
        }
    }
    if (field_2E != 0 && hit != 0) {
        if (ScnRes_FetchScaleRow_E53C(slope, hit - 1) != 0) {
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

int cf::CfSpawnPose::CopyHeaderAndLoad(ml::CVec3* out) {
    *out = mPos;
    return ProbePartyCollisions(out);
}

// 0x144: pose variant driven by the 0x14 count: the mod-360 remainder with the
// 0x8066A210 scale feeds the angle, the mod-100 remainder with the 0x80667B4C
// scale scales the radius (plus the 0x20 offset), and the rotated offset is
// accumulated onto the copied dst position x/z.
int cf::CfSpawnPose::ComputeSpawnPoseModulo(ml::CVec3* out) {
    f32 angle = field_18 + ml::math::degToRad(field_14 % 360);
    f32 rad = 0.01f * (field_14 % 100) * field_1C + field_20;
    *out = mPos;
    out->x += rad * nw4r::math::SinRad(angle);
    out->z += rad * nw4r::math::CosRad(angle);
    return ProbePartyCollisions(out);
}

// 0x120: pose A uses the pi/2 offset and a radius derived from the halved
// (field_14-1) step; odd field_14 adds the rotated offset, even subtracts it.
int cf::CfSpawnPose::ComputeSpawnPoseA(ml::CVec3* out) {
    *out = mPos;
    s32 n = field_14;
    f32 radius = (f32)((n - 1) >> 1) * field_1C + field_1C;
    f32 angle = field_18 + ml::halfpi;
    if ((n & 1) != 0) {
        out->x += radius * nw4r::math::SinRad(angle);
        out->z += radius * nw4r::math::CosRad(angle);
    } else {
        out->x -= radius * nw4r::math::SinRad(angle);
        out->z -= radius * nw4r::math::CosRad(angle);
    }
    return ProbePartyCollisions(out);
}

// 0xC8: pose rotation without the angle offset -- the trig argument is just
// the field_18 angle, the radius is field_14 * field_1C, both
// components subtract, then the party-collision probe.
int cf::CfSpawnPose::ComputeSpawnPoseDirect(ml::CVec3* out) {
    *out = mPos;
    f32 radius = (f32)field_14 * field_1C;
    out->x -= radius * nw4r::math::SinRad(field_18);
    out->z -= radius * nw4r::math::CosRad(field_18);
    return ProbePartyCollisions(out);
}

// 0xDC: copy the record, then rotate the copied position about the +0x18
// angle (pi/4 offset) by the field_14 * field_1C radius, and
// probe the party collision state.
int cf::CfSpawnPose::ComputeSpawnPoseB(ml::CVec3* out) {
    *out = mPos;  // only the 12-byte position (word moves, second word first)
    f32 radius = (f32)field_14 * field_1C;
    f32 angle = field_18 + ml::quarterpi;
    out->x -= radius * nw4r::math::SinRad(angle);
    out->z -= radius * nw4r::math::CosRad(angle);
    return ProbePartyCollisions(out);
}

// 0xDC: ComputeSpawnPoseB with the pi/4 offset subtracted instead of added.
int cf::CfSpawnPose::ComputeSpawnPoseC(ml::CVec3* out) {
    *out = mPos;
    f32 radius = (f32)field_14 * field_1C;
    f32 angle = field_18 - ml::quarterpi;
    out->x -= radius * nw4r::math::SinRad(angle);
    out->z -= radius * nw4r::math::CosRad(angle);
    return ProbePartyCollisions(out);
}

// 0x12C: pose D keeps the halved (field_14-1) radius, but the pi/4 offset is
// added for odd (field_14-1) and subtracted otherwise; both arms subtract.
int cf::CfSpawnPose::ComputeSpawnPoseD(ml::CVec3* out) {
    *out = mPos;
    s32 m = field_14 - 1;
    f32 radius = (f32)(m >> 1) * field_1C + field_1C;
    if ((m & 1) != 0) {
        f32 angle = field_18 + ml::quarterpi;
        out->x -= radius * nw4r::math::SinRad(angle);
        out->z -= radius * nw4r::math::CosRad(angle);
    } else {
        f32 angle = field_18 - ml::quarterpi;
        out->x -= radius * nw4r::math::SinRad(angle);
        out->z -= radius * nw4r::math::CosRad(angle);
    }
    return ProbePartyCollisions(out);
}

// 0x13C: pose variant that subtracts half the step always and adds the
// pi/2-offset rotation only when field_14 bit 0 is set.
int cf::CfSpawnPose::ComputeSpawnPoseStaggered(ml::CVec3* out) {
    *out = mPos;
    f32 dx = 0.0f;
    f32 dz = 0.0f;
    if ((field_14 & 1) != 0) {
        f32 a = field_18 + ml::halfpi;
        dx += field_1C * nw4r::math::SinRad(a);
        dz += field_1C * nw4r::math::CosRad(a);
    }
    f32 rad = (f32)(field_14 >> 1) * field_1C;
    dx -= rad * nw4r::math::SinRad(field_18);
    dz -= rad * nw4r::math::CosRad(field_18);
    out->x += dx;
    out->z += dz;
    return ProbePartyCollisions(out);
}

// 0x198: the step-count pose variant. The (field_14 - 1) modulo 3 picks the
// angle nudge (minus pi/4, plus pi/4) and, for the remaining case, normalises
// the radius to its (rad, rad) 2-vector magnitude through the nw4r FrSqrt
// helper. The radius is then scaled by (m / 3) + 1 and the rotated offset is
// subtracted from the destination x/z before the party probe.

int cf::CfSpawnPose::ComputeSpawnPoseFull(ml::CVec3* out) {
    *out = mPos;
    f32 rad, ang;
    ang = field_18;
    rad = field_1C;
    s32 m = (field_14 - 1) % 3;
    if (m == 0) {
        ang -= ml::quarterpi;
    } else if (m == 1) {
        ang += ml::quarterpi;
    } else {
        rad = nw4r::math::FSqrt(rad * rad + rad * rad);
    }
    rad = (f32)((field_14 - 1) / 3) * rad + rad;
    out->x -= rad * nw4r::math::SinRad(ang);
    out->z -= rad * nw4r::math::CosRad(ang);
    return ProbePartyCollisions(out);
}
