#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/menu/CMenuItem.hpp"
#include "kyoshin/CMainMenu.hpp"

#include "kyoshin/menu/CMenuGCItem.hpp"
#include "kyoshin/cf/CInfoCf.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/CTaskGame.hpp"
#include <revolution/gx/GXPixel.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CfRes.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/CItem.hpp" // ItemKind

CMenuItem::~CMenuItem() {}

void CMenuItem::Init() {
    if (mItemCategory == 0) {
        cf::CfGameManager::setTimeStop(1);
    }

    mBgTex = CBgTex(0);

    if (mBgTex.load()) {
        mBgTex.createLayout();
    }

    char* name = BdatTouchStringCell("MNU_item", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 1);
    mTitleAHelp.load();

    mItemBoxGrid = CItemBoxGrid(mItemCategory == 0 ? CItemBoxGrid::ITEM_GRID_SINGLE : CItemBoxGrid::ITEM_GRID_MULTI, 0, mScene, mLoadBdatFiles);

    mItemBoxGrid.ClearListSlots();

    if (mItemCategory == 0) {
        // The order of the item categories.
        mItemBoxGrid.PushAllToList();
    } else {
        mItemBoxGrid.PushToList(mItemCategory);
    }
    mItemBoxGrid.LoadItemBoxFiles();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuItem::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mItemBoxGrid.UnloadItemBox();

    sInstance = nullptr;
    if (mItemCategory == 0) {
        cf::CfGameManager::setTimeStop(0);
    }
}

void CMenuItem::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 pressed;
    if (cf::CfGameManager::isClassicController(-1)) {
        pressed = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        pressed = (pad->mPressedButtonFlags >> 10) & 1;
    }
    if (pressed != 0) {
        // Close a pending item-box interaction, then mark the menu done.
        if (!mItemBoxGrid.IsSubWinActive()) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != nullptr) {
                mainMenu->requestClose();
            }
            playUISound(6);
            mState = MENU_ITEM_STATE_CLOSED;
            mRemoveRequest = true;
        }
    }

    switch (mState) {
    case MENU_ITEM_STATE_INIT:
        // Once the bg texture, title bar and item grid are all ready,
        // start the panel intro animations and play the open cue.
        if (mBgTex.isLoaded() && mTitleAHelp.isInitialized() &&
            mItemBoxGrid.IsItemBoxReady()) {
            mTitleAHelp.beginOpen();
            mItemBoxGrid.InitItemDisplay();
            mState = MENU_ITEM_STATE_OPENING;
            playUISound(0x6d);
        }
        break;
    case MENU_ITEM_STATE_OPENING:
        // Advance to phase 2 once the title bar is idle and the grid ready.
        if (mTitleAHelp.isIdle() && mItemBoxGrid.IsIdle()) {
            mState = MENU_ITEM_STATE_INPUT;
        }
        break;
    case MENU_ITEM_STATE_INPUT:
        HandleInput();
        break;
    case MENU_ITEM_STATE_CLOSING:
        if (mTitleAHelp.isIdle() && mItemBoxGrid.IsIdle()) {
            mRemoveRequest = true;
        }
        break;
    }

    mBgTex.update();
    mItemBoxGrid.UpdateItemBox();
    mTitleAHelp.updateHelp();
}

void CMenuItem::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mItemBoxGrid.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuItem* CMenuItem::sInstance;

CMenuItem* CMenuItem::create(CProcess* parent, CScn* scene, u8 category, u32 loadBdatFiles) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuItem(scene, category, loadBdatFiles);

    sInstance = obj;
    obj->Regist(parent, false);

    return sInstance;
}

bool CMenuItem::isCreated() { return sInstance != nullptr; }

// Input while the menu is open.
void CMenuItem::HandleInput() {
    // Help bar follows the grid's current mode.
    u8 mode = mItemBoxGrid.GetPromptState();
    mTitleAHelp.layoutHelpRow(mode);

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool confirm, cancel;
    int up, left, down, right;
    bool sort, detail, tabs;
    if (cf::CfGameManager::isClassicController(-1)) {
        // Classic controller bit layout.
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        sort = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y) != 0;
        detail = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0;
        tabs = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        sort = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_FS_C) != 0;
        detail = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0;
        tabs = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_1) != 0;
    }

    if (confirm) {
        mItemBoxGrid.HandleConfirmBtn();
    } else if (cancel) {
        if (mItemBoxGrid.IsItemBoxActive()) {
            mItemBoxGrid.HandleCancelBtn(0);
        } else {
            // Nothing is open on top of the item box: close the menu.
            mTitleAHelp.beginClose();
            mItemBoxGrid.Close();
            mState = MENU_ITEM_STATE_CLOSING;
        }
    } else if (up != 0) {
        mItemBoxGrid.GridMoveCursorUp();
    } else if (down != 0) {
        mItemBoxGrid.GridMoveCursorDown();
    } else if (left != 0) {
        mItemBoxGrid.GridMoveCursorLeft();
    } else if (right != 0) {
        mItemBoxGrid.GridMoveCursorRight();
    } else if (sort) {
        mItemBoxGrid.OpenSortMenu();
    } else if (detail) {
        mItemBoxGrid.ShowSlotHelp();
    } else if (tabs) {
        mItemBoxGrid.CursorToTabs();
    }
}
