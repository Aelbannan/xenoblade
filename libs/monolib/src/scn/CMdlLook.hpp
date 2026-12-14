#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

// size: 0x74 (CScnItemModelNw4r allocates 0x74 bytes for it)
// Model-look controller: keeps a set of vectors/scales synced to a model.
class CMdlLook {
public:
    CMdlLook();
    virtual ~CMdlLook();

    // 0x00: vtable
    u8 field_0x04[0x0c];
    ml::CVec3 axes[2];           // 0x10 per-axis rotation axes (aimMdlLook loops k = 0..1)
    ml::CVec3 currentFacingVec;  // 0x28 facing vector dotted/crossed with the aim error in aimMdlLook
    ml::CVec3 targetVec;         // 0x34 look target set by setMdlLookTarget, transformed to local dir in aimMdlLook
    ml::CVec3 eulerAngles;       // 0x40 roll/pitch/yaw angles written by aimMdlLook, fed to MTX34RotXYZFIdx
    ml::CVec3 field_0x4c;        // 0x4c (only zeroed by the ctor; role not evidenced in this TU)
    ml::CVec3 targetAngles;      // 0x58 x/y: angles set by setMdlLookAngles, read as the per-axis angles; z: factor reset to 0.1 on target change and accumulated toward 0.9 in aimMdlLook
    f32 axisAngles[2];           // 0x64 per-axis angles blended toward the computed aim angle in aimMdlLook
    u32 markFrameSlotId;         // 0x6c slot id (-1 = none); matching it in syncMdlLookSlots triggers markMdlLookFrame
    u32 aimSlotId;               // 0x70 slot id (-1 = none); matching it in syncMdlLookSlots triggers aimMdlLook
};

