#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

namespace cf {

// Spawn-placement record (0x30, stack-local in its users) filled by its constructor;
// `place` places one spawn around mPos. The names are ours.
struct CfSpawnPose {
    /* 0x00 */ ml::CVec3 mPos;       // centre of the group
    /* 0x0C */ s32 mType;            // which of the place functions is used
    /* 0x10 */ u32 pad_10;           // not used
    /* 0x14 */ s32 mIndex;           // place in the group, from 1
    /* 0x18 */ f32 mAngle;           // the group's facing
    /* 0x1C */ f32 mSpacing;
    /* 0x20 */ f32 mMinRadius;
    /* 0x24 */ f32 mFloorY;          // height of the floor settleOnGround found
    /* 0x28 */ f32 mProbeDepth;      // how much deeper settleOnGround searches
    /* 0x2C */ u8 mOnWater;          // the place is on water
    /* 0x2D */ u8 mSettle;           // settleOnGround does its work
    /* 0x2E */ u8 mRejectSliding;       // name-guess: settleOnGround rejects a floor that carries things along

    CfSpawnPose(const ml::CVec3& pos, f32 angle, int type, int index, f32 spacing, f32 minRadius);
    void setSettle(u8 val) { mSettle = val; }

    // Run the place function mType selects (member-pointer table).
    int place(ml::CVec3* out);

    // Each places `out` around mPos and then settles it on the ground.
    int placeAtCentre(ml::CVec3* out);
    int placeRandomly(ml::CVec3* out);
    int placeBeside(ml::CVec3* out);
    int placeBehind(ml::CVec3* out);
    int placeBehindRight(ml::CVec3* out);
    int placeBehindLeft(ml::CVec3* out);
    int placeInWedge(ml::CVec3* out);
    int placeInPairs(ml::CVec3* out);
    int placeInDiamond(ml::CVec3* out);
    int settleOnGround(ml::CVec3* pos);
};

} // namespace cf
