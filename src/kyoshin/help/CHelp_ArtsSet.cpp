#include "kyoshin/help/CHelp_ArtsSet.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

namespace cf {
UNKWORD CHelp_ArtsSet::isTriggered() {
    if (unkC != 0 && (s32)CfGameManager::getQueuedFileEventCount() < unkC) {
        return false;
    }
    return CMenuArtsSet_isCreated();
}
} // namespace cf
