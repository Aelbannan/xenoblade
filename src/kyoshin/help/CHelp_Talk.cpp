// Decompilation of kyoshin/help/CHelp_Talk

#include "kyoshin/help/CHelp_Talk.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"


namespace cf {

// Reset the talk help: enable the switch flag and clear the latched condition.
void CHelp_Talk::reset() {
    CHelpSwitch::reset();
    mConditionMet = false;
}

// The player talks to the character mTalkTargetId with the attitude mActionId. Without the test of mConditionMet in the
// first `if` the code changes.
int CHelp_Talk::isTriggered() {
    // Get the current voice action for player 0.
    CfObjectActor* voice = getObjectActor(CfGameManager::getPlayer(0));
    bool voiceActive = false;

    if (voice != nullptr) {
        if (voice->hasActorStatus(1) != 0) {
            voiceActive = true;
        }
    }

    // Slot 0x20 is CHelpSwitch::changeSwitch (not a Talk-only vf20).
    if (changeSwitch(voiceActive)) {
        if (voiceActive) {
        mConditionMet = true;

        if (mConditionMet && mTalkTargetId != 0) {
            cf::CfObjectActor* targetResult = static_cast<cf::CfObjectActor*>(
                getObjectActor(CfGameManager::getPlayer(0)));
            // The player's talk target, compared by its object id.
            CfObjectNpc* targetObj = targetResult != nullptr
                ? static_cast<CfObjectNpc*>(static_cast<CfObjectMove*>(findObjectById(
                    targetResult->getTargetId()))->getNpc())
                : nullptr;

            mConditionMet = targetObj != nullptr && mTalkTargetId == targetObj->mDataIndex;
        }

        // If the condition is still met and mCheckSelectFlag is set, check a global flag.
        if (mConditionMet && mCheckSelectFlag != 0) {
            mConditionMet = getGameFlag(FLAG_SELECT + 56) != 0;
        }

        // If the condition is still met and mCheckActorState is set, check the talk NPC's icon type.
        if (mConditionMet && mCheckActorState != 0) {
            cf::CfObjectActor* actorResult = static_cast<cf::CfObjectActor*>(
                getObjectActor(CfGameManager::getPlayer(0)));
            CfObjectNpc* stateObj = actorResult != nullptr
                ? static_cast<CfObjectNpc*>(static_cast<CfObjectMove*>(findObjectById(
                    actorResult->getTargetId()))->getNpc())
                : nullptr;
            mConditionMet = stateObj != nullptr && stateObj->getIconType() == 3;
        }
        } else {
            // No voice active: report the current latched condition as-is.
            return mConditionMet;
        }
    }
    return false;
}

} // namespace cf
