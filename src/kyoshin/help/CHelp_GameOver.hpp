#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_GameOver : public CHelp {
public:
    CHelp_GameOver(u32 seenFlag, u32 tutorialId, s32 minScenario, u8 needsEnemies) : CHelp(seenFlag, tutorialId) {
        mMinScenario = minScenario;
        mNeedsEnemies = needsEnemies;
    }

    virtual int isTriggered();

    // Minimum CfGameManager::getQueuedFileEventCount() for this help to
    // trigger; 0 disables the gate (see isTriggered).
    s32 mMinScenario; // 0xC
    u8 mNeedsEnemies; // 0x10 - only when the battle was not won
};
} // namespace cf
