#include "kyoshin/help/CHelp_EnemyCount.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"


namespace cf {
void CHelp_EnemyCount::reset() {
    mTimer = 0;
}

bool CHelp_EnemyCount::isTriggered() {
    if (mTimer <= 0) {
        // Despite the name of the class it waits for a treasure box to appear.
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
