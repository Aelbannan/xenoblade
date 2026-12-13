#include "kyoshin/help/CHelp_EnemyCount.hpp"
#include "kyoshin/cf/CfGameManager.hpp"


namespace cf {
void CHelp_EnemyCount::reset() {
    unkC = 0;
}

UNKWORD CHelp_EnemyCount::isTriggered() {
    if (unkC <= 0) {
        // Count the live enemies (reslist::size walks the ring).
        int count = getReslistC08()->size();

        if (count == 0) {
            return false;
        }

        unk10 = CfGameManager::getEnabledInputFlags();
        CfGameManager::enablePadFlags(-1, false);
        gmGameFlags |= 0x2000;
        unkC = 60;
        return false;
    }

    unkC = unkC - 1;
    if (unkC > 0) {
        return false;
    }
    CfGameManager::enablePadFlags(unk10, true);
    gmGameFlags &= ~0x2000;
    return true;
}
}
