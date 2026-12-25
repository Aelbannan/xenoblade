
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuItemExchange.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/GX.h>

#include "kyoshin/CBgTex.hpp"
#include <monolib/util/FixStr.hpp>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CBgTexApi.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/cf/CItem.hpp" // ItemKind

// name-guess
CMenuItemExchange* CMenuItemExchange::sInstance = nullptr;
// name-guess
u8 sItemExTabMode = 0;

CMenuItemExchange::CMenuItemExchange(CScn* scene, u32 arg)
    : mScene(scene), mPageId(arg), mBgTex(0), mTitleAHelp(NULL, 0), mItemBoxLine(0, 0),
      mItemBoxGrid(0, 0, 0, 1) {
    mPartyCursorOffFrames = 0.0f;
    mFadeFrames = 0.0f;
    mPhase = ITEM_EXCHANGE_PHASE_LOAD;
    sItemExTabMode = 0;
}

CMenuItemExchange::~CMenuItemExchange() {}

void CMenuItemExchange::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_shop", "name", 0x1a), 0);
    mTitleAHelp.load();

    mItemBoxLine = CItemBoxLine((u16)mPageId, CItemBoxLine::ITEM_LINE_EXCHANGE);
    mItemBoxLine.ResetTabBytes();
    mItemBoxLine.PushTabByte(ITEM_KIND_WEAPON);
    mItemBoxLine.PushTabByte(ITEM_KIND_HEAD);
    mItemBoxLine.PushTabByte(ITEM_KIND_BODY);
    mItemBoxLine.PushTabByte(ITEM_KIND_ARM);
    mItemBoxLine.PushTabByte(ITEM_KIND_WAIST);
    mItemBoxLine.PushTabByte(ITEM_KIND_LEGG);
    mItemBoxLine.PushTabByte(ITEM_KIND_MATERIAL);
    mItemBoxLine.PushTabByte(ITEM_KIND_GEM);
    mItemBoxLine.PushTabByte(ITEM_KIND_COLLECT);
    mItemBoxLine.LoadFiles();

    mItemBoxGrid = CItemBoxGrid(CItemBoxGrid::ITEM_GRID_EXCHANGE, (u16)mPageId, 0, 0);
    mItemBoxGrid.ClearListSlots();
    mItemBoxGrid.PushToList(ITEM_KIND_MATERIAL);
    mItemBoxGrid.PushToList(ITEM_KIND_COLLECT);

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuItemExchange::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    mBgTex.release();
    mTitleAHelp.teardown();
    mItemBoxLine.UnloadFiles();
    mItemBoxGrid.UnloadItemBox();
    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuItemExchange::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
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
    mBgTex.update();
    mItemBoxLine.UpdateStates();
    mItemBoxGrid.UpdateItemBox();
    mTitleAHelp.updateHelp();
}

void CMenuItemExchange::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() != 0) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mBgTex.draw(&drawInfo);
        mItemBoxLine.DrawLayout(&drawInfo);
        mItemBoxGrid.draw(&drawInfo);
        mTitleAHelp.drawHelp(&drawInfo);
    }
}

CMenuItemExchange* CMenuItemExchange::create(CProcess* registParent, CScn* scene,
                                            u32 arg) {
    if (sInstance != NULL) {
        return NULL;
    }
    CMenuItemExchange* obj = new (CWorkThreadSystem::getWorkMem())
        CMenuItemExchange(scene, arg);
    CMenuItemExchange::sInstance = obj;
    CMenuItemExchange::sInstance->Regist(registParent, false);
    return CMenuItemExchange::sInstance;
}

bool CMenuItemExchange::isCreated() { return sInstance != NULL; }

int CMenuItemExchange::getTabMode() { return sItemExTabMode; }

void CMenuItemExchange::Phase0Load() {
    if (mBgTex.isLoaded() != 0 &&
        mTitleAHelp.isInitialized() != 0 &&
        mItemBoxLine.IsReady() != 0) {
        mTitleAHelp.beginOpen();
        mItemBoxLine.OpenLine();
        mItemBoxGrid.LoadItemBoxFiles();
        mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_1;
        playUISound(0x6d);
    }
}

/* Exchange-menu phase gate: once the title/help bar is idle and the item-box
 * line is ready, advance the menu to phase 2 (mPhase). */
void CMenuItemExchange::GateFrom1() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_IDLE;
    }
}

// Input in the list of kinds. The trigger or shoulder buttons change the character of the info window.
void CMenuItemExchange::Phase2Idle() {
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }

    mPartyCursorOffFrames += 1.0f;
    if (mPartyCursorOffFrames > 10.0f) {
        mPartyCursorOffFrames = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        mItemBoxLine.ShowPartyCursor(false);
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0 && mItemBoxLine.IsBusy() == 0 &&
            getPartyCount() > 1) {
            mItemBoxLine.Info2SelectPrev();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0 && mItemBoxLine.IsBusy() == 0 &&
                   getPartyCount() > 1) {
            mItemBoxLine.Info2SelectNext();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mItemBoxLine.ResolveEntry();
            if (mItemBoxLine.IsItemChosen() != 0) {
                mTitleAHelp.markReplayClose();
                mItemBoxLine.LeaveState3();
                mFadeFrames = 0.0f;
                mPhase = ITEM_EXCHANGE_PHASE_FADE;
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_3;
            }
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mItemBoxLine.CursorPageBack();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mItemBoxLine.CursorPageDown();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mItemBoxLine.CursorPageUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mItemBoxLine.CursorPageDownRow();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0) {
            mItemBoxLine.ShowDetailWin();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0) {
            mItemBoxLine.RefreshTabSelect();
        }
    } else {
        mItemBoxLine.ShowPartyCursor(false);
        if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 && mItemBoxLine.IsBusy() == 0 &&
            getPartyCount() > 1) {
            if (mPartyCursorOffFrames > 1.0f) {
                playUISound(2);
            }
            mPartyCursorOffFrames = 0.0f;
            mItemBoxLine.ShowPartyCursor(true);
            if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                mItemBoxLine.Info2SelectPrev();
            } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                mItemBoxLine.Info2SelectNext();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0) {
            mItemBoxLine.ResolveEntry();
            if (mItemBoxLine.IsItemChosen() != 0) {
                mTitleAHelp.markReplayClose();
                mItemBoxLine.LeaveState3();
                mFadeFrames = 0.0f;
                mPhase = ITEM_EXCHANGE_PHASE_FADE;
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_3;
            }
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mItemBoxLine.CursorPageBack();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mItemBoxLine.CursorPageDown();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mItemBoxLine.CursorPageUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mItemBoxLine.CursorPageDownRow();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0) {
            mItemBoxLine.ShowDetailWin();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_1) != 0) {
            mItemBoxLine.RefreshTabSelect();
        }
    }

    u8 focus = mItemBoxLine.ResolveFocusId();
    mTitleAHelp.layoutHelpRow(focus);
}

/* Exchange-menu phase gate: idle title/help bar plus ready item-box grid
 * advances the menu to phase 1 (mPhase). */
void CMenuItemExchange::GateFrom3() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mRemoveRequest = 1;
    }
}

void CMenuItemExchange::Phase4Fade() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0 &&
        mItemBoxGrid.IsItemBoxReady() != 0) {
        mFadeFrames += 1.0f;
        // A greater-than here gives other code.
        if (!(mFadeFrames <= 1.0f)) {
            mFadeFrames = 0.0f;
            mTitleAHelp.layoutHelpRow(mItemBoxGrid.GetPromptState());
            mItemBoxGrid.SetExchangeItem(mItemBoxLine.TouchTabEntryItem());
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
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_INPUT;
    }
}

// Input in the grid.
void CMenuItemExchange::Phase6Input() {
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
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 10) & 1;
    } else {
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 6) & 1;
    }

    if (select != 0) {
        mItemBoxGrid.HandleConfirmBtn();
    } else if (cancel != 0) {
        if (mItemBoxGrid.IsItemBoxActive() != 0) {
            mItemBoxGrid.HandleCancelBtn(0);
        } else if (mItemBoxGrid.IsExchanged() == 0 &&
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
    if (mItemBoxGrid.IsExchanged() != 0) {
        sItemExTabMode = mItemBoxGrid.GetsPresent();
        mTitleAHelp.beginClose();
        mItemBoxGrid.AdvanceBoxState();
        mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_3;
    }
    if (mItemBoxGrid.HasNothingToExchange() != 0) {
        mTitleAHelp.markReplayClose();
        mItemBoxGrid.AdvanceBoxState();
        mPhase = ITEM_EXCHANGE_PHASE_ENTRY;
    }
}

/* Phase-8 entry: once the title/help bar is idle and the item-box grid is
 * ready, reset the help bar to mode 0, stop its animation, finish the line
 * load and advance the menu to phase 8 (mPhase). */
void CMenuItemExchange::Phase7Entry() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mTitleAHelp.layoutHelpRow(0);
        mTitleAHelp.reopenFromClose();
        mItemBoxLine.OpenLine();
        mPhase = ITEM_EXCHANGE_PHASE_GATE_FROM_8;
    }
}

/* Exchange-menu phase gate: twin of GateFrom1 (idle help bar + ready
 * item-box line) advancing the menu to phase 2. */
void CMenuItemExchange::GateFrom8() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_IDLE;
    }
}
