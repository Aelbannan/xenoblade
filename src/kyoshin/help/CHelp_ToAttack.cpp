// A file of its own, linked behind CTitle.cpp: its data stands behind that of CTitle.
#include "kyoshin/help/CHelp_ToAttack.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"  // getCfObjectPc
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getPlayer
#include "kyoshin/cf/CfMapItemManager.hpp" // testActorStatus

// Whether the player has left one of the two states since the last call.
UNKWORD cf::CHelp_ToAttack::isTriggered() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectPc* battleObj = getCfObjectPc(player);
    if (battleObj != nullptr) {
        if (mWasBattleStart != 0) {
            if (battleObj->hasActorStatus(cf::ACTOR_STATE_BATTLE_START) == 0) {
                return 1;
            }
        }
        if (mWasNotAttacked != 0) {
            if (battleObj->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET) == 0) {
                return 1;
            }
        }
        mWasBattleStart = battleObj->hasActorStatus(cf::ACTOR_STATE_BATTLE_START);
        mWasNotAttacked = battleObj->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET);
        return 0;
    }
    return 0;
}
