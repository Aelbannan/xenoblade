// Decomp of kyoshin/menu/CMenuShopSell.
// Shop sell menu screen process (IUICf task + IScnRender MI layout).

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuShopSell.hpp"

#include "kyoshin/CTaskGame.hpp"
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

// isIdle returns raw int so callers use cmpwi (CMenuCollepedia pattern).

// HandlePhase2 pad/flag callees (retail unmangled names). IsItemBoxActive is
// declared int so the caller compares with cmpwi directly; GetPromptState is
// declared int so the (u8) cast at the tail emits the retail clrlwi.

// Retail-unmangled callee names (US strips the member manglings for these
// func_ helpers; GetField61 keeps its bare name too). int returns keep the
// caller's `!= 0` as a plain cmpwi (no u8 mask), like retail.

// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).





// SetWideLocAdjust keeps its mangled nw4r form, so it is declared outside
// extern "C" for MWCC to re-mangle it.

// Shop-sell render-gate mode bitfield (.sbss; bit 21 = busy).
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"

/* Constructor: bases and members are built in layout order, then the state
 * byte is cleared. */
CMenuShopSell::CMenuShopSell(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mItemBoxGrid(0, 0, 0, 1) {
    mState = SHOP_SELL_STATE_HANDLE_PHASE0;
}

/* Destructor: members and bases are destroyed by the compiler. */
CMenuShopSell::~CMenuShopSell() {}

/* Set the screen up: rebuild the background, title/help bar and item grid in
 * place from fresh temporaries, fill the grid's category list and hook the
 * render callback into the owning scene. */
void CMenuShopSell::Init() {
    cf::CfGameManager::setPresentationFlag(true);

    mBgTex = CBgTex(0);
    mBgTex.BgTex_Acquire_3C14();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_shop", "name", 3), 7);
    mTitleAHelp.CTitleAHelp_load();

    mItemBoxGrid = CItemBoxGrid(1, 0, 0, 1);
    mItemBoxGrid.ClearListSlots();
    mItemBoxGrid.PushToList(2);
    mItemBoxGrid.PushToList(4);
    mItemBoxGrid.PushToList(5);
    mItemBoxGrid.PushToList(6);
    mItemBoxGrid.PushToList(7);
    mItemBoxGrid.PushToList(8);
    mItemBoxGrid.PushToList(11);
    mItemBoxGrid.PushToList(13);
    mItemBoxGrid.PushToList(3);
    mItemBoxGrid.PushToList(9);
    mItemBoxGrid.PushToList(10);
    mItemBoxGrid.LoadItemBoxFiles();

    mScene->addRenderCB(this, 13, 0);
}

/* Tear the shop-sell screen down: wait for the draw callback to finish,
 * remove the render callback from the owning scene, release each embedded
 * widget and clear the singleton instance flag. */
void CMenuShopSell::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mItemBoxGrid.UnloadItemBox();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

/* Per-frame update of the shop-sell screen. Gate on the task/busy flags, then
 * drive the 4-state FSM and refresh the bg / item grid / title bar each frame. */
void CMenuShopSell::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;

    switch (mState) {
    case SHOP_SELL_STATE_HANDLE_PHASE0:
        HandlePhase0();
        break;
    case SHOP_SELL_STATE_HANDLE_PHASE1:
        HandlePhase1();
        break;
    case SHOP_SELL_STATE_HANDLE_PHASE2:
        HandlePhase2();
        break;
    case SHOP_SELL_STATE_HANDLE_PHASE3:
        HandlePhase3();
        break;
    default:
        break;
    }

    mBgTex.BgTex_Tick_3D54();
    mItemBoxGrid.UpdateItemBox();
    mTitleAHelp.updateHelp();
}

/* Render the shop-sell screen through a stack DrawInfo: gate on the task/busy
 * flags and the scene-active check, then draw bg, item grid and title/help
 * bar in that order. */
void CMenuShopSell::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
    mItemBoxGrid.DrawItemBoxGrid(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

// Singleton storage (.sbss).
CMenuShopSell* CMenuShopSell::sInstance;

/* Shop-sell singleton factory: if no instance exists yet, construct the
 * CMenuShopSell through the work-thread placement new, publish it to the
 * singleton and register it as a CProcess child of `parent`. Returns the
 * singleton (or 0 when one already exists). */
CMenuShopSell* CMenuShopSell::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return 0;
    }

    CMenuShopSell* menu = new (CWorkThreadSystem::getWorkMem()) CMenuShopSell(scene);
    sInstance = menu;
    menu->Regist(parent, 0);
    return sInstance;
}

// (CMenuShopSell::sInstance != 0)
bool CMenuShopSell::isCreated() { return sInstance != nullptr; }

/* Phase 0 -> 1 (open): once the background, title bar and item grid are all
 * ready, run the open sequence (title bar + item grid) and play the open
 * sound, then advance the phase byte at 0x4AC4. */
void CMenuShopSell::HandlePhase0() {
    if (mBgTex.BgTex_IsLoaded_3E34() != 0 && mTitleAHelp.isInitialized() != 0 &&
        mItemBoxGrid.IsItemBoxReady() != 0) {
        mTitleAHelp.func_801C412C();
        mItemBoxGrid.InitItemDisplay();
        mState = SHOP_SELL_STATE_HANDLE_PHASE1;
        playUISound(0x6d);
    }
}

// Phase transition: once the title bar is idle and the item grid is ready,
// advance the state byte at 0x4AC4 to 2 (the CMenuGCItem::Move case-1 check,
// kept as a separate helper here).
void CMenuShopSell::HandlePhase1() {
    // isIdle called via the int-returning extern declaration (CMenuCollepedia
    // pattern) so the caller compares with cmpi (retail), not a byte mask.
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxGrid.GetField61() != 0) {
        mState = SHOP_SELL_STATE_HANDLE_PHASE2;
    }
}

// Phase 2 (interaction): poll the pad and drive the item-box grid. The two
// branches differ only in the button-bit layout (pointer-input controller vs
// plain pad); each handler ends by jumping to the shared focus refresh.
void CMenuShopSell::HandlePhase2() {
    if (CMenuTutorial::isCreated() != 0) return;

    // Read the frame's inputs for the current controller layout, then act on
    // the first one set (confirm, cancel, cursor, sort, detail, category).
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 select;
    u32 cancel;
    u32 left;
    u32 right;
    u32 down;
    u32 up;
    u32 sort;
    u32 detail;
    u32 category;
    if (cf::CfGameManager::isClassicController(-1) != 0) {


        left = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        right = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        down = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 10) & 1;
    } else {


        left = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        right = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        down = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 6) & 1;
    }

    if (select) {
        mItemBoxGrid.func_801CCAF0();
    } else if (cancel) {
        if (mItemBoxGrid.IsItemBoxActive() != 0) {
            mItemBoxGrid.HandleCancelBtn(0);
        } else {
            mTitleAHelp.beginClose();
            mItemBoxGrid.AdvanceBoxState();
            mState = SHOP_SELL_STATE_HANDLE_PHASE3;
        }
    } else if (left) {
        mItemBoxGrid.GridMoveCursorLeft();
    } else if (right) {
        mItemBoxGrid.GridMoveCursorRight();
    } else if (down) {
        mItemBoxGrid.GridMoveCursorDown();
    } else if (up) {
        mItemBoxGrid.GridMoveCursorUp();
    } else if (sort) {
        mItemBoxGrid.OpenSortMenu();
    } else if (detail) {
        mItemBoxGrid.TickItemBoxGrid();
    } else if (category) {
        mItemBoxGrid.SelectCatRow();
    }

    u8 prompt = mItemBoxGrid.GetPromptState();
    mTitleAHelp.layoutHelpRow(prompt);
}

// Phase transition: once the title bar is idle and the item grid is ready,
// set the closing-state flag at 0x54 (the CMenuGCItem::Move case-3 check,
// kept as a separate helper here).
void CMenuShopSell::HandlePhase3() {
    // isIdle called via the int-returning extern declaration (CMenuCollepedia
    // pattern) so the caller compares with cmpi (retail), not a byte mask.
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxGrid.GetField61() != 0) {
        mRemoveRequest = 1;
    }
}
