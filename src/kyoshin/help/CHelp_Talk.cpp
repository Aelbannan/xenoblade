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
// NOTE (open item): retail schedules the `mConditionMet = true` store before the
// mTalkTargetId guard load (`li r0,1 ; stb ; lwz`); this build hoists the load
// above the store (`lwz ; li r3,1 ; stb`).  Everything else - control flow,
// sizes, save set and the this -> r29 / voice -> r31 / flag -> r30 colours -
// reproduces retail exactly.  Same cross-version scheduler split documented
// for CtrlAct.cpp / CfCamEvent_1.cpp / code_800B06A4.cpp, which only match
// under mw_version="GC/3.0a5.2".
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

        // If mTalkTargetId is set, validate it against the talk target's id (+0x8C).
        if (mTalkTargetId != 0) {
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
