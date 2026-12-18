// Auto-scaffolded catalog TU for kyoshin/menu/CMenuItemExchange
// High-level C/C++ reconstruction from retail PPC.

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuItemExchange.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate

#include <revolution/GX.h>

#include "kyoshin/CBgTex.hpp"
#include <monolib/util/FixStr.hpp>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CBgTexApi.hpp"

// name-guess: ItemEx_Create/HasInstance treat this as the screen singleton at 0x80664428.
CMenuItemExchange* sItemExInstance = NULL;
// name-guess: item-box line tab mode latch at 0x8066442C, read by ItemEx_GetFlagByte.
u8 sItemExTabMode = 0;

/**
 * Class constructor. The base initialisers run IUIWindow's inline constructor
 * (temp CTTask<IUIWindow> vtable, null Move/Draw ptmf hooks, window fields) and
 * the IScnRender interface; MWCC then installs the composite vtable pair and
 * the four embedded widgets are constructed in the body.
 */
CMenuItemExchange::CMenuItemExchange(CScn* scene, u32 arg)
    : mScene(scene), mPageId(arg), mBgTex(0), mTitleAHelp(NULL, 0), mItemBoxLine(0, 0),
      mItemBoxGrid(0, 0, 0, 1) {
    mFloat511C = 0.0f;
    mFloat5120 = 0.0f;
    mPhase = ITEM_EXCHANGE_PHASE_LOAD;
    sItemExTabMode = 0;
}

// Destructor: members are destroyed in reverse order (grid, line, title,
// bg), then the IUIWindow base dtor runs with flags 0; stmw/lmw frame via
// optimize_for_size.
#pragma push
#pragma optimize_for_size on
CMenuItemExchange::~CMenuItemExchange() {}
#pragma pop

// ---------------------------------------------------------------------------
// CMenuItemExchange::Init (us-801bf844)
// Re-initialise each embedded widget by assignment from a temporary (the
// compiler-generated operator= copies are emitted out of line right after
// Init), then register the OC render callback on the owning scene.
// ---------------------------------------------------------------------------
void CMenuItemExchange::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);
    mBgTex.BgTex_Acquire_3C14();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell(lbl_eu_80505324, lbl_eu_80505324 + 9, 0x1a), 0);
    mTitleAHelp.CTitleAHelp_load();

    // Item-box line: register the tab entries (retail call order
    // 2,4,5,6,7,8,0xb,3,0xa) and finish the line setup.
    mItemBoxLine = CItemBoxLine((u16)mPageId, 2);
    mItemBoxLine.ResetTabBytes();
    mItemBoxLine.PushTabByte(2);
    mItemBoxLine.PushTabByte(4);
    mItemBoxLine.PushTabByte(5);
    mItemBoxLine.PushTabByte(6);
    mItemBoxLine.PushTabByte(7);
    mItemBoxLine.PushTabByte(8);
    mItemBoxLine.PushTabByte(0xb);
    mItemBoxLine.PushTabByte(3);
    mItemBoxLine.PushTabByte(0xa);
    mItemBoxLine.LoadFiles();

    // Item-box grid: register the two tab lists.
    mItemBoxGrid = CItemBoxGrid(2, (u16)mPageId, 0, 0);
    mItemBoxGrid.ClearListSlots();
    mItemBoxGrid.PushToList(0xb);
    mItemBoxGrid.PushToList(0xa);

    // Register the OC render callback (adjusted-this idiom: null this stays
    // null, otherwise the +0x6c sub-object).
    IScnRender* render = this;
    mScene->addRenderCB(render, 0xd, 0);
}



// Detach the render callback, tear down the embedded widgets, clear the
// global active flag, and reset the CfGameManager state.
void CMenuItemExchange::Term() {
    CDeviceVI::waitForDrawDone();
    IScnRender* render = this;
    mScene->removeRenderCB(render);
    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mItemBoxLine.UnloadFiles();
    mItemBoxGrid.UnloadItemBox();
    sItemExInstance = 0;
    cf::CfGameManager::setPresentationFlag(0);
}

// Phase handlers used by Move()'s state dispatch (retail jump table
// jumptable_eu_80533B98, 9 entries, states 0..8) are members defined below.

/*
 * Per-frame update: skip while the task system is busy or the exchange screen
 * mode flag (bit 10) is set; otherwise run the current phase handler
 * (state dispatch through the retail jump table) and tick every widget.
 */
void CMenuItemExchange::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    switch (mPhase) {
    case ITEM_EXCHANGE_PHASE_LOAD: Phase0Load(); break;
    case ITEM_EXCHANGE_PHASE_GATE_FROM_1: GateFrom1(); break;
    case ITEM_EXCHANGE_PHASE_IDLE: Phase2Idle(); break;
    case ITEM_EXCHANGE_PHASE_GATE_FROM_3: GateFrom3(); break;
    case ITEM_EXCHANGE_PHASE_FADE: Phase4Fade(); break;
    case ITEM_EXCHANGE_PHASE_GATE_FROM_5: GateFrom5(); break;
    case ITEM_EXCHANGE_PHASE_INPUT: Phase6Input(); break;
    case ITEM_EXCHANGE_PHASE_ENTRY: Phase7Entry(); break;
    case ITEM_EXCHANGE_PHASE_GATE_FROM_8: GateFrom8(); break;
    }
    mBgTex.BgTex_Tick_3D54();
    mItemBoxLine.UpdateStates();
    mItemBoxGrid.UpdateItemBox();
    mTitleAHelp.updateHelp();
}

/*
 * Render the exchange screen through a stack DrawInfo, gated on the task
 * system being idle and the global mode flag being clear.
 */
void CMenuItemExchange::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() != 0) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mBgTex.BgTex_Draw_3D7C(&drawInfo);
        mItemBoxLine.DrawLayout(&drawInfo);
        mItemBoxGrid.DrawItemBoxGrid(&drawInfo);
        mTitleAHelp.drawHelp(&drawInfo);
    }
}

/* Singleton factory (retail unmangled symbol): allocate the 0x5124-byte
 * screen from the work-thread heap, build it, register it under the parent
 * process and store/return the instance (0 when one already exists). */
CMenuItemExchange* ItemEx_Create(CProcess* registParent, CScn* scene,
                                            u32 arg) {
    if (sItemExInstance != NULL) {
        return NULL;
    }
    CMenuItemExchange* obj = new (CWorkThreadSystem::getWorkMem())
        CMenuItemExchange(scene, arg);
    sItemExInstance = obj;
    sItemExInstance->Regist(registParent, false);
    return sItemExInstance;
}

// (sItemExInstance != 0)
bool ItemEx_HasInstance() { return sItemExInstance != NULL; }

u8 ItemEx_GetFlagByte() { return sItemExTabMode; }

/* Load-finish hook: once the background layout and item-box line are ready,
 * hide the title/help bar prompt, finish the line load, ready the grid and
 * advance to phase 1 (mPhase), then kick op 0x6d. */
void CMenuItemExchange::Phase0Load() {
    if (mBgTex.BgTex_IsLoaded_3E34() != 0 &&
        mTitleAHelp.isInitialized() != 0 &&
        mItemBoxLine.GetSelectReady() != 0) {
        mTitleAHelp.func_801C412C();
        mItemBoxLine.OpenLine();
        mItemBoxGrid.LoadItemBoxFiles();
        mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_1;
        playUISound(0x6d);
    }
}

/* Exchange-menu phase gate: once the title/help bar is idle and the item-box
 * line is ready, advance the menu to phase 2 (mPhase). */
void CMenuItemExchange::GateFrom1() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxLine.IsReadyFlag() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_IDLE;
    }
}

// Item-line input while the exchange menu idles in phase 2: confirm, cancel,
// cursor paging, detail window and tab switching on the item line. Holding
// the Wii Remote trigger (or the classic shoulder buttons) switches the
// character shown in the info window.
void CMenuItemExchange::Phase2Idle() {
    if (MenuTutorialIsCreated() != 0) {
        return;
    }

    mFloat511C += 1.0f;
    if (mFloat511C > 10.0f) {
        mFloat511C = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        mItemBoxLine.ResetCursorB8(false);
        if ((pad->mTurboPressButtonFlags & 0x02000000) != 0 && mItemBoxLine.IsBusy() == 0 &&
            code80135FDC_getByte_64077() > 1) {
            mItemBoxLine.Info2SelectPrev();
        } else if ((pad->mTurboPressButtonFlags & 0x04000000) != 0 && mItemBoxLine.IsBusy() == 0 &&
                   code80135FDC_getByte_64077() > 1) {
            mItemBoxLine.Info2SelectNext();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00200000) != 0) {
            mItemBoxLine.ResolveEntry();
            if (mItemBoxLine.GetArmedFlag() != 0) {
                mTitleAHelp.markReplayClose();
                mItemBoxLine.LeaveState3();
                mFloat5120 = 0.0f;
                mPhase = ITEM_EXCHANGE_PHASE_FADE;
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x00400000) != 0) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_3;
            }
        } else if ((pad->mTurboPressButtonFlags & 0x8004) != 0) {
            mItemBoxLine.CursorPageBack();
        } else if ((pad->mTurboPressButtonFlags & 0x10008) != 0) {
            mItemBoxLine.CursorPageDown();
        } else if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
            mItemBoxLine.CursorPageUp();
        } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
            mItemBoxLine.CursorPageDownRow();
        } else if ((pad->mPad.mPressedButtonFlags & 0x200) != 0) {
            mItemBoxLine.ShowDetailWin();
        } else if ((pad->mPad.mPressedButtonFlags & 0x400) != 0) {
            mItemBoxLine.RefreshTabSelect();
        }
    } else {
        mItemBoxLine.ResetCursorB8(false);
        if ((pad->mPad.mHeldButtonFlags & 0x1000) != 0 && mItemBoxLine.IsBusy() == 0 &&
            code80135FDC_getByte_64077() > 1) {
            if (mFloat511C > 1.0f) {
                playUISound(2);
            }
            mFloat511C = 0.0f;
            mItemBoxLine.ResetCursorB8(true);
            if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
                mItemBoxLine.Info2SelectPrev();
            } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
                mItemBoxLine.Info2SelectNext();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x10) != 0) {
            mItemBoxLine.ResolveEntry();
            if (mItemBoxLine.GetArmedFlag() != 0) {
                mTitleAHelp.markReplayClose();
                mItemBoxLine.LeaveState3();
                mFloat5120 = 0.0f;
                mPhase = ITEM_EXCHANGE_PHASE_FADE;
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x20) != 0) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_3;
            }
        } else if ((pad->mTurboPressButtonFlags & 0x8004) != 0) {
            mItemBoxLine.CursorPageBack();
        } else if ((pad->mTurboPressButtonFlags & 0x10008) != 0) {
            mItemBoxLine.CursorPageDown();
        } else if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
            mItemBoxLine.CursorPageUp();
        } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
            mItemBoxLine.CursorPageDownRow();
        } else if ((pad->mPad.mPressedButtonFlags & 0x200) != 0) {
            mItemBoxLine.ShowDetailWin();
        } else if ((pad->mPad.mPressedButtonFlags & 0x40) != 0) {
            mItemBoxLine.RefreshTabSelect();
        }
    }

    u8 focus = mItemBoxLine.ResolveFocusId();
    mTitleAHelp.layoutHelpRow(focus);
}

/* Exchange-menu phase gate: idle title/help bar plus ready item-box grid
 * advances the menu to phase 1 (mPhase). */
void CMenuItemExchange::GateFrom3() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxLine.IsReadyFlag() != 0 &&
        mItemBoxGrid.GetField61() != 0) {
        mField64 = 1;
    }
}

/* Phase 4: once help bar/line/grid are ready, run the fade-in timer; when it
 * leaves the initial value, apply the grid selection to help bar + line and
 * advance to phase 5, kicking menu-op 0x6d. */
void CMenuItemExchange::Phase4Fade() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxLine.IsReadyFlag() != 0 &&
        mItemBoxGrid.IsItemBoxReady() != 0) {
        mFloat5120 += 1.0f;
        // Written as a negated <= in the original (retail cror eq,lt,eq).
        if (!(mFloat5120 <= 1.0f)) {
            mFloat5120 = 0.0f;
            mTitleAHelp.layoutHelpRow(mItemBoxGrid.GetPromptState());
            mItemBoxGrid.SetInfoMsgId(mItemBoxLine.TouchTabEntryItem());
            mTitleAHelp.reopenFromClose();
            mItemBoxGrid.InitItemDisplay();
            mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_5;
            playUISound(0x6d);
        }
    }
}

/* Exchange-menu phase gate: idle title/help bar plus ready item-box grid
 * advances the menu to phase 6 (mPhase). */
void CMenuItemExchange::GateFrom5() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxGrid.GetField61() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_INPUT;
    }
}

/* Phase 6 (main exchange input): decode turbo/pressed pad flags (the pressed
 * bit positions depend on the game-manager mode), dispatch one cursor/grid
 * action, then run the help-bar sync and the two phase transitions. */
void CMenuItemExchange::Phase6Input() {
    // Read the frame's inputs for the current controller layout, then act on
    // the first one set (select, cancel, cursor, sort, category).
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 select;
    u32 cancel;
    u32 left;
    u32 right;
    u32 down;
    u32 up;
    u32 sort;
    u32 category;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        left = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        right = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        down = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 10) & 1;
    } else {
        left = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        right = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        down = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        up = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 6) & 1;
    }

    if (select != 0) {
        mItemBoxGrid.func_801CCAF0();
    } else if (cancel != 0) {
        if (mItemBoxGrid.IsItemBoxActive() != 0) {
            mItemBoxGrid.HandleCancelBtn(0);
        } else if (mItemBoxGrid.GetExchFlag52C() == 0 &&
                   mItemBoxGrid.IsSubWinActive() == 0) {
            mTitleAHelp.markReplayClose();
            mItemBoxGrid.AdvanceBoxState();
            mPhase = ITEM_EXCHANGE_PHASE_ENTRY;
        }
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
    } else if (category != 0) {
        mItemBoxGrid.SelectCatRow();
    }

    // Help bar follows the grid's current mode.
    mTitleAHelp.layoutHelpRow(mItemBoxGrid.GetPromptState());
    if (mItemBoxGrid.GetExchFlag52C() != 0) {
        sItemExTabMode = mItemBoxGrid.GetField52D();
        mTitleAHelp.beginClose();
        mItemBoxGrid.AdvanceBoxState();
        mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_3;
    }
    if (mItemBoxGrid.GetIdleFlag542() != 0) {
        mTitleAHelp.markReplayClose();
        mItemBoxGrid.AdvanceBoxState();
        mPhase = ITEM_EXCHANGE_PHASE_ENTRY;
    }
}

/* Phase-8 entry: once the title/help bar is idle and the item-box grid is
 * ready, reset the help bar to mode 0, stop its animation, finish the line
 * load and advance the menu to phase 8 (mPhase). */
void CMenuItemExchange::Phase7Entry() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxGrid.GetField61() != 0) {
        mTitleAHelp.layoutHelpRow(0);
        mTitleAHelp.reopenFromClose();
        mItemBoxLine.OpenLine();
        mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_8;
    }
}

/* Exchange-menu phase gate: twin of GateFrom1 (idle help bar + ready
 * item-box line) advancing the menu to phase 2. */
void CMenuItemExchange::GateFrom8() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mItemBoxLine.IsReadyFlag() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_IDLE;
    }
}
