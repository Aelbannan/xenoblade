#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/menu/CMenuUpdate.hpp"
#include "kyoshin/menu/CMenuSelectShop.hpp"
#include "kyoshin/CSimpleEveTalkWin.hpp"
#include "kyoshin/CSysWinSave.hpp"
#include "kyoshin/menu/CMenuItemExchange.hpp"
#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/menu/CMenuKizunaTalk.hpp"
#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/menu/CMenuBattleEnd.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/CSystemWindow.hpp"
#include "kyoshin/CSysWinSelect.hpp"
#include "kyoshin/CSysWinScenarioLog.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CTalkWindow.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/CCol6SystemApi.hpp"
#include "kyoshin/CCol6System.hpp"
#include "kyoshin/CCol6Invite.hpp"
#include "kyoshin/CCol6CheckBat.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getPlayer

#include <types.h>
#include <string.h>

CUIWindowManager* CUIWindowManager::spInstance;
u16 sSelectNum;
void CtrlRemote_ResetSlotArrayObj(void* obj);
void GetItemMulti_ClearDoneLatch();
void TalkWin_ClearFlag_BDD0();

typedef reslist<IUIWindow*>::iterator WindowIter;
typedef _reslist_node<IUIWindow*> WindowNode;

// Singleton ctor: CProcess base first, then the complete-object vtable, the
// IFlagEvent sub-vtable, the scene, and the two window queues (each reslist
// default-constructs its sentinel, then reserves 8 node slots from the
// scene's alloc handle). Closes with the global timer-id reset.
CUIWindowManager::CUIWindowManager(CScn* pScene, mtl::ALLOC_HANDLE mHandle)
    : mScene(pScene) {
    mWindowParent = NULL;
    mRemoveAll = false;
    mCloseAll = false;

    mWindowList.reserve(pScene->getAllocHandle(), 8);
    mTalkWindowList.reserve(pScene->getAllocHandle(), 8);

    Col6_ClearGlobals_D0B8();
    resetQuestWindow();
    GetItemMulti_ClearDoneLatch();
    TalkWin_ClearFlag_BDD0();
    sSelectNum = 0;
}

// Retail dtor: destroys the two reslist window queues (the reslist dtors
// inline to the vtable-store + clear + free shape), then the CProcess base
// and the delete-this guard driven by the r4 delete flag.
CUIWindowManager::~CUIWindowManager() {}

CUIWindowManager* CUIWindowManager::getInstance() {
    return CUIWindowManager::spInstance;
}

// Init constructs the child CTest task (CProcess base ctor, CTTask<CTest>
// interim vtable, null PTMF callbacks, CTest vtable) in work memory.

void CUIWindowManager::Init() {
    CTest* inst = new (CWorkThreadSystem::getWorkMem()) CTest();
    mWindowParent = inst;
    inst->Regist(CUIWindowManager::spInstance, false);
    cf::IFlagEvent* flagEvent = this; // implicit MI conversion -- do not static_cast / ternary / if
    CtrlRemote_FetchSharedBufPtr();
    CtrlRemote_ResetSlotArrayObj(flagEvent);
}

void CUIWindowManager::Term() {
    cf::IFlagEvent* flagEvent = this; // implicit MI conversion -- do not static_cast / ternary / if
    CtrlRemote_FetchSharedBufPtr();
    CtrlRemote_ResetSlotArrayByIndex((u32)flagEvent);

    mWindowParent->SetRemove();
    CUIWindowManager::spInstance = NULL;
}

static inline s32 getWindowSelectNum(IUIWindow* window) {
    if (window->mTagProc == NULL) {
        return window->mSelectNum;
    }
    return window->mTagProc->field_828;
}

void CUIWindowManager::Move() {
    if (spInstance == NULL) {
        return;
    }

    WindowIter pending[16];
    int count;

    for (WindowIter it = spInstance->mWindowList.begin(); it != spInstance->mWindowList.end(); ++it) {
        s32 selectNum = getWindowSelectNum(*it);
        if (selectNum > 0) {
            sSelectNum = (u16)selectNum;
            break;
        }
    }
    for (WindowIter it = spInstance->mTalkWindowList.begin(); it != spInstance->mTalkWindowList.end(); ++it) {
        s32 selectNum = getWindowSelectNum(*it);
        if (selectNum > 0) {
            sSelectNum = (u16)selectNum;
            break;
        }
    }

    for (WindowIter it = mWindowList.begin(); it != mWindowList.end(); ++it) {
        if ((*it)->mCloseRequest != 0 || mCloseAll != 0) {
            for (WindowIter walk = mWindowList.begin(); walk != mWindowList.end(); ++walk) {
                (*walk)->mCloseRequest = 1;
            }
            break;
        }
    }

    for (WindowIter it = mTalkWindowList.begin(); it != mTalkWindowList.end(); ++it) {
        if ((*it)->mCloseRequest != 0 || mCloseAll != 0) {
            for (WindowIter walk = mTalkWindowList.begin(); walk != mTalkWindowList.end(); ++walk) {
                (*walk)->mCloseRequest = 1;
            }
            break;
        }
    }

    count = 0;
    for (WindowIter it = mWindowList.begin(); it != mWindowList.end(); ++it) {
        if ((*it)->mRemoveRequest != 0 || mRemoveAll != 0) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        mWindowList.erase(pending[i]);
    }

    count = 0;
    for (WindowIter it = mTalkWindowList.begin(); it != mTalkWindowList.end(); ++it) {
        if ((*it)->mRemoveRequest != 0 || mRemoveAll != 0) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        mTalkWindowList.erase(pending[i]);
    }

    mRemoveAll = false;
    mCloseAll = false;
}

// Window-creation dispatcher keyed on the request id. Each accepted range
// creates a CMenuUpdate window via MenuUpdate_SpawnProcessForMode / CMenuLandTelop::create and queues
// it on the primary window list; the quest path (0x221..0x607) additionally
// gates on flag-memory resources, the talk-event bit and the player's
// current target.
void CUIWindowManager::FlagEvent1(int id, int arg2, int arg3) {
    // Tested once up front and again inside the 0x20c9 case; MWCC keeps a
    // single compare in cr1 and re-branches at both sites.
    if (arg2 == arg3) {
        return;
    }

    switch (id) {
    case 0x221 ... 0x607: {
        // Quest window: gated on two flag-memory resources, the manager
        // singleton, and the quest-entry text lookup not returning 2.
        if (arg2 != 0 && arg2 != 0xc8 && arg2 != 0xfe && arg2 != 0xff) {
            bool locked = CtrlRemote_TouchBitByArg(0x334b) == 0;
            if (locked) {
                return;
            }
            locked = CtrlRemote_TouchBitByArg(0x337f) == 0;
            if (locked) {
                return;
            }
            // Null-check the singleton, but do not keep it live across the
            // flag-memory calls below (retail re-reads the global each phase).
            if (CUIWindowManager::spInstance == NULL) {
                return;
            }
            if (BdatGetU8Direct(
                    gQuestBdatTables[getQuestMapId(id - 0x220)],
                    "qst_genre", id - 0x220) == 2) {
                return;
            }
            CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(CUIWindowManager::spInstance->mWindowParent,
                                            CUIWindowManager::spInstance->mScene, 1, id - 0x220, 0, 0);
            if (win == NULL) {
                return;
            }
            reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
            list.insert(list.end(), win);
        }
        break;
    }
    case 0xa21 ... 0xb4b: {
        // Plain update window.
        CUIWindowManager* inst = CUIWindowManager::spInstance;
        if (inst == NULL) {
            return;
        }
        CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(inst->mWindowParent,
                                        inst->mScene, 2, 0, 0, 0);
        if (win == NULL) {
            return;
        }
        reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
        list.insert(list.end(), win);
        break;
    }
    case 0x609 ... 0x797: {
        // Talk-target update window: only while a talk event is active
        // and the player has a live, flagged talk target.
        if ((gmGameFlags & 0x01000000) != 0) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != NULL) {
                int sel = player->CObjectParam_getSelfObjectId();
                if (sel != 0) {
                    cf::CfObject* target = findObjectById(sel);
                    if (target != NULL && (target->unk64 & 8) != 0) {
                        CtrlObjectParam_SetWorkTailValue(target->unk8C_3);
                    }
                }
            }
        }
        CUIWindowManager* inst = CUIWindowManager::spInstance;
        if (inst == NULL) {
            return;
        }
        CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(inst->mWindowParent,
                                        inst->mScene, 2, 0, 0, 0);
        if (win == NULL) {
            return;
        }
        reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
        list.insert(list.end(), win);
        break;
    }
    case 0x20c9 ... 0x24af: {
        if (arg2 == arg3) {
            return;
        }
        if (arg2 != 1) {
            return;
        }
        // The map area is revealed even when the telop cannot be shown.
        int landmark = id - 0x20c8;
        CUIWindowManager* inst = CUIWindowManager::spInstance;
        if (inst != NULL) {
            CMenuLandTelop* win = CMenuLandTelop::create(inst->mWindowParent,
                                            inst->mScene,
                                            landmark, 0);
            if (win != NULL) {
                reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
                list.insert(list.end(), win);
            }
        }
        TryRevealMapArea(BdatGetU8ByTableKey("landmarklist", "mapID", landmark));
        break;
    }
    }
}

// Singleton accessor/creator: return the existing manager, or allocate a
// 0xA4-byte instance from the work heap, construct it (falling back to the
// MEM2 handle when the caller passes -1), register it under `pParent`, and
// cache it in the global singleton slot.
CUIWindowManager* CUIWindowManager::create(CProcess* pParent, CScnNw4r* pScene,
                                           mtl::ALLOC_HANDLE mHandle) {
    if (spInstance != NULL) {
        return spInstance;
    }
    if ((u32)mHandle == 0xFFFFFFFF) {
        mHandle = mtl::MemManager::getHandleMEM2();
    }
    CUIWindowManager* inst = new (CWorkThreadSystem::getWorkMem()) CUIWindowManager(pScene, mHandle);
    spInstance = inst;
    inst->Regist(pParent, false);
    return spInstance;
}

// Talk window. An open one of the same speaker is removed first, and the new one
// is told that it replaced it.
IUIWindow* CUIWindowManager::createTalk(u32 objectId, const char* text, u32 voice) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (CUICfManager_getArcResourceAccessor() == NULL) {
        return NULL;
    }

    // An open window with the same objectId is retired and unlinked (first match
    // only); the new window is then told whether it replaced one.
    bool found = false;
    {
        // A node walk, not reslist iterators: through operator*'s reference
        // MWCC emits the objectId compare with its operands swapped. n is defined
        // before sentinel: that order puts the sentinel in r3 (retail alloc).
        WindowNode* n = CUIWindowManager::spInstance->mTalkWindowList.mStartNodePtr->mNext;
        WindowNode* sentinel = CUIWindowManager::spInstance->mTalkWindowList.mStartNodePtr;
        for (; n != sentinel; n = n->mNext) {
            if (n->mItem->mObjectId == objectId) {
                n->mItem->SetRemove();
                found = true;
                WindowNode* prev = n->mPrev;
                WindowNode* next = n->mNext;
                prev->mNext = next;
                next->mPrev = prev;
                n->mNext = NULL;
                break;
            }
        }
    }

    // Retail queues the factory result without a null check.
    CTalkWindow* win = TalkWin_Create_CC78(CUIWindowManager::spInstance->mWindowParent,
                                           CUIWindowManager::spInstance->mScene, objectId, text,
                                           found, 0, voice);
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mTalkWindowList;
    list.insert(list.end(), win);
    return win;
}

// The talk window of this speaker closes itself after its last page.
void CUIWindowManager::closeTalkWhenDone(u32 objectId) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return;
    }
    if (objectId == 0) {
        return;
    }

    for (WindowIter it = inst->mTalkWindowList.begin(); it != inst->mTalkWindowList.end(); ++it) {
        u32 winId = (*it)->mObjectId;
        if (winId == objectId) {
            CTalkWindow* talk = dynamic_cast<CTalkWindow*>(*it);
            if (talk != NULL) {
                talk->mCloseWhenDone = 1;
            }
            return;
        }
    }
}

// Asks the talk windows to close, or removes them at once.
void CUIWindowManager::closeTalks(int ask) {
    if (CUIWindowManager::spInstance == NULL) {
        return;
    }

    WindowIter pending[16];
    int count = 0;
    for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
        if (ask != 0) {
            (*it)->mCloseRequest = 1;
        } else {
            (*it)->mForceClose = 1;
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        CUIWindowManager::spInstance->mTalkWindowList.erase(pending[i]);
    }
}

// Talk window without a name plate. Null when an open one took the text.
IUIWindow* CUIWindowManager::createEveTalk(u32 objectId, const char* text) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (CUICfManager_getArcResourceAccessor() == NULL) {
        return NULL;
    }
    // Retail reloads the singleton for the factory args (its live range
    // ends at the guard check) instead of keeping it in a saved register.
    CSimpleEveTalkWin* win = eveTalkWinCreateRegister(CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene, objectId, text, 0);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mTalkWindowList;
    list.insert(list.end(), win);
    return win;
}

// System window with one text. An empty text opens nothing.
IUIWindow* CUIWindowManager::createSystemWindow(const char* str, CScn* scene, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (str[0] == 0) {
        return NULL;
    }
    if (force == 0 && CUICfManager::requestMessage(str) != 0) {
        return NULL;
    }
    CSystemWindow* win = SysWinCreateSingleton(
        CUIWindowManager::spInstance->mWindowParent,
        scene != NULL ? scene : CUIWindowManager::spInstance->mScene, 0, str, NULL);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// System window with two texts.
IUIWindow* CUIWindowManager::createSystemWindow(const char* str1, const char* str2, CScn* scene, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (force == 0 && CUICfManager::requestMessage(str1, str2) != 0) {
        return NULL;
    }
    CSystemWindow* win = SysWinCreateSingleton(
        CUIWindowManager::spInstance->mWindowParent,
        scene != NULL ? scene : CUIWindowManager::spInstance->mScene, 1, str1, str2);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Window about a buff.
IUIWindow* CUIWindowManager::createSysWinBuff(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinBuff* win = CSysWinBuff::create(inst->mWindowParent, inst->mScene, (u16)id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Scenario log window.
IUIWindow* CUIWindowManager::createSysWinScenarioLog() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinScenarioLog* win = CSysWinScenarioLog::create(inst->mWindowParent, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// System window with a question and two answers (script command winSysSelect).
IUIWindow* CUIWindowManager::createSysWinSelect(const char* str1, const char* str2, const char* str3) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinSelect* win = SysWinSelectCreate(inst->mWindowParent, inst->mScene, str1, str2, str3);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Quest window.
IUIWindow* CUIWindowManager::createQuestWin(u32 questId, u32 state, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (force == 0 && CUICfManager::requestQuest(questId, state) != 0) {
        return NULL;
    }
    // Retail queues the factory result without a null check.
    CQuestWindow* win = createQuestWindow(CUIWindowManager::spInstance->mWindowParent,
                                          CUIWindowManager::spInstance->mScene, questId, state);
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Update notice. Quests of genre 2 get none.
IUIWindow* CUIWindowManager::createMenuUpdate(int mode, u32 id, s32 arg2,
                                    s32 arg3) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (mode == 1) {
        int idx = (int)getQuestMapId(id);
        if (BdatGetU8Direct(gQuestBdatTables[idx], "qst_genre",
                              id) == 2) {
            return NULL;
        }
    }
    CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(
        CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene,
        mode, (int)id, (int)arg2, (int)arg3);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Name of a landmark.
IUIWindow* CUIWindowManager::createLandTelop(u32 landmark, u32 arg) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuLandTelop* win = CMenuLandTelop::create(inst->mWindowParent, inst->mScene, (u16)landmark, (u8)arg);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Reconstruction of Colony 6 (script command createCol6Sys).
IUIWindow* CUIWindowManager::createCol6System() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6System* win = col6SysCreate(inst->mWindowParent, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Colony 6 hint window.
IUIWindow* CUIWindowManager::createCol6Hint() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6Hint* win = col6HintAlloc(inst->mWindowParent, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Colony 6 invitation.
IUIWindow* CUIWindowManager::createCol6Invite(u32 mode, u32 arg1, u32 arg2) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6Invite* win = CCol6Invite::Create(inst->mWindowParent, mode, arg1, arg2);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Messages after a Colony 6 battle.
IUIWindow* CUIWindowManager::createCol6CheckBat() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6CheckBat* win = CCol6CheckBat::Create(inst->mWindowParent);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Choice between buying and selling. Not while a quest count is shown.
IUIWindow* CUIWindowManager::createSelectShop(u32 shopId) {
    if (CUIWindowManager::spInstance == NULL) {
        return NULL;
    }
    if (CMenuQstCnt::isCreated()) {
        return NULL;
    }
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    CMenuSelectShop* win = CMenuSelectShop::create(inst->mWindowParent, inst->mScene, shopId);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return (IUIWindow*)(void*)win;
}

// Item exchange window.
IUIWindow* CUIWindowManager::createItemExchange(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuItemExchange* win = CMenuItemExchange::create(inst->mWindowParent, inst->mScene, id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Window for up to four items by id.
IUIWindow* CUIWindowManager::createGetItemMulti(u32 itemId1, u32 itemId2, u32 itemId3, u32 itemId4, u32 itemId5,
                                    bool a6, bool force, bool a8, bool a9) {
    // Retail homes the stack byte arg into a callee-saved register with a
    // single lbz at entry and forwards it unmasked.
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (!force && CUICfManager::requestItemIds(itemId1, itemId2, itemId3, itemId4, itemId5)) {
        return NULL;
    }
    CMenuGetItemMulti* win = GetItemMulti_CreateInstance(
        CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene,
        itemId1, itemId2, itemId3, itemId4, a6, a8, a9);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// The same window for item records.
IUIWindow* CUIWindowManager::createGetItemMulti(CItemFour* box, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (force == 0 && CUICfManager::requestItems(box) != 0) {
        return NULL;
    }
    CMenuGetItemMulti* win = GetItemMulti_CreateSimple(CUIWindowManager::spInstance->mWindowParent,
                                               CUIWindowManager::spInstance->mScene, box);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Heart-to-heart window.
IUIWindow* CUIWindowManager::createKizunaTalk(u32 charId) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuKizunaTalk* win = CMenuKizunaTalk::create(CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene, charId);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Quest count notice.
IUIWindow* CUIWindowManager::createQstCnt0(u32 questId, u32 targetId, u32 count, u32 goal) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuQstCnt* win = CMenuQstCnt::create(
        inst->mWindowParent, inst->mScene,
        (u16)questId, (u16)targetId, (u8)count, (u8)goal, 0);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Quest count notice for the other kind of target.
IUIWindow* CUIWindowManager::createQstCnt1(u32 questId, u32 targetId, u32 count, u32 goal) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuQstCnt* win = CMenuQstCnt::create(
        inst->mWindowParent, inst->mScene,
        (u16)questId, (u16)targetId, (u8)count, (u8)goal, 1);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Battle end window.
IUIWindow* CUIWindowManager::createBattleEnd(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuBattleEnd* win = CMenuBattleEnd::create(inst->mWindowParent, inst->mScene, 2, id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Notice that the party changed.
IUIWindow* CUIWindowManager::createPTChangeNotice(u32 force) {
    // No local caching of the singleton here: retail reloads the global
    // around each call instead of keeping it in a saved register.
    if (CUIWindowManager::spInstance == NULL) {
        return NULL;
    }
    if (force == 0 && CUICfManager::requestPTChangeNotice()) {
        return NULL;
    }
    CMenuPTChangeNotice* win = PTNotice_Create_3B9C(CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Question whether to save.
IUIWindow* CUIWindowManager::createSysWinSave() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinSave* win = CSysWinSave::create(inst->mWindowParent, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Chain attack window.
IUIWindow* CUIWindowManager::createBattleChain(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuBattleChain* win = CMenuBattleChain::create(inst->mWindowParent, inst->mScene, (u8)id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// A window is open that scripts and talks wait for (script command winTalkWait).
int CUIWindowManager::isBlocking(int) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return 0;
    }
    for (WindowIter it = inst->mWindowList.begin(); it != inst->mWindowList.end(); ++it) {
        if ((*it)->mIsBlocking != 0) {
            return 1;
        }
    }
    for (WindowIter it = inst->mTalkWindowList.begin(); it != inst->mTalkWindowList.end(); ++it) {
        if ((*it)->mIsBlocking != 0) {
            return 1;
        }
    }
    CMenuFade* fade = getFadeMenu();
    if (fade != NULL) {
        if (isFadeActive(fade) != 0) {
            return 1;
        }
    }
    if (CMenuItemExchange::isCreated() != 0) {
        return 1;
    }
    return 0;
}

// Script command getSelectNum.
u32 CUIWindowManager::getSelectNum()
{
    return sSelectNum;
}

void CUIWindowManager::clearSelectNum() {
    sSelectNum = 0;
}

// With ask the windows get a close request (or the forced one), otherwise they
// are removed at once.
void CUIWindowManager::closeAll(bool ask, bool force) {
    if (CUIWindowManager::spInstance == NULL) {
        return;
    }

    if (ask) {
        if (force) {
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList.begin(); it != CUIWindowManager::spInstance->mWindowList.end(); ++it) {
                (*it)->mForceClose = 1;
            }
            for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
                (*it)->mForceClose = 1;
            }
        } else {
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList.begin(); it != CUIWindowManager::spInstance->mWindowList.end(); ++it) {
                (*it)->mCloseRequest = 1;
            }
            for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
                (*it)->mCloseRequest = 1;
            }
        }
    } else {
        WindowIter pending[16];
        int count;

        count = 0;
        for (WindowIter it = CUIWindowManager::spInstance->mWindowList.begin(); it != CUIWindowManager::spInstance->mWindowList.end(); ++it) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            CUIWindowManager::spInstance->mWindowList.erase(pending[i]);
        }

        count = 0;
        for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
            (*it)->mForceClose = 1;
            (*it)->SetRemove();
            pending[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            CUIWindowManager::spInstance->mTalkWindowList.erase(pending[i]);
        }
    }
}

void CUIWindowManager::CTest::Draw() {}

void CUIWindowManager::CTest::Move() {}

void CUIWindowManager::CTest::Term() {}

void CUIWindowManager::CTest::Init() {}

