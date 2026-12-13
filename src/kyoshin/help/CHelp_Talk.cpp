// Decompilation of kyoshin/help/CHelp_Talk

#include "kyoshin/help/CHelp_Talk.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// C++ linkage at global scope -> MWCC emits retail symbol findObjectById__Fi.
void* findObjectById(int id);

namespace cf {

// Reset the talk help: enable the switch flag and clear the state byte.
void CHelp_Talk::reset() {
    CHelpSwitch::reset();
    field_0x16 = false;
}

// Evaluate whether the talk help condition is satisfied.
//
// NOTE (open item): retail schedules the `field_0x16 = true` store before the
// field_0x10 guard load (`li r0,1 ; stb ; lwz`); this build hoists the load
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
        field_0x16 = true;

        // If field_0x10 is set, validate it against the talk target's id (+0x8C).
        if (field_0x10 != 0) {
            cf::CfObjectActor* targetResult = static_cast<cf::CfObjectActor*>(
                MapFx_ResolveOwner(CfGameManager::getPlayer(0)));
            // The embedded CfObjectMove's CObjectParam slot yields the actor id.
            CTalkActor* targetObj = targetResult != nullptr
                ? (CTalkActor*)((cf::CfObjectMove*)findObjectById(
                    targetResult->CObjectParam_getSelfObjectId()))->getSelfIfActive()
                : nullptr;

            field_0x16 = targetObj != nullptr && field_0x10 == targetObj->field_8C;
        }

        // If state is still set and field_0x14 is set, check a global flag.
        if (field_0x16 && field_0x14 != 0) {
            field_0x16 = CtrlRemote_TouchBitByArg(0x7D0) != 0;
        }

        // If state is still set and field_0x15 is set, check the actor's state id.
        if (field_0x16 && field_0x15 != 0) {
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
            field_0x16 = stateOk;
        }
        } else {
            // No voice active: report the current state byte as-is.
            return field_0x16;
        }
    }
    return false;
}

} // namespace cf
