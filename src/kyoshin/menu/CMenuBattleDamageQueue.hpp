#pragma once

#include "types.h"

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class ArcResourceAccessor;
}
} // namespace nw4r

// The EXP, AP and PP of one reward.
struct CMenuBattleDamageSlot {
    CMenuBattleDamageSlot() : mExp(0), mAp(0), mPp(0) {}

    u32 mExp; // 0x00
    u32 mAp; // 0x04
    u32 mPp; // 0x08
};

// The rewards that wait to be shown for one party member.
struct CMenuBattleDamageQueue {
    CMenuBattleDamageQueue() : mAccessor(NULL), mLayout(NULL), mAnimIn(NULL), mFlag(0) {}
    CMenuBattleDamageQueue(nw4r::lyt::ArcResourceAccessor* accessor) : mAccessor(accessor), mLayout(NULL), mAnimIn(NULL), mFlag(0) {}
    ~CMenuBattleDamageQueue() {}

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x00 sub-layout resource accessor (BPS Init)
    nw4r::lyt::Layout* mLayout;          // 0x04
    nw4r::lyt::AnimTransform* mAnimIn;  // 0x08
    u8 mFlag;                            // 0x0C: 0 = empty, 1 = drawn, 2 = filled
    CMenuBattleDamageSlot mSlots[0x20];  // 0x10

    void build(u8 index); // name-guess
    void enqueue(u32 exp, u32 ap, u32 pp);
    void draw();
};
