// Retail ~CUICfManager calls __dt__8CProcessFv directly and emits the weak
// CTTask<CUICfManager> dtor after the ctor: the CTTask / IWorkEvent base
// dtors are inline-empty in this TU.

#include "kyoshin/CSystemWindowApi.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CUICfManager.hpp"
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

// Flat retail symbol (Move calls it by the unmangled name).
extern "C" CMainMenu* CUICfManager_queueMoveBaseMenu();
extern "C" {
// gmGameFlags and gmPauseFlags are defined in CfGameManager.cpp; the canonical
// extern declarations come from CfGameManagerData.hpp (via CMiniMap.hpp).



}
#include "kyoshin/code_800B06A4Api.hpp"

// Slot-reset helper below (TU-local free function, C++ linkage).
int CUICfManager_tryResetFreeSlot(CUICfSlotList* list);
// CUICfManager_claimSlotByTemplate: like CUICfManager_tryResetSlots but forwards its first argument (the
// caller's this) as the src arg of the template-copy claim CUICfManager_claimFreeSlotByCopy.
// Declaring CUICfManager_claimFreeSlotByCopy extern "C" makes its C++ definition emit the
// flat retail symbol.
extern "C" int CUICfManager_claimFreeSlotByCopy(CUICfSlotList* list, CItemFour* src);
// CUICfManager_claimSlotByIds: forwards all five args to the 5-id slot claim
// CUICfManager_claimFreeSlotByIds after the null gate (retail shifts the arg registers up).
extern "C" int CUICfManager_claimFreeSlotByIds(CUICfSlotList* list, u16 a1, u16 a2, u16 a3, u16 a4, u16 a5);
// CUICfManager_claimSlotByIdState: forwards both args (id, state) to the slot claim
// CUICfManager_claimFreeSlotByIdState after the null gate (retail: or r5,r4,r4; or r4,r3,r3).
extern "C" int CUICfManager_claimFreeSlotByIdState(CUICfSlotList* list, u16 id, u32 state);
// CUICfManager_claimSlotFormatted: forwards its string to the "%s"-formatting slot claim
// CUICfManager_claimFreeSlotFormatted (same null-gate shape as the other slot helpers).
extern "C" int CUICfManager_claimFreeSlotFormatted(CUICfSlotList* list, const char* str);
// CUICfManager_claimSlotByTwoIds: same forward of two strings to CUICfManager_claimFreeSlotByTwoIds.
extern "C" int CUICfManager_claimFreeSlotByTwoIds(CUICfSlotList* list, const char* str1, const char* str2);

// us-80134774: create + queue the CMenuSkipTimer-style menu. Same create+queue
// body as CUICfManager_queueMoveBaseMenu above; only the factory differs (no gates in retail).
// Flat-prototype decl makes the definition below emit the retail symbol.
extern "C" CMenuSkipTimer* CUICfManager_queueSkipTimerMenu();
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"

// ---------------------------------------------------------------------------
// Busy test shared by the slot claims: any open notice/tutorial/item/quest/
// system window, or any of the 8 init slots not free (state 7).
static inline int CUICfManager_isWindowBusy() {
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

static inline int CUICfManager_isSlotBusy(CUICfSlotList* list) {
    if (CUICfManager_isWindowBusy())
        return 1;
    for (u8 i = 0; i < 8; i++) {
        if (list->mSlots[i].field_0 != 7)
            return 1;
    }
    return 0;
}

// Out-of-line empty destructor: auto-inlined at every use, but emitted as a
// real function because the manager's exception-cleanup record destroys
// mSlotList through it.
CUICfSlotList::~CUICfSlotList() {}

// A quest notice (type 4) is waiting in the list.
inline bool CUICfSlotList::hasQuestSlot() const {
    for (u8 i = 0; i < 8; i++) {
        if (mSlots[i].field_0 == 4) return true;
    }
    return false;
}

// CUICfManager_dispatchFreeSlot (us-80130a88)
//
// Per-slot state machine for the free-menu system. Runs only when the task /
// global gate bits are clear, then dispatches on the slot's flag byte:
//   0 -> close the party window; 1 -> claim a tutorial slot; 2 -> open the
//   5-id selection window; 3 -> reset a block region; 4 -> open the id window;
//   5/6 -> open the message windows. The slot flag is then reset to 7 (free)
// and the slot list is re-sorted (CUICfManager_sortSlotList).
// ---------------------------------------------------------------------------
extern "C" void CUICfManager_dispatchFreeSlot(CUICfSlotList* list) {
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
    if (CUICfManager_isWindowBusy()) {
        return;
    }

    CUICfSwapSlot* slot = &list->mSlots[0];
    if (slot->field_0 == 7) {
        return;
    }
    switch (slot->field_0) {
    case 0:
        UIWin_CreatePTChange(1);
        break;
    case 1: {
        u8 idx = slot->field_1;
        if (CUICfManager::spInstance != NULL) {
            CMenuTutorial* menu = CMenuTutorial::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, idx);
            if (menu != NULL) {
                reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
                queue.insert(queue.end(), menu);
            }
        }
        break;
    }
    case 3:
        UIWin_CreateB4790Win(&slot->mItems, 1);
        break;
    case 2:
        UIWin_CreateItemMulti(slot->mItemIds[0], slot->mItemIds[1], slot->mItemIds[2], slot->mItemIds[3],
                      slot->mItemIds[4], true, true, true, false);
        break;
    case 4:
        UIWin_CreateQuestWin(slot->mQuest.id, slot->mQuest.state, 1);
        break;
    case 5:
        UIWin_CreateSysWin0(slot->strE6.b, 0, 1);
        break;
    case 6:
        UIWin_CreateSysWin1(slot->strE6.b, slot->str126.b, 0, 1);
        break;
    default:
        break;
    }

    slot->field_0 = 7;
    CUICfManager_sortSlotList(list);
}

// CUICfManager_tryResetFreeSlot (us-80130d18): slot reset. When no busy gate is set and
// some init slot is in use, clears the first free (state 7) slot and rebuilds
// the slot list (CUICfManager_sortSlotsByFlag) unless the 0xb40 byte is set.
int CUICfManager_tryResetFreeSlot(CUICfSlotList* list) {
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
            if (list->mSlots[i].field_0 != 7) {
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
            if (list->mSlots[j].field_0 == 7) {
                list->mSlots[j].field_0 = 0;
                changed = 1;
                break;
            }
        }
        if (changed != 0 && list->mNoSort == 0) {
            CUICfManager_sortSlotsByFlag(list);
        }
        return 1;
    }
    return 0;
}

// CUICfManager_claimFreeSlotByIndex (us-80130f00): slot claim. Same busy-gate + all-free scan
// skeleton as CUICfManager_claimFreeSlotByIds; the claim body sets flag 1 and the index byte
// at +1, then rebuilds the slot list unless the 0xb40 byte is set.
extern "C" int CUICfManager_claimFreeSlotByIndex(CUICfSlotList* list, u8 index) {
    if (CUICfManager_isSlotBusy(list)) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfSwapSlot* slot = &list->mSlots[j];
            if (slot->field_0 == 7) {
                changed = 1;
                slot->field_0 = 1;
                slot->field_1 = index;
                break;
            }
        }
        if (changed != 0 && list->mNoSort == 0) {
            CUICfManager_sortSlotsByFlag(list);
        }
        return 1;
    }
    return 0;
}

// CUICfManager_claimFreeSlotByCopy (us-801311f4): template-copy slot claim. Same
// gate/scan skeleton; the claim body sets slot flag 3 and copies four
// 0x34-byte blocks (src +0/0x34/0x68/0x9C -> slot +4/0x38/0x6C/0xA0) plus a
// word (src +0xD0 -> slot +0xD4) via the block-copy helper.
int CUICfManager_claimFreeSlotByCopy(CUICfSlotList* list, CItemFour* src) {
    if (CUICfManager_isSlotBusy(list)) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfSwapSlot* slot = &list->mSlots[j];
            if (slot->field_0 == 7) {
                slot->field_0 = 3;
                changed = 1;
                slot->mItems = *src;
                break;
            }
        }
        if (changed != 0 && list->mNoSort == 0) {
            CUICfManager_sortSlotsByFlag(list);
        }
        return 1;
    }
    return 0;
}

// CUICfManager_claimFreeSlotByIds (us-80131434): 5-id slot claim. When the busy gates are
// clear and every init slot is free (state 7), fills the first free slot
// with flag 2 and the five u16 ids at +0xD8..+0xE0, then rebuilds the slot
// list unless the 0xb40 byte is set. Returns 1 when it claimed (or was
// busy), 0 when everything was already idle.
int CUICfManager_claimFreeSlotByIds(CUICfSlotList* list, u16 a1, u16 a2, u16 a3, u16 a4, u16 a5) {
    if (CUICfManager_isSlotBusy(list)) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfSwapSlot* slot = &list->mSlots[j];
            if (slot->field_0 == 7) {
                slot->field_0 = 2;
                changed = 1;
                slot->mItemIds[0] = a1;
                slot->mItemIds[1] = a2;
                slot->mItemIds[2] = a3;
                slot->mItemIds[3] = a4;
                slot->mItemIds[4] = a5;
                break;
            }
        }
        if (changed != 0 && list->mNoSort == 0) {
            CUICfManager_sortSlotsByFlag(list);
        }
        return 1;
    }
    return 0;
}

// CUICfManager_claimFreeSlotByIdState (us-80131648): slot claim. When idle, fills the first free
// init slot (state 7) with flag 4, the passed id (u16 at +0xE2) and state
// (u8 at +0xE4), then rebuilds the slot list unless the 0xb40 byte is set.
int CUICfManager_claimFreeSlotByIdState(CUICfSlotList* list, u16 id, u32 state) {
    if (CUICfManager_isSlotBusy(list)) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfSwapSlot* slot = &list->mSlots[j];
            if (slot->field_0 == 7) {
                slot->field_0 = 4;
                changed = 1;
                slot->mQuest.id = id;
                slot->mQuest.state = state;
                break;
            }
        }
        if (changed != 0 && list->mNoSort == 0) {
            CUICfManager_sortSlotsByFlag(list);
        }
        return 1;
    }
    return 0;
}

// CUICfManager_claimFreeSlotFormatted (us-80131854): single-arg slot claim that sprintf-formats
// the passed string into the slot's +0xE6 buffer. Same gate/scan skeleton as
// CUICfManager_claimFreeSlotByIds; the claim body sets slot flag 5 and formats the string.
int CUICfManager_claimFreeSlotFormatted(CUICfSlotList* list, const char* str) {
    if (CUICfManager_isSlotBusy(list)) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfSwapSlot* slot = &list->mSlots[j];
            if (slot->field_0 == 7) {
                slot->field_0 = 5;
                changed = 1;
                sprintf(slot->strE6.b, "%s", str);
                break;
            }
        }
        if (changed != 0 && list->mNoSort == 0) {
            CUICfManager_sortSlotsByFlag(list);
        }
        return 1;
    }
    return 0;
}

// CUICfManager_claimFreeSlotByTwoIds (us-80131a6c): two-arg slot claim that sprintf-formats both
// strings into the slot's +0xE6 and +0x126 buffers. Same gate/scan skeleton as
// CUICfManager_claimFreeSlotFormatted.
int CUICfManager_claimFreeSlotByTwoIds(CUICfSlotList* list, const char* str1, const char* str2) {
    if (CUICfManager_isSlotBusy(list)) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfSwapSlot* slot = &list->mSlots[j];
            if (slot->field_0 == 7) {
                slot->field_0 = 6;
                changed = 1;
                sprintf(slot->strE6.b, "%s", str1);
                sprintf(slot->str126.b, "%s", str2);
                break;
            }
        }
        if (changed != 0 && list->mNoSort == 0) {
            CUICfManager_sortSlotsByFlag(list);
        }
        return 1;
    }
    return 0;
}

// Copy constructor: the CItemFour member default-constructs first (records
// cleared, count zeroed), then every field is copied over and the two
// strings are re-printed through "%s".
inline CUICfSwapSlot::CUICfSwapSlot(const CUICfSwapSlot& other) {
    field_0 = other.field_0;
    field_1 = other.field_1;
    mItems = other.mItems;
    mItemIds[0] = other.mItemIds[0];
    mItemIds[1] = other.mItemIds[1];
    mItemIds[2] = other.mItemIds[2];
    mItemIds[3] = other.mItemIds[3];
    mItemIds[4] = other.mItemIds[4];
    mQuest.id = other.mQuest.id;
    mQuest.state = other.mQuest.state;
    sprintf(strE6.b, "%s", other.strE6.b);
    sprintf(str126.b, "%s", other.str126.b);
}

// ---------------------------------------------------------------------------
// CUICfManager_sortSlotsByFlag (us-80131c8c)
//
// Bubble-sort pass over the 8 init slots by flag byte (ascending; flag 7 =
// free sorts last). Each pass compares adjacent slots and, when out of
// order, swaps them through three stack templates (CItem_copyRecMasked block
// copies + sprintf of the two id strings). Passes repeat until a pass makes
// no swap; the pass length shrinks by one each time (retail subfic limit).
// ---------------------------------------------------------------------------
extern "C" void CUICfManager_sortSlotsByFlag(CUICfSlotList* list) {
    for (u8 start = 0; start < 7; start++) {
        bool didSwap = false;
        for (u8 i = 0; i < 7 - start; i++) {
            CUICfSwapSlot* slotI = &list->mSlots[i];
            CUICfSwapSlot* slotJ = &list->mSlots[i + 1];
            if (slotI->field_0 > slotJ->field_0) {
                didSwap = 1;
                CUICfSwapSlot a(*slotI);
                CUICfSwapSlot b(*slotJ);
                *slotI = b;
                CUICfSwapSlot c(a);
                *slotJ = c;
            }
        }
        if (!didSwap) break;
    }
}

// CUICfManager_sortSlotList (us-801322f4)
//
// Same bubble-sort pass as CUICfManager_sortSlotsByFlag, but sorting by in-use status:
// a slot is swapped with its neighbour when it is free (flag == 7) and the
// neighbour is in use, so freed slots sink to the end. The
// comparison booleanizes each flag's != 7 (retail subfic/subi/or/srwi).
// ---------------------------------------------------------------------------
extern "C" void CUICfManager_sortSlotList(CUICfSlotList* list) {
    for (u8 start = 0; start < 7; start++) {
        bool didSwap = false;
        for (u8 i = 0; i < 7 - start; i++) {
            CUICfSwapSlot* slotI = &list->mSlots[i];
            CUICfSwapSlot* slotJ = &list->mSlots[i + 1];
            if ((slotI->field_0 != 7) < (slotJ->field_0 != 7)) {
                didSwap = 1;
                CUICfSwapSlot a(*slotI);
                CUICfSwapSlot b(*slotJ);
                *slotI = b;
                CUICfSwapSlot c(a);
                *slotJ = c;
            }
        }
        if (!didSwap) break;
    }
}

CUICfManager::CUICfManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle)
    : mArcResourceAccessor(NULL), mFileHandle(NULL), unk118((int)mHandle), unk11C(pScene),
      unk120(0), unk144(NULL), mClearFlag(0), mMarkFlag(0) {
    mSlotList.mNoSort = 0;
    mFlags = 0;
    mEventQueue.reserve(pScene->getAllocHandle(), 12);
    mMoveFunc = &CUICfManager::MoveWaitFile;
}

// ---------------------------------------------------------------------------
// CUICfManager::~CUICfManager (us-80132dc8)
// ~CUICfManager: the reslist<IUICf*> member's dtor is inlined (clear, then
// free the node pool), the PackedFonts are destroyed and the CTTask chain
// collapses to a direct __dt__8CProcessFv call.
CUICfManager::~CUICfManager() {}

void CUICfManager::Init() {
    mFileHandle = CDeviceFile::readFile(unk118, sUICfArcPath, static_cast<IWorkEvent*>(this), 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFileHandle, 3);

    CTest* test = new (CWorkThreadSystem::getWorkMem()) CTest;
    unk144 = test;
    test->Regist(CUICfManager::spInstance, false);

    mSlotList.Reset();
}

void CUICfManager::Term() {
    closeFileHandle(&mFileHandle);

    mtl::MemManager::deallocate(mPackedFont60.Destroy());
    mtl::MemManager::deallocate(mPackedFont9C.Destroy());
    mtl::MemManager::deallocate(mPackedFontD8.Destroy());

    releaseArcResourceAccessor(mArcResourceAccessor);
    mArcResourceAccessor = NULL;
    unk118 = -1;

    cf::IFlagEvent* flagEvent = this;
    CtrlRemote_FetchSharedBufPtr();
    CtrlRemote_ResetSlotArrayByIndex((u32)flagEvent);

    unk144->SetRemove();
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
static CMenuKeyAssign* CUICfManager_queueKeyAssignMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x8;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~0x8;
    CMenuKeyAssign* menu = CMenuKeyAssign::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// Inlined into CUICfManager::Move (flag 0x20); no out-of-line copy survives.
static CMenuSymbolMark* CUICfManager_queueSymbolMarkMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x20;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~0x20;
    CMenuSymbolMark* menu = CMenuSymbolMark::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// Inlined into CUICfManager::Move (flag 0x40); no out-of-line copy survives.
static CMenuBattleMode* CUICfManager_queueBattleModeMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x40;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~0x40;
    CMenuBattleMode* menu = CMenuBattleMode::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// Inlined into CUICfManager::Move (flag 0x80); no out-of-line copy survives.
static CMenuLvUp* CUICfManager_queueLvUpMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x80;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~0x80;
    CMenuLvUp* menu = CMenuLvUp::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

void CUICfManager::Move() {
    u16 flags = getFlags();
    if ((flags & 0x2) != 0) {
        mFlags &= ~0x2;
        CUICfManager_createQueuedMenus();
    } else if ((flags & 0x1) != 0) {
        mFlags &= ~0x1;
        CUICfManager_queueMoveBaseMenu();
    } else if ((flags & 0x4) != 0) {
        mFlags &= ~0x4;
        CUICfManager_prepareMenus();
    } else if ((flags & 0x8) != 0) {
        mFlags &= ~0x8;
        CUICfManager_queueKeyAssignMenu();
    } else if ((flags & 0x10) != 0) {
        mFlags &= ~0x10;
        CUICfManager_queueEventMenu();
    } else if ((flags & 0x20) != 0) {
        mFlags &= ~0x20;
        CUICfManager_queueSymbolMarkMenu();
    } else if ((flags & 0x40) != 0) {
        mFlags &= ~0x40;
        CUICfManager_queueBattleModeMenu();
    } else if ((flags & 0x80) != 0) {
        mFlags &= ~0x80;
        CUICfManager_queueLvUpMenu();
    }
    if (!gmTestGameFlags(0x02000400) && !gmTestGameFlags(0x00040000) &&
        cf::CfGameManager::getPlayer(0) != NULL) {
        // Give every enemy in view a state bar.
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x130, 0);
        holder.get()->filterInRange(cf::CfGameManager::getPlayer(0)->CfObject_getPosVector(), 0, 100.0f);

        CScnItemCamera* camera = unk11C->findCamera(-1);
        ml::CVec3 camPos = camera->mTransform.mPrevPos;
        ml::CVec3 camTarget = camera->mTarget;
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObject* obj = holder.get()->getEntryAt(i)->object;
            if (obj == NULL || obj->CfObject_checkSubReady() == 0 || lookupWorkAtAddr(obj) == 0) continue;
            ml::CVec3 pos = *holder.get()->getEntryAt(i)->object->CfObject_getPosVector();
            if (CheckViewAngle60(camPos, camTarget, pos) != 0) {
                CMenuEnemyState::create(unk144, unk11C, holder.get()->getObjectIdAt(i));
            }
        }
    }

    // One marked menu (or the manager's own flag) marks them all.
    for (reslist<IUICf*>::iterator it = mEventQueue.begin(); it != mEventQueue.end(); ++it) {
        if ((*it)->mField55 != 0 || mMarkFlag != 0) {
            for (reslist<IUICf*>::iterator walk = mEventQueue.begin(); walk != mEventQueue.end(); ++walk) {
                (*walk)->mField55 = 1;
            }
            break;
        }
    }

    // Remove the finished menus from the queue.
    reslist<IUICf*>::iterator pending[16];
    int pendingCount = 0;
    bool needWait = true;
    for (reslist<IUICf*>::iterator it = mEventQueue.begin(); it != mEventQueue.end(); ++it) {
        if ((*it)->mField54 != 0 || mClearFlag != 0) {
            if (needWait) {
                CDeviceVI::waitForDrawDone();
                needWait = false;
            }
            (*it)->SetRemove();
            pending[pendingCount++] = it;
        }
    }
    for (int i = 0; i < pendingCount; i++) {
        mEventQueue.erase(pending[i]);
    }

    mClearFlag = 0;
    mMarkFlag = 0;
    CUICfManager_dispatchFreeSlot(&mSlotList);

    int wait = unk120 - 1;
    unk120 = wait;
    if (wait < 0) {
        unk120 = 0;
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
        uiMgr->mPackedFont60.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size1, 0x20), size1, fd1, lbl_8066DCF8);
        u8* fd2 = static_cast<u8*>(uiMgr->mArcResourceAccessor->GetResource('fnta', "battle_font02.brfna", NULL));
        size2 = nw4r::ut::PackedFont::GetRequireBufferSize(fd2, lbl_8066DCF8, 1.0f);
        uiMgr->mPackedFont9C.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size2, 0x20), size2, fd2, lbl_8066DCF8);
        u8* fd3 = static_cast<u8*>(uiMgr->mArcResourceAccessor->GetResource('fnta', "battle_font03.brfna", NULL));
        size3 = nw4r::ut::PackedFont::GetRequireBufferSize(fd3, lbl_8066DCF8, 1.0f);
        uiMgr->mPackedFontD8.Construct(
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
        const void* table = gQuestBdatTables[SearchThresholdIdx(row)];
        u8 genre = BdatGetU8Direct(table, "qst_genre", sQuestBdatRowOffset);
        if (genre == 2) return;
        UIWin_CreateQuestWin(sQuestBdatRowOffset, 1, 0);

        u16 countedQuests[] = {
            0x00c, 0x00d, 0x00f, 0x010, 0x01a, 0x01f, 0x020, 0x026, 0x029,
            0x02c, 0x030, 0x0b3, 0x0b7, 0x0bb, 0x0bc, 0x0bd, 0x0c3, 0x0c4,
            0x0cd, 0x0db, 0x16c, 0x16d, 0x171, 0x19e, 0x224, 0x225, 0,
        };
        int quest = sQuestBdatRowOffset;
        for (u8 i = 0; countedQuests[i] != 0; i++) {
            if (countedQuests[i] == quest) {
                incrementEventCounter(0xb9);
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
        code80135FDC_setByte_6407F(award);
        if (CUICfManager::spInstance != NULL) {
            CMenuGetItem* menu =
                CMenuGetItem::createMulti(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, award, 1);
            if (menu != NULL) {
                reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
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
                incrementEventCounter(0xc8);
            } else if (a1 >= 50) {
                incrementEventCounter(0xc7);
            } else if (a1 >= 1) {
                incrementEventCounter(0xc6);
            }
            break;
        case 1:
            if (a1 == 150) {
                incrementEventCounter(0xc5);
            } else if (a1 >= 100) {
                incrementEventCounter(0xc4);
            } else if (a1 >= 50) {
                incrementEventCounter(0xc3);
            }
            break;
        }
        break;
    case 0x22 ... 0x27:
        if (a1 >= 4000) {
            incrementEventCounter((u8)(id + 0x81));
            if (a1 >= 8000) {
                incrementEventCounter(0xa8);
                incrementEventCounter(0xa9);
            }
        }
        break;
    case 0x609 ... 0x797:
        if (a2 == 0 && a1 > 0) {
            incrementEventCounter(0x9f);
            incrementEventCounter(0xa0);
            incrementEventCounter(0xa1);
            incrementEventCounter(0xa2);
        }
        if (a1 >= 5) {
            incrementEventCounter(0x9e);
        }
        break;
    }
}

// Singleton creator (us-801341b8): fall back to the MEM2 handle when the
// caller passes -1, allocate the 0xC94-byte instance from the work heap,
// construct it, cache it in the global singleton slot, register it under
// pParent, and return the cached slot value.
extern "C" CUICfManager* CUICfManager_createInstance(CProcess* pParent, CScnNw4r* pScene,
                                       mtl::ALLOC_HANDLE mHandle) {
    if ((u32)mHandle == 0xFFFFFFFF) {
        mHandle = mtl::MemManager::getHandleMEM2();
    }
    CUICfManager* mgr = new (CWorkThreadSystem::getWorkMem()) CUICfManager(pScene, mHandle);
    CUICfManager::spInstance = mgr;
    mgr->Regist(pParent, false);
    return CUICfManager::spInstance;
}

// CUICfManager_queueMoveBaseMenu (us-80134244): teardown/create of the base menu for Move's
// mFlags bit 0x1. Gates on the singleton + resource accessor, probes the
// busy chain (with the 0x20-resource / state-2 retry sound), then creates
// the menu via CMainMenu_Create and pushes it onto the event queue (same
// reslist shape as the CUICfManager_queueQuestLogMenu family).
extern "C" CMainMenu* CUICfManager_queueMoveBaseMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x1;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~0x1;
    int st = CUICfManager::spInstance->checkMenuOpenGate();
    if (st != 0) {
        if ((gmGameFlags & 0x40000000u) == 0) {
            if (CtrlRemote_TouchBitByArg(0x20) > 4 && st == 2) {
                playUISound(5);
            }
        }
        return NULL;
    }
    CMainMenu* menu = CMainMenu::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_createQueuedMenus: create the menu via CMenuMiniMap2::create and queue it
// (mFlags bit 0x2; busy-bit/accessor gates + scene-mode guard).
CMenuMiniMap2* CUICfManager_createQueuedMenus() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x2;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~0x2;
    // No minimap menu on map rows 0, 1 and 0x1D.
    u8 row = gCurFldMapRow;
    if (row <= 1 || row == 0x1d) {
        return NULL;
    }
    CMenuMiniMap2* menu = CMenuMiniMap2::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueQuestLogMenu: create the quest-log menu and queue it (id narrowed to u16).
CMenuQuestLog* CUICfManager_queueQuestLogMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuQuestLog* menu = CMenuQuestLog::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, (u16)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

extern "C" int CUICfManager_prepareMenus() {
    if (CUICfManager::spInstance == NULL) {
        return 0;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x4;
        return 0;
    }
    CUICfManager::spInstance->mFlags &= ~0x4;
    CUICfManager::spInstance->mFlags |= 0x8;
    CUICfManager::spInstance->mFlags |= 0x10;
    CUICfManager::spInstance->mFlags |= 0x20;
    CUICfManager::spInstance->mFlags |= 0x40;
    CUICfManager::spInstance->mFlags |= 0x80;
    return 0;
}

// CUICfManager_queueEventMenu: create the event menu via CMenuEnemyState::create and queue it
// (mFlags bit 0x10; busy-bit and accessor gates, same as Move's flag path).
CMenuEnemyState* CUICfManager_queueEventMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    if (CUICfManager::spInstance->mArcResourceAccessor == NULL) {
        CUICfManager::spInstance->mFlags |= 0x10;
        return NULL;
    }
    CUICfManager::spInstance->mFlags &= ~0x10;
    CMenuEnemyState* menu = CMenuEnemyState::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, 0);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

CMenuSkipTimer* CUICfManager_queueSkipTimerMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuSkipTimer* menu = CMenuSkipTimer::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueBaseMenuItem: construct the base menu item and queue it.
CMenuItem* CUICfManager_queueBaseMenuItem() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuItem* menu = CMenuItem::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, 0, 1);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-8013492c: create the pause-style menu via CMenuPause's factory and queue
// it. The 3rd factory arg is the u8-narrowed first param, the 2nd is the
// caller's scene id or the manager's own unk11C when 0.
extern "C" CMenuItem* CUICfManager_queuePauseItemMenu(u32 category, CScn* scene, u32 loadBdatFiles) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuItem* menu = CMenuItem::create(CUICfManager::spInstance->unk144, scene != NULL ? scene : CUICfManager::spInstance->unk11C, (u8)category, loadBdatFiles);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80134a1c: create + queue a CMenuZeal; the function's own
// u32 param passes straight through as the factory's 3rd arg (kept live in
// r5 across the singleton loads). Same shape as CUICfManager_queueMapSelectMenu otherwise.
CMenuZeal* CUICfManager_queueFactoryMenu(u32 param, f32 value) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuZeal* menu = CMenuZeal::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, param, value);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80134024: create + queue the CMenuShopBuy-style menu. Takes one param
// passed straight through as the factory's 3rd arg (kept live in r5 across
// the singleton loads). Same shape as CUICfManager_queueShopSellMenu otherwise.
CMenuShopBuy* CUICfManager_queueShopBuyMenu(u32 param) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuShopBuy* menu = CMenuShopBuy::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, param);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80134bd4: create the shop-sell menu and queue it. Every queue helper has
// this shape: the factory returns the concrete menu, and binding it to
// reslist<IUICf*>::insert's const IUICf*& materialises the converted pointer in
// a stack temp (retail's stw r3,8(r31) right after the call, reloaded for the
// node store and the return).
CMenuShopSell* CUICfManager_queueShopSellMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuShopSell* menu = CMenuShopSell::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80134cac: create + queue the CMenuPTState-style menu. Same create+queue
// body as CUICfManager_queueShopSellMenu above; only the factory (CMenuPTState::create) differs.
CMenuPTState* CUICfManager_queuePTStateMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuPTState* menu = CMenuPTState::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80134d84: create + queue the CMenuMakeCrystal-style menu. Explicit body
// (same shape as CUICfManager_queueMapSelectMenu below); only the factory call differs.
CMenuMakeCrystal* CUICfManager_queueMakeCrystalMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuMakeCrystal* menu = CMenuMakeCrystal::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80134e5c: create + queue the CMenuArtsSet-style menu.
CMenuArtsSet* CUICfManager_queueArtsSetMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuArtsSet* menu = CMenuArtsSet::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80134f34: create the map-select menu and queue it.
CMenuMapSelect* CUICfManager_queueMapSelectMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuMapSelect* menu = CMenuMapSelect::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-8013500c: probe CUICfManager_isWorldMapBusy, then create the world-map menu via
// CMenuMapSelectSC::create and queue it.
CMenuMapSelectSC* CUICfManager_queueWorldMapMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager::spInstance->isWorldMapBusy() != 0) {
        return NULL;
    }
    CMenuMapSelectSC* menu = CMenuMapSelectSC::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-801350fc: create the pause menu via __ct__CMenuPause and queue it
// (gated on the gmPauseFlags busy bit).
CMenuPause* CUICfManager_queuePauseMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if ((gmPauseFlags & 0x01000000u) != 0) {
        return NULL;
    }
    CMenuPause* menu = CMenuPause::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-801351e8: create + queue the CMenuCollepedia-style menu.
// Same create+queue body as CUICfManager_queueMapSelectMenu above; only the factory differs.
CMenuCollepedia* CUICfManager_queueCollepediaMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuCollepedia* menu = CMenuCollepedia::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-801352c0: create + queue the CMenuKizunagram-style menu. Same body as
// CUICfManager_queueMapSelectMenu above; only the factory differs (this helper's own argument
// becomes the factory's third parameter, materialized in the prologue).
CMenuKizunagram* CUICfManager_queueKizunagramMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuKizunagram* menu = CMenuKizunagram::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-8013539c: create + queue the CMenuPassiveSkill-style menu.
CMenuPassiveSkill* CUICfManager_queuePassiveSkillMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuPassiveSkill* menu = CMenuPassiveSkill::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80135474: create + queue the CMenuPlayAward-style menu.
CMenuPlayAward* CUICfManager_queuePlayAwardMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuPlayAward* menu = CMenuPlayAward::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-8013554c: create + queue the CMenuKizunaTalkList-style menu.
CMenuKizunaTalkList* CUICfManager_queueKizunaTalkMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuKizunaTalkList* menu = CMenuKizunaTalkList::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueSaveMenu: create the save menu and queue it, forwarding both own args
// (retail keeps them in r6/r7 across the singleton check for the call).
CMenuSave* CUICfManager_queueSaveMenu(bool arg0, bool arg1) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuSave* menu = CMenuSave::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, false, arg0, arg1);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_openSaveMenu: create the save menu with fixed ctor args (1, 0, 1) and queue it.
extern "C" CMenuSave* CUICfManager_openSaveMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuSave* menu = CMenuSave::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, true, false, true);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueTutorialMenu: create the tutorial menu and queue it.
// arg0 = slot index (u8), arg1 = scene id (or the manager's own when 0),
// arg2 = skip-reset flag (0 resets the slot via CUICfManager_claimFreeSlotByIndex first).
extern "C" CMenuTutorial* CUICfManager_queueTutorialMenu(u32 id, CScn* scene, u32 keepSlot) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    if (keepSlot == 0) {
        int busy;
        if (CUICfManager::spInstance == NULL) {
            busy = 0;
        } else {
            busy = CUICfManager_claimFreeSlotByIndex(&CUICfManager::spInstance->mSlotList, (u8)id);
        }
        if (busy != 0) {
            return NULL;
        }
    }
    CMenuTutorial* menu = CMenuTutorial::create(CUICfManager::spInstance->unk144, scene != NULL ? scene : CUICfManager::spInstance->unk11C, (u8)id);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// ---------------------------------------------------------------------------
// Menu-create + event-queue push helpers (CUICfManager_queueQuestLogMenu family).
//
// Each one null-checks the singleton, creates the menu and queues it on
// mEventQueue (see CUICfManager_queueShopSellMenu).
// ---------------------------------------------------------------------------

// CUICfManager_queueOptionMenu: create the option menu and queue it.
CMenuOption* CUICfManager_queueOptionMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuOption* menu = CMenuOption::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueTutorialListMenu: create the tutorial-list menu and queue it (id narrowed to u16).
CMenuTutorialList* CUICfManager_queueTutorialListMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuTutorialList* menu = CMenuTutorialList::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, (u16)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueGameClearMenu: create the game-clear menu and queue it. Same skeleton as
// the CUICfManager_queueQuestLogMenu family but with no script argument; the factory is the
// CMenuGameClear singleton ctor.
CMenuGameClear* CUICfManager_queueGameClearMenu() {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGameClear* menu = CMenuGameClear::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueGCItemMenu: create the GC-item menu and queue it (id narrowed to u8).
CMenuGCItem* CUICfManager_queueGCItemMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGCItem* menu = CMenuGCItem::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, (u8)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueGetItemMenuNarrowed: create the get-item menu and queue it (id narrowed to u16).
CMenuGetItem* CUICfManager_queueGetItemMenuNarrowed(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGetItem* menu = CMenuGetItem::createSingle(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, (u16)arg);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueGetItemMenuText: create the get-item menu for the given text and queue it.
CMenuGetItem* CUICfManager_queueGetItemMenuText(const char* text) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGetItem* menu = CMenuGetItem::createText(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, text);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// CUICfManager_queueMultiGetItemMenu: create the multi get-item menu and queue it (id narrowed to u8).
CMenuGetItem* CUICfManager_queueMultiGetItemMenu(u32 arg) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuGetItem* menu = CMenuGetItem::createMulti(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, (u8)arg, 0);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

// us-80135f38: create the fade menu via CMenuFade::create and queue it. The first
// two float params reach the factory swapped (retail fmr f0,f1 / f1=f2 / f2=f0).
CMenuFade* CUICfManager_queueFadeMenu(s32 state, s32 dir, f32 wait, f32 fadeIn, f32 fadeOut) {
    if (CUICfManager::spInstance == NULL) {
        return NULL;
    }
    CMenuFade* menu = CMenuFade::create(CUICfManager::spInstance->unk144, CUICfManager::spInstance->unk11C, state, dir, fadeIn, wait, fadeOut);
    if (menu == NULL) {
        return NULL;
    }
    reslist<IUICf*>& queue = CUICfManager::spInstance->mEventQueue;
    queue.insert(queue.end(), menu);
    return menu;
}

extern "C" void CUICfManager_setTimeout30() {
    if (CUICfManager::spInstance != 0) {
        CUICfManager::spInstance->setTimeout30();
    }
}

extern "C" void CUICfManager_setFlagState(int value) {
    CUICfManager* base = CUICfManager::spInstance;
    CUICfManager* reload;
    if (base == NULL) {
        return;
    }
    if (value != 0) {
        base->mMarkFlag = 1;
    } else {
        base->mClearFlag = 1;
    }
    reload = CUICfManager::spInstance;
    reload->mFlags = 0;
}

nw4r::ut::PackedFont* getPackedFont() {
    CUICfManager* m = CUICfManager::spInstance;
    return m == 0 ? 0 : m->getPackedFont60();
}

// retail: lwz r3,CUICfManager::spInstance; cmpi r3,0; beq -> 0; addi r3,r3,0x9C
// returns the process sub-object at +0x9C, or null when the process is absent.
extern "C" nw4r::ut::PackedFont* CUICfManager_getPackedFont9C() {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) return 0;
    return m->getPackedFont9C();
}

extern "C" nw4r::ut::PackedFont* CUICfManager_getPackedFontD8() {
    CUICfManager* m = CUICfManager::spInstance;
    return m == 0 ? 0 : m->getPackedFontD8();
}

extern "C" nw4r::lyt::ArcResourceAccessor* CUICfManager_getArcResourceAccessor() {
    CUICfManager* m = CUICfManager::spInstance;
    return m == 0 ? 0 : static_cast<nw4r::lyt::ArcResourceAccessor*>(m->getArcResourceAccessor());
}

int CUICfManager_tryResetSlots() {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return CUICfManager_tryResetFreeSlot(&m->mSlotList);
}

int CUICfManager_claimSlotByTemplate(CItemFour* src) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return CUICfManager_claimFreeSlotByCopy(
        &m->mSlotList, src);
}

int CUICfManager_claimSlotByIds(u16 a1, u16 a2, u16 a3, u16 a4, u16 a5) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return CUICfManager_claimFreeSlotByIds(
        &m->mSlotList,
        a1, a2, a3, a4, a5);
}

int CUICfManager_claimSlotByIdState(u16 id, u32 state) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return CUICfManager_claimFreeSlotByIdState(
        &m->mSlotList, id, state);
}

int CUICfManager_claimSlotFormatted(const char* str) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return CUICfManager_claimFreeSlotFormatted(
        &m->mSlotList, str);
}

int CUICfManager_claimSlotByTwoIds(const char* str1, const char* str2) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == 0) {
        return 0;
    }
    return CUICfManager_claimFreeSlotByTwoIds(
        &m->mSlotList, str1, str2);
}

// CUICfManager_isUIBusy (us-801361dc): busy/slot-state probe: an open window,
// or any init slot not free (state 7).
extern "C" int CUICfManager_isUIBusy() {
    CUICfManager* inst = CUICfManager::spInstance;
    if (inst == NULL) {
        return 0;
    }
    CUICfSlotList* list = &inst->mSlotList;
    if (CUICfManager_isWindowBusy())
        return 1;
    for (u8 i = 0; i < 8; i++) {
        if (list->mSlots[i].field_0 != 7)
            return 1;
    }
    return 0;
}

extern "C" bool CUICfManager_hasInUseSlot() {
    if (CUICfManager::spInstance == NULL) return false;
    return CUICfManager::spInstance->mSlotList.hasQuestSlot();
}

extern "C" void CUICfManager_setMessageWindowVisible(u8 value) {
    CUICfManager* m = CUICfManager::spInstance;
    if (m == NULL)
        return;
    m->setFieldC8C(value);
}

// CUICfManager_checkMenuOpenGate (us-80136480): busy/slot-state probe. Returns 1 when any
// menu-system busy gate is set (sound/state gates first), 2 when the battle
// list, an enum-list fill, the player pose/state, the global settings bit,
// or any in-use slot (flag == 4) blocks the menus, else 0.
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
        questSlot = spInstance->mSlotList.hasQuestSlot();
    }
    if (questSlot) return 2;
    return 0;
}

// Busy/state probe called by CUICfManager_queueWorldMapMenu with the singleton as its arg
// (retail passes the just-loaded singleton through r3). noinline keeps
// the retail bl (MWCC would fold the trivial body otherwise).
int CUICfManager::isWorldMapBusy() {
    u8 mode = (u8)gCurFldMapRow;
    if (mode == 0x1a || mode == 0x1c) {
        return 1;
    }
    if ((int)unk120 > 0) {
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
