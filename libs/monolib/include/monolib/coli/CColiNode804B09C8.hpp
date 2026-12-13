#pragma once

#include <types.h>
#include <revolution/mtx/mtx.h>

// Collision list node built by the manager: two 3x4 transforms at
// +0x3c/+0x6c, a keyed doubly-linked list slot at +0x9c..+0xa8 and a
// 12-float axis/AABB block filled with the sdata2 constant. The constant
// is re-read after the identity calls because bl clobbers FPRs. Embedded
// in CfObjectMove (+0x60C) and CfGimmickLock (+0x8C/+0x140); ColiNodeInit
// is its constructor and __dt__804B095C its destructor (size 0xB4).
struct CColiNode804B09C8 {
    u32 field_0x00;                  // +0x00
    u8* field_0x04;                  // +0x04 owned collision-data buffer
    u32 field_0x08;                  // +0x08
    f32 field_0x0c[6];               // +0x0c..+0x23
    f32 field_0x24[6];               // +0x24..+0x3b
    Mtx field_0x3c;                  // +0x3c..+0x6b
    Mtx field_0x6c;                  // +0x6c..+0x9b
    CColiNode804B09C8* field_0x9c;   // +0x9c previous link
    CColiNode804B09C8* field_0xa0;   // +0xa0 next link
    f32 field_0xa4;                  // +0xa4
    u32 field_0xa8;                  // +0xa8 behaviour flags
    u32 field_0xac;                  // +0xac
    u16 field_0xb0;                  // +0xb0
    u16 field_0xb2;                  // +0xb2

    // Address of the +0x30 extent vector (field_0x24[3..5]); retail accessor
    // emitted in the kyoshin CPartsChange unit.
    void* GetField30();
};
