// Decompilation of kyoshin/help/CHelp_Talk

#include "kyoshin/help/CHelp_Talk.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// C++ linkage at global scope -> MWCC emits retail symbol findObjectById__Fi.
void* findObjectById(int id);

namespace cf {

// Reset the talk help: enable the switch flag and clear the latched condition.
void CHelp_Talk::reset() {
    CHelpSwitch::reset();
    mConditionMet = false;
}

// Evaluate whether the talk help condition is satisfied.
//
// The three narrowing checks below share the same shape: each is guarded
// by the latched mConditionMet and its own enable flag/id.  For the talk-
// target check that guard is still true from the store above, so the
// compiler folds the reload, but keeping the uniform guard is what makes
// the store schedule before the mTalkTargetId load, as in retail
// (`li r0,1 ; stb ; lwz`); dropping it hoists the load above the store.
// Everything else (control flow, sizes, save set, register colours) matches.
UNKWORD CHelp_Talk::isTriggered() {
    // Get the current voice action for player 0.
    CfObjectActor* voice = MapFx_ResolveOwner(CfGameManager::getPlayer(0));
    bool voiceActive = false;

    if (voice != nullptr) {
        u32* ret = (u32*)static_cast<CObjectState*>(voice->CActorState::unk4)->getStateData();
        u32 localVal = *ret;

        if (testActorStatus(voice, &localVal, 1) != 0) {
            voiceActive = true;
        }
    }

    // Slot 0x20 is CHelpSwitch::changeSwitch (not a Talk-only vf20).
    if (changeSwitch(voiceActive)) {
        if (voiceActive) {
        mConditionMet = true;

        // If the condition is still met and mTalkTargetId is set, validate it against the talk target's id (+0x8C).
        if (mConditionMet && mTalkTargetId != 0) {
            cf::CfObjectActor* targetResult = static_cast<cf::CfObjectActor*>(
                MapFx_ResolveOwner(CfGameManager::getPlayer(0)));
            // The embedded CfObjectMove's CObjectParam slot yields the actor id.
            CTalkActor* targetObj = targetResult != nullptr
                ? (CTalkActor*)((cf::CfObjectMove*)findObjectById(
                    targetResult->CObjectParam_getSelfObjectId()))->getSelfIfActive()
                : nullptr;

            mConditionMet = targetObj != nullptr && mTalkTargetId == targetObj->mActorId;
        }

        // If the condition is still met and mCheckTouchBit7D0 is set, check a global flag.
        if (mConditionMet && mCheckTouchBit7D0 != 0) {
            mConditionMet = CtrlRemote_TouchBitByArg(0x7D0) != 0;
        }

        // If the condition is still met and mCheckActorState is set, check the actor's state id.
        if (mConditionMet && mCheckActorState != 0) {
            cf::CfObjectActor* actorResult = static_cast<cf::CfObjectActor*>(
                MapFx_ResolveOwner(CfGameManager::getPlayer(0)));
            // vtable 0x228: current state id; success when it equals 3.
            CTalkActor* stateObj = actorResult != nullptr
                ? (CTalkActor*)((cf::CfObjectMove*)findObjectById(
                    actorResult->CObjectParam_getSelfObjectId()))->getSelfIfActive()
                : nullptr;
            bool stateOk = false;
            if (stateObj != nullptr && stateObj->vf228() == 3) {
                stateOk = true;
            }
            mConditionMet = stateOk;
        }
        } else {
            // No voice active: report the current latched condition as-is.
            return mConditionMet;
        }
    }
    return false;
}

} // namespace cf
