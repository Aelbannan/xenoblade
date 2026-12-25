// A file of its own, linked behind CTitle.cpp: its data stands behind that of CTitle.
#include "kyoshin/help/CHelp_ToAttack.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"  // getCfObjectPc
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getPlayer
#include "kyoshin/cf/CfMapItemManager.hpp" // testActorStatus

// Refresh the "to attack" button caches: resolve the current player's battle
// object, and if either cached button state says "held" while the live query
// (testActorStatus) reports otherwise, return 1 (state changed). Otherwise
// re-query both buttons (A = 0x7, Z = 0x800), store the results, return 0.
UNKWORD cf::CHelp_ToAttack::isTriggered() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectPc* battleObj = getCfObjectPc(player);
    if (battleObj != 0) {
        if (mHadStatus7 != 0) {
            if (battleObj->hasActorStatus(0x7) == 0) {
                return 1;
            }
        }
        if (mHadStatus8000000 != 0) {
            if (battleObj->hasActorStatus(0x08000000) == 0) {
                return 1;
            }
        }
        mHadStatus7 = battleObj->hasActorStatus(0x7);
        mHadStatus8000000 = battleObj->hasActorStatus(0x08000000);
        return 0;
    }
    return 0;
}
