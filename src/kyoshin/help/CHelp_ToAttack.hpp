#pragma once

#include "kyoshin/help/CHelp.hpp"

namespace cf {

// The start of a battle is over, or the player has attacked for the first time.
class CHelp_ToAttack : public CHelp {
public:
    CHelp_ToAttack(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) { reset(); }

    virtual bool isTriggered();
    virtual void reset() {
        mWasBattleStart = 0;
        mWasNotAttacked = 0;
    }

    // name-guess: the states of the player at the last update.
    u8 mWasBattleStart; // 0x0C
    u8 mWasNotAttacked; // 0x0D
};

} // namespace cf
