#include "kyoshin/help/CHelp_ArtsSet.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSet.hpp"

namespace cf {
int CHelp_ArtsSet::isTriggered() {
    if (mMinScenario != 0 && (s32)CfGameManager::getQueuedFileEventCount() < mMinScenario) {
        return false;
    }
    return CMenuArtsSet::isCreated();
}
} // namespace cf
