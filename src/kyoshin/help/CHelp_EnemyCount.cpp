#include "kyoshin/help/CHelp_EnemyCount.hpp"
#include "kyoshin/cf/CfGameManager.hpp"


namespace cf {
void CHelp_EnemyCount::reset() {
    mTimer = 0;
}

bool CHelp_EnemyCount::isTriggered() {
    if (mTimer <= 0) {
        // Count the live enemies (reslist::size walks the ring).
        int count = getTboxObjList()->size();

        if (count == 0) {
            return false;
        }

        mSavedFlags = CfGameManager::getEnabledInputFlags();
        CfGameManager::enablePadFlags(-1, false);
        gmGameFlags |= GAME_FLAG_PC_CTRL_OFF;
        mTimer = 60;
        return false;
    }

    mTimer = mTimer - 1;
    if (mTimer > 0) {
        return false;
    }
    CfGameManager::enablePadFlags(mSavedFlags, true);
    gmGameFlags &= ~GAME_FLAG_PC_CTRL_OFF;
    return true;
}
}
