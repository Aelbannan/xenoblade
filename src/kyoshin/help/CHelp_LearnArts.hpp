#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// A character has learned enough arts for the weapon in his hand.
class CHelp_LearnArts : public CHelp {
public:
    CHelp_LearnArts(u32 seenFlag, u32 tutorialId, s16 neededCount) : CHelp(seenFlag, tutorialId) {
        mNeededCount = neededCount;
    }

    virtual void reset();
    virtual bool isTriggered();

    s16 mNeededCount; // 0xC learned arts
    u8 mHasRewards;  // 0xE the quest window gives items; the help waits for the window that shows them
};

} // namespace cf


