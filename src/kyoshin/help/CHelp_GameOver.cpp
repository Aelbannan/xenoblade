#include "kyoshin/help/CHelp_GameOver.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"

namespace cf {
int CHelp_GameOver::isTriggered() {
    if (cf::CHelpManager::sInstance->isAfterGameOver() == 0) {
        return false;
    }
    if (mMinScenario != 0 && (s32)CfGameManager::getQueuedFileEventCount() < mMinScenario) {
        return false;
    }
    if (mNeedsEnemies != 0 && cf::CHelpManager::sInstance->mEnemiesLeft == 0) {
        return false;
    }
    return true;
}
} // namespace cf
