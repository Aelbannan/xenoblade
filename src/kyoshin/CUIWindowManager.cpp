#define CTTASK_INLINE_DTOR
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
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
u16 sUiWinTimer;
void CtrlRemote_ResetSlotArrayObj(void* obj);

// Both tasks of this unit (the manager and its CTest child) use these bodies.
template <typename TDerived>
void CTTask<TDerived>::Move() {
    if (mMoveFunc) {
        (static_cast<TDerived*>(this)->*mMoveFunc)();
    }
}

template <typename TDerived>
void CTTask<TDerived>::Draw() {
    if (mDrawFunc) {
        (static_cast<TDerived*>(this)->*mDrawFunc)();
    }
}

typedef reslist<IUIWindow*>::iterator WindowIter;
typedef _reslist_node<IUIWindow*> WindowNode;

// Singleton ctor: CProcess base first, then the complete-object vtable, the
// IFlagEvent sub-vtable, the scene, and the two window queues (each reslist
// default-constructs its sentinel, then reserves 8 node slots from the
// scene's alloc handle). Closes with the global timer-id reset.
CUIWindowManager::CUIWindowManager(CScn* pScene, mtl::ALLOC_HANDLE mHandle)
    : mScene(pScene) {
    mChildCTestProcess = NULL;
    mRequestRemoveAllWindows = false;
    mForceUpdateMarkRequest = false;

    mWindowList1.reserve(pScene->getAllocHandle(), 8);
    mWindowList2.reserve(pScene->getAllocHandle(), 8);

    Col6_ClearGlobals_D0B8();
    resetQuestWindow();
    GetItemMulti_ClearDoneLatch();
    TalkWin_ClearFlag_BDD0();
    sUiWinTimer = 0;
}

// Retail dtor: destroys the two reslist window queues (the reslist dtors
// inline to the vtable-store + clear + free shape), then the CProcess base
// and the delete-this guard driven by the r4 delete flag.
CUIWindowManager::~CUIWindowManager() {}

CUIWindowManager* UIWin_GetInstance() {
    return CUIWindowManager::spInstance;
}

// Init constructs the child CTest task (CProcess base ctor, CTTask<CTest>
// interim vtable, null PTMF callbacks, CTest vtable) in work memory.

void CUIWindowManager::Init() {
    CTest* inst = new (CWorkThreadSystem::getWorkMem()) CTest();
    mChildCTestProcess = inst;
    inst->Regist(CUIWindowManager::spInstance, false);
    cf::IFlagEvent* flagEvent = this; // implicit MI conversion -- do not static_cast / ternary / if
    CtrlRemote_FetchSharedBufPtr();
    CtrlRemote_ResetSlotArrayObj(flagEvent);
}

void CUIWindowManager::Term() {
    cf::IFlagEvent* flagEvent = this; // implicit MI conversion -- do not static_cast / ternary / if
    CtrlRemote_FetchSharedBufPtr();
    CtrlRemote_ResetSlotArrayByIndex((u32)flagEvent);

    mChildCTestProcess->SetRemove();
    CUIWindowManager::spInstance = NULL;
}

static inline s32 getWindowTimer(IUIWindow* window) {
    if (window->mTagProc == NULL) {
        return window->mField60;
    }
    return window->mTagProc->field_828;
}

void CUIWindowManager::Move() {
    if (spInstance == NULL) {
        return;
    }

    WindowIter pending[16];
    int count;

    for (WindowIter it = spInstance->mWindowList1.begin(); it != spInstance->mWindowList1.end(); ++it) {
        s32 timer = getWindowTimer(*it);
        if (timer > 0) {
            sUiWinTimer = (u16)timer;
            break;
        }
    }
    for (WindowIter it = spInstance->mWindowList2.begin(); it != spInstance->mWindowList2.end(); ++it) {
        s32 timer = getWindowTimer(*it);
        if (timer > 0) {
            sUiWinTimer = (u16)timer;
            break;
        }
    }

    for (WindowIter it = mWindowList1.begin(); it != mWindowList1.end(); ++it) {
        if ((*it)->mField65 != 0 || mForceUpdateMarkRequest != 0) {
            for (WindowIter walk = mWindowList1.begin(); walk != mWindowList1.end(); ++walk) {
                (*walk)->mField65 = 1;
            }
            break;
        }
    }

    for (WindowIter it = mWindowList2.begin(); it != mWindowList2.end(); ++it) {
        if ((*it)->mField65 != 0 || mForceUpdateMarkRequest != 0) {
            for (WindowIter walk = mWindowList2.begin(); walk != mWindowList2.end(); ++walk) {
                (*walk)->mField65 = 1;
            }
            break;
        }
    }

    count = 0;
    for (WindowIter it = mWindowList1.begin(); it != mWindowList1.end(); ++it) {
        if ((*it)->mField64 != 0 || mRequestRemoveAllWindows != 0) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        mWindowList1.erase(pending[i]);
    }

    count = 0;
    for (WindowIter it = mWindowList2.begin(); it != mWindowList2.end(); ++it) {
        if ((*it)->mField64 != 0 || mRequestRemoveAllWindows != 0) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        mWindowList2.erase(pending[i]);
    }

    mRequestRemoveAllWindows = false;
    mForceUpdateMarkRequest = false;
}

// Window-creation dispatcher keyed on the request id. Each accepted range
// creates a CMenuUpdate window via MenuUpdate_SpawnProcessForMode / createLandTelop and queues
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
                    gQuestBdatTables[SearchThresholdIdx(id - 0x220)],
                    "qst_genre", id - 0x220) == 2) {
                return;
            }
            CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(CUIWindowManager::spInstance->mChildCTestProcess,
                                            CUIWindowManager::spInstance->mScene, 1, id - 0x220, 0, 0);
            if (win == NULL) {
                return;
            }
            reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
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
        CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(inst->mChildCTestProcess,
                                        inst->mScene, 2, 0, 0, 0);
        if (win == NULL) {
            return;
        }
        reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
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
        CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(inst->mChildCTestProcess,
                                        inst->mScene, 2, 0, 0, 0);
        if (win == NULL) {
            return;
        }
        reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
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
            CMenuLandTelop* win = createLandTelop(inst->mChildCTestProcess,
                                            inst->mScene,
                                            landmark, 0);
            if (win != NULL) {
                reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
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

// existing window with the same id first (retail splices the node out of the
// reslist). Returns 0 when the singleton or layout manager is absent.
IUIWindow* UIWin_CreateTalkWin(u32 id, const char* msgSrc, u32 a3) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (CUICfManager_getArcResourceAccessor() == NULL) {
        return NULL;
    }

    // An open window with the same id is retired and unlinked (first match
    // only); the new window is then told whether it replaced one.
    bool found = false;
    {
        // A node walk, not reslist iterators: through operator*'s reference
        // MWCC emits the id compare with its operands swapped. n is defined
        // before sentinel: that order puts the sentinel in r3 (retail alloc).
        WindowNode* n = CUIWindowManager::spInstance->mWindowList2.mStartNodePtr->mNext;
        WindowNode* sentinel = CUIWindowManager::spInstance->mWindowList2.mStartNodePtr;
        for (; n != sentinel; n = n->mNext) {
            if (n->mItem->mField68 == id) {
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
    CTalkWindow* win = TalkWin_Create_CC78(CUIWindowManager::spInstance->mChildCTestProcess,
                                           CUIWindowManager::spInstance->mScene, id, msgSrc,
                                           found, 0, a3);
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList2;
    list.insert(list.end(), win);
    return win;
}

// Window-list lookup: find the secondary-queue window whose id matches,
// then dynamic_cast it to the talk-window type and set its +0xAC show flag.
void UIWin_ShowTalkWindow(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return;
    }
    if (id == 0) {
        return;
    }

    for (WindowIter it = inst->mWindowList2.begin(); it != inst->mWindowList2.end(); ++it) {
        u32 winId = (*it)->mField68;
        if (winId == id) {
            CTalkWindow* talk = dynamic_cast<CTalkWindow*>(*it);
            if (talk != NULL) {
                talk->field_AC = 1;
            }
            return;
        }
    }
}

// Window-queue sweep (retail UIWin_SweepQueue): walk the secondary queue. With
// mode == 0 mark each window for removal (mIsRemove + field_0x66) and collect
// the nodes; with mode != 0 just set the update-mark (field_0x65). Collected
// nodes are unlinked from the list (MWCC auto-unrolls the unlink loop by 8).
void UIWin_SweepQueue(int mode) {
    if (CUIWindowManager::spInstance == NULL) {
        return;
    }

    WindowIter pending[16];
    int count = 0;
    for (WindowIter it = CUIWindowManager::spInstance->mWindowList2.begin(); it != CUIWindowManager::spInstance->mWindowList2.end(); ++it) {
        if (mode != 0) {
            (*it)->mField65 = 1;
        } else {
            (*it)->mField66 = 1;
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        CUIWindowManager::spInstance->mWindowList2.erase(pending[i]);
    }
}

// Window factory: create the simple eve-talk window on the secondary queue.
// Returns 0 when the manager singleton is absent, the layout manager is not
// ready, or the factory declined (message handed to the existing window).
IUIWindow* UIWin_CreateEveTalkWin(u32 text, const char* msgSrc) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (CUICfManager_getArcResourceAccessor() == NULL) {
        return NULL;
    }
    // Retail reloads the singleton for the factory args (its live range
    // ends at the guard check) instead of keeping it in a saved register.
    CSimpleEveTalkWin* win = eveTalkWinCreateRegister(CUIWindowManager::spInstance->mChildCTestProcess, CUIWindowManager::spInstance->mScene, text, msgSrc, 0);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList2;
    list.insert(list.end(), win);
    return win;
}

// Window factory: create a system window on the primary queue. `str` is a
// non-empty string (the window title); returns 0 when the singleton is absent,
// the string is empty, or the entry check rejects the request.
IUIWindow* UIWin_CreateSysWin0(const char* str, CScn* scene, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (str[0] == 0) {
        return NULL;
    }
    if (force == 0 && CUICfManager_claimSlotFormatted(str) != 0) {
        return NULL;
    }
    CSystemWindow* win = SysWinCreateSingleton(
        CUIWindowManager::spInstance->mChildCTestProcess,
        scene != NULL ? scene : CUIWindowManager::spInstance->mScene, 0, str, NULL);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Window factory: create a system window on the primary queue (flag = 1
// variant). Returns 0 when the singleton is absent or the entry check rejects.
IUIWindow* UIWin_CreateSysWin1(const char* str1, const char* str2, CScn* scene, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (force == 0 && CUICfManager_claimSlotByTwoIds(str1, str2) != 0) {
        return NULL;
    }
    CSystemWindow* win = SysWinCreateSingleton(
        CUIWindowManager::spInstance->mChildCTestProcess,
        scene != NULL ? scene : CUIWindowManager::spInstance->mScene, 1, str1, str2);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create a CSysWinBuff window under the manager's
// parent/scene and queue it on the primary window list.
// Same body shape as CUICfManager's CF_QUEUE_MENU creators: save the
// factory result in a volatile stack-homed savedRet, re-read the singleton,
// walk the free-slot list with an i/byteOff cursor pair, then setItem+splice.
IUIWindow* UIWin_CreateSysWinBuff(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinBuff* win = CSysWinBuff::create(inst->mChildCTestProcess, inst->mScene, (u16)id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Window creator (void): create through SysWinLog_Create and queue on the
// primary window list. Retail spills the result to the frame across the
// inlined push_back scan.
IUIWindow* UIWin_CreateExtraWin() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinScenarioLog* win = SysWinLog_Create(inst->mChildCTestProcess, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator (same body shape as UIWin_CreateSysWinBuff).
IUIWindow* UIWin_Create25070Win(const char* str1, const char* str2, const char* str3) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinSelect* win = SysWinSelectCreate(inst->mChildCTestProcess, inst->mScene, str1, str2, str3);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Window factory: create the quest window on the primary queue. Returns 0
// when the manager singleton is absent or the entry check rejects the id;
// note this creator does NOT null-check the factory result before queueing.
IUIWindow* UIWin_CreateQuestWin(u32 id, u32 flag, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (force == 0 && CUICfManager_claimSlotByIdState(id, flag) != 0) {
        return NULL;
    }
    // Retail queues the factory result without a null check.
    CQuestWindow* win = createQuestWindow(CUIWindowManager::spInstance->mChildCTestProcess,
                                          CUIWindowManager::spInstance->mScene, id, flag);
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Window factory: create a window through the CMenuUpdate factory and queue
// it on the primary window list. Type 1 (quest) windows are rejected when the
// quest table already reports the row as shown. Retail inlines
// reslist::push_back (find-first-empty-slot + splice onto the sentinel).
IUIWindow* UIWin_CreateMenuUpdate(int first, u32 second, s32 third,
                                    s32 fourth) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (first == 1) {
        int idx = (int)SearchThresholdIdx(second);
        if (BdatGetU8Direct(gQuestBdatTables[idx], "qst_genre",
                              second) == 2) {
            return NULL;
        }
    }
    CMenuUpdate* win = MenuUpdate_SpawnProcessForMode(
        CUIWindowManager::spInstance->mChildCTestProcess, CUIWindowManager::spInstance->mScene,
        first, (int)second, (int)third, (int)fourth);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator (same body shape as UIWin_CreateSysWinBuff).
IUIWindow* UIWin_Create44EE4Win(u32 a1, u32 a2) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuLandTelop* win = createLandTelop(inst->mChildCTestProcess, inst->mScene, (u16)a1, (u8)a2);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create the window from col6SysCreate and queue it
// on the primary window list.
IUIWindow* UIWin_Create602F4Win() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6System* win = col6SysCreate(inst->mChildCTestProcess, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create the Col6 hint window and queue it on the
// primary window list.
IUIWindow* UIWin_Create5DCD0Win() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6Hint* win = col6HintAlloc(inst->mChildCTestProcess, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: construct a CCol6Invite subobject on the manager's
// flagged child window and queue the resulting window handle.
IUIWindow* UIWin_CreateCol6Invite(u32 a1, u32 a2, u32 a3) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6Invite* win = CCol6Invite::Create(inst->mChildCTestProcess, a1, a2, a3);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Window creator (int): construct a CCol6CheckBat subobject on the flagged
// child (mChildCTestProcess) and queue the result on the primary window list.
IUIWindow* UIWin_CreateCol6Check() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CCol6CheckBat* win = CCol6CheckBat::Create(inst->mChildCTestProcess);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create the shop-select window and queue it on the
// primary list (expanded inlined reslist::push_back). A quest-menu open guard
// can veto the creation.
IUIWindow* UIWin_CreateShopWin(u32 id) {
    if (CUIWindowManager::spInstance == NULL) {
        return NULL;
    }
    if (QstCnt_HasInstance_6B94()) {
        return NULL;
    }
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    CMenuSelectShop* win = ShopSel_CreateSingleton(inst->mChildCTestProcess, inst->mScene, id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return (IUIWindow*)(void*)win;
}

// Retail window creator: create the item-exchange window and queue it on the
// primary window list.
IUIWindow* UIWin_CreateBEDE0Win(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuItemExchange* win = ItemEx_Create(inst->mChildCTestProcess, inst->mScene, id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Window factory: create an item-multi window on the primary queue. The
// entry guard only runs when arg7 is clear. The 9th argument is a byte flag
// forwarded to the factory (retail reads it from the stack slot's low byte).
IUIWindow* UIWin_CreateItemMulti(u32 a1, u32 a2, u32 a3, u32 a4, u32 a5,
                                    u32 a6, u32 a7, u32 a8, bool a9) {
    // Retail homes the stack byte arg into a callee-saved register with a
    // single lbz at entry and forwards it unmasked.
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (a7 == 0 && CUICfManager_claimSlotByIds(a1, a2, a3, a4, a5)) {
        return NULL;
    }
    CMenuGetItemMulti* win = GetItemMulti_CreateInstance(
        CUIWindowManager::spInstance->mChildCTestProcess, CUIWindowManager::spInstance->mScene,
        a1, a2, a3, a4, a6, a8, a9);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Window factory: create an item-multi related window on the primary queue.
// Returns 0 when the singleton is absent, the entry guard rejects (only
// consulted when arg2 is clear), or the factory returned 0.
IUIWindow* UIWin_CreateB4790Win(CItemFour* box, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    if (force == 0 && CUICfManager_claimSlotByTemplate(box) != 0) {
        return NULL;
    }
    CMenuGetItemMulti* win = GetItemMulti_CreateSimple(CUIWindowManager::spInstance->mChildCTestProcess,
                                               CUIWindowManager::spInstance->mScene, box);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create the kizuna-talk window and queue it on the
// primary window list.
IUIWindow* UIWin_CreateKizunaTalk(u32 charId) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuKizunaTalk* win = createKizunaTalkSingleton(CUIWindowManager::spInstance->mChildCTestProcess, CUIWindowManager::spInstance->mScene, charId);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create the quest-log menu window and queue it.
// The trailing entry byte passed to the factory is a literal 0 here.
IUIWindow* UIWin_CreateQuestLog0(u32 a1, u32 a2, u32 a3, u32 a4) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuQstCnt* win = QstCnt_GetOrCreate(
        inst->mChildCTestProcess, inst->mScene,
        (u16)a1, (u16)a2, (u8)a3, (u8)a4, 0);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Same shape as UIWin_CreateQuestLog0 with the literal entry byte set to 1.
IUIWindow* UIWin_CreateQuestLog1(u32 a1, u32 a2, u32 a3, u32 a4) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuQstCnt* win = QstCnt_GetOrCreate(
        inst->mChildCTestProcess, inst->mScene,
        (u16)a1, (u16)a2, (u8)a3, (u8)a4, 1);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator (same body shape as UIWin_CreateSysWinBuff): factory call,
// volatile stack-homed savedRet, singleton re-read, free-slot cursor walk,
// expanded setItem + splice.
IUIWindow* UIWin_Create6F8B0Win(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuBattleEnd* win = createBattleEndMenu(inst->mChildCTestProcess, inst->mScene, 2, id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create the party-change-notice window and queue it.
// When flag is clear, an entry guard can still veto the creation.
IUIWindow* UIWin_CreatePTChange(u32 flag) {
    // No local caching of the singleton here: retail reloads the global
    // around each call instead of keeping it in a saved register.
    if (CUIWindowManager::spInstance == NULL) {
        return NULL;
    }
    if (flag == 0 && CUICfManager_tryResetSlots()) {
        return NULL;
    }
    CMenuPTChangeNotice* win = PTNotice_Create_3B9C(CUIWindowManager::spInstance->mChildCTestProcess, CUIWindowManager::spInstance->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator: create the save window (CSysWinSave) and queue it on
// the primary window list.
IUIWindow* UIWin_CreateSaveWin() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CSysWinSave* win = SysWinSave_Create(inst->mChildCTestProcess, inst->mScene);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Retail window creator (same body shape as UIWin_CreateSysWinBuff).
IUIWindow* UIWin_CreateAA2A0Win(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return NULL;
    }
    CMenuBattleChain* win = createBattleChainMenu(inst->mChildCTestProcess, inst->mScene, (u8)id);
    if (win == NULL) {
        return NULL;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList1;
    list.insert(list.end(), win);
    return win;
}

// Pending-update query: returns 1 when any window on either queue has its
// 0x67 pending flag set, or when one of the external activity guards reports
// nonzero.
int ItemEx_HasInstance();
int UIWin_HasPendingUpdate(int) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == NULL) {
        return 0;
    }
    for (WindowIter it = inst->mWindowList1.begin(); it != inst->mWindowList1.end(); ++it) {
        if ((*it)->mField67 != 0) {
            return 1;
        }
    }
    for (WindowIter it = inst->mWindowList2.begin(); it != inst->mWindowList2.end(); ++it) {
        if ((*it)->mField67 != 0) {
            return 1;
        }
    }
    CMenuFade* fade = getFadeMenu();
    if (fade != NULL) {
        if (isFadeActive(fade) != 0) {
            return 1;
        }
    }
    if (ItemEx_HasInstance() != 0) {
        return 1;
    }
    return 0;
}

u32 UIWin_GetTimer()
{
    return sUiWinTimer;
}

void UIWin_ClearTimer() {
    sUiWinTimer = 0;
}

// Bulk window-list control (retail UIWin_ControlWindowLists). With arg1 set, marks every
// window on both queues with the flag selected by arg2 (0x66 when set, 0x65
// when clear). With arg1 clear, tears both queues down: each primary-queue
// window is remove-flagged (SetRemove) and unlinked, then each
// secondary-queue window is marked (0x66 + SetRemove) and unlinked. The
// unlink passes collect iterators into a local array first.
void UIWin_ControlWindowLists(bool arg1, bool arg2) {
    if (CUIWindowManager::spInstance == NULL) {
        return;
    }

    if (arg1) {
        if (arg2) {
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList1.begin(); it != CUIWindowManager::spInstance->mWindowList1.end(); ++it) {
                (*it)->mField66 = 1;
            }
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList2.begin(); it != CUIWindowManager::spInstance->mWindowList2.end(); ++it) {
                (*it)->mField66 = 1;
            }
        } else {
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList1.begin(); it != CUIWindowManager::spInstance->mWindowList1.end(); ++it) {
                (*it)->mField65 = 1;
            }
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList2.begin(); it != CUIWindowManager::spInstance->mWindowList2.end(); ++it) {
                (*it)->mField65 = 1;
            }
        }
    } else {
        WindowIter pending[16];
        int count;

        count = 0;
        for (WindowIter it = CUIWindowManager::spInstance->mWindowList1.begin(); it != CUIWindowManager::spInstance->mWindowList1.end(); ++it) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            CUIWindowManager::spInstance->mWindowList1.erase(pending[i]);
        }

        count = 0;
        for (WindowIter it = CUIWindowManager::spInstance->mWindowList2.begin(); it != CUIWindowManager::spInstance->mWindowList2.end(); ++it) {
            (*it)->mField66 = 1;
            (*it)->SetRemove();
            pending[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            CUIWindowManager::spInstance->mWindowList2.erase(pending[i]);
        }
    }
}

void CUIWindowManager::CTest::Draw() {}

void CUIWindowManager::CTest::Move() {}

void CUIWindowManager::CTest::Term() {}

void CUIWindowManager::CTest::Init() {}

