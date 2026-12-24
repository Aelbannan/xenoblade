// Retail ~CUICfManager calls __dt__8CProcessFv directly and emits the weak
// CTTask<CUICfManager> dtor after the ctor: the CTTask / IWorkEvent base
// dtors are inline-empty in this TU.

#include "kyoshin/CSystemWindowApi.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"


#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDevice.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"


int sQuestBdatRowOffset;
CUICfManager* CUICfManager::spInstance;



extern "C" {
const char* sUICfArcPath = "menu/jp/common.arc";
// CProcess's deleting destructor is declared by CProcess.hpp itself.
// CProcess::Regist is declared by CProcess.hpp itself.
}
#include "monolib/util/reslist.hpp"
#include "kyoshin/menu/CMenuItem.hpp"
#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/menu/CMenuGameClear.hpp"
#include "kyoshin/menu/CMenuKizunaTalkList.hpp"
#include "kyoshin/menu/CMenuPassiveSkill.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/menu/CMenuSkipTimer.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/menu/CMenuTutorialList.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/menu/CMenuBattleMode.hpp"
#include "kyoshin/menu/CMenuGCItem.hpp"
#include "kyoshin/menu/CMenuKeyAssign.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"
#include "kyoshin/menu/CMenuLvUp.hpp"
#include "kyoshin/menu/CMenuPlayAward.hpp"
#include "kyoshin/menu/CMenuShopSell.hpp"
#include "kyoshin/menu/CMenuSymbolMark.hpp"
#include "kyoshin/menu/CMenuMapSelect.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"
#include "kyoshin/menu/CMenuArtsSet.hpp"
#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"
#include "kyoshin/menu/CMenuQuestLog.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/menu/CMenuGetItem.hpp"
#include "kyoshin/menu/CMenuOption.hpp"
#include "kyoshin/menu/CMenuShopBuy.hpp"
#include "kyoshin/menu/CMenuKizunagram.hpp"
#include "kyoshin/menu/CMenuCollepedia.hpp"

extern "C" {
// Kizuna-gram singleton factory (CMenuKizunagram.cpp, us-802594c8).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
}
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "kyoshin/code_800B06A4Api.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"

// A notice, tutorial, item, quest or system window is open.
static inline int isWindowOpen() {
    if (CMenuPTChangeNotice::isCreated() != 0)
        return 1;
    if (CMenuTutorial::isCreated() != 0)
        return 1;
    if (GetItemMulti_IsActiveFlag() != 0)
        return 1;
    if (hasQuestWindow() != 0)
        return 1;
    return SysWinGetSingleton() != 0;
}

inline int CUICfRequestList::isBusy() {
    if (isWindowOpen())
        return 1;
    for (u8 i = 0; i < 8; i++) {
        if (mRequests[i].mKind != CUICfRequest::KIND_NONE)
            return 1;
    }
    return 0;
}

// Out-of-line empty destructor: auto-inlined at every use, but emitted as a
// real function because the manager's exception-cleanup record destroys
// mRequestList through it.
CUICfRequestList::~CUICfRequestList() {}

// A quest window is waiting.
inline bool CUICfRequestList::hasQuest() const {
    for (u8 i = 0; i < 8; i++) {
        if (mRequests[i].mKind == CUICfRequest::KIND_QUEST) return true;
    }
    return false;
}

// Opens the window of the first request, once the game is running, nothing
// fades and no other window is open. The slot is free after that.
void CUICfRequestList::openNext() {
    if (CTaskGame::getInstance()->isFlag01Set() != 0 ||
        (gmPauseFlags & 0x00200000u) != 0) {
        return;
    }
    if (!gmTestGameFlags(0x01000000u) && gmTestGameFlags(0xafe40000u)) {
        return;
    }
    f32 v = ((CScn*)gmScene)->getFadeColor()->a;
    f32 d = 1.0f - v;
    if (d < 1.0f) {
        return;
    }
    if ((gmGameFlags & 0x00000200u) != 0) {
        return;
    }
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }
    if (isWindowOpen()) {
        return;
    }

    CUICfRequest* slot = &mRequests[0];
    if (slot->mKind == CUICfRequest::KIND_NONE) {
        return;
    }
    switch (slot->mKind) {
    case CUICfRequest::KIND_PT_CHANGE_NOTICE:
        CUIWindowManager::createPTChangeNotice(1);
        break;
    case CUICfRequest::KIND_TUTORIAL: {
        u8 idx = slot->mTutorialId;
        if (CUICfManager::spInstance != NULL) {
            CMenuTutorial* menu = CMenuTutorial::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, idx);
            if (menu != NULL) {
                reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
                queue.insert(queue.end(), menu);
            }
        }
        break;
    }
    case CUICfRequest::KIND_ITEMS:
        CUIWindowManager::createGetItemMulti(&slot->mItems, 1);
        break;
    case CUICfRequest::KIND_ITEM_IDS:
        CUIWindowManager::createGetItemMulti(slot->mItemIds[0], slot->mItemIds[1], slot->mItemIds[2], slot->mItemIds[3],
                      slot->mItemIds[4], true, true, true, false);
        break;
    case CUICfRequest::KIND_QUEST:
        CUIWindowManager::createQuestWin(slot->mQuest.id, slot->mQuest.state, 1);
        break;
    case CUICfRequest::KIND_MESSAGE:
        CUIWindowManager::createSystemWindow(slot->mText.mString, 0, 1);
        break;
    case CUICfRequest::KIND_MESSAGE_2:
        CUIWindowManager::createSystemWindow(slot->mText.mString, slot->mText2.mString, 0, 1);
        break;
    default:
        break;
    }

    slot->mKind = CUICfRequest::KIND_NONE;
    moveFreeToEnd();
}

// A request is only queued when its window has to wait. The new one goes to
// the first free slot, and the list is sorted again unless mKeepOrder is set.
int CUICfRequestList::addPTChangeNotice() {
    int flag;
    if (CMenuPTChangeNotice::isCreated() != 0) {
        flag = 1;
    } else if (CMenuTutorial::isCreated() != 0) {
        flag = 1;
    } else if (GetItemMulti_IsActiveFlag() != 0) {
        flag = 1;
    } else if (hasQuestWindow() != 0) {
        flag = 1;
    } else {
        flag = SysWinGetSingleton() != 0;
    }
    if (flag != 0) {
        flag = 1;
    } else {
        // u8 counter: MWCC fully unrolls this scan keeping li/mulli/lbzx
        // per site (an int counter folds to direct-offset lbz instead).
        for (u8 i = 0; i < 8; i++) {
            if (mRequests[i].mKind != CUICfRequest::KIND_NONE) {
                flag = 1;
                break;
            }
            flag = 0;
        }
    }
    if (flag != 0) {
        // Clear the first free (state 7) slot; u8 counter keeps this
        // countable loop in mtctr/bdnz form with the mulli index inside.
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            if (mRequests[j].mKind == CUICfRequest::KIND_NONE) {
                mRequests[j].mKind = CUICfRequest::KIND_PT_CHANGE_NOTICE;
                changed = 1;
                break;
            }
        }
        if (changed != 0 && mKeepOrder == 0) {
            sortByKind();
        }
        return 1;
    }
    return 0;
}

// See addPTChangeNotice; the tutorial page number is kept.
int CUICfRequestList::addTutorial(u8 index) {
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                changed = 1;
                slot->mKind = CUICfRequest::KIND_TUTORIAL;
                slot->mTutorialId = index;
                break;
            }
        }
        if (changed != 0 && mKeepOrder == 0) {
            sortByKind();
        }
        return 1;
    }
    return 0;
}

// See addPTChangeNotice; the item records are copied.
int CUICfRequestList::addItems(CItemFour* src) {
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                slot->mKind = CUICfRequest::KIND_ITEMS;
                changed = 1;
                slot->mItems = *src;
                break;
            }
        }
        if (changed != 0 && mKeepOrder == 0) {
            sortByKind();
        }
        return 1;
    }
    return 0;
}

// See addPTChangeNotice; the fifth id is stored and passed on, but the item
// window does not use it.
int CUICfRequestList::addItemIds(u16 a1, u16 a2, u16 a3, u16 a4, u16 a5) {
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                slot->mKind = CUICfRequest::KIND_ITEM_IDS;
                changed = 1;
                slot->mItemIds[0] = a1;
                slot->mItemIds[1] = a2;
                slot->mItemIds[2] = a3;
                slot->mItemIds[3] = a4;
                slot->mItemIds[4] = a5;
                break;
            }
        }
        if (changed != 0 && mKeepOrder == 0) {
            sortByKind();
        }
        return 1;
    }
    return 0;
}

// See addPTChangeNotice; the quest and its state are kept.
int CUICfRequestList::addQuest(u16 id, u32 state) {
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                slot->mKind = CUICfRequest::KIND_QUEST;
                changed = 1;
                slot->mQuest.id = id;
                slot->mQuest.state = state;
                break;
            }
        }
        if (changed != 0 && mKeepOrder == 0) {
            sortByKind();
        }
        return 1;
    }
    return 0;
}

// See addPTChangeNotice; the text is copied.
int CUICfRequestList::addMessage(const char* str) {
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                slot->mKind = CUICfRequest::KIND_MESSAGE;
                changed = 1;
                sprintf(slot->mText.mString, "%s", str);
                break;
            }
        }
        if (changed != 0 && mKeepOrder == 0) {
            sortByKind();
        }
        return 1;
    }
    return 0;
}

// See addPTChangeNotice; both texts are copied.
int CUICfRequestList::addMessage(const char* str1, const char* str2) {
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                slot->mKind = CUICfRequest::KIND_MESSAGE_2;
                changed = 1;
                sprintf(slot->mText.mString, "%s", str1);
                sprintf(slot->mText2.mString, "%s", str2);
                break;
            }
        }
        if (changed != 0 && mKeepOrder == 0) {
            sortByKind();
        }
        return 1;
    }
    return 0;
}

// Copy constructor: the CItemFour member default-constructs first (records
// cleared, count zeroed), then every field is copied over and the two
// strings are re-printed through "%s".
inline CUICfRequest::CUICfRequest(const CUICfRequest& other) {
    mKind = other.mKind;
    mTutorialId = other.mTutorialId;
    mItems = other.mItems;
    mItemIds[0] = other.mItemIds[0];
    mItemIds[1] = other.mItemIds[1];
    mItemIds[2] = other.mItemIds[2];
    mItemIds[3] = other.mItemIds[3];
    mItemIds[4] = other.mItemIds[4];
    mQuest.id = other.mQuest.id;
    mQuest.state = other.mQuest.state;
    sprintf(mText.mString, "%s", other.mText.mString);
    sprintf(mText2.mString, "%s", other.mText2.mString);
}

// Bubble sort by kind. Free slots have the highest kind and end up last. The
// slots are swapped through copies on the stack.
void CUICfRequestList::sortByKind() {
    for (u8 start = 0; start < 7; start++) {
        bool didSwap = false;
        for (u8 i = 0; i < 7 - start; i++) {
            CUICfRequest* slotI = &mRequests[i];
            CUICfRequest* slotJ = &mRequests[i + 1];
            if (slotI->mKind > slotJ->mKind) {
                didSwap = 1;
                CUICfRequest a(*slotI);
                CUICfRequest b(*slotJ);
                *slotI = b;
                CUICfRequest c(a);
                *slotJ = c;
            }
        }
        if (!didSwap) break;
    }
}

// Bubble sort that only moves free slots behind the used ones.
void CUICfRequestList::moveFreeToEnd() {
    for (u8 start = 0; start < 7; start++) {
        bool didSwap = false;
        for (u8 i = 0; i < 7 - start; i++) {
            CUICfRequest* slotI = &mRequests[i];
            CUICfRequest* slotJ = &mRequests[i + 1];
            if ((slotI->mKind != CUICfRequest::KIND_NONE) < (slotJ->mKind != CUICfRequest::KIND_NONE)) {
                didSwap = 1;
                CUICfRequest a(*slotI);
                CUICfRequest b(*slotJ);
                *slotI = b;
                CUICfRequest c(a);
                *slotJ = c;
            }
        }
        if (!didSwap) break;
    }
}

CUICfManager::CUICfManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle)
    : mArcResourceAccessor(NULL), mFileHandle(NULL), mAllocHandle((int)mHandle), mScene(pScene),
      mMapSelectWait(0), mMenuParent(NULL), mRemoveAll(0), mCloseAll(0) {
    mRequestList.mKeepOrder = 0;
    mFlags = 0;
    mMenuList.reserve(pScene->getAllocHandle(), 12);
    mMoveFunc = &CUICfManager::MoveWaitFile;
}

// ---------------------------------------------------------------------------
// CUICfManager::~CUICfManager (us-80132dc8)
// ~CUICfManager: the reslist<IUICf*> member's dtor is inlined (clear, then
// free the node pool), the PackedFonts are destroyed and the CTTask chain
// collapses to a direct __dt__8CProcessFv call.
CUICfManager::~CUICfManager() {}

void CUICfManager::Init() {
    mFileHandle = CDeviceFile::readFile(mAllocHandle, sUICfArcPath, static_cast<IWorkEvent*>(this), 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFileHandle, 3);

    CTest* test = new (CWorkThreadSystem::getWorkMem()) CTest;
    mMenuParent = test;
    test->Regist(CUICfManager::spInstance, false);

    mRequestList.Reset();
}

void CUICfManager::Term() {
    closeFileHandle(&mFileHandle);

    mtl::MemManager::deallocate(mBattleFont01.Destroy());
    mtl::MemManager::deallocate(mBattleFont02.Destroy());
    mtl::MemManager::deallocate(mBattleFont03.Destroy());

    releaseArcResourceAccessor(mArcResourceAccessor);
    mArcResourceAccessor = NULL;
    mAllocHandle = -1;

    cf::IFlagEvent* flagEvent = this;
    CtrlRemote_FetchSharedBufPtr();
    CtrlRemote_ResetSlotArrayByIndex((u32)flagEvent);

    mMenuParent->SetRemove();
    CUICfManager::spInstance = NULL;
}

// ---------------------------------------------------------------------------
// CUICfManager::Move
//
// Early r4 is NOT a fake-Fv arg -- retail does `lhz r4, 0xc90(r3)` (mFlags).
// Bitflag-driven create/teardown against CUICfManager::spInstance, then optional
// enum-list proximity spawn, then mark/clear walks of the menu queue.
// ---------------------------------------------------------------------------


// Inlined into CUICfManager::Move (flag 0x8); no out-of-line copy survives.
CMenuKeyAssign* CUICfManager::queueKeyAssignMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_KEY_ASSIGN;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_KEY_ASSIGN;
    CMenuKeyAssign* menu = CMenuKeyAssign::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Inlined into CUICfManager::Move (flag 0x20); no out-of-line copy survives.
CMenuSymbolMark* CUICfManager::queueSymbolMarkMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_SYMBOL_MARK;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_SYMBOL_MARK;
    CMenuSymbolMark* menu = CMenuSymbolMark::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Inlined into CUICfManager::Move (flag 0x40); no out-of-line copy survives.
CMenuBattleMode* CUICfManager::queueBattleModeMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_BATTLE_MODE;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_BATTLE_MODE;
    CMenuBattleMode* menu = CMenuBattleMode::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Inlined into CUICfManager::Move (flag 0x80); no out-of-line copy survives.
CMenuLvUp* CUICfManager::queueLvUpMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_LV_UP;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_LV_UP;
    CMenuLvUp* menu = CMenuLvUp::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

void CUICfManager::Move() {
    u16 flags = getFlags();
    if ((flags & FLAG_MINI_MAP) != 0) {
        mFlags &= ~FLAG_MINI_MAP;
        CUICfManager::queueMiniMap();
    } else if ((flags & FLAG_MAIN_MENU) != 0) {
        mFlags &= ~FLAG_MAIN_MENU;
        CUICfManager::queueMainMenu();
    } else if ((flags & FLAG_HUD) != 0) {
        mFlags &= ~FLAG_HUD;
        CUICfManager::requestHudMenus();
    } else if ((flags & FLAG_KEY_ASSIGN) != 0) {
        mFlags &= ~FLAG_KEY_ASSIGN;
        CUICfManager::queueKeyAssignMenu();
    } else if ((flags & FLAG_ENEMY_STATE) != 0) {
        mFlags &= ~FLAG_ENEMY_STATE;
        CUICfManager::queueEnemyStateMenu();
    } else if ((flags & FLAG_SYMBOL_MARK) != 0) {
        mFlags &= ~FLAG_SYMBOL_MARK;
        CUICfManager::queueSymbolMarkMenu();
    } else if ((flags & FLAG_BATTLE_MODE) != 0) {
        mFlags &= ~FLAG_BATTLE_MODE;
        CUICfManager::queueBattleModeMenu();
    } else if ((flags & FLAG_LV_UP) != 0) {
        mFlags &= ~FLAG_LV_UP;
        CUICfManager::queueLvUpMenu();
    }
    if (!gmTestGameFlags(0x02000400) && !gmTestGameFlags(0x00040000) &&
        cf::CfGameManager::getPlayer(0) != NULL) {
        // Give every enemy in view a state bar.
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x130, 0);
        holder.get()->filterInRange(cf::CfGameManager::getPlayer(0)->CfObject_getPosVector(), 0, 100.0f);

        CScnItemCamera* camera = mScene->findCamera(-1);
        ml::CVec3 camPos = camera->mTransform.mPrevPos;
        ml::CVec3 camTarget = camera->mTarget;
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObject* obj = holder.get()->getEntryAt(i)->object;
            if (obj == NULL || obj->CfObject_checkSubReady() == 0 || lookupWorkAtAddr(obj) == 0) continue;
            ml::CVec3 pos = *holder.get()->getEntryAt(i)->object->CfObject_getPosVector();
            if (CheckViewAngle60(camPos, camTarget, pos) != 0) {
                CMenuEnemyState::create(mMenuParent, mScene, holder.get()->getObjectIdAt(i));
            }
        }
    }

    // One marked menu (or the manager's own flag) marks them all.
    for (reslist<IUICf*>::iterator it = mMenuList.begin(); it != mMenuList.end(); ++it) {
        if ((*it)->mCloseRequest != 0 || mCloseAll != 0) {
            for (reslist<IUICf*>::iterator walk = mMenuList.begin(); walk != mMenuList.end(); ++walk) {
                (*walk)->mCloseRequest = 1;
            }
            break;
        }
    }

    // Remove the finished menus from the queue.
    reslist<IUICf*>::iterator pending[16];
    int pendingCount = 0;
    bool needWait = true;
    for (reslist<IUICf*>::iterator it = mMenuList.begin(); it != mMenuList.end(); ++it) {
        if ((*it)->mRemoveRequest != 0 || mRemoveAll != 0) {
            if (needWait) {
                CDeviceVI::waitForDrawDone();
                needWait = false;
            }
            (*it)->SetRemove();
            pending[pendingCount++] = it;
        }
    }
    for (int i = 0; i < pendingCount; i++) {
        mMenuList.erase(pending[i]);
    }

    mRemoveAll = 0;
    mCloseAll = 0;
    mRequestList.openNext();

    int wait = mMapSelectWait - 1;
    mMapSelectWait = wait;
    if (wait < 0) {
        mMapSelectWait = 0;
    }
}

// Initial move state installed by the ctor: once no file handle is pending,
// switch to the idle (empty) move state.
void CUICfManager::MoveWaitFile() {
    if (mFileHandle == 0) {
        mMoveFunc = &CUICfManager::MoveIdle;
    }
}

void CUICfManager::MoveIdle() {}

// ---------------------------------------------------------------------------
// CUICfManager::OnFileEvent (us-80133c50): IWorkEvent override. Once the
// layout archive arrives, attach it and build the three packed fonts.
// ---------------------------------------------------------------------------
bool CUICfManager::OnFileEvent(CEventFile* evt) {
    CUICfManager* uiMgr = this;
    CFileHandle* handle = uiMgr->mFileHandle;
    if (handle == evt->mFileHandle) {
        u8* fileData = static_cast<u8*>(handle->getData());
        uiMgr->mArcResourceAccessor = CLibLayout::createArcResourceAccessor();
        uiMgr->mArcResourceAccessor->Attach(fileData, "arc");
        u32 size1, size2, size3;
        u8* fd1 = static_cast<u8*>(uiMgr->mArcResourceAccessor->GetResource('fnta', "battle_font01.brfna", NULL));
        size1 = nw4r::ut::PackedFont::GetRequireBufferSize(fd1, lbl_8066DCF8, 1.0f);
        uiMgr->mBattleFont01.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size1, 0x20), size1, fd1, lbl_8066DCF8);
        u8* fd2 = static_cast<u8*>(uiMgr->mArcResourceAccessor->GetResource('fnta', "battle_font02.brfna", NULL));
        size2 = nw4r::ut::PackedFont::GetRequireBufferSize(fd2, lbl_8066DCF8, 1.0f);
        uiMgr->mBattleFont02.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size2, 0x20), size2, fd2, lbl_8066DCF8);
        u8* fd3 = static_cast<u8*>(uiMgr->mArcResourceAccessor->GetResource('fnta', "battle_font03.brfna", NULL));
        size3 = nw4r::ut::PackedFont::GetRequireBufferSize(fd3, lbl_8066DCF8, 1.0f);
        uiMgr->mBattleFont03.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size3, 0x20), size3, fd3, lbl_8066DCF8);

        uiMgr->mFileHandle = NULL;
        cf::IFlagEvent* ev = static_cast<cf::IFlagEvent*>(uiMgr);
        CtrlRemote_FetchSharedBufPtr();
        CtrlRemote_ResetSlotArrayObj(ev);
        return true;
    }
    return false;
}

// Story, quest and award flags changed: open the matching notice and bump the
// play-award counters.
void CUICfManager::FlagEvent1(int id, int a1, int a2) {
    if (a1 == a2) return;

    switch (id) {
    // Quest state.
    case 0x221 ... 0x607: {
        int row = id - 0x220;
        sQuestBdatRowOffset = row;
        if (a1 < 0xfe || a1 > 0xff) return;
        const void* table = gQuestBdatTables[getQuestMapId(row)];
        u8 genre = BdatGetU8Direct(table, "qst_genre", sQuestBdatRowOffset);
        if (genre == 2) return;
        CUIWindowManager::createQuestWin(sQuestBdatRowOffset, 1, 0);

        u16 countedQuests[] = {
            0x00c, 0x00d, 0x00f, 0x010, 0x01a, 0x01f, 0x020, 0x026, 0x029,
            0x02c, 0x030, 0x0b3, 0x0b7, 0x0bb, 0x0bc, 0x0bd, 0x0c3, 0x0c4,
            0x0cd, 0x0db, 0x16c, 0x16d, 0x171, 0x19e, 0x224, 0x225, 0,
        };
        int quest = sQuestBdatRowOffset;
        for (u8 i = 0; countedQuests[i] != 0; i++) {
            if (countedQuests[i] == quest) {
                countPlayAward(0xb9);
                break;
            }
        }
        break;
    }
    // Play award earned.
    case 0x312c ... 0x31f3: {
        if (a1 == 0) return;
        if (a2 != 0) return;
        u8 no = id - 0x312c;
        u8 award = no != 0 ? no : 200;
        setLastPlayAward(award);
        if (CUICfManager::spInstance != NULL) {
            CMenuGetItem* menu =
                CMenuGetItem::createMulti(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, award, 1);
            if (menu != NULL) {
                reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
                queue.insert(queue.end(), menu);
            }
        }
        u16 exp = BdatGetU16ByTableKey("JNL_playaward", "exp", award);
        if (exp != 0) {
            for (int i = 1; i <= 8; i++) {
                CtrlObjectParam_GetCharEntry((u16)i)->applyArtsRankUp(exp, 0, 0);
            }
        }
        break;
    }
    case 0x7fc ... 0x804:
        switch (id - 0x7fc) {
        case 0:
            if (a1 == 100) {
                countPlayAward(0xc8);
            } else if (a1 >= 50) {
                countPlayAward(0xc7);
            } else if (a1 >= 1) {
                countPlayAward(0xc6);
            }
            break;
        case 1:
            if (a1 == 150) {
                countPlayAward(0xc5);
            } else if (a1 >= 100) {
                countPlayAward(0xc4);
            } else if (a1 >= 50) {
                countPlayAward(0xc3);
            }
            break;
        }
        break;
    case 0x22 ... 0x27:
        if (a1 >= 4000) {
            countPlayAward((u8)(id + 0x81));
            if (a1 >= 8000) {
                countPlayAward(0xa8);
                countPlayAward(0xa9);
            }
        }
        break;
    case 0x609 ... 0x797:
        if (a2 == 0 && a1 > 0) {
            countPlayAward(0x9f);
            countPlayAward(0xa0);
            countPlayAward(0xa1);
            countPlayAward(0xa2);
        }
        if (a1 >= 5) {
            countPlayAward(0x9e);
        }
        break;
    }
}

// Singleton creator (us-801341b8): fall back to the MEM2 handle when the
// caller passes -1, allocate the 0xC94-byte instance from the work heap,
// construct it, cache it in the global singleton slot, register it under
// pParent, and return the cached slot value.
extern "C" CUICfManager* CUICfManager::create(CProcess* pParent, CScnNw4r* pScene,
                                       mtl::ALLOC_HANDLE mHandle) {
    if ((u32)mHandle == 0xFFFFFFFF) {
        mHandle = mtl::MemManager::getHandleMEM2();
    }
    CUICfManager* mgr = new (CWorkThreadSystem::getWorkMem()) CUICfManager(pScene, mHandle);
    CUICfManager::spInstance = mgr;
    mgr->Regist(pParent, false);
    return CUICfManager::spInstance;
}

// Main menu. A sound tells the player when it may not open now.
CMainMenu* CUICfManager::queueMainMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_MAIN_MENU;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_MAIN_MENU;
    int st = CUICfManager::spInstance->checkMenuOpenGate();
    if (st != 0) {
        if ((gmGameFlags & 0x40000000u) == 0) {
            if (CtrlRemote_TouchBitByArg(0x20) > 4 && st == 2) {
                playUISound(5);
            }
        }
        return NULL;
    }
    CMainMenu* menu = CMainMenu::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Mini map. Map rows 0, 1 and 0x1D have none.
CMenuMiniMap2* CUICfManager::queueMiniMap() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_MINI_MAP;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_MINI_MAP;
    // No minimap menu on map rows 0, 1 and 0x1D.
    u8 row = gCurFldMapRow;
    if (row <= 1 || row == 0x1d) {
        return NULL;
    }
    CMenuMiniMap2* menu = CMenuMiniMap2::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Quest log, opened at the given quest (0 for none).
CMenuQuestLog* CUICfManager::queueQuestLogMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuQuestLog* menu = CMenuQuestLog::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, (u16)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

int CUICfManager::requestHudMenus() {
    if (CUICfManager::spInstance == NULL) {
        return 0;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_HUD;
        return 0;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_HUD;
    CUICfManager::spInstance->mFlags |= FLAG_KEY_ASSIGN;
    CUICfManager::spInstance->mFlags |= FLAG_ENEMY_STATE;
    CUICfManager::spInstance->mFlags |= FLAG_SYMBOL_MARK;
    CUICfManager::spInstance->mFlags |= FLAG_BATTLE_MODE;
    CUICfManager::spInstance->mFlags |= FLAG_LV_UP;
    return 0;
}

// State bars of the enemies.
CMenuEnemyState* CUICfManager::queueEnemyStateMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= FLAG_ENEMY_STATE;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~FLAG_ENEMY_STATE;
    CMenuEnemyState* menu = CMenuEnemyState::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, 0);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

CMenuSkipTimer* CUICfManager::queueSkipTimerMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuSkipTimer* menu = CMenuSkipTimer::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Item menu.
CMenuItem* CUICfManager::queueItemMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuItem* menu = CMenuItem::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, 0, 1);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Item menu with one category, for a caller with its own scene (or null).
CMenuItem* CUICfManager::queueItemMenu(u32 category, CScn* scene, u32 loadBdatFiles) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuItem* menu = CMenuItem::create(CUICfManager::spInstance->mMenuParent, scene != NULL ? scene : CUICfManager::spInstance->mScene, (u8)category, loadBdatFiles);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Zeal menu.
CMenuZeal* CUICfManager::queueZealMenu(u32 param, f32 value) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuZeal* menu = CMenuZeal::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, param, value);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Buying side of the shop.
CMenuShopBuy* CUICfManager::queueShopBuyMenu(u32 param) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuShopBuy* menu = CMenuShopBuy::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, param);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Selling side of the shop. Every queue function has
// this shape: the factory returns the concrete menu, and binding it to
// reslist<IUICf*>::insert's const IUICf*& materialises the converted pointer in
// a stack temp (retail's stw r3,8(r31) right after the call, reloaded for the
// node store and the return).
CMenuShopSell* CUICfManager::queueShopSellMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuShopSell* menu = CMenuShopSell::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Party state menu.
CMenuPTState* CUICfManager::queuePTStateMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuPTState* menu = CMenuPTState::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Crystal making menu.
CMenuMakeCrystal* CUICfManager::queueMakeCrystalMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuMakeCrystal* menu = CMenuMakeCrystal::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Arts menu.
CMenuArtsSet* CUICfManager::queueArtsSetMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuArtsSet* menu = CMenuArtsSet::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Map menu.
CMenuMapSelect* CUICfManager::queueMapSelectMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuMapSelect* menu = CMenuMapSelect::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Map menu opened with its own button; it may not open while isWorldMapBusy says so.
CMenuMapSelectSC* CUICfManager::queueMapSelectSCMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager::spInstance->isWorldMapBusy() != 0) {
        return NULL;
    }
    CMenuMapSelectSC* menu = CMenuMapSelectSC::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Pause menu.
CMenuPause* CUICfManager::queuePauseMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    CMenuPause* menu = CMenuPause::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Collectopaedia.
CMenuCollepedia* CUICfManager::queueCollepediaMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuCollepedia* menu = CMenuCollepedia::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Affinity chart.
CMenuKizunagram* CUICfManager::queueKizunagramMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuKizunagram* menu = CMenuKizunagram::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Skill tree menu.
CMenuPassiveSkill* CUICfManager::queuePassiveSkillMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuPassiveSkill* menu = CMenuPassiveSkill::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Achievements.
CMenuPlayAward* CUICfManager::queuePlayAwardMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuPlayAward* menu = CMenuPlayAward::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// List of heart-to-hearts.
CMenuKizunaTalkList* CUICfManager::queueKizunaTalkListMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuKizunaTalkList* menu = CMenuKizunaTalkList::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Save menu.
CMenuSave* CUICfManager::queueSaveMenu(bool arg0, bool arg1) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuSave* menu = CMenuSave::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, false, arg0, arg1);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Save menu with the other set of constructor arguments.
CMenuSave* CUICfManager::openSaveMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuSave* menu = CMenuSave::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, true, false, true);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Tutorial page. Unless keepSlot is set it waits for other windows to close.
CMenuTutorial* CUICfManager::queueTutorialMenu(u32 id, CScn* scene, u32 keepSlot) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if (keepSlot == 0) {
        int busy;
        if (CUICfManager::spInstance == NULL) {
            busy = 0;
        } else {
            busy = CUICfManager::spInstance->mRequestList.addTutorial((u8)id);
        }
        if (busy != 0) {
            return NULL;
        }
    }
    CMenuTutorial* menu = CMenuTutorial::create(CUICfManager::spInstance->mMenuParent, scene != NULL ? scene : CUICfManager::spInstance->mScene, (u8)id);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}


// Option menu.
CMenuOption* CUICfManager::queueOptionMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuOption* menu = CMenuOption::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// List of tutorials, opened at the given page (0 for none).
CMenuTutorialList* CUICfManager::queueTutorialListMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuTutorialList* menu = CMenuTutorialList::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, (u16)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Game clear screen.
CMenuGameClear* CUICfManager::queueGameClearMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGameClear* menu = CMenuGameClear::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Item hand-over of the game clear screen, for one category.
CMenuGCItem* CUICfManager::queueGCItemMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGCItem* menu = CMenuGCItem::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, (u8)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Notice for one item.
CMenuGetItem* CUICfManager::queueGetItemMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGetItem* menu = CMenuGetItem::createSingle(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, (u16)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// The same notice with a given text.
CMenuGetItem* CUICfManager::queueGetItemTextMenu(const char* text) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGetItem* menu = CMenuGetItem::createText(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, text);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Notice for a play award.
CMenuGetItem* CUICfManager::queueGetItemMultiMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGetItem* menu = CMenuGetItem::createMulti(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, (u8)arg, 0);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

// Fade. The factory takes wait and fadeIn in the other order.
CMenuFade* CUICfManager::queueFadeMenu(s32 state, s32 dir, f32 wait, f32 fadeIn, f32 fadeOut) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuFade* menu = CMenuFade::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, state, dir, fadeIn, wait, fadeOut);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mMenuList;
    queue.insert(queue.end(), menu);
    return menu;
}

void CUICfManager::startMapSelectWait() {
    if (CUICfManager::spInstance != 0) {
        CUICfManager::spInstance->mMapSelectWait = 30;
    }
}

void CUICfManager::closeAll(int value) {
    CUICfManager* base = CUICfManager::spInstance;
    CUICfManager* reload;
    if (base == NULL) {
        return;
    }
    if (value != 0) {
        base->mCloseAll = 1;
    } else {
        base->mRemoveAll = 1;
    }
    reload = CUICfManager::spInstance;
    reload->mFlags = 0;
}

nw4r::ut::PackedFont* getBattleFont01() {
    CUICfManager* m = CUICfManager::spInstance;
    return m == 0 ? 0 : &m->mBattleFont01;
}

nw4r::ut::PackedFont* getBattleFont02() {
    CUICfManager* m = CUICfManager::spInstance;
    return m == 0 ? 0 : &m->mBattleFont02;
}

nw4r::ut::PackedFont* getBattleFont03() {
    CUICfManager* m = CUICfManager::spInstance;
    return m == 0 ? 0 : &m->mBattleFont03;
}

nw4r::lyt::ArcResourceAccessor* CUICfManager_getArcResourceAccessor() {
    CUICfManager* m = CUICfManager::spInstance;
    return m == 0 ? 0 : m->mArcResourceAccessor;
}

int CUICfManager::requestPTChangeNotice() {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return m->mRequestList.addPTChangeNotice();
}

int CUICfManager::requestItems(CItemFour* src) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return m->mRequestList.addItems(src);
}

int CUICfManager::requestItemIds(u16 a1, u16 a2, u16 a3, u16 a4, u16 a5) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return m->mRequestList.addItemIds(a1, a2, a3, a4, a5);
}

int CUICfManager::requestQuest(u16 id, u32 state) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return m->mRequestList.addQuest(id, state);
}

int CUICfManager::requestMessage(const char* str) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return m->mRequestList.addMessage(str);
}

int CUICfManager::requestMessage(const char* str1, const char* str2) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return m->mRequestList.addMessage(str1, str2);
}

// A window is open or waiting (script command isPrioReq).
int CUICfManager::isPrioReq() {
    CUICfManager* inst = CUICfManager::spInstance;
    if (inst == NULL) {
        return 0;
    }
    CUICfRequestList* list = &inst->mRequestList;
    if (isWindowOpen())
        return 1;
    for (u8 i = 0; i < 8; i++) {
        if (list->mRequests[i].mKind != CUICfRequest::KIND_NONE)
            return 1;
    }
    return 0;
}

bool CUICfManager::hasQuestRequest() {
    if (CUICfManager::spInstance == NULL) return false;
    return CUICfManager::spInstance->mRequestList.hasQuest();
}

void CUICfManager::setKeepRequestOrder(u8 value) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == NULL)
        return;
    m->mRequestList.mKeepOrder = value;
}

// Whether a menu may open: 0 yes, 1 no, 2 no and the caller plays the refusal sound.
int CUICfManager::checkMenuOpenGate() {
    if (cf::CfGameManager::isSceneActive() != 0) return 1;
    if (CtrlRemote_TouchBitByArg(0x3508) != 0 && CtrlRemote_TouchBitByArg(0x20) <= 4) return 1;
    if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) return 2;
    {
        // Somebody of the party has to be on the field.
        CfEnumListHolder holder(0x20, 0x800);
        holder.get()->filterActorStatus(3, 4, 0);
        if (holder.get()->mObjList.mCount == 0) return 2;
    }

    if (gmTestGameFlags(0xafe40000u)) return 1;
    if (gmTestGameFlags(4) || cf::CfGameManager::isAnyFieldFlagSet() != 0) return 1;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        if (actor->CActorParam_getHp() == 0.0f) return 2;
        cf::CActParamAnimGame* anim = actor->mTarget[0];
        if (anim != NULL) {
            if ((anim->field530 & 1) != 0 || (anim->field4EC & (1 << 8)) != 0) return 2;
            if ((anim->field4EC & (1 << 15)) == 0 && (anim->field4EC & (1 << 1)) == 0) return 2;
        }
    }
    if ((gmGameFlags & 0x200) != 0) return 1;
    bool locked = !CtrlRemote_TouchBitByArg(0x334b);
    if (locked) return 1;
    if (CMenuTutorial::isCreated() != 0) return 1;
    if (CMenuQuestLog::isCreated() != 0) return 1;
    if (CMenuArtsSelect_isCreated() != 0) return 1;
    if (hasQuestWindow() != 0) return 1;
    if ((getUnk80664658()->mFlags & (1 << 19)) != 0) return 2;
    bool questSlot;
    if (spInstance == NULL) {
        questSlot = false;
    } else {
        questSlot = spInstance->mRequestList.hasQuest();
    }
    if (questSlot) return 2;
    return 0;
}

// Whether the skip travel map has to stay closed.
int CUICfManager::isWorldMapBusy() {
    u8 mode = (u8)gCurFldMapRow;
    if (mode == 0x1a || mode == 0x1c) {
        return 1;
    }
    if ((int)mMapSelectWait > 0) {
        return 1;
    }
    int st = checkMenuOpenGate();
    if (st != 0) {
        if (st == 2) {
            playUISound(5);
        }
        return 1;
    }
    if (CMainMenu_IsOpen() != 0) {
        return 1;
    }
    if (SysWinGetSingleton() != 0) {
        return 1;
    }
    if (GetItemMulti_IsActiveFlag() != 0) {
        return 1;
    }
    if (CMenuPTChangeNotice::isCreated() != 0) {
        return 1;
    }
    if (CMenuTutorial::isCreated() != 0) {
        return 1;
    }
    if (CSysWinBuff::getInstance() != 0) {
        return 1;
    }
    CGimmickGlobal* g = getUnk80664658();
    if ((g->mFlags & 0x40000) != 0) {
        playUISound(5);
        return 1;
    }
    // Name the subtraction result: the delta is compared against 1.0f, and
    // this expression shape gives MWCC the same FPR colors as retail without
    // hoisting the constant across the CScn::getFadeColor call.
    f32 v = ((CScn*)gmScene)->getFadeColor()->a;
    f32 d = 1.0f - v;
    return d < 1.0f;
}
