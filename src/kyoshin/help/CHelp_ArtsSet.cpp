#include "kyoshin/help/CHelp_ArtsSet.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSet.hpp"

namespace cf {
UNKWORD CHelp_ArtsSet::isTriggered() {
    if (mMinQueuedFileEventCount != 0 && (s32)CfGameManager::getQueuedFileEventCount() < mMinQueuedFileEventCount) {
        return false;
    }
    return CMenuArtsSet::isCreated();
}
} // namespace cf
