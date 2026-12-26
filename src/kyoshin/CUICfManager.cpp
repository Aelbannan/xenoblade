#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "monolib/device/CDeviceFontInfoExt.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include <types.h>
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/MenuUtil.hpp"

#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDevice.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"

int sQuestBdatRowOffset;
CUICfManager* CUICfManager::spInstance;

const char* sUICfArcPath = "menu/jp/common.arc";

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

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "kyoshin/cf/CfObjectManager.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CSystemWindow.hpp"
#include "kyoshin/CQuestWindow.hpp"

// A notice, tutorial, item, quest or system window is open.
static inline bool isWindowOpen() {
    if (CMenuPTChangeNotice::isCreated())
        return true;
    if (CMenuTutorial::isCreated())
        return true;
    if (CMenuGetItemMulti::isActive())
        return true;
    if (hasQuestWindow())
        return true;
    return CSystemWindow::getInstance() != nullptr;
}

inline bool CUICfRequestList::isBusy() {
    if (isWindowOpen())
        return true;
    for (u8 i = 0; i < 8; i++) {
        if (mRequests[i].mKind != CUICfRequest::KIND_NONE)
            return true;
    }
    return false;
}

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
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!gmTestGameFlags(GAME_FLAG_TALK_EVENT) && gmTestGameFlags(GAME_MASK_BUSY | GAME_FLAG_EVENT)) {
        return;
    }
    f32 alpha = gmScene->getFadeColor()->a;
    f32 fade = 1.0f - alpha;
    if (fade < 1.0f) {
        return;
    }
    if ((gmGameFlags & GAME_FLAG_GAME_OVER) != 0) {
        return;
    }
    if (cf::CfGameManager::isSceneStopped()) {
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
        if (CUICfManager::spInstance != nullptr) {
            CMenuTutorial* menu = CMenuTutorial::create(CUICfManager::spInstance->mMenuParent, CUICfManager::spInstance->mScene, idx);
            if (menu != nullptr) {
                CUICfManager::spInstance->addMenu(menu);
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
        CUIWindowManager::createSystemWindow(slot->mText.mString, nullptr, 1);
        break;
    case CUICfRequest::KIND_MESSAGE_2:
        CUIWindowManager::createSystemWindow(slot->mText.mString, slot->mText2.mString, nullptr, 1);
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
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                slot->mKind = CUICfRequest::KIND_PT_CHANGE_NOTICE;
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
int CUICfRequestList::addItemIds(u16 itemId1, u16 itemId2, u16 itemId3, u16 itemId4, u16 itemId5) {
    if (isBusy()) {
        int changed = 0;
        for (u8 j = 0; j < 8; j++) {
            CUICfRequest* slot = &mRequests[j];
            if (slot->mKind == CUICfRequest::KIND_NONE) {
                slot->mKind = CUICfRequest::KIND_ITEM_IDS;
                changed = 1;
                slot->mItemIds[0] = itemId1;
                slot->mItemIds[1] = itemId2;
                slot->mItemIds[2] = itemId3;
                slot->mItemIds[3] = itemId4;
                slot->mItemIds[4] = itemId5;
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
                didSwap = true;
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
                didSwap = true;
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
    : mArcResourceAccessor(nullptr), mFileHandle(nullptr), mAllocHandle(mHandle), mScene(pScene),
      mMapSelectWait(0), mMenuParent(nullptr), mRemoveAll(0), mCloseAll(0) {
    mRequestList.mKeepOrder = 0;
    mFlags = 0;
    mMenuList.reserve(pScene->getAllocHandle(), 12);
    mMoveFunc = &CUICfManager::MoveWaitFile;
}

CUICfManager::~CUICfManager() {}

void CUICfManager::Init() {
    mFileHandle = CDeviceFile::readFile(mAllocHandle, sUICfArcPath, this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFileHandle, 3);

    CTest* test = new (CWorkThreadSystem::getWorkMem()) CTest;
    mMenuParent = test;
    test->Regist(spInstance, false);

    mRequestList.Reset();
}

void CUICfManager::Term() {
    closeFileHandle(&mFileHandle);

    mtl::MemManager::deallocate(mBattleFont01.Destroy());
    mtl::MemManager::deallocate(mBattleFont02.Destroy());
    mtl::MemManager::deallocate(mBattleFont03.Destroy());

    releaseArcResourceAccessor(mArcResourceAccessor);
    mArcResourceAccessor = nullptr;
    mAllocHandle = -1;

    cf::IFlagEvent* flagEvent = this;
    fetchGameFlagData();
    removeFlagEvent(flagEvent);

    mMenuParent->SetRemove();
    spInstance = nullptr;
}

CMenuKeyAssign* CUICfManager::createKeyAssignMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return nullptr;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_KEY_ASSIGN;
        return nullptr;
    }
    spInstance->mFlags &= ~FLAG_KEY_ASSIGN;
    CMenuKeyAssign* menu = CMenuKeyAssign::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

CMenuSymbolMark* CUICfManager::createSymbolMarkMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return nullptr;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_SYMBOL_MARK;
        return nullptr;
    }
    spInstance->mFlags &= ~FLAG_SYMBOL_MARK;
    CMenuSymbolMark* menu = CMenuSymbolMark::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

CMenuBattleMode* CUICfManager::createBattleModeMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return nullptr;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_BATTLE_MODE;
        return nullptr;
    }
    spInstance->mFlags &= ~FLAG_BATTLE_MODE;
    CMenuBattleMode* menu = CMenuBattleMode::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

CMenuLvUp* CUICfManager::createLvUpMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return nullptr;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_LV_UP;
        return nullptr;
    }
    spInstance->mFlags &= ~FLAG_LV_UP;
    CMenuLvUp* menu = CMenuLvUp::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

void CUICfManager::Move() {
    u16 flags = getFlags();
    if ((flags & FLAG_MINI_MAP) != 0) {
        mFlags &= ~FLAG_MINI_MAP;
        createMiniMap();
    } else if ((flags & FLAG_MAIN_MENU) != 0) {
        mFlags &= ~FLAG_MAIN_MENU;
        createMainMenu();
    } else if ((flags & FLAG_HUD) != 0) {
        mFlags &= ~FLAG_HUD;
        requestHud();
    } else if ((flags & FLAG_KEY_ASSIGN) != 0) {
        mFlags &= ~FLAG_KEY_ASSIGN;
        createKeyAssignMenu();
    } else if ((flags & FLAG_ENEMY_STATE) != 0) {
        mFlags &= ~FLAG_ENEMY_STATE;
        createEnemyStateMenu();
    } else if ((flags & FLAG_SYMBOL_MARK) != 0) {
        mFlags &= ~FLAG_SYMBOL_MARK;
        createSymbolMarkMenu();
    } else if ((flags & FLAG_BATTLE_MODE) != 0) {
        mFlags &= ~FLAG_BATTLE_MODE;
        createBattleModeMenu();
    } else if ((flags & FLAG_LV_UP) != 0) {
        mFlags &= ~FLAG_LV_UP;
        createLvUpMenu();
    }
    if (!gmTestGameFlags(GAME_MASK_REALTIME_EVENT) && !gmTestGameFlags(GAME_FLAG_EVENT_STARTED) &&
        cf::CfGameManager::getPlayer(0) != nullptr) {
        // Give every enemy in view a state bar.
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER | cf::CfObjEnumList::ENUM_PC |
                cf::CfObjEnumList::ENUM_ENE, 0);
        holder.get()->filterInRange(cf::CfGameManager::getPlayer(0)->getPosVector(), 0, 100.0f);

        CScnItemCamera* camera = mScene->findCamera(-1);
        ml::CVec3 camPos = camera->mTransform.mPrevPos;
        ml::CVec3 camTarget = camera->mTarget;
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObject* obj = holder.get()->getEntryAt(i)->object;
            if (obj == nullptr || !obj->isVisible() || !isLiveObject(obj)) continue;
            ml::CVec3 pos = *holder.get()->getEntryAt(i)->object->getPosVector();
            if (CheckViewAngle60(camPos, camTarget, pos)) {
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
        if ((*it)->mRemoveRequest || mRemoveAll != 0) {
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

void CUICfManager::MoveWaitFile() {
    if (mFileHandle == nullptr) {
        mMoveFunc = &CUICfManager::MoveIdle;
    }
}

void CUICfManager::MoveIdle() {}

// The layout archive has arrived: attaches it and builds the three fonts.
bool CUICfManager::OnFileEvent(CEventFile* evt) {
    if (mFileHandle == evt->mFileHandle) {
        u8* fileData = mFileHandle->getData();
        mArcResourceAccessor = CLibLayout::createArcResourceAccessor();
        mArcResourceAccessor->Attach(fileData, "arc");
        u32 size1;
        u8* fontData1 = static_cast<u8*>(mArcResourceAccessor->GetResource('fnta', "battle_font01.brfna", nullptr));
        size1 = nw4r::ut::PackedFont::GetRequireBufferSize(fontData1, sNoGlyphGroups, 1.0f);
        mBattleFont01.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size1, 0x20), size1, fontData1, sNoGlyphGroups);
        u8* fontData2 = static_cast<u8*>(mArcResourceAccessor->GetResource('fnta', "battle_font02.brfna", nullptr));
        u32 size2 = nw4r::ut::PackedFont::GetRequireBufferSize(fontData2, sNoGlyphGroups, 1.0f);
        mBattleFont02.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size2, 0x20), size2, fontData2, sNoGlyphGroups);
        u8* fontData3 = static_cast<u8*>(mArcResourceAccessor->GetResource('fnta', "battle_font03.brfna", nullptr));
        u32 size3 = nw4r::ut::PackedFont::GetRequireBufferSize(fontData3, sNoGlyphGroups, 1.0f);
        mBattleFont03.Construct(
            mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), size3, 0x20), size3, fontData3, sNoGlyphGroups);

        mFileHandle = nullptr;
        cf::IFlagEvent* ev = this;
        fetchGameFlagData();
        addFlagEvent(ev);
        return true;
    }
    return false;
}

// Story, quest and award flags changed: open the matching notice and bump the
// play-award counters.
void CUICfManager::FlagEvent1(int id, int value, int oldValue) {
    if (value == oldValue) return;

    switch (id) {
    // Quest state.
    case FLAG_QUEST + 1 ... FLAG_QUEST + 999: {
        int row = id - FLAG_QUEST;
        sQuestBdatRowOffset = row;
        if (value < 0xfe || value > 0xff) return;
        BdatHeader* table = gQuestBdatTables[getQuestMapId(row)];
        if (BdatGetU8Direct(table, "qst_genre", sQuestBdatRowOffset) == QUEST_GENRE_HIDDEN) return;
        CUIWindowManager::createQuestWin(sQuestBdatRowOffset, 1, 0);

        u16 countedQuests[] = {
            0x00c, 0x00d, 0x00f, 0x010, 0x01a, 0x01f, 0x020, 0x026, 0x029,
            0x02c, 0x030, 0x0b3, 0x0b7, 0x0bb, 0x0bc, 0x0bd, 0x0c3, 0x0c4,
            0x0cd, 0x0db, 0x16c, 0x16d, 0x171, 0x19e, 0x224, 0x225, 0,
        };
        for (u8 i = 0; countedQuests[i] != 0; i++) {
            if (countedQuests[i] == sQuestBdatRowOffset) {
                countPlayAward(AWARD_COUNTED_QUESTS);
                break;
            }
        }
        break;
    }
    // Play award earned.
    case FLAG_AWARD ... FLAG_AWARD + 199: {
        if (value == 0) return;
        if (oldValue != 0) return;
        u8 no = id - FLAG_AWARD;
        u8 award = no != 0 ? no : 200;
        setLastPlayAward(award);
        if (spInstance != nullptr) {
            CMenuGetItem* menu =
                CMenuGetItem::createRow(spInstance->mMenuParent, spInstance->mScene, award, 1);
            if (menu != nullptr) {
                spInstance->addMenu(menu);
            }
        }
        u16 exp = BdatGetU16ByTableKey("JNL_playaward", "exp", award);
        if (exp != 0) {
            for (int i = 1; i <= 8; i++) {
                cf::CtrlObjectParamWork::getCharEntry(i)->gainExpApSp(exp, 0, 0);
            }
        }
        break;
    }
    case FLAG_COL6_POINTS ... FLAG_COL6_BATTLE:
        switch (id - FLAG_COL6_POINTS) {
        case FLAG_COL6_POINTS - FLAG_COL6_POINTS:
            if (value == 100) {
                countPlayAward(AWARD_COL6_POINTS_100);
            } else if (value >= 50) {
                countPlayAward(AWARD_COL6_POINTS_50);
            } else if (value >= 1) {
                countPlayAward(AWARD_COL6_POINTS_1);
            }
            break;
        case FLAG_COL6_PEOPLE - FLAG_COL6_POINTS:
            if (value == 150) {
                countPlayAward(AWARD_COL6_PEOPLE_150);
            } else if (value >= 100) {
                countPlayAward(AWARD_COL6_PEOPLE_100);
            } else if (value >= 50) {
                countPlayAward(AWARD_COL6_PEOPLE_50);
            }
            break;
        }
        break;
    case FLAG_POPULAR + 1 ... FLAG_POPULAR + 6:
        if (value >= 4000) {
            // AWARD_TOWN_1 for FLAG_POPULAR + 1, and so on. The sixth has none of its own: it gets AWARD_TOWN_8000.
            countPlayAward((u8)(id + 0x81));
            if (value >= 8000) {
                countPlayAward(AWARD_TOWN_8000);
                countPlayAward(AWARD_TOWNS_8000);
            }
        }
        break;
    case FLAG_RELATE + 1 ... FLAG_RELATE + 399:
        if (oldValue == 0 && value > 0) {
            countPlayAward(AWARD_RELATIONS_10);
            countPlayAward(AWARD_RELATIONS_50);
            countPlayAward(AWARD_RELATIONS_100);
            countPlayAward(AWARD_RELATIONS_200);
        }
        if (value >= 5) {
            countPlayAward(AWARD_RELATION_5);
        }
        break;
    }
}

// MEM2 is used when the caller gives no heap (-1).
CUICfManager* CUICfManager::create(CProcess* pParent, CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle) {
    if (mHandle == mtl::INVALID_HANDLE) {
        mHandle = mtl::MemManager::getHandleMEM2();
    }
    CUICfManager* mgr = new (CWorkThreadSystem::getWorkMem()) CUICfManager(pScene, mHandle);
    spInstance = mgr;
    mgr->Regist(pParent, false);
    return spInstance;
}

// Main menu. A sound tells the player when it may not open now.
CMainMenu* CUICfManager::createMainMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_MAIN_MENU;
        return nullptr;
    }
    spInstance->mFlags &= ~FLAG_MAIN_MENU;
    int answer = spInstance->checkMenuAllowed();
    if (answer != MENU_ALLOWED) {
        if ((gmGameFlags & GAME_FLAG_TIME_STOP) == 0) {
            if (getGameFlag(FLAG_SCENARIO) > 4 && answer == MENU_REFUSED_WITH_SOUND) {
                playUISound(5);
            }
        }
        return nullptr;
    }
    CMainMenu* menu = CMainMenu::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Mini map. Map rows 0, 1 and 0x1D have none.
CMenuMiniMap2* CUICfManager::createMiniMap() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return nullptr;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_MINI_MAP;
        return nullptr;
    }
    spInstance->mFlags &= ~FLAG_MINI_MAP;
    // No minimap menu on map rows 0, 1 and 0x1D.
    u8 row = gCurFldMapRow;
    if (row <= 1 || row == 0x1d) {
        return nullptr;
    }
    CMenuMiniMap2* menu = CMenuMiniMap2::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Quest log, opened at the given quest (0 for none).
CMenuQuestLog* CUICfManager::createQuestLogMenu(u32 questId) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuQuestLog* menu = CMenuQuestLog::create(spInstance->mMenuParent, spInstance->mScene, (u16)questId);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Asks for the menus of the field; Move opens them one after another.
int CUICfManager::requestHud() {
    if (spInstance == nullptr) {
        return 0;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_HUD;
        return 0;
    }
    spInstance->mFlags &= ~FLAG_HUD;
    spInstance->mFlags |= FLAG_KEY_ASSIGN;
    spInstance->mFlags |= FLAG_ENEMY_STATE;
    spInstance->mFlags |= FLAG_SYMBOL_MARK;
    spInstance->mFlags |= FLAG_BATTLE_MODE;
    spInstance->mFlags |= FLAG_LV_UP;
    return 0;
}

// State bars of the enemies.
CMenuEnemyState* CUICfManager::createEnemyStateMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return nullptr;
    }
    if (spInstance->mArcResourceAccessor == nullptr) {
        spInstance->mFlags |= FLAG_ENEMY_STATE;
        return nullptr;
    }
    spInstance->mFlags &= ~FLAG_ENEMY_STATE;
    CMenuEnemyState* menu = CMenuEnemyState::create(spInstance->mMenuParent, spInstance->mScene, 0);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

CMenuSkipTimer* CUICfManager::createSkipTimerMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuSkipTimer* menu = CMenuSkipTimer::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Item menu.
CMenuItem* CUICfManager::createItemMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuItem* menu = CMenuItem::create(spInstance->mMenuParent, spInstance->mScene, 0, 1);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Item menu with one category, for a caller with its own scene (or null).
CMenuItem* CUICfManager::createItemMenu(u32 category, CScn* scene, u32 loadBdatFiles) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuItem* menu = CMenuItem::create(spInstance->mMenuParent, scene != nullptr ? scene : spInstance->mScene, category, loadBdatFiles);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Zeal menu.
CMenuZeal* CUICfManager::createZealMenu(u32 kind, f32 speed) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuZeal* menu = CMenuZeal::create(spInstance->mMenuParent, spInstance->mScene, kind, speed);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Buying side of the shop.
CMenuShopBuy* CUICfManager::createShopBuyMenu(u32 pageId) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuShopBuy* menu = CMenuShopBuy::create(spInstance->mMenuParent, spInstance->mScene, pageId);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Selling side of the shop.
CMenuShopSell* CUICfManager::createShopSellMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuShopSell* menu = CMenuShopSell::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Party state menu.
CMenuPTState* CUICfManager::createPTStateMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuPTState* menu = CMenuPTState::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Crystal making menu.
CMenuMakeCrystal* CUICfManager::createMakeCrystalMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuMakeCrystal* menu = CMenuMakeCrystal::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Arts menu.
CMenuArtsSet* CUICfManager::createArtsSetMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuArtsSet* menu = CMenuArtsSet::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Map menu.
CMenuMapSelect* CUICfManager::createMapSelectMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuMapSelect* menu = CMenuMapSelect::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Map menu opened with its own button; it may not open while isMapMenuRefused says so.
CMenuMapSelectSC* CUICfManager::createMapSelectSCMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if (spInstance->isMapMenuRefused()) {
        return nullptr;
    }
    CMenuMapSelectSC* menu = CMenuMapSelectSC::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Pause menu.
CMenuPause* CUICfManager::createPauseMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0) {
        return nullptr;
    }
    CMenuPause* menu = CMenuPause::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Collectopaedia.
CMenuCollepedia* CUICfManager::createCollepediaMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuCollepedia* menu = CMenuCollepedia::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Affinity chart.
CMenuKizunagram* CUICfManager::createKizunagramMenu(u32 showAll) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuKizunagram* menu = CMenuKizunagram::create(spInstance->mMenuParent, spInstance->mScene, showAll);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Skill tree menu.
CMenuPassiveSkill* CUICfManager::createPassiveSkillMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuPassiveSkill* menu = CMenuPassiveSkill::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Achievements.
CMenuPlayAward* CUICfManager::createPlayAwardMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuPlayAward* menu = CMenuPlayAward::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// List of heart-to-hearts.
CMenuKizunaTalkList* CUICfManager::createKizunaTalkListMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuKizunaTalkList* menu = CMenuKizunaTalkList::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Save menu.
CMenuSave* CUICfManager::createSaveMenu(bool cantCancel, bool setsPresentation) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuSave* menu = CMenuSave::create(spInstance->mMenuParent, spInstance->mScene, false, cantCancel, setsPresentation);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// The menu that loads a saved game, on the title screen.
CMenuSave* CUICfManager::createTitleLoadMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuSave* menu = CMenuSave::create(spInstance->mMenuParent, spInstance->mScene, true, false, true);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Tutorial page. Unless keepSlot is set it waits for other windows to close.
CMenuTutorial* CUICfManager::createTutorialMenu(u32 id, CScn* scene, u32 keepSlot) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    if (keepSlot == 0) {
        if (requestTutorial(id) != 0) {
            return nullptr;
        }
    }
    CMenuTutorial* menu = CMenuTutorial::create(spInstance->mMenuParent, scene != nullptr ? scene : spInstance->mScene, (u8)id);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Option menu.
CMenuOption* CUICfManager::createOptionMenu(u32 kind) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuOption* menu = CMenuOption::create(spInstance->mMenuParent, spInstance->mScene, kind);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// List of tutorials, opened at the given page (0 for none).
CMenuTutorialList* CUICfManager::createTutorialListMenu(u32 page) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuTutorialList* menu = CMenuTutorialList::create(spInstance->mMenuParent, spInstance->mScene, page);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Game clear screen.
CMenuGameClear* CUICfManager::createGameClearMenu() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuGameClear* menu = CMenuGameClear::create(spInstance->mMenuParent, spInstance->mScene);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Item hand-over of the game clear screen, for one category.
CMenuGCItem* CUICfManager::createGCItemMenu(u32 category) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuGCItem* menu = CMenuGCItem::create(spInstance->mMenuParent, spInstance->mScene, (u8)category);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Notice for one item.
CMenuGetItem* CUICfManager::createGetItemMenu(u32 itemId) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuGetItem* menu = CMenuGetItem::createItem(spInstance->mMenuParent, spInstance->mScene, (u16)itemId);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// The same notice with a given text.
CMenuGetItem* CUICfManager::createGetItemTextMenu(const char* text) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuGetItem* menu = CMenuGetItem::createText(spInstance->mMenuParent, spInstance->mScene, text);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Shows a message of the battle, row 0x53 + rowId of MNU_battle.
CMenuGetItem* CUICfManager::createBattleMessageMenu(u32 rowId) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuGetItem* menu = CMenuGetItem::createRow(spInstance->mMenuParent, spInstance->mScene, (u8)rowId, 0);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

// Fade. The factory takes wait and fadeIn in the other order.
CMenuFade* CUICfManager::createFadeMenu(s32 kind, s32 color, f32 wait, f32 fadeIn, f32 fadeOut) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CMenuFade* menu = CMenuFade::create(spInstance->mMenuParent, spInstance->mScene, kind, color, fadeIn, wait, fadeOut);
    if (menu == nullptr) {
        return nullptr;
    }
    spInstance->addMenu(menu);
    return menu;
}

void CUICfManager::startMapSelectWait() {
    if (spInstance != nullptr) {
        spInstance->mMapSelectWait = 30;
    }
}

void CUICfManager::closeAll(int ask) {
    CUICfManager* base = CUICfManager::spInstance;
    if (base == nullptr) {
        return;
    }
    if (ask != 0) {
        base->mCloseAll = 1;
    } else {
        base->mRemoveAll = 1;
    }
    CUICfManager* reload = CUICfManager::spInstance;
    reload->mFlags = 0;
}

nw4r::ut::PackedFont* CUICfManager::getBattleFont01() {
    CUICfManager* m = spInstance;
    return m == nullptr ? nullptr : &m->mBattleFont01;
}

nw4r::ut::PackedFont* CUICfManager::getBattleFont02() {
    CUICfManager* m = spInstance;
    return m == nullptr ? nullptr : &m->mBattleFont02;
}

nw4r::ut::PackedFont* CUICfManager::getBattleFont03() {
    CUICfManager* m = spInstance;
    return m == nullptr ? nullptr : &m->mBattleFont03;
}

nw4r::lyt::ArcResourceAccessor* CUICfManager::getArcResourceAccessor() {
    CUICfManager* m = spInstance;
    return m == nullptr ? nullptr : m->mArcResourceAccessor;
}

int CUICfManager::requestPTChangeNotice() {
    CUICfManager* m = spInstance;
    if (m == nullptr) {
        return 0;
    }
    return m->mRequestList.addPTChangeNotice();
}

int CUICfManager::requestTutorial(u8 id) {
    CUICfManager* m = spInstance;
    if (m == nullptr) {
        return 0;
    }
    return m->mRequestList.addTutorial(id);
}

int CUICfManager::requestItems(CItemFour* src) {
    CUICfManager* m = spInstance;
    if (m == nullptr) {
        return 0;
    }
    return m->mRequestList.addItems(src);
}

int CUICfManager::requestItemIds(u16 itemId1, u16 itemId2, u16 itemId3, u16 itemId4, u16 itemId5) {
    CUICfManager* m = spInstance;
    if (m == nullptr) {
        return 0;
    }
    return m->mRequestList.addItemIds(itemId1, itemId2, itemId3, itemId4, itemId5);
}

int CUICfManager::requestQuest(u16 id, u32 state) {
    CUICfManager* m = spInstance;
    if (m == nullptr) {
        return 0;
    }
    return m->mRequestList.addQuest(id, state);
}

int CUICfManager::requestMessage(const char* str) {
    CUICfManager* m = spInstance;
    if (m == nullptr) {
        return 0;
    }
    return m->mRequestList.addMessage(str);
}

int CUICfManager::requestMessage(const char* str1, const char* str2) {
    CUICfManager* m = spInstance;
    if (m == nullptr) {
        return 0;
    }
    return m->mRequestList.addMessage(str1, str2);
}

// A window is open or waiting (script command isPrioReq).
bool CUICfManager::isPrioReq() {
    CUICfManager* inst = spInstance;
    if (inst == nullptr) {
        return false;
    }
    CUICfRequestList* list = &inst->mRequestList;
    if (isWindowOpen())
        return true;
    for (u8 i = 0; i < 8; i++) {
        if (list->mRequests[i].mKind != CUICfRequest::KIND_NONE)
            return true;
    }
    return false;
}

bool CUICfManager::hasQuestRequest() {
    if (spInstance == nullptr) return false;
    return spInstance->mRequestList.hasQuest();
}

void CUICfManager::setKeepRequestOrder(u8 value) {
    CUICfManager* m = spInstance;
    if (m == nullptr)
        return;
    m->mRequestList.mKeepOrder = value;
}

// Whether a menu may open now.
int CUICfManager::checkMenuAllowed() {
    if (cf::CfGameManager::isFadeOutDone()) return MENU_REFUSED;
    if (getGameFlag(FLAG_GAME_CLEAR) != 0 && getGameFlag(FLAG_SCENARIO) <= 4) return MENU_REFUSED;
    if (cf::CBattleManager::getInstance()->mActors.size() != 0) return MENU_REFUSED_WITH_SOUND;
    {
        // Somebody of the party has to be alive and out of battle.
        CfEnumListHolder holder(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
        holder.get()->filterActorStatus(cf::ACTOR_STATE_IDLE, cf::ACTOR_STATE_JUMP, 0);
        if (holder.get()->mObjList.mCount == 0) return MENU_REFUSED_WITH_SOUND;
    }

    if (gmTestGameFlags(GAME_MASK_BUSY | GAME_FLAG_EVENT)) return MENU_REFUSED;
    if (gmTestGameFlags(GAME_FLAG_MAP_JUMP) || cf::CfGameManager::isEventActive()) return MENU_REFUSED;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        if (actor->getHp() == 0.0f) return MENU_REFUSED_WITH_SOUND;
        cf::CActParamAnimGame* anim = actor->mTarget[0];
        if (anim != nullptr) {
            if ((anim->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) != 0 ||
                (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) != 0) return MENU_REFUSED_WITH_SOUND;
            if ((anim->mMoveFlags & cf::CActParamAnimGame::MOVE_ON_GROUND) == 0 &&
                (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) return MENU_REFUSED_WITH_SOUND;
        }
    }
    if ((gmGameFlags & GAME_FLAG_GAME_OVER) != 0) return MENU_REFUSED;
    bool locked = !getGameFlag(FLAG_TUTORIAL_MENU);
    if (locked) return MENU_REFUSED;
    if (CMenuTutorial::isCreated()) return MENU_REFUSED;
    if (CMenuQuestLog::isCreated()) return MENU_REFUSED;
    if (CMenuArtsSelect::isCreated()) return MENU_REFUSED;
    if (hasQuestWindow()) return MENU_REFUSED;
    if ((getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_MENU) != 0) return MENU_REFUSED_WITH_SOUND;
    if (hasQuestRequest()) return MENU_REFUSED_WITH_SOUND;
    return MENU_ALLOWED;
}

// Whether the map menu with its own button (skip travel) has to stay closed. Plays the sound of the refusal.
bool CUICfManager::isMapMenuRefused() {
    u8 row = gCurFldMapRow;
    if (row == 0x1a || row == 0x1c) {
        return true;
    }
    if ((int)mMapSelectWait > 0) {
        return true;
    }
    int answer = checkMenuAllowed();
    if (answer != MENU_ALLOWED) {
        if (answer == MENU_REFUSED_WITH_SOUND) {
            playUISound(5);
        }
        return true;
    }
    if (CMainMenu::isOpen()) {
        return true;
    }
    if (CSystemWindow::getInstance() != nullptr) {
        return true;
    }
    if (CMenuGetItemMulti::isActive()) {
        return true;
    }
    if (CMenuPTChangeNotice::isCreated()) {
        return true;
    }
    if (CMenuTutorial::isCreated()) {
        return true;
    }
    if (CSysWinBuff::getInstance() != nullptr) {
        return true;
    }
    CGimmickGlobal* g = getGimmickGlobal();
    if ((g->mFlags & CGimmickGlobal::FLAG_NO_MAP_JUMP) != 0) {
        playUISound(5);
        return true;
    }
    f32 alpha = gmScene->getFadeColor()->a;
    f32 fade = 1.0f - alpha;
    return fade < 1.0f;
}
