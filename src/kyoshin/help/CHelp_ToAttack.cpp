// CHelp_ToAttack is its own TU, linked right after CTitle.cpp: retail places
// its typestr after CTitle's string pool and its vtable/RTTI after CTitle's
// data, which a class emitted inside CTitle.cpp cannot produce.
#include "kyoshin/help/CHelp_ToAttack.hpp"
#include "kyoshin/CTitle.hpp"            // CHelpBattleObj view, getCfObjectPc
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getPlayer
#include "kyoshin/cf/CfMapItemManager.hpp" // testActorStatus

// Refresh the "to attack" button caches: resolve the current player's battle
// object, and if either cached button state says "held" while the live query
// (testActorStatus) reports otherwise, return 1 (state changed). Otherwise
// re-query both buttons (A = 0x7, Z = 0x800), store the results, return 0.
UNKWORD cf::CHelp_ToAttack::isTriggered() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CHelpBattleObj* battleObj = getCfObjectPc(player);
    u32 valA;
    u32 valB;
    u32 valC;
    u32 valD;
    if (battleObj != 0) {
        if (field_0xC != 0) {
            valA = *battleObj->field_0x4->vf30();
            if (testActorStatus(battleObj, &valA, 0x7) == 0) {
                return 1;
            }
        }
        if (field_0xD != 0) {
            valB = *battleObj->field_0x4->vf30();
            if (testActorStatus(battleObj, &valB, 0x08000000) == 0) {
                return 1;
            }
        }
        int rc;
        valC = *battleObj->field_0x4->vf30();
        rc = testActorStatus(battleObj, &valC, 0x7);
        field_0xC = rc;
        valD = *battleObj->field_0x4->vf30();
        rc = testActorStatus(battleObj, &valD, 0x08000000);
        field_0xD = rc;
        return 0;
    }
    return 0;
}
