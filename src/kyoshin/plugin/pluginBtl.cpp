// Plugin functions for the YGG VM "btl" subsystem (battle management).
// These are called from script via the function table registered in
// pluginBtlRegist.
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

#include "monolib/vm/yvm2.h"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CArtsSelectContainer.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"


int startObserve(VMThread* pThread) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->setObserving(1);
    return 0;
}

int endObserve(VMThread* pThread) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->setObserving(0);
    return 0;
}

int defeatingCount(VMThread* pThread) {
    VMArg* argPtr = vmArgPtrGet(pThread, 1);
    int key = vmArgIntGet(2, argPtr);
    VMArg arg;
    arg.type = VM_TYPE_INT;
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    arg.value.uintVal = bm->getDefeatCount(key);
    vmRetValSet(pThread, &arg);
    return 1;
}

int isEnd(VMThread* pThread) {
    VMArg arg;
    int result = 0;
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActors.size() == 0) {
        CfEnumListHolder holder(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
        cf::CfObjEnumList* list = holder.get();
        list->filterActorStatus(cf::ACTOR_STATE_IDLE, cf::ACTOR_STATE_JUMP, 0);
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
    bm->endBattle();
    return 0;
}


int attack(VMThread* pThread) {
    int begin;
    if (vmArgOmitChk(pThread, 1) != 0) {
        begin = 1;
    } else {
        begin = vmArgBoolGet(2, vmArgPtrGet(pThread, 1));
    }
    for (int i = 0; i < 3; i++) {
        cf::CfObjectPc* actor = dynamic_cast<cf::CfObjectPc*>(cf::CfGameManager::getPlayer(i));
        if (actor != nullptr) {
            // The party draws its weapons and fights, or stops.
            if (begin != 0) {
                actor->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
                actor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_END);
            } else {
                actor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
                actor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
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
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, 0);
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
        ocObj = nullptr;
    } else {
        ocObj = vmArgOCGet(2, vmArgPtrGet(pThread, 1));
    }
    if (ocObj != nullptr) {
        CScriptObjectTable* objects = CScriptObjectTable::getInstance();
        cf::CfObject* target = objects->lookup(ocObj->value.uintVal);
        if (target != nullptr) {
            cf::CfObjectSelectorData::getInstance()->requestTarget((unsigned int)target->mObjectId);
        }
    } else {
        CfEnumListHolder holder;
        cf::CfObjEnumList* list = holder.get();
        list->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, cf::CfObjEnumList::ENUM_OPT_VISIBLE |
                cf::CfObjEnumList::ENUM_OPT_ALIVE);
        ml::CVec3* leaderPos = cf::CfGameManager::getPlayer(0)->getPosVector();
        list = holder.get();
        list->sortEntriesByDistance(leaderPos);
        cf::CfObjectSelectorData::getInstance()->setRequestParams(cf::CfObjEnumList::ENUM_TARGET_ENE, 0, 0);
        u32 id = holder.get()->findFirstUnmarkedId();
        cf::CfObjectSelectorData::getInstance()->requestTarget(id);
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
        bm->clearFlags(cf::CBattleManager::BATTLE_FLAG_NO_VISION);
    } else {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->setFlag(cf::CBattleManager::BATTLE_FLAG_NO_VISION, 1);
    }
    return 0;
}

int voiceEvent(VMThread* pThread) {
    if (vmArgOmitChk(pThread, 1) ? 1 : vmArgBoolGet(2, vmArgPtrGet(pThread, 1))) {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->startVoiceEvent();
    } else {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->endVoiceEvent();
    }
    return 0;
}

int isVoiceEvent(VMThread* pThread) {
    int result = 0;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) {
        if (!CMenuArtsSelect::isCreated() && !CMenuPTState::isCreated()) {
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
    cf::CtrlObjectParamArtsTable* arts = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK)->getArtsTable();
    for (int i = 0; i < 8; i++) {
        arts->unlockLevel7(0, 1, i);
        arts->unlockLevel10(0, 1, i);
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
        cf::CActorParam* action = getObjectActor(player);
        if (action != nullptr) {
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
        if (action != nullptr) {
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
    cf::CVisionSub* vision = bm->getActiveVision();
    if (vision != nullptr) {
        cf::CfObject* object = findObjectById(vision->mActorId);
        cf::CfObjectActor* actor = getObjectActor(object);
        // The manager is fetched again here.
        bm = cf::CBattleManager::getInstance();
        bm->mVision.applyChange(vision, cf::CVision::CHANGE_DEAD, 1, nullptr);
        if (actor != nullptr) {
            actor->rebootAction();
            actor->clearHoldFlags();
        }
    }
    return 0;
}

int setPTG(VMThread* pThread) {
    int ptg = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm != nullptr) {
        bm = cf::CBattleManager::getInstance();
        bm->mPartyGauge.setClamped(ptg);
    }
    return 0;
}

int getPTG(VMThread* pThread) {
    u32 ptg = 0;
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm != nullptr) {
        bm = cf::CBattleManager::getInstance();
        ptg = bm->mPartyGauge.gaugeValue;
    }
    VMArg arg;
    arg.type = VM_TYPE_INT;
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

// name-guess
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
