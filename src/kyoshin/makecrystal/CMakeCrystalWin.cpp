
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

CMakeCrystalWin::CMakeCrystalWin(CMenuMakeCrystal* menu, CScn* menuScene)
    : mMenu(menu), mMenuScene(menuScene), mScene(0), mThread(0), mTitleAHelp(0, 0), mModelDisp(0),
      mCrystalBox(0), mLoad(0) {
    field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS;
    field_4361 = 0;
}

CMakeCrystalWin::~CMakeCrystalWin() {}

// Opens the window's view and scene, then builds the title help, crystal box, model
// display and loading overlay.
void CMakeCrystalWin::mkCrystalBuildWin() {
    mThread = static_cast<CProc*>(CTaskGame::getInstance()->getThread())->pssCreateView("CMakeCrystalWin", CTaskGame::getInstance()->getView(), 0);
    mThread->setRect(cf::CfGameManager::getMainView()->getRect());
    mThread->setClearColor(ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mThread->setMsgFlag4(false);

    ScnInitParam param(mMenuScene, 20.0f, 0x20, 0x20, 8);
    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), "CMakeCrystalScn", 0xD0000, mtl::MemManager::getHandleMEM2(), &param);
    mScene->swapViewParam(mThread, 0);
    mScene->mVirtualLight->initLights2();
    registerEffScene(mScene);

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_crystal", "info", 1), 0x30);
    mTitleAHelp.CTitleAHelp_load();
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
    if (scene != 0) {
        scene->removeRenderCB(this);
    }

    mTitleAHelp.teardown();
    mModelDisp.CleanupFiles();
    mCrystalBox.teardownCrystalBox();
    mLoad.teardownLayout();

    CScn* scene2 = mScene;
    if (scene2 != 0) {
        unregisterEffectScene(scene2);
        mScene->unk_3E4 = 1;
        mScene->SetRemove();
        mScene = 0;
    }

    CView* thread = mThread;
    if (thread != 0) {
        WORK_ID workID = thread->mWorkID;
        CTaskGame* game = CTaskGame::getInstance();
        // CTaskGame+0x6C holds the parent process passed to the ctor (typed
        // CWorkThread* by __ct__9CTaskGameFP5CViewP11CWorkThreadi).
        static_cast<CProc*>(game->mThread)->pssDetachView(workID);
        mThread->wkSetEvent(CWorkThread::EVT_NONE);
        mThread = 0;
    }
}


// Per-frame driver: runs the handler of the current window state, keeps the child
// view's rect at the screen size, then moves the four parts.
void CMakeCrystalWin::mkCrystalTick() {
    switch (field_4360) {
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS: mkCrystalDismissToState1(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_IDLE: mkCrystalToState2Idle(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT: mkCrystalToState3Box(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_FLAG4361: mkCrystalSetFlag4361(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_CLOSE: mkCrystalToState5Banner(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CHARGE: mkCrystalToState6Box(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_REOPEN: mkCrystalToState2Banner(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW: mkCrystalToState8Box(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_READY: mkCrystalToState9Ready(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_START: mkCrystalToStateAReady(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_A: mkCrystalToStateBCharge(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_B: mkCrystalRebuildOnChargeC(); break;
    }
    if (mThread != 0) {
        mThread->setRect(ml::CRect16(ml::CPnt16(0, 0), gmCurrentView->mRectData.mViewSize));
    }
    mTitleAHelp.updateHelp();
    mModelDisp.TickAll();
    mCrystalBox.updateCrystalBoxState();
    mLoad.updateLayout();
}

u32 CMakeCrystalWin::mkCrystalGetFlag4361() { return field_4361; }

// Returns 0 only when the game is not busy, the crystal box is inactive and the window
// state is between 1 and 6.
int CMakeCrystalWin::mkCrystalIsBusyState() {
    if (CMenuTutorial::isCreated() != 0) {
        return 1;
    }
    if (mCrystalBox.getCrystalBoxSysWin() != 0) {
        return 1;
    }
    u8 state = field_4360;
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
                mTitleAHelp.func_801C412C();
                mCrystalBox.openCrystalBox();
                field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_IDLE;
                playUISound(0x6d);
            }
        }
    }
}

// State 1: once the title help banner is idle and the crystal box is active, goes to
// state 2.
void CMakeCrystalWin::mkCrystalToState2Idle() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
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
            prev = (buttons & 0x8004) != 0;
            next = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
            pageBack = (buttons & 0x2001) != 0;
            pageFwd = (buttons & 0x4002) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
            sysWin = (pad->mPad.mPressedButtonFlags >> 9) & 1;
            deselect = (pad->mPad.mPressedButtonFlags >> 10) & 1;
        } else {
            u32 buttons = pad->mTurboPressButtonFlags;
            confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
            cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
            prev = (buttons & 0x8004) != 0;
            next = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
            pageBack = (buttons & 0x2001) != 0;
            pageFwd = (buttons & 0x4002) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
            sysWin = (pad->mPad.mPressedButtonFlags >> 9) & 1;
            deselect = (pad->mPad.mPressedButtonFlags >> 6) & 1;
        }

        if (confirm != 0) {
            mCrystalBox.handleCrystalBoxConfirm();
            if (mCrystalBox.getCrystalBoxActive() == 0) {
                mCrystalBox.openPairSelect();
                field_4360 = 4;
            }
        } else if (cancel != 0) {
            if (mCrystalBox.isCrystalBoxBusy() != 0) {
                mCrystalBox.cancelCrystalBox(1);
            } else {
                mCrystalBox.cancelCrystalBox(1);
                if (mCrystalBox.getCrystalBoxActive() == 0) {
                    mTitleAHelp.beginClose();
                    mCrystalBox.closeCrystalBox();
                    field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_FLAG4361;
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

// Once the title help banner is idle and the crystal box is active, sets field_4361.
void CMakeCrystalWin::mkCrystalSetFlag4361() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            field_4361 = 1;
        }
    }
}

// When the crystal box is active, switches the title help banner to mode 0x37 and goes
// to state 5.
void CMakeCrystalWin::mkCrystalToState5Banner() {
    if (mCrystalBox.getCrystalBoxActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x37);
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CHARGE;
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
        prev = (buttons & 0x8004) != 0;
        next = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
        pageBack = (buttons & 0x2001) != 0;
        confirm = (pressed >> 21) & 1;
        pageFwd = (buttons & 0x4002) != 0;
        cancel = (pressed >> 22) & 1;
    } else {
        u32 buttons = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        prev = (buttons & 0x8004) != 0;
        next = ((buttons & 0x10000) | (buttons & 0x8)) != 0;
        pageBack = (buttons & 0x2001) != 0;
        confirm = (pressed >> 4) & 1;
        pageFwd = (buttons & 0x4002) != 0;
        cancel = (pressed >> 5) & 1;
    }

    if (confirm != 0) {
        mCrystalBox.handleCrystalBoxConfirm();
        if (mCrystalBox.getCrystalBoxActive() == 0) {
            mTitleAHelp.layoutHelpRow(0);
            mCrystalBox.leaveCrystalBox();
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW;
        }
    } else if (cancel != 0) {
        mCrystalBox.cancelCrystalBox(1);
        if (mCrystalBox.getCrystalBoxActive() == 0) {
            mCrystalBox.closePairSelect();
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_REOPEN;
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
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
    }
}

// Once the title help banner is idle and the crystal box is active, syncs the crystal
// cursor, updates the display selection, and shows the loading overlay when either
// selection index reaches 3.
void CMakeCrystalWin::mkCrystalToState8Box() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mCrystalBox.teardownCrystalBox();
            mModelDisp.setCrystalCursor(mCrystalBox.rebuildCrystalBoxSelTable());

            u8 a = mCrystalBox.getMainMember();
            u8 b = mCrystalBox.getPartner();
            mModelDisp.UnlinkFileSlot(a, b);
            if ((u32)a >= 3 || (u32)b >= 3) {
                mLoad.startFadeInStep();
            }
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_READY;
        }
    }
}


// When the model display is ready, shows it, advances the loading overlay animation
// and goes to state 9.
void CMakeCrystalWin::mkCrystalToState9Ready() {
    if (mModelDisp.CheckReady() != 0) {
        mModelDisp.StartCharge();
        mLoad.startRetryStep();
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_START;
    }
}

// Once the title help banner is idle and the model display is ready, goes to state 10.
void CMakeCrystalWin::mkCrystalToStateAReady() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mModelDisp.getCrystalStateA() != 0) {
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_A;
        }
    }
}

// When the model display is charging, goes to state 11 and starts the banner. The
// banner always follows the display mode.
void CMakeCrystalWin::mkCrystalToStateBCharge() {
    if (mModelDisp.getCrystalStateB() != 0) {
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_B;
        mTitleAHelp.beginClose();
    }
    int mode = mModelDisp.GetPromptState();
    mTitleAHelp.layoutHelpRow((u8)mode);
}

// When the title help banner is idle and the model display has finished charging,
// rebuilds the crystal box and the model display and starts the banner. Otherwise
// marks the window as not ready.
void CMakeCrystalWin::mkCrystalRebuildOnChargeC() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mModelDisp.getCrystalStateC() != 0) {
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS;
            mModelDisp.CleanupFiles();

            // Rebuild the crystal box and the model display from fresh
            // temporaries (constructed, copied in, destroyed).
            mCrystalBox = CMCCrystalBox(0);
            mCrystalBox.initCrystalBoxResources();
            mModelDisp = CModelDispMakeCrystal(mScene);
            mModelDisp.InitFiles();
            mTitleAHelp.layoutHelpRow(0x30);
        } else {
            field_4361 = 1;
        }
    }
}


// Render callback: draw the crystal window's four subobjects once the task
// gate is clear. Same guard + stack DrawInfo scheme as
// CSystemWindow::cbRenderBefore.
void CMakeCrystalWin::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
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
