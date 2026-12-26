#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/plugin/pluginUi.hpp"
#include "kyoshin/plugin/pluginArgs.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "monolib/util.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

using namespace ml;

// Object selection masks of the three party slots, for the trust effects.
const CfSlotTable pluginTrustEffectSlots = {{cf::CfObjEnumList::ENUM_LEADER,
    cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3}};

// Reads its two arguments and does nothing with them.
void ui_mesGetArts(VMThread* pThread) {
    int num1 = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int num2 = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
}

// winTalk(object, text): opens the talk window of an object.
static int winTalk(VMThread* pThread) {
    int objectId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    const char* str = vmArgStringGet(3, vmArgPtrGet(pThread, 2));
    CUIWindowManager::createTalk(objectId, str, 1);
    return 0;
}

// name-guess
static inline cf::CfObjectImplWalker* getPlayerImpl() {
    cf::CfObjectPc* player = dynamic_cast<cf::CfObjectPc*>(cf::CfGameManager::getPlayer(0));
    return static_cast<cf::CfObjectImplWalker*>(player->mImpl);
}

// pcTalk(kind): starts a conversation between party members (bdat pctalk_01, pctalk_02).
int pcTalk(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    getPlayerImpl()->stepPartyTalk(id, id == 8);
    return 0;
}

// Holds the script while a talk window is open or the party still talks.
int winTalkWait(VMThread* pThread) {
    if (CUIWindowManager::isBlocking(1)) {
        vmWaitModeSet(pThread);
    } else {
        if (getPlayerImpl()->hasAnyFlags(cf::CfObjectImpl::FLAG_PARTY_TALK)) {
            vmWaitModeSet(pThread);
        }
    }
    return 0;
}

// winTalkNoName(text): opens a talk window without a name plate.
int winTalkNoName(VMThread* pThread) {
    CUIWindowManager::createEveTalk(0, vmArgStringGet(2, vmArgPtrGet(pThread, 1)));
    return 0;
}

// fadeIn(frames, color = CMenuFade::COLOR_BLACK).
int fadeIn_1(VMThread* pThread) {
    int time = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int color = getIntArg(pThread, 2, CMenuFade::COLOR_BLACK);
    CUICfManager::createFadeMenu(CMenuFade::KIND_IN, color, -1.0f, -1.0f, time);
    return 0;
}

// fadeOut(frames, color = CMenuFade::COLOR_BLACK).
int fadeOut_1(VMThread* pThread) {
    int time = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int color = getIntArg(pThread, 2, CMenuFade::COLOR_BLACK);
    CUICfManager::createFadeMenu(CMenuFade::KIND_OUT, color, -1.0f, time, -1.0f);
    return 0;
}

static PluginFuncData sUiPluginFuncs[] = {
    { "winTalk", winTalk },
    { "pcTalk", pcTalk },
    { "winTalkWait", winTalkWait },
    { "winTalkNoName", winTalkNoName },
    { "fadeIn", fadeIn_1 },
    { "fadeOut", fadeOut_1 },
    { "fadeWait", fadeWait_1 },
    { "createCol6Sys", createCol6Sys },
    { "createCol6Hint", createCol6Hint },
    { "createCol6Invite", createCol6Invite },
    { "createCol6Init", createCol6Init },
    { "checkCol6Bat", checkCol6Bat },
    { "simpleEventStart", simpleEventStart },
    { "simpleEventEnd", simpleEventEnd },
    { "setTrust", setTrust },
    { "setItemMulti", setItemMulti },
    { "setKizunaTalk", setKizunaTalk },
    { "winSys", winSys },
    { "winSysSelect", winSysSelect },
    { "getSelectNum", getSelectNum },
    { "mesGetArts", mesGetArts },
    { "mesAddPT", mesAddPT },
    { "mesSubPT", mesSubPT },
    { "mesVisionON", mesVisionON },
    { "mesVisionOFF", mesVisionOFF },
    { "mesMonadoON", mesMonadoON },
    { "mesMonadoOFF", mesMonadoOFF },
    { "ptChangeNotice", ptChangeNotice },
    { "save", save },
    { "kizunaTalkStart", kizunaTalkStart },
    { "kizunaTalkEnd", kizunaTalkEnd },
    { "isPrioReq", isPrioReq },
    { "gameClear", gameClear },
    { "setLastTalkNpc", setLastTalkNpc },
    { "isSETalkVoiceWait", isSETalkVoiceWait },
    { "setSETalkVoiceWait", setSETalkVoiceWait },
    { "clearSETalkVoiceWait", clearSETalkVoiceWait },
    { nullptr, nullptr },
};

// Holds the script while a fade runs.
int fadeWait_1(VMThread* pThread) {
    CMenuFade* fade = CMenuFade::getInstance();
    if (fade && fade->isActive()) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

int createCol6Sys(VMThread* pThread) {
    CUIWindowManager::createCol6System();
    return 0;
}

int createCol6Hint(VMThread* pThread) {
    CUIWindowManager::createCol6Hint();
    return 0;
}

int createCol6Invite(VMThread* pThread) {
    int npcId = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int points = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int people = vmArgIntGet(4, vmArgPtrGet(pThread, 3));
    CUIWindowManager::createCol6Invite((u16)npcId, (u8)points, (u8)people);
    return 0;
}

int createCol6Init(VMThread* pThread) {
    ShowCol6Parts();
    return 0;
}

int checkCol6Bat(VMThread* pThread) {
    CUIWindowManager::createCol6CheckBat();
    return 0;
}

int simpleEventStart(VMThread* pThread) {
    startSimpleEvent();
    return 0;
}

int simpleEventEnd(VMThread* pThread) {
    endSimpleEvent();
    return 0;
}

// setTrust(slot A, slot B, pair, change): changes the affinity of a character pair, kept
// in 0..5000, and shows the up or down effect on both characters.
int setTrust(VMThread* pThread) {
    int slotA = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int slotB = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int pair = vmArgIntGet(4, vmArgPtrGet(pThread, 3));
    int change = vmArgIntGet(5, vmArgPtrGet(pThread, 4));

    // The full change is kept for the message, even when the value reached its limit.
    int saved = 0;
    int cur = getGameFlag(pair + FLAG_PC_RELATE);
    int val = cur + change;
    if (val < 0) val = 0;
    if (val > 0x1388) {
        saved = change;
        change = change - (val - 0x1388);
        if (change < 0) change = 0;
        val = 0x1388;
    }
    setGameFlag(pair + FLAG_PC_RELATE, val);
    if (saved != 0) change = saved;

    if (change != 0) {
        int effectId = 0;
        if (change > 0) {
            effectId = 0xac;
            playUISound(0x34);
        } else if (change < 0) {
            effectId = 0xae;
            playUISound(0x36);
        }

        // The slots are given from 1.
        slotA--;
        slotB--;
        if (slotA < 0) slotA = 0;
        else if (slotA > 2) slotA = 2;
        if (slotB < 0) slotB = 0;
        else if (slotB > 2) slotB = 2;

        CfSlotTable tbl = pluginTrustEffectSlots;
        int done = 0;
        CfEnumListHolder holder;

        holder.get()->startEnumObjects(tbl.values[slotA], 0);
        if (holder.get()->mObjList.mCount >= 1) {
            if (!isKizunaTalk()) {
                CTaskGameEff::createCasterEffect(effectId, dynamic_cast<cf::CfObjectMove*>(holder.get()->getEntryAt(0)->object));
            }
            done++;
        }

        holder.get()->startEnumObjects(tbl.values[slotB], 0);
        if (holder.get()->mObjList.mCount >= 1) {
            if (!isKizunaTalk()) {
                CTaskGameEff::createCasterEffect(effectId, dynamic_cast<cf::CfObjectMove*>(holder.get()->getEntryAt(0)->object));
            }
            done++;
        }

        if (done >= 2) {
            CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_PARTY_AFFINITY, 0, pair, change);
        }
    }
    return 0;
}

// setItemMulti(item, item, item, item, flag): "item received" window. All arguments may
// be omitted.
int setItemMulti(VMThread* pThread) {
    int b;
    int idx = 1;

    int itemId1 = getOptInt(pThread, idx, 0);

    int itemId2 = getOptInt(pThread, idx, 0);

    int itemId3 = getOptInt(pThread, idx, 0);

    int itemId4 = getOptInt(pThread, idx, 0);

    if (vmArgOmitChk(pThread, idx)) {
        b = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        b = vmArgBoolGet(idx, arg);
    }

    CUIWindowManager::createGetItemMulti(itemId1, itemId2, itemId3, itemId4, 0, 1, 0, 1, b != 0);
    return 0;
}

int setKizunaTalk(VMThread* pThread) {
    CUIWindowManager::createKizunaTalk(vmArgIntGet(2, vmArgPtrGet(pThread, 1)));
    return 0;
}

int winSys(VMThread* pThread) {
    CUIWindowManager::createSystemWindow(vmArgStringGet(2, vmArgPtrGet(pThread, 1)), nullptr, 0);
    return 0;
}

// winSysSelect(text, choice, choice).
int winSysSelect(VMThread* pThread) {
    const char* str1 = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    const char* str2 = vmArgStringGet(3, vmArgPtrGet(pThread, 2));
    const char* str3 = vmArgStringGet(4, vmArgPtrGet(pThread, 3));
    CUIWindowManager::createSysWinSelect(str1, str2, str3);
    return 0;
}

int getSelectNum(VMThread* pThread) {
    VMArg arg;
    arg.type = VM_TYPE_INT;
    arg.value.uintVal = CUIWindowManager::getSelectNum();
    vmRetValSet(pThread, &arg);
    return 1;
}

// mesGetArts(character, art): "<character> learned <art>".
int mesGetArts(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    int idx = vmArgIntGet(3, vmArgPtrGet(pThread, 2));

    char* row = BdatGetStrDirect(cf::CfBdat::spBtlPcListFileData, "name", id);
    char* sIdx = BdatGetStrByTableKey("pc_arts", "name", idx);
    char* sName = BdatGetStrByTableKey("MNU_sysmes", "name", 7);
    char* sFoot = BdatGetStrByTableKey("MNU_sysmes", "name", 0xa);

    ml::FixStr<64> str;
    str.format("%s%s%s", row, sName, sIdx);
    CUIWindowManager::createSystemWindow(str.mString, sFoot, nullptr, 0);
    return 0;
}

// Tells that a character joined or left the party.
static void mesPTSet(int id, int captionIdx) {
    char* name = BdatGetStrDirect(cf::CfBdat::spBtlPcListFileData, "name", id);
    CUIWindowManager::createSystemWindow(name, BdatGetStrByTableKey("MNU_sysmes", "name", captionIdx), nullptr, 0);
}

int mesAddPT(VMThread* pThread) {
    mesPTSet(vmArgIntGet(2, vmArgPtrGet(pThread, 1)), 0xb);
    return 0;
}

int mesSubPT(VMThread* pThread) {
    mesPTSet(vmArgIntGet(2, vmArgPtrGet(pThread, 1)), 0xc);
    return 0;
}

// Opens a system window with a fixed text of the system message table.
static int showSystemMessage(int index) {
    CUIWindowManager::createSystemWindow(BdatGetStrByTableKey("MNU_sysmes", "name", index), nullptr, 0);
    return 0;
}

int mesVisionON(VMThread* pThread) { return showSystemMessage(0xd); }
int mesVisionOFF(VMThread* pThread) { return showSystemMessage(0xe); }
int mesMonadoON(VMThread* pThread) { return showSystemMessage(0xf); }
int mesMonadoOFF(VMThread* pThread) { return showSystemMessage(0x10); }

int ptChangeNotice(VMThread* pThread) {
    cf::CfGameManager::enablePadFlags(-1, 1);
    CUIWindowManager::createPTChangeNotice(0);
    return 0;
}

int save(VMThread* pThread) {
    if (!(gmPauseFlags & PAUSE_FLAG_SAVE_DISABLED)) CUIWindowManager::createSysWinSave();
    return 0;
}

int kizunaTalkStart(VMThread* pThread) {
    startKizunaTalk();
    gmPauseFlags |= PAUSE_FLAG_KIZUNA_TALK;
    cf::CfGameManager::restartFieldBgm();
    return 0;
}

int kizunaTalkEnd(VMThread* pThread) {
    gmPauseFlags &= ~PAUSE_FLAG_KIZUNA_TALK;
    endKizunaTalk();
    return 0;
}

// TRUE while a priority request is open.
int isPrioReq(VMThread* pThread) {
    VMArg arg;
    bool busy = CUICfManager::isPrioReq();
    arg.type = !busy + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int gameClear(VMThread* pThread) {
    CUICfManager::createGameClearMenu();
    return 0;
}

// Records which row of the NPC list was talked to last; an id of 0 or less clears the
// record.
int setLastTalkNpc(VMThread* pThread) {
    int id = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    if (id <= 0) {
        cf::CtrlObjectParamWork::setLastTalkNpc(0);
        return 0;
    }
    BdatHeader* tbl = cf::CfBdat::spFldNpcListFileData;
    int count = CBdat::getMaxRow(tbl);
    for (int i = 1; i <= count; i++) {
        if (BdatGetU16Direct(tbl, "rlt_meet", i) == id) {
            cf::CtrlObjectParamWork::setLastTalkNpc(i);
            break;
        }
    }
    return 0;
}

// TRUE while a talk voice is still to be waited for.
int isSETalkVoiceWait(VMThread* pThread) {
    VMArg arg;
    arg.type = !isTalkVoiceWait() + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int setSETalkVoiceWait(VMThread* pThread) {
    setTalkVoiceWait();
    return 0;
}

int clearSETalkVoiceWait(VMThread* pThread) {
    clearTalkVoiceWait();
    return 0;
}

void pluginUiRegist() {
    vmPluginRegist("ui", sUiPluginFuncs);
}
