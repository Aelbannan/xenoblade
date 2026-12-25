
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

CMenuItemExchange::CMenuItemExchange(CScn* scene, u32 pageId)
    : mScene(scene), mPageId(pageId), mBgTex(0), mTitleAHelp(nullptr, 0), mItemBoxLine(0, 0),
      mItemBoxGrid(0, 0, nullptr, 1) {
    mPartyCursorOffFrames = 0.0f;
    mGridWaitFrames = 0.0f;
    mPhase = ITEM_EXCHANGE_PHASE_LOAD;
    sItemExTabMode = 0;
}

CMenuItemExchange::~CMenuItemExchange() {}

void CMenuItemExchange::Init() {
    cf::CfGameManager::setTimeStop(1);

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

    mItemBoxGrid = CItemBoxGrid(CItemBoxGrid::ITEM_GRID_EXCHANGE, (u16)mPageId, nullptr, 0);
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
    cf::CfGameManager::setTimeStop(0);
}

void CMenuItemExchange::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    switch (mPhase) {
    case ITEM_EXCHANGE_PHASE_LOAD: beginOpen(); break;
    case ITEM_EXCHANGE_PHASE_WAIT_OPEN: waitOpen(); break;
    case ITEM_EXCHANGE_PHASE_LIST_INPUT: handleListInput(); break;
    case ITEM_EXCHANGE_PHASE_WAIT_CLOSE: waitClose(); break;
    case ITEM_EXCHANGE_PHASE_OPEN_GRID: openGrid(); break;
    case ITEM_EXCHANGE_PHASE_WAIT_GRID: waitGridOpen(); break;
    case ITEM_EXCHANGE_PHASE_GRID_INPUT: handleGridInput(); break;
    case ITEM_EXCHANGE_PHASE_REOPEN_LIST: reopenList(); break;
    case ITEM_EXCHANGE_PHASE_WAIT_REOPEN: waitListReopen(); break;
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
                                            u32 pageId) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuItemExchange* obj = new (CWorkThreadSystem::getWorkMem())
        CMenuItemExchange(scene, pageId);
    CMenuItemExchange::sInstance = obj;
    CMenuItemExchange::sInstance->Regist(registParent, false);
    return CMenuItemExchange::sInstance;
}

bool CMenuItemExchange::isCreated() { return sInstance != nullptr; }

int CMenuItemExchange::getTabMode() { return sItemExTabMode; }

void CMenuItemExchange::beginOpen() {
    if (mBgTex.isLoaded() != 0 &&
        mTitleAHelp.isInitialized() != 0 &&
        mItemBoxLine.IsReady() != 0) {
        mTitleAHelp.beginOpen();
        mItemBoxLine.OpenLine();
        mItemBoxGrid.LoadItemBoxFiles();
        mPhase = ITEM_EXCHANGE_PHASE_WAIT_OPEN;
        playUISound(0x6d);
    }
}

// Starts the input once the list is open.
void CMenuItemExchange::waitOpen() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_LIST_INPUT;
    }
}

// Input in the list of kinds. The trigger or shoulder buttons change the character of the info window.
void CMenuItemExchange::handleListInput() {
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
                mGridWaitFrames = 0.0f;
                mPhase = ITEM_EXCHANGE_PHASE_OPEN_GRID;
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mPhase = ITEM_EXCHANGE_PHASE_WAIT_CLOSE;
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
                mGridWaitFrames = 0.0f;
                mPhase = ITEM_EXCHANGE_PHASE_OPEN_GRID;
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mPhase = ITEM_EXCHANGE_PHASE_WAIT_CLOSE;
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

// Removes the menu once everything is closed.
void CMenuItemExchange::waitClose() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mRemoveRequest = 1;
    }
}

// Opens the grid for the kind that was picked, once the list is closed.
void CMenuItemExchange::openGrid() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0 &&
        mItemBoxGrid.IsItemBoxReady() != 0) {
        mGridWaitFrames += 1.0f;
        // A greater-than here gives other code.
        if (!(mGridWaitFrames <= 1.0f)) {
            mGridWaitFrames = 0.0f;
            mTitleAHelp.layoutHelpRow(mItemBoxGrid.GetPromptState());
            mItemBoxGrid.SetExchangeItem(mItemBoxLine.TouchTabEntryItem());
            mTitleAHelp.reopenFromClose();
            mItemBoxGrid.InitItemDisplay();
            mPhase = ITEM_EXCHANGE_PHASE_WAIT_GRID;
            playUISound(0x6d);
        }
    }
}

// Starts the input in the grid once it is open.
void CMenuItemExchange::waitGridOpen() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_GRID_INPUT;
    }
}

// Input in the grid.
void CMenuItemExchange::handleGridInput() {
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
            mPhase = ITEM_EXCHANGE_PHASE_REOPEN_LIST;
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
        mPhase = ITEM_EXCHANGE_PHASE_WAIT_CLOSE;
    }
    if (mItemBoxGrid.HasNothingToExchange() != 0) {
        mTitleAHelp.markReplayClose();
        mItemBoxGrid.AdvanceBoxState();
        mPhase = ITEM_EXCHANGE_PHASE_REOPEN_LIST;
    }
}

// Opens the list again once the grid is closed.
void CMenuItemExchange::reopenList() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mTitleAHelp.layoutHelpRow(0);
        mTitleAHelp.reopenFromClose();
        mItemBoxLine.OpenLine();
        mPhase = ITEM_EXCHANGE_PHASE_WAIT_REOPEN;
    }
}

// Starts the input once the list is open again.
void CMenuItemExchange::waitListReopen() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxLine.IsIdle() != 0) {
        mPhase = ITEM_EXCHANGE_PHASE_LIST_INPUT;
    }
}
