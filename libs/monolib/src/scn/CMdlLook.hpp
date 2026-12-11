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
    ml::CVec3 field_0x10[2];   // 0x10 per-slot axis vectors
    ml::CVec3 field_0x28;      // 0x28 current facing vector
    ml::CVec3 field_0x34;      // 0x34 tracked vector A
    ml::CVec3 field_0x40;      // 0x40
    ml::CVec3 field_0x4c;      // 0x4c
    ml::CVec3 field_0x58;      // 0x58 scale-ish triple
    f32 field_0x64[2];         // 0x64 per-axis blend factors
    u32 field_0x6c;            // 0x6c slot index (-1 = none)
    u32 field_0x70;            // 0x70 slot index (-1 = none)
};

