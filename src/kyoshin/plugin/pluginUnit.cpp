// Auto-scaffolded catalog TU for kyoshin/plugin/pluginUnit
// Plugin functions for the YGG VM "unit" subsystem (battle units, arts).
// These are called from script via the function table registered in
// pluginUnitRegist.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include <math.h>
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "monolib/vm/yvm2.h"
#include "kyoshin/plugin/pluginArgs.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"

namespace cf {
class CfObjectActor;
}
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// Bdat_GetTable_AA34 (learnArts / clearPcBtlState): plugin/ocBdat.hpp.
int learnArts(VMThread* pThread);
int clearPcBtlState(VMThread* pThread);

using namespace cf;

// The actor HP getters dispatch real CActorParam-chain virtuals on the
// resolved actor (cf::CfObjectActor, whose primary base at offset 0 is
// cf::CActorParam). Retail slot map (US lbl_eu_80529DA0 CfObjectPc primary
// vtable): +0x128 = CActorParam_getHp (lfs f1, 0x17E8(r3); current
// HP) and +0x12C = CActorParam_getDamageScale (lfs f1, 0x17F4(r3); max HP).
// Both are declared with the correct float signature in object/CActorParam.hpp,
// so the calls go through the real type - no cast-only interface needed.
// (The earlier CfObjectHpIf pad guessed these were CfObject slots 54/55, whose
// base implementations return int r3, not float f1.)

// True on the frame the actor enters the given state: the previous state word doesn't have it, the
// current one does.
static inline bool hasEnteredState(cf::CfObjectActor* actor, u32 state) {
    bool entered = false;
    u32 previous = *static_cast<u32*>(actor->CActorState::unk4->setStateBitMask2());
    if (!testActorStatus(actor, &previous, state)) {
        u32 current = *actor->CActorState::unk4->getStateData();
        if (testActorStatus(actor, &current, state)) {
            entered = true;
        }
    }
    return entered;
}

/// Script command: return the current HP of a player character (PC) actor,
/// ceiled and converted to int. The actor is resolved by id (arg 2) via
/// findObjB28ById (pc list lookup); the HP value comes from the CActorParam
/// virtual at vtable+0x128 (CActorParam_getHp, float in f1). On
/// miss, returns -1.
int getPcHp(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectActor* actor = findObjB28ById(id);
    VMArg result;
    if (actor != nullptr) {
        // Dispatch the CActorParam vtable slot at 0x128
        // (CActorParam_getHp).
        CActorParam* obj = reinterpret_cast<CActorParam*>(actor);
        result.type = VM_TYPE_INT;
        // Force ceil(double) and explicit float round before fctiwz.
        float val = (float)ceil(obj->CActorParam_getHp());
        result.value.intVal = (int)val;
    } else {
        result.type = VM_TYPE_INT;
        result.value.intVal = -1;
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: return the current HP rate (%) of a player character (PC)
/// actor. Resolves the actor by id (arg 2) via findObjB28ById (pc list
/// lookup), then reads the max-HP value (vtable+0x12C,
/// CActorParam_getDamageScale) and current-HP value (vtable+0x128,
/// CActorParam_getHp) from the CActorParam vtable, computing
/// `ceil(100.0f * (cur / max))`. On miss, returns -1.
int getPcHpRate(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    CActorParam* actor = reinterpret_cast<CActorParam*>(findObjB28ById(id));
    VMArg result;
    if (actor != nullptr) {
        result.type = VM_TYPE_INT;
        // First virtual: vtable+0x12C returns max-HP (saved in f31 by retail).
        float maxHp = actor->CActorParam_getDamageScale();
        // Second virtual: vtable+0x128 returns current-HP (result in f1, then
        // fdivs against f31 yields cur/max). Order is fixed by retail codegen.
        float curHp = actor->CActorParam_getHp();
        // (float)ceil(...) forces MWCC to emit fdivs+fmuls before ceil,
        // then frsp+fctiwz to round to int (matching retail).
        result.value.intVal = (int)(float)ceil(100.0f * (curHp / maxHp));
    } else {
        result.type = VM_TYPE_INT;
        result.value.intVal = -1;
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: return the current HP of an enemy (ENE) actor, ceiled
/// and converted to int. Mirrors getPcHp but resolves the actor via
/// findObjB48ById (ene list lookup).
int getEneHp(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectActor* actor = findObjB48ById(id);
    VMArg result;
    if (actor != nullptr) {
        CActorParam* obj = reinterpret_cast<CActorParam*>(actor);
        result.type = VM_TYPE_INT;
        // Force ceil(double) and explicit float round before fctiwz.
        float val = (float)ceil(obj->CActorParam_getHp());
        result.value.intVal = (int)val;
    } else {
        result.type = VM_TYPE_INT;
        result.value.intVal = -1;
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: return the current HP rate (%) of an enemy (ENE) actor.
/// Mirrors getPcHpRate but resolves the actor via findObjB48ById (ene list
/// lookup). On miss, returns -1.
int getEneHpRate(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    CActorParam* actor = reinterpret_cast<CActorParam*>(findObjB48ById(id));
    VMArg result;
    if (actor != nullptr) {
        result.type = VM_TYPE_INT;
        float maxHp = actor->CActorParam_getDamageScale();
        float curHp = actor->CActorParam_getHp();
        result.value.intVal = (int)(float)ceil(100.0f * (curHp / maxHp));
    } else {
        result.type = VM_TYPE_INT;
        result.value.intVal = -1;
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: set a battle-state entry on a player character actor.
/// Resolves the actor by id (arg 2) via findObjB28ById (PC list lookup),
/// then populates a CBattleStateEntry struct and dispatches it to
/// CBattleManager::runBattleEvent. When state == 0xce, the unk18 field is
/// forced to 0xa.
int setPcBtlState(VMThread* pThread) {
    int idx = 3;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int state = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int time = getOptInt(pThread, idx, 0);
    int value = getOptInt(pThread, idx, 0);
    int arg6 = getOptInt(pThread, idx, 0);
    int arg7 = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    cf::CfObjectActor* actor = findObjB28ById(id);
    if (actor != nullptr) {
        CBattleStateEntry entry;
        memset(&entry, 0, sizeof(entry));
        entry.unk00 = actor->getTargetId();
        entry.unk04 = 0;
        entry.unk0C = state;
        entry.unk10 = value;
        entry.unk14 = arg6;
        entry.unk20 = time;
        entry.unk24 = arg7;
        if (state == 0xCE) {
            entry.unk10 = 10;
        }
        cf::CBattleManager::getInstance()->runBattleEvent(actor, &entry, nullptr);
    }
    return 0;
}

// Script command: clear a battle-state flag on a player actor. Resolves the
// actor by id (arg 2) and, if the actor exists, dispatches the clear to the
// battle manager's virtual at +0x20 via CBattleMan_ClearActorStatus with a second id (arg 3).
int clearPcBtlState(VMThread* pThread) {
    int id1 = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int id2 = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* actor = findObjB28ById(id1);
    if (actor != nullptr) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->clearActorStatus(actor, (u32)id2);
    }
    return 0;
}

/// Script command: set a battle-state entry on an enemy actor. Resolves the
/// actor by id (arg 2) via findObjB48ById (ENE list lookup), then populates a
/// CBattleStateEntry struct from the remaining optional arguments and
/// dispatches it to CBattleManager::runBattleEvent.
int setEneBtlState(VMThread* pThread) {
    int idx = 3;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int state = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int time = getOptInt(pThread, idx, 0);
    int value = getOptInt(pThread, idx, 0);
    int arg6 = getOptInt(pThread, idx, 0);
    int arg7 = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    cf::CfObjectActor* actor = findObjB48ById(id);
    if (actor != nullptr) {
        CBattleStateEntry entry;
        memset(&entry, 0, sizeof(entry));
        entry.unk00 = actor->getTargetId();
        entry.unk04 = 0;
        entry.unk0C = state;
        entry.unk10 = value;
        entry.unk14 = arg6;
        entry.unk20 = time;
        entry.unk24 = arg7;
        cf::CBattleManager::getInstance()->runBattleEvent(actor, &entry, nullptr);
    }
    return 0;
}

// Script command: clear a battle-state flag on an enemy actor. Resolves the
// actor by id (arg 2) and, if the actor exists, dispatches the clear to the
// battle manager's virtual at +0x20 via CBattleMan_ClearActorStatus with a second id (arg 3).
// Mirror of clearPcBtlState but uses findObjB48ById (ene list lookup) instead
// of findObjB28ById (pc list lookup).
int clearEneBtlState(VMThread* pThread) {
    int id1 = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int id2 = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* actor = findObjB48ById(id1);
    if (actor != nullptr) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->clearActorStatus(actor, (u32)id2);
    }
    return 0;
}

/// Script command: check whether the PC actor with the given id is currently
/// performing an arts attack matching the given arts type. Returns 1 if the
/// actor is attacking with the specified arts, 2 otherwise. The check queries
/// the actor's arts-state sub-object (at offset 4) via testActorStatus with
/// selector 0xa, then compares the matched entry's field_0x77 byte against
/// the provided arts type.
int onPcArtsAttack(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int artsType = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* actor = findObjB28ById(id);

    VMArg result;
    result.type = VM_TYPE_FALSE;
    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) && actor != nullptr) {
        if (hasEnteredState(actor, 10)) {
            cf::CAttackParam* attack = actor->CActorParam_getBattleStats()->unk50;
            if (attack != nullptr && artsType == attack->unk77) {
                result.type = VM_TYPE_TRUE;
            }
        }
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: check whether the enemy actor with the given id is
/// performing an arts attack matching the given arts type. Mirrors
/// onPcArtsAttack but resolves the actor via findObjB48ById (ENE list lookup)
/// and includes extra mode-based logic that checks the battle manager's
/// current target.
int onEneArtsAttack(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int artsType = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    // 0: any attack, 1: only the one shown in a vision, 2: only once that vision has bit 0x4000 set.
    int mode = vmArgOmitChk(pThread, 3) ? 0 : vmArgIntGet(4, vmArgPtrGet(pThread, 3));
    cf::CAttackParam* attack;
    cf::CfObjectActor* actor = findObjB48ById(id);

    VMArg result;
    result.type = VM_TYPE_FALSE;
    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) && actor != nullptr) {
        if (hasEnteredState(actor, 10)) {
            attack = actor->CActorParam_getBattleStats()->unk50;
            if (attack != nullptr && artsType == attack->unk77) {
                if (mode == 1) {
                    cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
                    if (vision != nullptr && vision->getSubObject() == attack) {
                        result.type = VM_TYPE_TRUE;
                    }
                } else if (mode == 2) {
                    cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
                    if (vision != nullptr && vision->getSubObject() == attack && (vision->field_824 & 0x4000)) {
                        result.type = VM_TYPE_TRUE;
                    }
                } else {
                    result.type = VM_TYPE_TRUE;
                }
            }
        }
    }
    vmRetValSet(pThread, &result);
    return 1;
}

// Script command: synchronize two enemy actors by copying a 4-byte field
// from one resolved ene to another. The resolved enes are looked up by id
// (arg 2 = destination, arg 3 = source) via findObjB48ById. The copy
// `*(u32*)((u8*)dest + 0x45B8) = *(u32*)((u8*)src + 0x3F10)` runs only
// when both lookups succeed. The (u8*)obj + literal pattern matches the
// established CBattleState access for deep fields past CfObjectModel /
// CfObjectMove.
int synchro(VMThread* pThread) {
    int id1 = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int id2 = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* dest = findObjB48ById(id1);
    cf::CfObjectActor* src = findObjB48ById(id2);
    if (dest != nullptr && src != nullptr) {
        u32 val = *reinterpret_cast<const u32*>(
            reinterpret_cast<const u8*>(src) + 0x3F10);
        *reinterpret_cast<u32*>(reinterpret_cast<u8*>(dest) + 0x45B8) = val;
    }
    return 0;
}

// name-guess: retail .data:0x80535460 is an anonymous PluginFuncData array;
// no name exists for it in any region's symbols.txt.
static PluginFuncData sPluginUnitCommands[13] = {
    { "getPcHp", getPcHp },
    { "getPcHpRate", getPcHpRate },
    { "getEneHp", getEneHp },
    { "getEneHpRate", getEneHpRate },
    { "setPcBtlState", setPcBtlState },
    { "clearPcBtlState", clearPcBtlState },
    { "setEneBtlState", setEneBtlState },
    { "clearEneBtlState", clearEneBtlState },
    { "onPcArtsAttack", onPcArtsAttack },
    { "onEneArtsAttack", onEneArtsAttack },
    { "synchro", synchro },
    { "learnArts", learnArts },
    { nullptr, nullptr },
};

// Script command: teach a learnable art to the player. Looks up an art-id
// mapping in the bdat table ("ac_p" / "u" columns), resolves the actor slot
// via CtrlObjectParam_GetCharEntry, then dispatches the learn to the actor-param handler
// CtrlObjectParam_ClaimArtsSlotRow with the original art id.
int learnArts(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    (void)Bdat_GetTable_AA34();
    void* fp = getFP("pc_arts");
    u32 val = getBdatStringColumnValue(fp, "pc", id);
    // u8 spill/reload through a 4-byte array forces MWCC to emit the retail
    // `stw r3, 0x8(r1); lbz r3, 0x8(r1)` pattern; a plain `(u8)val` is
    // folded to `rlwinm r3, r3, 0, 24, 31` and the codegen regresses.
    u8 bytes[4];
    *reinterpret_cast<u32*>(bytes) = val;
    u8 byte = bytes[0];
    CtrlObjectParam_GetCharEntry(byte)->claimArtsSlotRow(id);
    return 0;
}

void pluginUnitRegist() {
    vmPluginRegist("unit", sPluginUnitCommands);
}
