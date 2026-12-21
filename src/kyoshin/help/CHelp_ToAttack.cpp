// CHelp_ToAttack is its own TU, linked right after CTitle.cpp: retail places
// its typestr after CTitle's string pool and its vtable/RTTI after CTitle's
// data, which a class emitted inside CTitle.cpp cannot produce.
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
    u32 valA;
    u32 valB;
    u32 valC;
    u32 valD;
    if (battleObj != 0) {
        if (mCachedAButtonState != 0) {
            valA = *battleObj->cf::CActorState::unk4->getStateData();
            if (testActorStatus(battleObj, &valA, 0x7) == 0) {
                return 1;
            }
        }
        if (mCachedZButtonState != 0) {
            valB = *battleObj->cf::CActorState::unk4->getStateData();
            if (testActorStatus(battleObj, &valB, 0x08000000) == 0) {
                return 1;
            }
        }
        int rc;
        valC = *battleObj->cf::CActorState::unk4->getStateData();
        rc = testActorStatus(battleObj, &valC, 0x7);
        mCachedAButtonState = rc;
        valD = *battleObj->cf::CActorState::unk4->getStateData();
        rc = testActorStatus(battleObj, &valD, 0x08000000);
        mCachedZButtonState = rc;
        return 0;
    }
    return 0;
}
