#pragma once

#include <types.h>

// 32-slot event data table: 8 rows of 5 bytes at +0x000 (32 x 0x28, set to 1)
// and 8 words at +0x500 (32 x 0x20, zeroed), plus per-slot u8/u16 flags.
// The CtrlObjectParam work buffer embeds one at +0x3890.
struct CEventDataTable {
    // Each slot's u16 id is set to 0xC00, its u8 flag cleared, and each of
    // its 8 rows zeroed (word) and set to 1 (5 bytes). (CTaskREvent.cpp)
    void init();

    u8 mBytes[32][8][5];     // +0x000 (32 x 0x28)
    u32 mWords[32][8];       // +0x500 (32 x 0x20)
    u8 mFlags900[32];        // +0x900
    u16 mIds920[32];         // +0x920
};
