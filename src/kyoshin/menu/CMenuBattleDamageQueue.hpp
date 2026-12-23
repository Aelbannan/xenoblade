#pragma once

#include "types.h"

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class ArcResourceAccessor;
}
} // namespace nw4r

// 0xc-byte queued digit triple (stride of the 0x20-element array at +0x10 of
// CMenuBattleDamageQueue). BtlDmg_QueueEnqueue appends, BtlDmg_QueueDraw draws one.
struct CMenuBattleDamageSlot {
    // Inline zeroing ctor: retail constructs CMenuBattleDamageSlot arrays with
    // the peeled-first-element + 8x-unrolled 12-byte fill (slot ctor
    // 0x8010BE00, BtlDmg_QueueEnqueue's stack buffer).
    CMenuBattleDamageSlot() : mVal0(0), mVal1(0), mVal2(0) {}

    u32 mVal0; // 0x00
    u32 mVal1; // 0x04
    u32 mVal2; // 0x08
};

// Damage-number queue backing BtlDmg_QueueDraw: layout + busy flag + digit slots.
struct CMenuBattleDamageQueue {
    // Scalars are initialised before the slot array (retail 0x8010BE00 stores
    // +0x00..+0x0C first, then constructs mSlots).
    CMenuBattleDamageQueue() : mAccessor(NULL), mLayout(NULL), field_08(NULL), mFlag(0) {}
    // BPS Init re-assigns each slot's queue from a temporary bound to the
    // sub-layout resource accessor.
    CMenuBattleDamageQueue(nw4r::lyt::ArcResourceAccessor* accessor) : mAccessor(accessor), mLayout(NULL), field_08(NULL), mFlag(0) {}
    ~CMenuBattleDamageQueue() {}

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x00 sub-layout resource accessor (BPS Init)
    nw4r::lyt::Layout* mLayout;          // 0x04
    nw4r::lyt::AnimTransform* field_08;  // 0x08
    u8 mFlag;                            // 0x0C: 0 = empty, 1 = drawn, 2 = filled
    CMenuBattleDamageSlot mSlots[0x20];  // 0x10

    void build(u8 index); // name-guess, inlined into CMenuBattlePlayerState::Init
    void enqueue(u32 v0, u32 v1, u32 v2);
    void draw();
};
