#pragma once

#include "types.h"

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class ArcResourceAccessor;
}
} // namespace nw4r

// The EXP, AP and PP of one reward. name-guess.
struct CMenuBattleReward {
    CMenuBattleReward() : mExp(0), mAp(0), mPp(0) {}

    u32 mExp; // 0x00
    u32 mAp; // 0x04
    u32 mPp; // 0x08
};

// The rewards that wait to be shown for one party member. name-guess.
struct CMenuBattleRewardQueue {
    // name-guess: values of mState.
    enum State {
        STATE_EMPTY = 0,
        STATE_SHOWN = 1,
        STATE_WAITING = 2 // the first reward is shown next
    };

    CMenuBattleRewardQueue() : mAccessor(nullptr), mLayout(nullptr), mAnimIn(nullptr), mState(STATE_EMPTY) {}
    CMenuBattleRewardQueue(nw4r::lyt::ArcResourceAccessor* accessor) : mAccessor(accessor), mLayout(nullptr), mAnimIn(nullptr), mState(STATE_EMPTY) {}
    ~CMenuBattleRewardQueue() {}

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x00 sub-layout resource accessor (BPS Init)
    nw4r::lyt::Layout* mLayout;          // 0x04
    nw4r::lyt::AnimTransform* mAnimIn;  // 0x08
    u8 mState;                           // 0x0C: a State
    CMenuBattleReward mSlots[0x20];  // 0x10

    void build(u8 index); // name-guess
    void enqueue(u32 exp, u32 ap, u32 pp);
    void showNext(); // name-guess
};
