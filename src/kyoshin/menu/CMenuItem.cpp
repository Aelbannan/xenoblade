#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/menu/CMenuItem.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr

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

// ---- Declarations private to this unit (C-style imports). ----

// C-linkage imports (retail-unmangled symbols: US strips the member
// manglings for the func_ helpers, and the CfGameManager statics carry their
// C++ mangling inside the identifier). Declared extern "C" so MWCC emits the
// retail reloc names verbatim (same scheme as CfTFile.hpp / code_800A75FC.hpp).
extern "C" {
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// BgTex_Release_3D9C: CBgTex member (kyoshin/CBgTex.hpp)


// BgTex_Acquire_3C14: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_SetupRegion_3A24: CBgTex member (kyoshin/CBgTex.hpp)
// CTitleAHelp::CTitleAHelp_load() is declared in kyoshin/CTitleAHelp.hpp.
}

// CInfoCf vtable (retail .data:0x805309B0), the UI-state singleton pointer
// (sbss; instance stored by __ct__cf_CInfoCf, cleared by the dtor), and the
// Menu singleton pointer (sbss), cleared by CMenuItem::Term.

// Title/help name-string base used by CMenuItem::Init (retail rodata).

// Render-gate mode bitfield (.sbss; bit 21 = busy), shared with the other
// menu-screen TUs.
extern u32 gmPauseFlags;

// Menu/task-flow imports previously pulled in via CSkipTimer.hpp (that header
// carries a conflicting __ct__7CSysWinFUc declaration, so they are declared here).
// Declared by kyoshin/CMainMenu.hpp.
extern "C" void ArtsInfo_SetReadyFlag();
extern void playUISound(u32);


// Input-handler callees (retail unmangled names).
// BgTex_Tick_3D54: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_Draw_3D7C: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_IsLoaded_3E34: CBgTex member (kyoshin/CBgTex.hpp)


// Global: UI state flag read by InfoCfGetUiFlags.

// Members and bases are destroyed by the compiler.
CMenuItem::~CMenuItem() {}

// CItemBoxGrid modes this menu opens with: the single-player item list, or
// the variant used when mItemCategory is set.
enum {
    ITEM_GRID_SINGLE = 0,
    ITEM_GRID_MULTI = 3,
};

void CMenuItem::Init() {
    // Gate the game-manager handoff until the menu flag is clear (retail
    // reads mItemCategory before any widget setup).
    if (mItemCategory == 0) {
        cf::CfGameManager::setPresentationFlag(1);
    }

    // --- Re-initialise the embedded CBgTex via a temporary ---
    mBgTex = CBgTex(0);

    if (mBgTex.BgTex_Acquire_3C14() != 0) {
        mBgTex.BgTex_SetupRegion_3A24();
    }

    // --- Re-initialise the embedded CTitleAHelp via a temporary ---
    char* name = BdatTouchStringCell("MNU_item", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 1);
    mTitleAHelp.CTitleAHelp_load();

    // --- Re-initialise the embedded CItemBoxGrid via a temporary ---
    mItemBoxGrid = CItemBoxGrid(mItemCategory == 0 ? ITEM_GRID_SINGLE : ITEM_GRID_MULTI, 0, (u32)mScene, mLoadBdatFiles);

    mItemBoxGrid.ClearListSlots();

    if (mItemCategory == 0) {
        // Single-player item list ordering.
        mItemBoxGrid.PushToList(2);
        mItemBoxGrid.PushToList(4);
        mItemBoxGrid.PushToList(5);
        mItemBoxGrid.PushToList(6);
        mItemBoxGrid.PushToList(7);
        mItemBoxGrid.PushToList(8);
        mItemBoxGrid.PushToList(0xb);
        mItemBoxGrid.PushToList(0xd);
        mItemBoxGrid.PushToList(0xc);
        mItemBoxGrid.PushToList(3);
        mItemBoxGrid.PushToList(9);
        mItemBoxGrid.PushToList(0xa);
    } else {
        mItemBoxGrid.PushToList(mItemCategory);
    }
    mItemBoxGrid.LoadItemBoxFiles();

    mScene->addRenderCB(this, 0xd, 0);
}

// Tear down the menu screen: wait for the draw callback to finish, remove the
// render callback from the owning scene, release each embedded widget, clear
// the singleton flag, and hand control back to the game manager when the
// menu-state byte is clear.
void CMenuItem::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mItemBoxGrid.UnloadItemBox();

    sInstance = nullptr;
    if (mItemCategory == 0) {
        cf::CfGameManager::setPresentationFlag(0);
    }
}

void CMenuItem::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;

    // Button input: the confirm trigger comes from a different pad bit in
    // co-op vs single-player mode.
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
            if (CMainMenu_GetInstancePtr() != 0) {
                ArtsInfo_SetReadyFlag();
            }
            playUISound(6);
            mState = MENU_ITEM_STATE_CLOSED;
            mField54 = 1;
        }
    }

    switch (mState) {
    case MENU_ITEM_STATE_INIT:
        // Once the bg texture, title bar and item grid are all ready,
        // start the panel intro animations and play the open cue.
        if (mBgTex.BgTex_IsLoaded_3E34() != 0 && mTitleAHelp.isInitialized() != 0 &&
            mItemBoxGrid.IsItemBoxReady() != 0) {
            mTitleAHelp.func_801C412C();
            mItemBoxGrid.InitItemDisplay();
            mState = MENU_ITEM_STATE_OPENING;
            playUISound(0x6d);
        }
        break;
    case MENU_ITEM_STATE_OPENING:
        // Advance to phase 2 once the title bar is idle and the grid ready.
        if (mTitleAHelp.func_801C4124() != 0 && mItemBoxGrid.GetField61() != 0) {
            mState = MENU_ITEM_STATE_INPUT;
        }
        break;
    case MENU_ITEM_STATE_INPUT:
        HandleInput();
        break;
    case MENU_ITEM_STATE_CLOSING:
        // Same idle+ready check, but sets the phase flag at 0x54 instead.
        if (mTitleAHelp.func_801C4124() != 0 && mItemBoxGrid.GetField61() != 0) {
            mField54 = 1;
        }
        break;
    }

    mBgTex.BgTex_Tick_3D54();
    mItemBoxGrid.UpdateItemBox();
    mTitleAHelp.updateHelp();
}

void CMenuItem::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
    mItemBoxGrid.DrawItemBoxGrid(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

/*
 * Menu item-screen singleton factory. If the singleton already exists, returns NULL. Otherwise
 * constructs the process in work memory, registers it under `parent`, stores
 * the singleton pointer and returns it.
 */
CMenuItem* CMenuItem::sInstance;

CMenuItem* CMenuItem::create(CProcess* parent, CScn* scene, u8 category, u8 loadBdatFiles) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuItem(scene, category, loadBdatFiles);

    sInstance = obj;
    obj->Regist(parent, false);

    return sInstance;
}

unsigned long ItemMenu_IsPresent(void) { return CMenuItem::sInstance != nullptr; }

/* Item-menu main input handler. Syncs the help bar to the grid mode, then
 * decodes the pad: turbo/pressed masks for cancel/page-turn/decide, and
 * pressed-bit positions that depend on the game-manager controller mode
 * (classic vs. others). Dispatches one grid action in priority order. */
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
        turboCancel = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        pageTurn = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        up = (pad->mPad.mPressedButtonFlags & 0x00200000) != 0;
        down = (pad->mPad.mPressedButtonFlags & 0x00400000) != 0;
        cancel = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        decide = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        leftTrigger = (pad->mPad.mPressedButtonFlags & 0x01000000) != 0;
        xHeld = (pad->mPad.mPressedButtonFlags & 0x00000200) != 0;
        yHeld = (pad->mPad.mPressedButtonFlags & 0x00000400) != 0;
    } else {
        turboCancel = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        pageTurn = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        up = (pad->mPad.mPressedButtonFlags & 0x00000010) != 0;
        down = (pad->mPad.mPressedButtonFlags & 0x00000020) != 0;
        cancel = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        decide = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        leftTrigger = (pad->mPad.mPressedButtonFlags & 0x00000800) != 0;
        xHeld = (pad->mPad.mPressedButtonFlags & 0x00000200) != 0;
        yHeld = (pad->mPad.mPressedButtonFlags & 0x00000040) != 0;
    }

    if (up != 0) {
        mItemBoxGrid.func_801CCAF0();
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
        mItemBoxGrid.TickItemBoxGrid();
    } else if (yHeld != 0) {
        mItemBoxGrid.SelectCatRow();
    }
}
