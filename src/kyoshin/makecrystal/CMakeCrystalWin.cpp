
#include "monolib.mch"
#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/makecrystal/CMakeCrystalWin.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CPartyStateWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CTaskManager.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/CTaskGameEff.hpp"

CMakeCrystalWin::CMakeCrystalWin(CMenuMakeCrystal* menu, CScn* menuScene)
    : mMenu(menu), mMenuScene(menuScene), mScene(nullptr), mView(nullptr), mTitleAHelp(nullptr, 0), mModelDisp(nullptr),
      mCrystalBox(0), mLoad(0) {
    mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS;
    mFinished = 0;
}

CMakeCrystalWin::~CMakeCrystalWin() {}

// Opens the window's view and scene, then builds the title help, crystal box, model
// display and loading overlay.
void CMakeCrystalWin::mkCrystalBuildWin() {
    mView = CTaskGame::getInstance()->getThread()->pssCreateView("CMakeCrystalWin", CTaskGame::getInstance()->getView(), 0);
    mView->setRect(cf::CfGameManager::getMainView()->getRect());
    mView->setClearColor(ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mView->setColorClear(false);

    ScnInitParam param(mMenuScene, 20.0f, 0x20, 0x20, 8);
    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), "CMakeCrystalScn", 0xD0000, mtl::MemManager::getHandleMEM2(), &param);
    mScene->swapViewParam(mView, 0);
    mScene->mVirtualLight->initLights2();
    CTaskGameEff::registerScene(mScene);

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_crystal", "info", 1), 0x30);
    mTitleAHelp.load();
    mCrystalBox = CMCCrystalBox(0);
    mCrystalBox.initCrystalBoxResources();
    mModelDisp = CModelDispMakeCrystal(mScene);
    mModelDisp.InitFiles();
    mLoad = CLoad(1);
    mLoad.beginFileRequest();
    mScene->addRenderCB(this, 0xd, 0);
}

// Closes the crystal window: removes the render callback from the scene, releases the
// four parts, and detaches and clears the child work thread's view.
void CMakeCrystalWin::mkCrystalTeardown() {
    CDeviceVI::waitForDrawDone();

    CScn* scene = mScene;
    if (scene != nullptr) {
        scene->removeRenderCB(this);
    }

    mTitleAHelp.teardown();
    mModelDisp.CleanupFiles();
    mCrystalBox.teardownCrystalBox();
    mLoad.teardownLayout();

    CScn* scene2 = mScene;
    if (scene2 != nullptr) {
        CTaskGameEff::unregisterScene(scene2);
        mScene->mStopped = 1;
        mScene->SetRemove();
        mScene = nullptr;
    }

    CView* view = mView;
    if (view != nullptr) {
        WORK_ID workID = view->mWorkID;
        CTaskGame* game = CTaskGame::getInstance();
        game->mThread->pssDetachView(workID);
        mView->wkSetEvent(CWorkThread::EVT_NONE);
        mView = nullptr;
    }
}

// Runs the current state, then updates the view and the parts.
void CMakeCrystalWin::mkCrystalTick() {
    switch (mState) {
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS: mkCrystalDismissToState1(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_IDLE: mkCrystalToState2Idle(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT: mkCrystalToState3Box(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_FINISH: mkCrystalFinish(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_CLOSE: mkCrystalToState5Banner(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CHARGE: mkCrystalToState6Box(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_REOPEN: mkCrystalToState2Banner(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW: mkCrystalToState8Box(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_READY: mkCrystalToState9Ready(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_START: mkCrystalToStateAReady(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_A: mkCrystalToStateBCharge(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_B: mkCrystalRebuildOnChargeC(); break;
    }
    if (mView != nullptr) {
        mView->setRect(ml::CRect16(ml::CPnt16(0, 0), gmCurrentView->mRectData.mViewSize));
    }
    mTitleAHelp.updateHelp();
    mModelDisp.TickAll();
    mCrystalBox.updateCrystalBoxState();
    mLoad.updateLayout();
}

bool CMakeCrystalWin::isFinished() { return mFinished; }

// Returns 0 only when the game is not busy, the crystal box is inactive and the window
// state is between 1 and 6.
int CMakeCrystalWin::mkCrystalIsBusyState() {
    if (CMenuTutorial::isCreated() != 0) {
        return 1;
    }
    if (mCrystalBox.getCrystalBoxSysWin() != 0) {
        return 1;
    }
    u8 state = mState;
    int result = 1;
    if (state < CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW &&
        state != CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS) {
        result = 0;
    }
    return result;
}

CScn* CMakeCrystalWin::getScene() { return mScene; }

// When the banner, crystal box and loading overlay are all ready, dismisses them, goes
// to state 1 and plays the crystal sound.
void CMakeCrystalWin::mkCrystalDismissToState1() {
    if (mTitleAHelp.isInitialized() != 0) {
        if (mCrystalBox.isCrystalBoxReady() != 0) {
            if (mLoad.isLoadReady() != 0) {
                mTitleAHelp.beginOpen();
                mCrystalBox.openCrystalBox();
                mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_IDLE;
                playUISound(0x6d);
            }
        }
    }
}

// State 1: once the title help banner is idle and the crystal box is active, goes to
// state 2.
void CMakeCrystalWin::mkCrystalToState2Idle() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
        }
    }
}

// Crystal box browsing. Confirm and cancel move the window to state 4 or 3 once the
// box settles. The d-pad and page buttons drive the box cursor. The banner always
// shows the box's current action.
void CMakeCrystalWin::mkCrystalToState3Box() {
    if (CMenuTutorial::isCreated() == 0) {
        cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        int confirm;
        int cancel;
        int prev;
        int next;
        int deselect;
        int pageBack;
        int pageFwd;
        int sort;
        int sysWin;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            u32 buttons = pad->mTurboPressButtonFlags;
            confirm = (pad->mPad.mPressedButtonFlags >> 21) & 1;
            cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
            prev = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            next = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
            pageBack = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
            pageFwd = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
            sysWin = (pad->mPad.mPressedButtonFlags >> 9) & 1;
            deselect = (pad->mPad.mPressedButtonFlags >> 10) & 1;
        } else {
            u32 buttons = pad->mTurboPressButtonFlags;
            confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
            cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
            prev = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            next = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
            pageBack = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
            pageFwd = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
            sysWin = (pad->mPad.mPressedButtonFlags >> 9) & 1;
            deselect = (pad->mPad.mPressedButtonFlags >> 6) & 1;
        }

        if (confirm != 0) {
            mCrystalBox.handleCrystalBoxConfirm();
            if (mCrystalBox.getCrystalBoxActive() == 0) {
                mCrystalBox.openPairSelect();
                mState = 4;
            }
        } else if (cancel != 0) {
            if (mCrystalBox.isCrystalBoxBusy() != 0) {
                mCrystalBox.cancelCrystalBox(1);
            } else {
                mCrystalBox.cancelCrystalBox(1);
                if (mCrystalBox.getCrystalBoxActive() == 0) {
                    mTitleAHelp.beginClose();
                    mCrystalBox.closeCrystalBox();
                    mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_FINISH;
                }
            }
        } else if (prev != 0) {
            mCrystalBox.stepCrystalBoxCursorPrev();
        } else if (next != 0) {
            mCrystalBox.stepCrystalBoxCursorNext();
        } else if (pageBack != 0) {
            mCrystalBox.stepCrystalBoxPageBack();
        } else if (pageFwd != 0) {
            mCrystalBox.pageCrystalBoxCursorFwd();
        } else if (sort != 0) {
            mCrystalBox.toggleCrystalSortMenu();
        } else if (sysWin != 0) {
            mCrystalBox.showSkillHelp();
        } else if (deselect != 0) {
            mCrystalBox.deselectCrystalBoxItem();
        }
        int action = mCrystalBox.getCrystalBoxAction();
        mTitleAHelp.layoutHelpRow((u8)action);
    }
}

// Once the title help banner is idle and the crystal box is active, sets mFinished.
void CMakeCrystalWin::mkCrystalFinish() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mFinished = 1;
        }
    }
}

// When the crystal box is active, switches the title help banner to mode 0x37 and goes
// to state 5.
void CMakeCrystalWin::mkCrystalToState5Banner() {
    if (mCrystalBox.getCrystalBoxActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x37);
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CHARGE;
    }
}

// Crystal box browsing while choosing crystals to craft. Confirm closes the banner and
// goes to state 7, cancel backs out to state 6. The d-pad and page buttons drive the
// box cursor.
void CMakeCrystalWin::mkCrystalToState6Box() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int cancel;
    int confirm;
    int prev;
    int next;
    int pageBack;
    int pageFwd;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 buttons = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        prev = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        next = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
        pageBack = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (pressed >> 21) & 1;
        pageFwd = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pressed >> 22) & 1;
    } else {
        u32 buttons = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        prev = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        next = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
        pageBack = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (pressed >> 4) & 1;
        pageFwd = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pressed >> 5) & 1;
    }

    if (confirm != 0) {
        mCrystalBox.handleCrystalBoxConfirm();
        if (mCrystalBox.getCrystalBoxActive() == 0) {
            mTitleAHelp.layoutHelpRow(0);
            mCrystalBox.leaveCrystalBox();
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW;
        }
    } else if (cancel != 0) {
        mCrystalBox.cancelCrystalBox(1);
        if (mCrystalBox.getCrystalBoxActive() == 0) {
            mCrystalBox.closePairSelect();
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_REOPEN;
        }
    } else if (prev != 0) {
        mCrystalBox.stepCrystalBoxCursorPrev();
    } else if (next != 0) {
        mCrystalBox.stepCrystalBoxCursorNext();
    } else if (pageBack != 0) {
        mCrystalBox.stepCrystalBoxPageBack();
    } else if (pageFwd != 0) {
        mCrystalBox.pageCrystalBoxCursorFwd();
    }
}

// When the crystal box is active, switches the banner to mode 0x34 and goes to state
// 2.
void CMakeCrystalWin::mkCrystalToState2Banner() {
    if (mCrystalBox.getCrystalBoxActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x34);
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
    }
}

// Once the title help banner is idle and the crystal box is active, syncs the crystal
// cursor, updates the display selection, and shows the loading overlay when either
// selection index reaches 3.
void CMakeCrystalWin::mkCrystalToState8Box() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mCrystalBox.teardownCrystalBox();
            mModelDisp.setEntries(mCrystalBox.rebuildCrystalBoxSelTable());

            u8 a = mCrystalBox.getMainMember();
            u8 b = mCrystalBox.getPartner();
            mModelDisp.SetMembers(a, b);
            if ((u32)a >= 3 || (u32)b >= 3) {
                mLoad.startFadeInStep();
            }
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_READY;
        }
    }
}

// When the model display is ready, shows it, advances the loading overlay animation
// and goes to state 9.
void CMakeCrystalWin::mkCrystalToState9Ready() {
    if (mModelDisp.IsReady() != 0) {
        mModelDisp.Start();
        mLoad.startRetryStep();
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_START;
    }
}

// Once the title help banner is idle and the model display is ready, goes to state 10.
void CMakeCrystalWin::mkCrystalToStateAReady() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mModelDisp.isIdle() != 0) {
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_A;
        }
    }
}

// When the model display is charging, goes to state 11 and starts the banner. The
// banner always follows the display mode.
void CMakeCrystalWin::mkCrystalToStateBCharge() {
    if (mModelDisp.isEnded() != 0) {
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_B;
        mTitleAHelp.beginClose();
    }
    int mode = mModelDisp.GetKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)mode);
}

// When the title help banner is idle and the model display has finished charging,
// rebuilds the crystal box and the model display and starts the banner. Otherwise
// marks the window as not ready.
void CMakeCrystalWin::mkCrystalRebuildOnChargeC() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mModelDisp.isAgain() != 0) {
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS;
            mModelDisp.CleanupFiles();

            mCrystalBox = CMCCrystalBox(0);
            mCrystalBox.initCrystalBoxResources();
            mModelDisp = CModelDispMakeCrystal(mScene);
            mModelDisp.InitFiles();
            mTitleAHelp.layoutHelpRow(0x30);
        } else {
            mFinished = 1;
        }
    }
}

// Draws the four parts of the window.
void CMakeCrystalWin::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mModelDisp.DrawAll(&drawInfo);
    mCrystalBox.drawCrystalBox(&drawInfo);
    mLoad.drawIfVisible(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}
