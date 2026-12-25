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
        cf::CfGameManager::setPresentationFlag(1);
    }

    mBgTex = CBgTex(0);

    if (mBgTex.load() != 0) {
        mBgTex.createLayout();
    }

    char* name = BdatTouchStringCell("MNU_item", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 1);
    mTitleAHelp.load();

    mItemBoxGrid = CItemBoxGrid(mItemCategory == 0 ? CItemBoxGrid::ITEM_GRID_SINGLE : CItemBoxGrid::ITEM_GRID_MULTI, 0, mScene, mLoadBdatFiles);

    mItemBoxGrid.ClearListSlots();

    if (mItemCategory == 0) {
        // The order of the item categories.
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
        cf::CfGameManager::setPresentationFlag(0);
    }
}

void CMenuItem::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 pressed;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        pressed = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        pressed = (pad->mPressedButtonFlags >> 10) & 1;
    }
    if (pressed != 0) {
        // Close a pending item-box interaction, then mark the menu done.
        if (mItemBoxGrid.IsSubWinActive() == 0) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != 0) {
                mainMenu->requestClose();
            }
            playUISound(6);
            mState = MENU_ITEM_STATE_CLOSED;
            mRemoveRequest = 1;
        }
    }

    switch (mState) {
    case MENU_ITEM_STATE_INIT:
        // Once the bg texture, title bar and item grid are all ready,
        // start the panel intro animations and play the open cue.
        if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
            mItemBoxGrid.IsItemBoxReady() != 0) {
            mTitleAHelp.beginOpen();
            mItemBoxGrid.InitItemDisplay();
            mState = MENU_ITEM_STATE_OPENING;
            playUISound(0x6d);
        }
        break;
    case MENU_ITEM_STATE_OPENING:
        // Advance to phase 2 once the title bar is idle and the grid ready.
        if (mTitleAHelp.isIdle() != 0 && mItemBoxGrid.IsIdle() != 0) {
            mState = MENU_ITEM_STATE_INPUT;
        }
        break;
    case MENU_ITEM_STATE_INPUT:
        HandleInput();
        break;
    case MENU_ITEM_STATE_CLOSING:
        if (mTitleAHelp.isIdle() != 0 && mItemBoxGrid.IsIdle() != 0) {
            mRemoveRequest = 1;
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
    if (isMenuEnabled() == 0) return;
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

u32 CMenuItem::isCreated() { return sInstance != nullptr; }

// Input while the menu is open.
void CMenuItem::HandleInput() {
    // Help bar follows the grid's current mode.
    u8 mode = mItemBoxGrid.GetPromptState();
    mTitleAHelp.layoutHelpRow(mode);

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool up, down;
    int turboCancel, cancel, pageTurn, decide;
    bool leftTrigger, xHeld, yHeld;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Classic controller bit layout.
        turboCancel = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        pageTurn = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        up = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        down = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0;
        cancel = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        decide = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        leftTrigger = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y) != 0;
        xHeld = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0;
        yHeld = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0;
    } else {
        turboCancel = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        pageTurn = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        up = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        down = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0;
        cancel = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        decide = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        leftTrigger = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_FS_C) != 0;
        xHeld = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0;
        yHeld = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_1) != 0;
    }

    if (up != 0) {
        mItemBoxGrid.HandleConfirmBtn();
    } else if (down != 0) {
        if (mItemBoxGrid.IsItemBoxActive() != 0) {
            mItemBoxGrid.HandleCancelBtn(0);
        } else {
            // Scroll failed: hide the help prompt, refresh the grid and move
            // to state 3.
            mTitleAHelp.beginClose();
            mItemBoxGrid.AdvanceBoxState();
            mState = MENU_ITEM_STATE_CLOSING;
        }
    } else if (turboCancel != 0) {
        mItemBoxGrid.GridMoveCursorLeft();
    } else if (pageTurn != 0) {
        mItemBoxGrid.GridMoveCursorRight();
    } else if (cancel != 0) {
        mItemBoxGrid.GridMoveCursorDown();
    } else if (decide != 0) {
        mItemBoxGrid.GridMoveCursorUp();
    } else if (leftTrigger != 0) {
        mItemBoxGrid.OpenSortMenu();
    } else if (xHeld != 0) {
        mItemBoxGrid.tick();
    } else if (yHeld != 0) {
        mItemBoxGrid.SelectCatRow();
    }
}
