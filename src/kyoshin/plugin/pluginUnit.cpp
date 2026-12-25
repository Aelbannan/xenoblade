// Plugin functions for the YGG VM "unit" subsystem (battle units, arts).
// These are called from script via the function table registered in
// pluginUnitRegist.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include <math.h>
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "monolib/vm/yvm2.h"
#include "kyoshin/plugin/pluginArgs.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

namespace cf {
class CfObjectActor;
}
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// CBdat::getInstance (learnArts / clearPcBtlState): plugin/ocBdat.hpp.
int learnArts(VMThread* pThread);
int clearPcBtlState(VMThread* pThread);

using namespace cf;

// True on the frame the actor enters the given state: the previous state word doesn't have it, the
// current one does.
static inline bool hasEnteredState(cf::CfObjectActor* actor, u32 state) {
    bool entered = false;
    u32 previous = *actor->mObjectState->getPrevObjState();
    if (!testActorStatus(actor, &previous, state)) {
        if (actor->hasActorStatus(state)) {
            entered = true;
        }
    }
    return entered;
}

// Script command: HP of the player character `id` (argument 2), rounded up; -1 when it is not there.
int getPcHp(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectActor* actor = findPcByDataId(id);
    VMArg result;
    if (actor != nullptr) {
        result.type = VM_TYPE_INT;
        // Force ceil(double) and explicit float round before fctiwz.
        float val = (float)ceil(actor->getHp());
        result.value.intVal = (int)val;
    } else {
        result.type = VM_TYPE_INT;
        result.value.intVal = -1;
    }
    vmRetValSet(pThread, &result);
    return 1;
}

// Script command: HP of the player character `id` (argument 2) in percent, rounded up; -1 when it is not there.
int getPcHpRate(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    CActorParam* actor = findPcByDataId(id);
    VMArg result;
    if (actor != nullptr) {
        result.type = VM_TYPE_INT;
        float maxHp = actor->getMaxHp();
        // The full HP are read first.
        float curHp = actor->getHp();
        // The conversion to float is needed, without it the code changes.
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
/// findEneByDataId (ene list lookup).
int getEneHp(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfObjectActor* actor = findEneByDataId(id);
    VMArg result;
    if (actor != nullptr) {
        result.type = VM_TYPE_INT;
        // Force ceil(double) and explicit float round before fctiwz.
        float val = (float)ceil(actor->getHp());
        result.value.intVal = (int)val;
    } else {
        result.type = VM_TYPE_INT;
        result.value.intVal = -1;
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: return the current HP rate (%) of an enemy (ENE) actor.
/// Mirrors getPcHpRate but resolves the actor via findEneByDataId (ene list
/// lookup). On miss, returns -1.
int getEneHpRate(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    CActorParam* actor = findEneByDataId(id);
    VMArg result;
    if (actor != nullptr) {
        result.type = VM_TYPE_INT;
        float maxHp = actor->getMaxHp();
        float curHp = actor->getHp();
        result.value.intVal = (int)(float)ceil(100.0f * (curHp / maxHp));
    } else {
        result.type = VM_TYPE_INT;
        result.value.intVal = -1;
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: set a battle-state entry on a player character actor.
/// Resolves the actor by id (arg 2) via findPcByDataId (PC list lookup),
/// then populates a CBattleStateEntry struct and dispatches it to
/// CBattleManager::runBattleEvent. When state == 0xce, the unk18 field is
/// forced to 0xa.
int setPcBtlState(VMThread* pThread) {
    int idx = 3;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int state = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int time = getOptInt(pThread, idx, 0);
    int value = getOptInt(pThread, idx, 0);
    int value2 = getOptInt(pThread, idx, 0);
    int interval = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    cf::CfObjectActor* actor = findPcByDataId(id);
    if (actor != nullptr) {
        CBattleStateEntry entry;
        memset(&entry, 0, sizeof(entry));
        entry.mGiverId = actor->getObjectId();
        entry.mSourceKey = 0;
        entry.mId = state;
        entry.mValue = value;
        entry.mValue2 = value2;
        entry.mTimeLeft = time;
        entry.mInterval = interval;
        if (state == 0xCE) {
            entry.mValue = 10;
        }
        cf::CBattleManager::getInstance()->runBattleEvent(actor, &entry, nullptr);
    }
    return 0;
}

// Script command: end a status (argument 3) of the player character `id` (argument 2).
int clearPcBtlState(VMThread* pThread) {
    int pcId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int statusId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* actor = findPcByDataId(pcId);
    if (actor != nullptr) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->clearActorStatus(actor, (u32)statusId);
    }
    return 0;
}

/// Script command: set a battle-state entry on an enemy actor. Resolves the
/// actor by id (arg 2) via findEneByDataId (ENE list lookup), then populates a
/// CBattleStateEntry struct from the remaining optional arguments and
/// dispatches it to CBattleManager::runBattleEvent.
int setEneBtlState(VMThread* pThread) {
    int idx = 3;
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int state = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int time = getOptInt(pThread, idx, 0);
    int value = getOptInt(pThread, idx, 0);
    int value2 = getOptInt(pThread, idx, 0);
    int interval = vmArgOmitChk(pThread, idx) ? 0 : vmArgIntGet(idx, vmArgPtrGet(pThread, idx++));

    cf::CfObjectActor* actor = findEneByDataId(id);
    if (actor != nullptr) {
        CBattleStateEntry entry;
        memset(&entry, 0, sizeof(entry));
        entry.mGiverId = actor->getObjectId();
        entry.mSourceKey = 0;
        entry.mId = state;
        entry.mValue = value;
        entry.mValue2 = value2;
        entry.mTimeLeft = time;
        entry.mInterval = interval;
        cf::CBattleManager::getInstance()->runBattleEvent(actor, &entry, nullptr);
    }
    return 0;
}

// Script command: end a status (argument 3) of the enemy `id` (argument 2).
int clearEneBtlState(VMThread* pThread) {
    int eneId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int statusId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* actor = findEneByDataId(eneId);
    if (actor != nullptr) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->clearActorStatus(actor, (u32)statusId);
    }
    return 0;
}

// Script command: whether the player character `id` (argument 2) is using the art of argument 3.
int onPcArtsAttack(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int artsType = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* actor = findPcByDataId(id);

    VMArg result;
    result.type = VM_TYPE_FALSE;
    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) && actor != nullptr) {
        if (hasEnteredState(actor, 10)) {
            cf::CAttackParam* attack = actor->getMove()->mArts;
            if (attack != nullptr && artsType == attack->mIdx) {
                result.type = VM_TYPE_TRUE;
            }
        }
    }
    vmRetValSet(pThread, &result);
    return 1;
}

/// Script command: check whether the enemy actor with the given id is
/// performing an arts attack matching the given arts type. Mirrors
/// onPcArtsAttack but resolves the actor via findEneByDataId (ENE list lookup)
/// and includes extra mode-based logic that checks the battle manager's
/// current target.
int onEneArtsAttack(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int artsType = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    // 0: any attack, 1: only the one shown in a vision, 2: only once that vision has bit 0x4000 set.
    int mode = vmArgOmitChk(pThread, 3) ? 0 : vmArgIntGet(4, vmArgPtrGet(pThread, 3));
    cf::CAttackParam* attack;
    cf::CfObjectActor* actor = findEneByDataId(id);

    VMArg result;
    result.type = VM_TYPE_FALSE;
    if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) && actor != nullptr) {
        if (hasEnteredState(actor, 10)) {
            attack = actor->getMove()->mArts;
            if (attack != nullptr && artsType == attack->mIdx) {
                if (mode == 1) {
                    cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
                    if (vision != nullptr && vision->getArts() == attack) {
                        result.type = VM_TYPE_TRUE;
                    }
                } else if (mode == 2) {
                    cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
                    if (vision != nullptr && vision->getArts() == attack && (vision->mFlags & cf::CVisionSub::VISION_CHANGED)) {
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

// Script command: synchro(dest, src) makes the enemy `src` the partner of the
// enemy `dest`. Nothing happens unless both ids resolve.
int synchro(VMThread* pThread) {
    int destId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int srcId = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    cf::CfObjectActor* dest = findEneByDataId(destId);
    cf::CfObjectActor* src = findEneByDataId(srcId);
    if (dest != nullptr && src != nullptr) {
        dest->mPartnerId = src->mObjectId;
    }
    return 0;
}

// name-guess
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
// via CtrlObjectParamWork::getCharEntry, then dispatches the learn to the actor-param handler
// CtrlObjectParam_ClaimArtsSlotRow with the original art id.
int learnArts(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    BdatHeader* fp = CBdat::getInstance()->getFP("pc_arts");
    u8 byte = getBdatStringColumnValue(fp, "pc", id).b;
    cf::CtrlObjectParamWork::getCharEntry(byte)->claimArtsSlotRow(id);
    return 0;
}

void pluginUnitRegist() {
    vmPluginRegist("unit", sPluginUnitCommands);
}
