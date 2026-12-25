
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuGCItem.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CBgTexApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CItem.hpp" // ItemKind

CMenuGCItem* CMenuGCItem::sInstance;

inline CMenuGCItem::CMenuGCItem(CScn* scene, u32 category)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mItemBoxGrid(0, 0, nullptr, 1) {
    mState = MENU_GC_ITEM_STATE_INIT;
    mCategory = category;
}

CMenuGCItem::~CMenuGCItem() {}

void CMenuGCItem::Init() {
    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_item", "name", 1), 118);
    mTitleAHelp.load();

    mItemBoxGrid = CItemBoxGrid(CItemBoxGrid::ITEM_GRID_GAME_CLEAR, 0, mScene, 1);
    mItemBoxGrid.ClearListSlots();
    if (mCategory == 0) {
        mItemBoxGrid.PushToList(ITEM_KIND_WEAPON);
        mItemBoxGrid.PushToList(ITEM_KIND_HEAD);
        mItemBoxGrid.PushToList(ITEM_KIND_BODY);
        mItemBoxGrid.PushToList(ITEM_KIND_ARM);
        mItemBoxGrid.PushToList(ITEM_KIND_WAIST);
        mItemBoxGrid.PushToList(ITEM_KIND_LEGG);
        mItemBoxGrid.PushToList(ITEM_KIND_MATERIAL);
        mItemBoxGrid.PushToList(ITEM_KIND_ARTS);
        mItemBoxGrid.PushToList(ITEM_KIND_VALUABLE);
        mItemBoxGrid.PushToList(ITEM_KIND_GEM);
        mItemBoxGrid.PushToList(ITEM_KIND_CRYSTAL);
        mItemBoxGrid.PushToList(ITEM_KIND_COLLECT);
    } else {
        mItemBoxGrid.PushToList(mCategory);
    }
    mItemBoxGrid.LoadItemBoxFiles();

    mScene->addRenderCB(this, 13, 0);
}

void CMenuGCItem::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mItemBoxGrid.UnloadItemBox();

    sInstance = nullptr;
}

/* Per-frame update of the GC-item screen. Gate on the task/busy flags, then
 * drive the 4-state FSM and refresh the bg / help bar / item grid each frame. */
void CMenuGCItem::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    switch (mState) {
    case MENU_GC_ITEM_STATE_INIT:
        // Everything has loaded: open.
        if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
            mItemBoxGrid.IsItemBoxReady() != 0) {
            mTitleAHelp.beginOpen();
            mItemBoxGrid.InitItemDisplay();
            mState = MENU_GC_ITEM_STATE_OPENING;
            playUISound(0x6d);
        }
        break;
    case MENU_GC_ITEM_STATE_OPENING:
        // Advance to phase 2 once the title bar is idle and the grid is ready.
        if (mTitleAHelp.isIdle() != 0 && mItemBoxGrid.IsIdle() != 0) {
            mState = MENU_GC_ITEM_STATE_INPUT;
        }
        break;
    case MENU_GC_ITEM_STATE_INPUT:
        HandlePhase2();
        break;
    case MENU_GC_ITEM_STATE_CLOSING:
        if (mTitleAHelp.isIdle() != 0 && mItemBoxGrid.IsIdle() != 0) {
            mRemoveRequest = 1;
        }
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mItemBoxGrid.UpdateItemBox();
}

void CMenuGCItem::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mItemBoxGrid.draw(&drawInfo);
}

CMenuGCItem* CMenuGCItem::create(CProcess* registParent, CScn* scene, u32 category) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuGCItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGCItem(scene, category);
    sInstance = obj;
    obj->Regist(registParent, false);
    return sInstance;
}

int CMenuGCItem::isCreated() {
    return sInstance != nullptr;
}

// Input while the menu is open. Confirming the hand-over closes it.
void CMenuGCItem::HandlePhase2() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int confirm, cancel, left, right, down, up, sort, tick;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        confirm = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        right = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
        tick = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    } else {
        confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        right = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
        tick = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    }

    if (confirm != 0) {
        mItemBoxGrid.HandleConfirmBtn();
        if (mItemBoxGrid.IsConfirmed() != 0) {
            mTitleAHelp.beginClose();
            mItemBoxGrid.AdvanceBoxState();
            mState = MENU_GC_ITEM_STATE_CLOSING;
        }
    } else if (cancel != 0) {
        mItemBoxGrid.HandleCancelBtn(0);
    } else if (left != 0) {
        mItemBoxGrid.GridMoveCursorLeft();
    } else if (right != 0) {
        mItemBoxGrid.GridMoveCursorRight();
    } else if (down != 0) {
        mItemBoxGrid.GridMoveCursorDown();
    } else if (up != 0) {
        mItemBoxGrid.GridMoveCursorUp();
    } else if (sort != 0) {
        mItemBoxGrid.OpenSortMenu();
    } else if (tick != 0) {
        mItemBoxGrid.tick();
    }

    mTitleAHelp.layoutHelpRow(mItemBoxGrid.GetPromptState());
}
