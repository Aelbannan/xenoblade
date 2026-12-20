#pragma once

#include <types.h>

namespace cf { class IResInfo; }

// Entry-table regions of the CfRes instance (+0x80/+0xBC/+0xF8/+0x134)
// returned by the CfRes_getInstPtr* getters.
struct UnkRes866A0 {
    u32 field_0x0;         // 0x00 flags
    u32 field_0x4;         // 0x04
    u32 field_0x8;         // 0x08
    u8 field_0xC[0x14];    // 0x0C-0x1F
    u32 field_0x20;        // 0x20
    u32 field_0x24;        // 0x24
    u32 field_0x28;        // 0x28
    cf::IResInfo* field_0x2C; // 0x2C
};
UnkRes866A0* CfRes_getInstPtr80();
extern "C" UnkRes866A0* CfRes_getInstPtrBC();
UnkRes866A0* CfRes_getInstPtrF8();
UnkRes866A0* CfRes_getInstPtr134();
