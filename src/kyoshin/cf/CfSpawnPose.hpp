#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

namespace cf {

// Spawn-placement record (0x30, stack-local in its users) filled by its constructor;
// ComputeSpawnPose places one spawn around mPos. The name is ours.
struct CfSpawnPose {
    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ s32 field_0C;
    /* 0x10 */ u32 field_10;
    /* 0x14 */ s32 field_14;
    /* 0x18 */ f32 field_18;
    /* 0x1C */ f32 field_1C;
    /* 0x20 */ f32 field_20;
    /* 0x24 */ f32 field_24;
    /* 0x28 */ f32 field_28;
    /* 0x2C */ u8 field_2C;
    /* 0x2D */ u8 field_2D;
    /* 0x2E */ u8 field_2E;

    CfSpawnPose(const ml::CVec3& pos, f32 angle, int poseIdx, int count, f32 f2, f32 f3);
    void SetField2D(u8 val) { field_2D = val; }

    // Run the spawn-pose routine field_0C selects (member-pointer table).
    int ComputeSpawnPose(ml::CVec3* out);

    // Spawn-pose routines (picked by field_0C through a member-pointer table):
    // each places `out` around mPos and then settles it on the ground.
    int CopyHeaderAndLoad(ml::CVec3* out);
    int ComputeSpawnPoseModulo(ml::CVec3* out);
    int ComputeSpawnPoseA(ml::CVec3* out);
    int ComputeSpawnPoseDirect(ml::CVec3* out);
    int ComputeSpawnPoseB(ml::CVec3* out);
    int ComputeSpawnPoseC(ml::CVec3* out);
    int ComputeSpawnPoseD(ml::CVec3* out);
    int ComputeSpawnPoseStaggered(ml::CVec3* out);
    int ComputeSpawnPoseFull(ml::CVec3* out);
    int ProbePartyCollisions(ml::CVec3* pos);
};

} // namespace cf
