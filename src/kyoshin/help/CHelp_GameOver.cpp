#include "kyoshin/help/CHelp_GameOver.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"

namespace cf {
UNKWORD CHelp_GameOver::isTriggered() {
    if (isHelpPopupReady(cf::CHelpManager::sInstance) == 0) {
        return false;
    }
    if (mMinQueuedFileEventCount != 0 && (s32)CfGameManager::getQueuedFileEventCount() < mMinQueuedFileEventCount) {
        return false;
    }
    if (mFlag10 != 0 && cf::CHelpManager::sInstance->mField18 == 0) {
        return false;
    }
    return true;
}
} // namespace cf
