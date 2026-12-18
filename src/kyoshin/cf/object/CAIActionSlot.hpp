#pragma once

#include <types.h>
#include <string.h>
#include "monolib/util/fixed_ring.hpp"

namespace cf {

class CAttackParam;

// One 0xE-byte action record in CAIAction::entries (12 action bytes plus the
// flag halfword the store helper maintains). Declaring the array with its real
// element type removes the offset overlay otherwise used for the flag word.
// Retail clears each record with memset(p, 0, 0xE) (CAIAction ctor loop and
// every slot embedding), likely an inline constructor; see the CAIAction ctor.
struct CAIActionEntry {
    CAIActionEntry() {
        memset(this, 0, sizeof(CAIActionEntry));
    }

    // Action bytes written by CAIAction::storeEntry (+0x0..+0xA; retail
    // copies them one at a time, +0xB is padding).
    u8 b0;   // 0x00
    u8 b1;   // 0x01
    u8 b2;   // 0x02
    u8 b3;   // 0x03
    u8 b4;   // 0x04
    u8 b5;   // 0x05
    u8 b6;   // 0x06
    u8 b7;   // 0x07
    u8 b8;   // 0x08
    u8 b9;   // 0x09
    u8 b10;  // 0x0A
    u16 flags;                // 0x0C

    enum TargetType {
        AI_ACTION_TARGET_NONE = 0,
        AI_ACTION_TARGET_OWN_SIDE = 1,
        AI_ACTION_TARGET_ENEMY = 2,
        AI_ACTION_TARGET_ENUM16 = 4,
        AI_ACTION_TARGET_ENUM16_FIRST = 5,
        AI_ACTION_TARGET_DEFAULT = 6,
        AI_ACTION_TARGET_PARTY_A = 7,
        AI_ACTION_TARGET_ALLIES_EXCEPT_SELF = 8,
        AI_ACTION_TARGET_PARTY_B = 9,
        AI_ACTION_TARGET_OWN_SIDE_FALLBACK = 10,
        AI_ACTION_TARGET_SIDE = 11,
        AI_ACTION_TARGET_VISION_A = 12,
        AI_ACTION_TARGET_VISION_B = 13,
        AI_ACTION_TARGET_NODE_TAG_FIRST = 14,
        AI_ACTION_TARGET_NODE_TAG_LAST = 21,
        AI_ACTION_TARGET_FILTER_STATUS = 34,
        AI_ACTION_TARGET_PASSTHROUGH = 37
    };

    // Same action: bytes b1..b9 agree (b0, the table id, and b10 are not
    // compared). Retail inlines it into CAIAction::ringAppend.
    bool isSameAction(const CAIActionEntry& o) const {
        if (b1 != o.b1)
            return false;
        if (b2 != o.b2)
            return false;
        if (b3 != o.b3)
            return false;
        if (b4 != o.b4)
            return false;
        if (b5 != o.b5)
            return false;
        if (b6 != o.b6)
            return false;
        if (b7 != o.b7)
            return false;
        if (b8 != o.b8)
            return false;
        return b9 == o.b9;
    }
};

// 0x20-byte AI action slot (slots[] / trailer / export buffer). The action
// record at +0x04 is a CAIActionEntry: retail clears a slot with its memset
// (+0x04, 0xE) then the slot's own memset (0x20), and slot assignment is the
// retail memberwise copy (0x00, 0x08/0x04 pair, 0x0C, 0x10 flags, ...).
struct CAIActionSlot {
    CAIActionSlot() {
        memset(this, 0, sizeof(CAIActionSlot));
    }

    u32 unk00;            // 0x00
    CAIActionEntry entry; // 0x04 .. 0x11
    s16 unk12;            // 0x12
    f32 unk14;            // 0x14
    CAttackParam* unk18;  // 0x18 selected arts record (judgeAction)
    s32 unk1C;            // 0x1C
    // Reason code tagDispatch leaves in unk1C. fetchAction's retry test reads it through
    // this const accessor: retail reloads +0x1C there instead of reusing the plain load.
    s32 getReason() const { return unk1C; }
};

// Fixed 16-slot queue embedded in CAIAction (+0xC) and CVisionSlot (+0x3D8C); retail keeps the
// out-of-line weak destructor in CfObjectEne.cpp.
typedef mtl::fixed_ring<CAIActionSlot, 16> CAIActionSlotQueue;

} // namespace cf
