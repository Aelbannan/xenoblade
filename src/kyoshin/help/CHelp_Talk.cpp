
#include "kyoshin/help/CHelp_Talk.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"


namespace cf {

void CHelp_Talk::reset() {
    CHelpSwitch::reset();
    mConditionMet = false;
}

// Whether the player has ended a talk that fits the conditions. Without the test of mConditionMet in the first `if` the
// code changes.
bool CHelp_Talk::isTriggered() {
    CfObjectActor* player = getObjectActor(CfGameManager::getPlayer(0));
    bool isTalking = false;

    if (player != nullptr) {
        if (player->hasActorStatus(ACTOR_STATE_TALK)) {
            isTalking = true;
        }
    }

    if (changeSwitch(isTalking)) {
        if (isTalking) {
            mConditionMet = true;

            if (mConditionMet && mTalkTargetId != 0) {
                cf::CfObjectActor* talker = static_cast<cf::CfObjectActor*>(
                    getObjectActor(CfGameManager::getPlayer(0)));
                CfObjectNpc* npc = talker != nullptr
                    ? static_cast<CfObjectNpc*>(static_cast<CfObjectMove*>(findObjectById(
                        talker->getTargetId()))->getNpc())
                    : nullptr;

                mConditionMet = npc != nullptr && mTalkTargetId == npc->mDataIndex;
            }

            if (mConditionMet && mCheckSelectFlag != 0) {
                mConditionMet = getGameFlag(FLAG_SELECT + 56) != 0;
            }

            if (mConditionMet && mCheckActorState != 0) {
                cf::CfObjectActor* talker = static_cast<cf::CfObjectActor*>(
                    getObjectActor(CfGameManager::getPlayer(0)));
                CfObjectNpc* npc = talker != nullptr
                    ? static_cast<CfObjectNpc*>(static_cast<CfObjectMove*>(findObjectById(
                        talker->getTargetId()))->getNpc())
                    : nullptr;
                mConditionMet = npc != nullptr && npc->getIconType() == CfObjectNpc::ICON_TYPE_SHOP;
            }
        } else {
            // The talk is over.
            return mConditionMet;
        }
    }
    return false;
}

} // namespace cf
