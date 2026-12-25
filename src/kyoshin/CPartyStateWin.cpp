#include "monolib.mch"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CPartyStateWin.hpp"
#include "kyoshin/CPartyMemBudget.hpp"

#include "kyoshin/CTitleAHelp.hpp"
#include <revolution/GX.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/CTaskManager.hpp"
#include "functions.hpp"
#include "kyoshin/CModelDisp.hpp"
#include "kyoshin/CPartyState.hpp"
#include "kyoshin/CEquipChange.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CViewFrame.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CProc.hpp"
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/CUIBattleManager.hpp"

CPartyStateWin::CPartyStateWin(CMenuPTState* menu, CScn* menuScene)
    : mMenu(menu), mMenuScene(menuScene), mScene(nullptr), mView(nullptr), mTitleHelp(nullptr, 0), mModelDisp(nullptr),
      mModelDispEquip(nullptr, 0), mSysWin(0) {
    mState = PARTY_STATE_OPEN;
    mClosed = 0;
    mInputTimer = 0.0f;
}

CPartyStateWin::~CPartyStateWin() {}

void CPartyStateWin::OpenWindow() {
    mView = CTaskGame::getInstance()->getThread()->pssCreateView("CPartyStateWin", CTaskGame::getInstance()->getView(), 0);

    CView* mainView = cf::CfGameManager::getMainView();
    ml::CRect16 rect = mainView->getRect();
    mView->setRect(rect);

    mView->setClearColor(ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mView->setColorClear(false);

    CPartyMemBudget mem;
    ScnInitParam param(mMenuScene, 0.0f, 0x20, 0x20, 0x10);
    mtl::ALLOC_HANDLE handle = mem.pickHandle(0x90000);

    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), "CPartyStateScn", 0x90000,
                              handle, &param);
    mScene->swapViewParam(mView, 0);
    CTaskGameEff::registerScene(mScene);
    mScene->getVirtualLight()->initLights2();
    mtl::MemManager::setOptimalAlloc(true);

    mTitleHelp = CTitleAHelp(BdatTouchStringCell("MNU_party", "name", 1), 0x10);
    mTitleHelp.load();

    mModelDisp = CModelDisp(mScene);
    mModelDisp.initPoseSlots();

    mPartyState = CPartyState();
    mPartyState.loadLayoutArc();

    mModelDispEquip = CModelDispEquip(mScene, 0);
    mModelDispEquip.SyncScalePose();

    mEquipChange = CEquipChange();
    mEquipChange.LoadFiles();

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);

    CSysWin* sysWin = &mSysWin;
    sysWin->loadSystemArc();

    mScene->addRenderCB(this, 0xd, 0);
}

void CPartyStateWin::TeardownWindow() {
    CDeviceVI::waitForDrawDone();
    mtl::MemManager::setOptimalAlloc(false);
    CTaskGameEff::unregisterScene(mScene);
    CScn* scene = mScene;
    if (scene != nullptr) {
        scene->removeRenderCB(this);
    }
    mTitleHelp.teardown();
    mModelDisp.teardownAll();
    mPartyState.term();
    mModelDispEquip.ResetDisplay();
    mEquipChange.CleanupFiles();
    mSysWin.termLayout();
    CScn* scene2 = mScene;
    if (scene2 != nullptr) {
        mScene->mStopped = 1;
        mScene->SetRemove();
        mScene = nullptr;
    }
    CView* view = mView;
    if (view != nullptr) {
        WORK_ID wid = view->mWorkID;
        CTaskGame* game = CTaskGame::getInstance();
        game->mThread->pssDetachView(wid);
        mView->wkSetEvent(CWorkThread::EVT_NONE);
        mView = nullptr;
    }
}

void CPartyStateWin::FrameStep() {
    switch (mState) {
    case PARTY_STATE_OPEN: StateOpen(); break;
    case PARTY_STATE_GATE_OPEN: StateGateOpen(); break;
    case PARTY_STATE_PARTY_INPUT: StatePartyInput(); break;
    case PARTY_STATE_SETTLE: StateSettle(); break;
    case PARTY_STATE_REFRESH: StateRefresh(); break;
    case PARTY_STATE_EQUIP_INIT:
        mTitleHelp.reopenFromClose();
        mEquipChange.InitScreen();
        mState = PARTY_STATE_GATE_EQUIP;
        break;
    case PARTY_STATE_GATE_EQUIP: StateGateEquip(); break;
    case PARTY_STATE_EQUIP_INPUT: StateEquipInput(); break;
    case PARTY_STATE_REBUILD: StateRebuild(); break;
    case PARTY_STATE_GATE_REOPEN: StateGateReopen(); break;
    case PARTY_STATE_EQUIP_NEXT: StateEquipNext(); break;
    case PARTY_STATE_EQUIP_PREV: StateEquipPrev(); break;
    case PARTY_STATE_EQUIP_REFRESH: StateEquipRefresh(); break;
    case PARTY_STATE_WAIT_SYSWIN:
        if (mSysWin.isIdle() != 0) {
            mState = PARTY_STATE_SHORTCUT_OPEN;
        }
        break;
    case PARTY_STATE_SHORTCUT_OPEN: StateShortcutOpen(); break;
    case PARTY_STATE_WAIT_SHORTCUT:
        if (mSysWin.isIdle() != 0) {
            mState = PARTY_STATE_EQUIP_INPUT;
        }
        break;
    case PARTY_STATE_EQUIP_EXIT: StateEquipExit(); break;
    case PARTY_STATE_EQUIP_DISPLAY_WAIT:
        if (mModelDispEquip.IsFadeDone() != 0) {
            mState = PARTY_STATE_EQUIP_DISPLAY;
        }
        break;
    case PARTY_STATE_EQUIP_DISPLAY: StateEquipDisplay(); break;
    case PARTY_STATE_EQUIP_MENU_OPEN: StateEquipMenuOpen(); break;
    case PARTY_STATE_MARK_EQUIP_ACTIVE: StateMarkEquipActive(); break;
    }
    mTitleHelp.updateHelp();
    mModelDisp.tickState();
    mPartyState.advancePanel();
    mModelDispEquip.StepStateDispatch();
    if (mState != PARTY_STATE_EQUIP_DISPLAY) {
        mEquipChange.AdvanceScreen();
    }
    mSysWin.dispatchPhase();
    if (mView != nullptr) {
        mView->setRect(ml::CRect16(ml::CPnt16(0, 0), gmCurrentView->mRectData.mViewSize));
    }
}

int CPartyStateWin::IsClosed() { return mClosed; }

void CPartyStateWin::StepPartySub() {
    if (mPartyState.isPartyReady()) {
        CUIBattleManager::releaseAll();
    }
}

// Whether the menu has to stay open.
int CPartyStateWin::QueryMenuClose() {
    if (mState == PARTY_STATE_EQUIP_REFRESH) {
        return 1;
    }
    if (cf::CfGameManager::isPlayerReadyForEvent(0, true) == 0) {
        return 1;
    }
    if (mSysWin.isOpened() != 0) {
        return 1;
    }
    return mEquipChange.IsSubcurBusy();
}

void CPartyStateWin::StateOpen() {
    if (mTitleHelp.isInitialized() &&
        mPartyState.isPartySettled()) {
        mTitleHelp.beginOpen();
        mPartyState.setupSelect();
        mModelDisp.startFadeOut();
        mState = PARTY_STATE_GATE_OPEN;
        RefreshTitleHelp();
        playUISound(0x6D);
    }
}

void CPartyStateWin::StateGateOpen() {
    if (mTitleHelp.isIdle() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag()) {
        mState = PARTY_STATE_PARTY_INPUT;
    }
}

// A opens the equipment of a member, or swaps it with the highlighted one. Y highlights a member, B goes back.
void CPartyStateWin::StatePartyInput() {
    cf::CfPadData* cfPad = cf::CfGameManager::getCfPadData();
    bool up, down, left, right;
    u32 a, b, y;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_UP | PAD_INPUT_FLAG_UP)) != 0;
        down = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_DOWN | PAD_INPUT_FLAG_DOWN)) != 0;
        left = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_LEFT | PAD_INPUT_FLAG_LEFT)) != 0;
        right = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_RIGHT | PAD_INPUT_FLAG_RIGHT)) != 0;
        a = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        b = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        y = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_Y) & 1;
    } else {
        up = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_UP | PAD_INPUT_FLAG_UP)) != 0;
        down = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_DOWN | PAD_INPUT_FLAG_DOWN)) != 0;
        left = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_LEFT | PAD_INPUT_FLAG_LEFT)) != 0;
        right = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_RIGHT | PAD_INPUT_FLAG_RIGHT)) != 0;
        a = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        b = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        y = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_FS_C) & 1;
    }
    if (a) {
        mPartyState.cancelSelect();
        RefreshTitleHelp();
        if (mPartyState.isPartyCloseRequested() != 0) {
            updatePartyList(0);
            mTitleHelp.markReplayClose();
            mPartyState.startClose();
            mModelDisp.startFadeIn();
            mState = PARTY_STATE_REFRESH;
        }
    } else if (b) {
        if (mPartyState.isPartyHighlightSet() != 0) {
            mPartyState.clearHighlight();
            RefreshTitleHelp();
        } else if (cf::CfGameManager::isPlayerReadyForEvent(0, true)) {
            mTitleHelp.beginClose();
            mPartyState.startClose();
            mModelDisp.startFadeIn();
            mState = PARTY_STATE_SETTLE;
        }
    } else if (up) {
        mPartyState.stepSelectBack();
        RefreshTitleHelp();
    } else if (down) {
        mPartyState.stepSelectForward();
        RefreshTitleHelp();
    } else if (left) {
        mPartyState.pageDown();
        RefreshTitleHelp();
    } else if (right) {
        mPartyState.pageUp();
        RefreshTitleHelp();
    } else if (y) {
        u32 cfgIsZero = (getGameFlag(FLAG_TUTORIAL_PARTY) == 0);
        if (cfgIsZero || getPartyCount() <= 1) {
        } else {
            mPartyState.confirmSelect();
            RefreshTitleHelp();
        }
    }
}

void CPartyStateWin::StateSettle() {
    if (mTitleHelp.isIdle() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag()) {
        if (mClosed == 0) {
            if (mPartyState.isPartyReady()) {
                CUIBattleManager::releaseAll();
            }
            mClosed = 1;
        }
    }
}

// The equipment screen follows the party screen.
void CPartyStateWin::StateRefresh() {
    if (mTitleHelp.isIdle() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag() &&
        mEquipChange.IsReady() &&
        mSysWin.isReady()) {
        mModelDisp.teardownAll();
        char* name =
            BdatTouchStringCell("MNU_item", "name", 0x6b);
        mTitleHelp.setNameText(name);
        mTitleHelp.layoutHelpRow(0x15);
        mModelDispEquip.SetEquipSlot((u8)mPartyState.getPartySelectIndex());
        u32 equipSlot = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)equipSlot);
        mState = PARTY_STATE_EQUIP_INIT;
    }
}

void CPartyStateWin::StateGateEquip() {
    if (mTitleHelp.isIdle() && mEquipChange.IsIdle())
        mState = PARTY_STATE_EQUIP_INPUT;
}

// Shoulder buttons change the character (on the Wii Remote with a direction while the button is held).
void CPartyStateWin::StateEquipInput() {
    mInputTimer += 1.0f;
    if (mInputTimer > 10.0f) {
        mInputTimer = 10.0f;
    }
    if (mEquipChange.IsIdle() == 0) {
        return;
    }
    cf::CfPadData* cfPad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // -- classic-controller chain --
        mEquipChange.ShowSubPanes(0);
        if ((cfPad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0 &&
            getPartyCount() > 1 &&
            mEquipChange.IsSortOrSubPage() == 0 &&
            mEquipChange.IsWeaponRow() == 0) {
            if (mEquipChange.CheckBoxOpen() != 0 &&
                (u8)mEquipChange.MapCursorToCat() == 3) {
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), nullptr);
                mSysWin.applyKind(1);
                mSysWin.open();
                mState = PARTY_STATE_WAIT_SYSWIN;
            } else {
                mModelDispEquip.StartFadeIn();
                mState = PARTY_STATE_EQUIP_PREV;
                playUISound(0xA);
            }
        } else if ((cfPad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0 &&
            getPartyCount() > 1 &&
            mEquipChange.IsSortOrSubPage() == 0 &&
            mEquipChange.IsWeaponRow() == 0) {
            if (mEquipChange.CheckBoxOpen() != 0 &&
                (u8)mEquipChange.MapCursorToCat() == 3) {
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), nullptr);
                mSysWin.applyKind(1);
                mSysWin.open();
                mState = PARTY_STATE_WAIT_SYSWIN;
            } else {
                mModelDispEquip.StartFadeIn();
                mState = PARTY_STATE_EQUIP_NEXT;
                playUISound(0xA);
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mEquipChange.ConfirmSelect();
            if (mEquipChange.GetBoxCount() != 0) {
                mModelDispEquip.StartFadeIn();
                mState = PARTY_STATE_EQUIP_REFRESH;
            } else if ((u8)mEquipChange.GetLockedState() == 2) {
                playUISound(0x5);
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), nullptr);
                mSysWin.applyKind(1);
                mSysWin.open();
                mState = PARTY_STATE_WAIT_SYSWIN;
            } else if (mEquipChange.IsEquipKept() != 0) {
                u16 v = mEquipChange.GetEquippedResId(1);
                if (v == 0x296 || v == 0x2A0) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), nullptr);
                    mSysWin.applyKind(1);
                    mSysWin.open();
                    mState = PARTY_STATE_WAIT_SYSWIN;
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            if (mEquipChange.IsIdle() == 0) {
                return;
            }
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.OpenSubPage();
            } else {
                mTitleHelp.markReplayClose();
                mEquipChange.CloseScreen();
                mModelDispEquip.StartFadeIn();
                mState = PARTY_STATE_REBUILD;
            }
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mEquipChange.CursorPrev();
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mEquipChange.CursorNext();
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mEquipChange.CursorUp();
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mEquipChange.CursorRight();
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y) != 0) {
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.ConfirmSort();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0) {
                u8 v = (u8)mEquipChange.RunMainFlow();
                if (v == 1) {
                    mModelDispEquip.StartFadeIn();
                    mState = PARTY_STATE_EQUIP_REFRESH;
                } else if (v == 2) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), nullptr);
                    mSysWin.applyKind(1);
                    mSysWin.open();
                    mState = PARTY_STATE_WAIT_SYSWIN;
                } else if (v != 3) {
                    playUISound(0x5);
                    u16 w = mEquipChange.GetEquippedResId(0);
                    if (w == 0x296 || w == 0x2A0) {
                        mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), nullptr);
                        mSysWin.applyKind(1);
                        mSysWin.open();
                        mState = PARTY_STATE_WAIT_SYSWIN;
                    }
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0) {
            if (mEquipChange.IsMenuBusy() == 0 &&
                mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.HandleEIBName();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0 &&
                mModelDispEquip.IsBuilt() != 0 &&
                mEquipChange.CheckBoxOpen() == 0) {
                mState = PARTY_STATE_EQUIP_EXIT;
                mModelDispEquip.StartFadeIn();
                playUISound(0x2);
            } else if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.TryCloseEIBRow();
            }
        }
    } else {
        // -- Wii-layout chain --
        mEquipChange.ShowSubPanes(0);
        if ((cfPad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 &&
            getPartyCount() > 1 &&
            mEquipChange.IsSortOrSubPage() == 0 &&
            mEquipChange.IsWeaponRow() == 0) {
            if (mInputTimer > 1.0f) {
                playUISound(0x2);
            }
            mInputTimer = 0.0f;
            mEquipChange.ShowSubPanes(1);
            if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                if (mEquipChange.CheckBoxOpen() != 0 &&
                    (u8)mEquipChange.MapCursorToCat() == 3) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), nullptr);
                    mSysWin.applyKind(1);
                    mSysWin.open();
                    mState = PARTY_STATE_WAIT_SYSWIN;
                } else {
                    mModelDispEquip.StartFadeIn();
                    mState = PARTY_STATE_EQUIP_PREV;
                    playUISound(0xA);
                }
            } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                if (mEquipChange.CheckBoxOpen() != 0 &&
                    (u8)mEquipChange.MapCursorToCat() == 3) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), nullptr);
                    mSysWin.applyKind(1);
                    mSysWin.open();
                    mState = PARTY_STATE_WAIT_SYSWIN;
                } else {
                    mModelDispEquip.StartFadeIn();
                    mState = PARTY_STATE_EQUIP_NEXT;
                    playUISound(0xA);
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0) {
            mEquipChange.ConfirmSelect();
            if (mEquipChange.GetBoxCount() != 0) {
                mModelDispEquip.StartFadeIn();
                mState = PARTY_STATE_EQUIP_REFRESH;
            } else if ((u8)mEquipChange.GetLockedState() == 2) {
                playUISound(0x5);
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), nullptr);
                mSysWin.applyKind(1);
                mSysWin.open();
                mState = PARTY_STATE_WAIT_SYSWIN;
            } else if (mEquipChange.IsEquipKept() != 0) {
                u16 v = mEquipChange.GetEquippedResId(1);
                if (v == 0x296 || v == 0x2A0) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), nullptr);
                    mSysWin.applyKind(1);
                    mSysWin.open();
                    mState = PARTY_STATE_WAIT_SYSWIN;
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            if (mEquipChange.IsIdle() == 0) {
                return;
            }
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.OpenSubPage();
            } else {
                mTitleHelp.markReplayClose();
                mEquipChange.CloseScreen();
                mModelDispEquip.StartFadeIn();
                mState = PARTY_STATE_REBUILD;
            }
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mEquipChange.CursorPrev();
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mEquipChange.CursorNext();
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mEquipChange.CursorUp();
        } else if ((cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mEquipChange.CursorRight();
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_FS_C) != 0) {
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.ConfirmSort();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_2) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0) {
                u8 v = (u8)mEquipChange.RunMainFlow();
                if (v == 1) {
                    mModelDispEquip.StartFadeIn();
                    mState = PARTY_STATE_EQUIP_REFRESH;
                } else if (v == 2) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), nullptr);
                    mSysWin.applyKind(1);
                    mSysWin.open();
                    mState = PARTY_STATE_WAIT_SYSWIN;
                } else if (v != 3) {
                    playUISound(0x5);
                    u16 w = mEquipChange.GetEquippedResId(0);
                    if (w == 0x296 || w == 0x2A0) {
                        mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), nullptr);
                        mSysWin.applyKind(1);
                        mSysWin.open();
                        mState = PARTY_STATE_WAIT_SYSWIN;
                    }
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0) {
            if (mEquipChange.IsMenuBusy() == 0 &&
                mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.HandleEIBName();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_1) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0 &&
                mModelDispEquip.IsBuilt() != 0 &&
                mEquipChange.CheckBoxOpen() == 0) {
                mState = PARTY_STATE_EQUIP_EXIT;
                mModelDispEquip.StartFadeIn();
                playUISound(0x2);
            } else if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.TryCloseEIBRow();
            }
        }
    }
    if (mSysWin.isOpened() != 0) {
        mTitleHelp.layoutHelpRow(0);
    } else {
        u32 v = mEquipChange.GetMenuId();
        mTitleHelp.layoutHelpRow((u8)v);
    }
}

// Back from the equipment to the party screen.
void CPartyStateWin::StateRebuild() {
    if (mTitleHelp.isIdle() &&
        mModelDispEquip.IsFadeDone() &&
        mEquipChange.IsIdle()) {
        mModelDispEquip.ResetDisplay();
        char* name = BdatTouchStringCell("MNU_party", "name", 1);
        mTitleHelp.setNameText(name);
        RefreshTitleHelp();
        mTitleHelp.reopenFromClose();
        mPartyState.setupSelect();
        mModelDisp.startFadeOut();
        mState = PARTY_STATE_GATE_REOPEN;
    }
}

void CPartyStateWin::StateGateReopen() {
    if (mTitleHelp.isIdle() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag()) {
        mState = PARTY_STATE_PARTY_INPUT;
    }
}

void CPartyStateWin::StateEquipNext() {
    if (mModelDispEquip.IsFadeDone()) {
        mModelDispEquip.NextEquipSlot();
        u32 equipSlot = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)equipSlot);
        mState = PARTY_STATE_EQUIP_INPUT;
    }
}

void CPartyStateWin::StateEquipPrev() {
    if (mModelDispEquip.IsFadeDone()) {
        mModelDispEquip.PrevEquipSlot();
        u32 equipSlot = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)equipSlot);
        mState = PARTY_STATE_EQUIP_INPUT;
    }
}

// The equipment has changed: refresh the model and the character on the field.
void CPartyStateWin::StateEquipRefresh() {
    if (mModelDispEquip.IsFadeDone()) {
        mModelDispEquip.SetEquipSlot(-1);
        u32 v = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)v);
        if ((u8)mModelDispEquip.GetEquipSlot() < 3) {
            u32 names[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(names[(u8)mModelDispEquip.GetEquipSlot()], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
                if (slot->object != nullptr) {
                    getCfObjectPc(slot->object)->setupFrame(0);
                }
            }
        }
        mState = PARTY_STATE_EQUIP_INPUT;
    }
}

// A message waits for A or B.
void CPartyStateWin::StateShortcutOpen() {
    const CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 cond;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        cond = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B)) != 0;
    } else {
        cond = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B)) != 0;
    }
    if (cond != 0) {
        mState = PARTY_STATE_WAIT_SHORTCUT;
        mSysWin.close();
    }
}

// To the display of the model alone.
void CPartyStateWin::StateEquipExit() {
    if (mModelDispEquip.IsFadeDone()) {
        mState = PARTY_STATE_EQUIP_DISPLAY_WAIT;
        mModelDispEquip.StartFadeOut();
        mModelDispEquip.ResetView();
    }
}

// The held buttons turn, zoom, fade and move the model; the pressed ones toggle the help or go back.
void CPartyStateWin::StateEquipDisplay() {
    const CPad* pad = cf::CfGameManager::getCurrentPad();
    int shift, reset, depthDown, depthUp, alphaDown, alphaUp, heightA, heightB, help, menu;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        shift = (pad->mHeldButtonFlags >> 25) & 1;
        reset = (pad->mHeldButtonFlags >> 28) & 1;
        depthDown = (pad->mHeldButtonFlags >> 1) & 1;
        depthUp = pad->mHeldButtonFlags & PAD_INPUT_FLAG_LEFT;
        alphaDown = (pad->mHeldButtonFlags >> 17) & 1;
        alphaUp = (pad->mHeldButtonFlags >> 18) & 1;
        heightA = (pad->mHeldButtonFlags >> 2) & 1;
        heightB = (pad->mHeldButtonFlags >> 3) & 1;
        help = (pad->mPressedButtonFlags >> 9) & 1;
        menu = ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) |
                (pad->mPressedButtonFlags & PAD_INPUT_FLAG_MINUS)) != 0;
    } else {
        shift = (pad->mHeldButtonFlags >> 11) & 1;
        reset = (pad->mHeldButtonFlags >> 12) & 1;
        depthDown = (pad->mHeldButtonFlags >> 4) & 1;
        depthUp = (pad->mHeldButtonFlags >> 5) & 1;
        alphaDown = pad->mHeldButtonFlags & PAD_INPUT_FLAG_LEFT;
        alphaUp = (pad->mHeldButtonFlags >> 1) & 1;
        heightA = (pad->mHeldButtonFlags >> 2) & 1;
        heightB = (pad->mHeldButtonFlags >> 3) & 1;
        help = (pad->mPressedButtonFlags >> 9) & 1;
        menu = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_B | PAD_INPUT_FLAG_1)) != 0;
    }

    if (cf::CfGameManager::isClassicController(-1) != 0) {
        if (reset) {
            mModelDispEquip.ResetView();
        } else if (depthDown) {
            mModelDispEquip.MoveCameraNear();
        } else if (depthUp) {
            mModelDispEquip.MoveCameraFar();
        } else if (alphaDown) {
            mModelDispEquip.TurnModelMinus();
        } else if (alphaUp) {
            mModelDispEquip.TurnModelPlus();
        } else if (heightA) {
            mModelDispEquip.MoveCameraUp();
        } else if (heightB) {
            mModelDispEquip.MoveCameraDown();
        } else if (help) {
            mTitleHelp.setActive(mTitleHelp.isActive() ? 0 : 1);
            if (mTitleHelp.isActive() != 0) {
                playUISound(0xd);
            } else {
                playUISound(0xe);
            }
        } else if (menu) {
            mState = PARTY_STATE_EQUIP_MENU_OPEN;
            mModelDispEquip.StartFadeIn();
            playUISound(0x2);
        }
        mTitleHelp.layoutHelpRow(0x2f);
    } else if (shift) {
        mTitleHelp.layoutHelpRow(0x2d);
        if (reset) {
            mModelDispEquip.ResetView();
        } else if (depthDown) {
            mModelDispEquip.MoveCameraNear();
        } else if (depthUp) {
            mModelDispEquip.MoveCameraFar();
        } else if (alphaDown) {
            mModelDispEquip.TurnModelMinus();
        } else if (alphaUp) {
            mModelDispEquip.TurnModelPlus();
        }
    } else {
        if (heightA) {
            mModelDispEquip.MoveCameraDown();
        } else if (heightB) {
            mModelDispEquip.MoveCameraUp();
        } else if (help) {
            mTitleHelp.setActive(mTitleHelp.isActive() ? 0 : 1);
            if (mTitleHelp.isActive() != 0) {
                playUISound(0xd);
            } else {
                playUISound(0xe);
            }
        } else if (menu) {
            mState = PARTY_STATE_EQUIP_MENU_OPEN;
            mModelDispEquip.StartFadeIn();
            playUISound(0x2);
        }
        mTitleHelp.layoutHelpRow(0x2c);
    }
}

void CPartyStateWin::StateEquipMenuOpen() {
    if (mModelDispEquip.IsFadeDone()) {
        mState = PARTY_STATE_MARK_EQUIP_ACTIVE;
        mModelDispEquip.StartFadeOut();
        mModelDispEquip.ResetViewShifted();
    }
}

void CPartyStateWin::StateMarkEquipActive() {
    if (mModelDispEquip.IsFadeDone() != 0) {
        mState = PARTY_STATE_EQUIP_INPUT;
        mTitleHelp.setActive(1);
    }
}

void CPartyStateWin::RefreshTitleHelp() {
    u8 helpRows[] = {0x10, 0x12, 0x11, 0x13};
    u8 val = mPartyState.getHighlightState();
    u32 cfgIsZero = (getGameFlag(FLAG_TUTORIAL_PARTY) == 0);
    if (cfgIsZero || getPartyCount() <= 1) {
        if (val == 0) {
            val = 3;
        }
    }
    mTitleHelp.layoutHelpRow(helpRows[val]);
}

void CPartyStateWin::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (isMenuEnabled() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mPartyState.draw(&drawInfo);
    if (mState < PARTY_STATE_EQUIP_EXIT) {
        mEquipChange.DrawLayouts(&drawInfo);
    }
    mSysWin.drawLayout(&drawInfo);
    mTitleHelp.drawHelp(&drawInfo);
}
