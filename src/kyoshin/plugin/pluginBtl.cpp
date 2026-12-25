// Auto-scaffolded catalog TU for kyoshin/plugin/pluginBtl
// Plugin functions for the YGG VM "btl" subsystem (battle management).
// These are called from script via the function table registered in
// pluginBtlRegist.
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/cfsys/CfWalkerCore.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/code_800B06A4.hpp"

// Retail symbol has C linkage (plain reloc name); declared here per the
// reloc-name fix rather than including the heavy menu header.

#include "monolib/vm/yvm2.h"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"


// (Actor slots now fold onto their owners: tension 0x304 ->
// cf::CActorParam::setTensionLevel, TP 0x150 ->
// setTp, attack flags +0x08/+0x10 ->
// cf::CfWalkMoveSub::m08/m10, target getter +0xAC ->
// cf::CfObject::getPosVector.)

// CArtsSelectContainer::getInstance/CArtsSelectContainer::lookup: canonical decls in kyoshin/code_801862C0.hpp.

// --- pluginBtl function implementations ---

int startObserve(VMThread* pThread) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->setPartyFlagReset(1);
    return 0;
}

int endObserve(VMThread* pThread) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->setPartyFlagReset(0);
    return 0;
}

int defeatingCount(VMThread* pThread) {
    VMArg* argPtr = vmArgPtrGet(pThread, 1);
    int key = vmArgIntGet(2, argPtr);
    VMArg arg;
    arg.type = 3;
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    arg.value.uintVal = bm->getUnk94Count(key);
    vmRetValSet(pThread, &arg);
    return 1;
}

int isEnd(VMThread* pThread) {
    VMArg arg;
    int result = 0;
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList1.size() == 0) {
        CfEnumListHolder holder(0x20, 0x800);
        cf::CfObjEnumList* list = holder.get();
        list->filterActorStatus(3, 4, 0);
        list = holder.get();
        if (list->mObjList.mCount != 0) {
            result = 1;
        }
    }
    arg.type = !result + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int end(VMThread* pThread) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->refreshChainEnum();
    return 0;
}


int attack(VMThread* pThread) {
    int showArt;
    if (vmArgOmitChk(pThread, 1) != 0) {
        showArt = 1;
    } else {
        showArt = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    }
    for (int i = 0; i < 3; i++) {
        cf::CfObjectPc* actor = dynamic_cast<cf::CfObjectPc*>(cf::CfGameManager::getPlayer(i));
        if (actor != 0) {
            // showArt set: player-side arts on / enemy-side off; cleared: swapped.
            if (showArt != 0) {
                actor->setStateBitMask(0x100);
                actor->setStateBitFlag(0x200);
            } else {
                actor->setStateBitMask(0x200);
                actor->setStateBitFlag(0x100);
            }
        }
    }
    return 0;
}

int attackEne(VMThread* pThread) {
    int targetId;
    if (vmArgOmitChk(pThread, 1) != 0) {
        targetId = 0;
    } else {
        targetId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x100, 0);
    // Count is re-read via the holder accessor every iteration (retail shape).
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* unit = getObjectActor(holder.get()->getObjectAt(i));
        if (targetId == unit->mDataIndex) {
            cf::CBattleManager::getInstance()->registerBattleActor(unit);
        }
    }
    return 0;
}


int selectTgt(VMThread* pThread) {
    VMArg* ocObj;
    if (vmArgOmitChk(pThread, 1) != 0) {
        ocObj = 0;
    } else {
        ocObj = (VMArg*)vmArgOCGet(2, vmArgPtrGet(pThread, 1));
    }
    if (ocObj != 0) {
        CArtsSelectContainer* mgr = CArtsSelectContainer::getInstance();
        cf::CfObject* slot = mgr->lookup(ocObj->value.uintVal);
        if (slot != 0) {
            cf::CfObjectSelectorData::getInstance()->updateFilter((unsigned int)slot->mObjectId);
        }
    } else {
        CfEnumListHolder holder;
        cf::CfObjEnumList* list = holder.get();
        list->startEnumObjects(0x100, 0x802);
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        // Target getter at vtable+0xAC is
        // cf::CfObject::getPosVector on the player object.
        ml::CVec3* target = ((cf::CfObject*)player)->getPosVector();
        list = holder.get();
        list->sortEntriesByDistance(target);
        cf::CfObjectSelectorData::getInstance()->setRequestParams(0x80000003, 0, 0);
        u32 val = holder.get()->findFirstCleanObjectId();
        cf::CfObjectSelectorData::getInstance()->updateFilter(val);
    }
    return 0;
}

int vision(VMThread* pThread) {
    int enable;
    if (vmArgOmitChk(pThread, 1) != 0) {
        enable = 1;
    } else {
        enable = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    }
    if (enable) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->CBattleMan_ClearStateMask(0x200);
    } else {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->setPartyMaskFlag(0x200, 1);
    }
    return 0;
}

int voiceEvent(VMThread* pThread) {
    // Ternary keeps the omit-check/arg-read result in r3 across the merge,
    // matching retail's register allocation.
    if (vmArgOmitChk(pThread, 1) ? 1 : vmArgBoolGet(2, vmArgPtrGet(pThread, 1))) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->raiseBattleFlag10();
    } else {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->dropBattleFlag10();
    }
    return 0;
}

int isVoiceEvent(VMThread* pThread) {
    int result = 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) != 0) {
        if (!CMenuArtsSelect::isCreated() && CMenuPTState::isCreated() == 0) {
            result = 1;
        }
    }
    // Only the bool type byte is written; the value field stays uninitialized.
    VMArg arg;
    arg.type = !result + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int unlockMonadoArts(VMThread* pThread) {
    cf::CtrlObjectParamArtsTable* arts = cf::CtrlObjectParamWork::getCharEntry(1)->getArtsTable();
    for (int i = 0; i < 8; i++) {
        arts->setFlag80(0, 1, i);
        arts->setFlag40(0, 1, i);
    }
    return 0;
}

int setTensionLv(VMThread* pThread) {
    int level;
    if (vmArgOmitChk(pThread, 1) != 0) {
        level = 3;
    } else {
        level = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        cf::CActorParam* action = (cf::CActorParam*)getObjectActor(player);
        if (action != 0) {
            action->setTensionLevel(level - 1);
        }
    }
    return 0;
}

int setTP(VMThread* pThread) {
    int tp;
    int id;
    int argNo = 1;
    if (vmArgOmitChk(pThread, argNo) != 0) {
        tp = 100;
        argNo++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argNo++);
        tp = vmArgIntGet(argNo, arg);
    }
    if (vmArgOmitChk(pThread, argNo) != 0) {
        id = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, argNo++);
        id = vmArgIntGet(argNo, arg);
    }
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* action = getObjectActor(cf::CfGameManager::getPlayer(i));
        if (action != 0) {
            if (id == 0 || id == action->getDataIndex()) {
                action->setTp(tp);
            }
        }
    }
    return 0;
}

int breakVision(VMThread* pThread) {
    if (vmArgOmitChk(pThread, 1) == 0) {
        vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    }
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    cf::CVisionSub* visionList = bm->CBattleMan_FetchVisionObj();
    if (visionList != 0) {
        cf::CfObject* actor = findObjectById(visionList->mActorId);
        cf::CfObjectActor* voiceAction = getObjectActor(actor);
        // Retail re-fetches the manager here instead of caching it across the
        // intervening calls (keeps the frame small).
        bm = cf::CBattleManager::getInstance();
        bm->mVision.routeVisionSlotFx(visionList, 5, 1, 0);
        if (voiceAction != 0) {
            voiceAction->rebootAction();
            voiceAction->clearHoldFlags();
        }
    }
    return 0;
}

int setPTG(VMThread* pThread) {
    int ptg = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm != 0) {
        bm = cf::CBattleManager::getInstance();
        bm->mPartyGauge.setClamped(ptg);
    }
    return 0;
}

int getPTG(VMThread* pThread) {
    u32 ptg = 0;
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm != 0) {
        bm = cf::CBattleManager::getInstance();
        ptg = bm->mPartyGauge.gaugeValue;
    }
    VMArg arg;
    arg.type = 3;
    arg.value.uintVal = ptg;
    vmRetValSet(pThread, &arg);
    return 1;
}

int test(VMThread* pThread) {
    CBdat::getInstance();
    BdatHeader* bdat = CBdat::getInstance()->getFP("ene_arts");
    u32 count = CBdat::getMaxRow(bdat);
    for (int i = 1; i < (int)count; i++) {
        getBdatStringColumnValue(bdat, "name", i);
    }
    return 0;
}

// --- Plugin registration ---

// name-guess: retail .data object 0x80532360, the btl plugin's VM command table.
static PluginFuncData sBtlPluginFuncs[] = {
    { "startObserve", startObserve },
    { "endObserve", endObserve },
    { "defeatingCount", defeatingCount },
    { "isEnd", isEnd },
    { "end", end },
    { "attack", attack },
    { "attackEne", attackEne },
    { "selectTgt", selectTgt },
    { "vision", vision },
    { "voiceEvent", voiceEvent },
    { "isVoiceEvent", isVoiceEvent },
    { "unlockMonadoArts", unlockMonadoArts },
    { "setTensionLv", setTensionLv },
    { "setTP", setTP },
    { "breakVision", breakVision },
    { "setPTG", setPTG },
    { "getPTG", getPTG },
    { "test", test },
    { nullptr, nullptr },
};

void pluginBtlRegist() {
    vmPluginRegist("btl", sBtlPluginFuncs);
}
