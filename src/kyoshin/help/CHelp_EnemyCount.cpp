#include "kyoshin/help/CHelp_EnemyCount.hpp"
#include "kyoshin/cf/CfGameManager.hpp"


namespace cf {
void CHelp_EnemyCount::reset() {
    mTimer = 0;
}

UNKWORD CHelp_EnemyCount::isTriggered() {
    if (mTimer <= 0) {
        // Count the live enemies (reslist::size walks the ring).
        int count = getReslistC08()->size();

        if (count == 0) {
            return false;
        }

        mSavedFlags = CfGameManager::getEnabledInputFlags();
        CfGameManager::enablePadFlags(-1, false);
        gmGameFlags |= 0x2000;
        mTimer = 60;
        return false;
    }

    mTimer = mTimer - 1;
    if (mTimer > 0) {
        return false;
    }
    CfGameManager::enablePadFlags(mSavedFlags, true);
    gmGameFlags &= ~0x2000;
    return true;
}
}
