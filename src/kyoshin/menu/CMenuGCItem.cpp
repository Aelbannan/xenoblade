// FULL_MATCH: CMenuGCItem_RenderThunk58, CMenuGCItem_DtorThunk58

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

// Data imports (MWCC does not mangle global-scope data names).
extern u32 gmPauseFlags; // render-gate mode bitfield (.sbss; bit 21 = busy)

// C-linkage callees (retail unmangled names for the func_ helpers).






// DrawInfo helper - retail emits the mangled nw4r form
// (SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo), so it is a normal C++ global.

// Phase-2 helper defined below (phase-2 input dispatch; advances mState to 3).

CMenuGCItem* CMenuGCItem::sInstance;

/*
 * Constructor: the retail single function that lazily allocates the GC-item
 * instance (create below), then builds it: CTTask/IUICf bases, the parent
 * pointer at 0x5C, the BgTex and title/help members, the item-box grid, then
 * the state bytes.
 */
inline CMenuGCItem::CMenuGCItem(CProcess* parent, u32 arg)
    : mParentRef(parent), mBgTex(0), mTitleAHelp(nullptr, 0), mItemBoxGrid(0, 0, 0, 1) {
    mState = MENU_GC_ITEM_STATE_INIT;
    mArg = arg;
}

/* Destructor: members and bases are destroyed by the compiler. */
CMenuGCItem::~CMenuGCItem() {}

/* Build the GC-item screen: reset the bg texture, title/help bar and item
 * grid from temporaries, fill the grid's category list (the full list, or the
 * single category passed at creation) and hook the render callback. */
void CMenuGCItem::Init() {
    mBgTex = CBgTex(0);
    mBgTex.BgTex_Acquire_3C14();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_item", "name", 1), 118);
    mTitleAHelp.CTitleAHelp_load();

    mItemBoxGrid = CItemBoxGrid(4, 0, (u32)mParentRef, 1);
    mItemBoxGrid.ClearListSlots();
    if (mArg == 0) {
        mItemBoxGrid.PushToList(2);
        mItemBoxGrid.PushToList(4);
        mItemBoxGrid.PushToList(5);
        mItemBoxGrid.PushToList(6);
        mItemBoxGrid.PushToList(7);
        mItemBoxGrid.PushToList(8);
        mItemBoxGrid.PushToList(11);
        mItemBoxGrid.PushToList(13);
        mItemBoxGrid.PushToList(12);
        mItemBoxGrid.PushToList(3);
        mItemBoxGrid.PushToList(9);
        mItemBoxGrid.PushToList(10);
    } else {
        mItemBoxGrid.PushToList(mArg);
    }
    mItemBoxGrid.LoadItemBoxFiles();

    reinterpret_cast<CScn*>(mParentRef)->addRenderCB(this, 13, 0);
}

/* Tear the GC-item screen down: wait for the draw callback to finish, remove
 * the render callback from the parent scene, release each embedded widget and
 * clear the singleton instance. */
void CMenuGCItem::Term() {
    CDeviceVI::waitForDrawDone();

    reinterpret_cast<CScn*>(mParentRef)->removeRenderCB(this);

    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mItemBoxGrid.UnloadItemBox();

    sInstance = nullptr;
}

/* Per-frame update of the GC-item screen. Gate on the task/busy flags, then
 * drive the 4-state FSM and refresh the bg / help bar / item grid each frame. */
void CMenuGCItem::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;

    switch (mState) {
    case MENU_GC_ITEM_STATE_INIT:
        // Once the bg texture, title bar and item grid are all ready, start
        // the panel intro animations and play the open cue (sound 0x6d).
        if (mBgTex.BgTex_IsLoaded_3E34() != 0 && mTitleAHelp.isInitialized() != 0 &&
            mItemBoxGrid.IsItemBoxReady() != 0) {
            mTitleAHelp.func_801C412C();
            mItemBoxGrid.InitItemDisplay();
            mState = MENU_GC_ITEM_STATE_OPENING;
            playUISound(0x6d);
        }
        break;
    case MENU_GC_ITEM_STATE_OPENING:
        // Advance to phase 2 once the title bar is idle and the grid is ready.
        if (mTitleAHelp.func_801C4124() != 0 && mItemBoxGrid.GetField61() != 0) {
            mState = MENU_GC_ITEM_STATE_INPUT;
        }
        break;
    case MENU_GC_ITEM_STATE_INPUT:
        this->HandlePhase2();
        break;
    case MENU_GC_ITEM_STATE_CLOSING:
        // Same idle+ready check, but sets the phase flag at 0x54 instead.
        if (mTitleAHelp.func_801C4124() != 0 && mItemBoxGrid.GetField61() != 0) {
            mField54 = 1;
        }
        break;
    }

    mBgTex.BgTex_Tick_3D54();
    mTitleAHelp.updateHelp();
    mItemBoxGrid.UpdateItemBox();
}

/* Render the GC-item screen through a stack DrawInfo: gate on the task/busy
 * flags and the scene-active check, then draw bg, title/help bar and item
 * grid in that order. */
void CMenuGCItem::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mItemBoxGrid.DrawItemBoxGrid(&drawInfo);
}

/*
 * Factory: refuse if an instance already exists, otherwise construct it in the
 * work memory, record it as the singleton, register it under `registParent`
 * and return the stored instance.
 */
CMenuGCItem* CMenuGCItem::create(CProcess* registParent, CProcess* parent, u32 arg) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuGCItem* obj = new (CWorkThreadSystem::getWorkMem()) CMenuGCItem(parent, arg);
    sInstance = obj;
    obj->Regist(registParent, false);
    return sInstance;
}

int CMenuGCItem_IsActive() {
    return CMenuGCItem::sInstance != nullptr;
}

/*
 * Phase-2 input: decode the pad (confirm / cancel / sort / tick bits move with
 * the controller type), run one grid action, then let the help bar follow the
 * grid's prompt state. Confirming the hand-over closes the menu (state 3).
 */
void CMenuGCItem::HandlePhase2() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int confirm, cancel, left, right, down, up, sort, tick;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        confirm = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        left = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        right = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        down = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
        tick = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    } else {
        confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        left = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        right = ((pad->mTurboPressButtonFlags & 0x10000) | (pad->mTurboPressButtonFlags & 0x8)) != 0;
        down = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
        tick = (pad->mPad.mPressedButtonFlags >> 9) & 1;
    }

    if (confirm != 0) {
        mItemBoxGrid.func_801CCAF0();
        if (mItemBoxGrid.GetField549() != 0) {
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
        mItemBoxGrid.TickItemBoxGrid();
    }

    mTitleAHelp.layoutHelpRow(mItemBoxGrid.GetPromptState());
}
