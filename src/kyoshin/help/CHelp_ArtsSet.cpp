#include "kyoshin/help/CHelp_ArtsSet.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSet.hpp"

namespace cf {
bool CHelp_ArtsSet::isTriggered() {
    if (mMinScenario != 0 && (s32)CfGameManager::getStoryProgress() < mMinScenario) {
        return false;
    }
    return CMenuArtsSet::isCreated();
}
} // namespace cf
