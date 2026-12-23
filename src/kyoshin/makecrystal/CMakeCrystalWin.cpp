// Auto-scaffolded catalog TU for kyoshin/makecrystal/CMakeCrystalWin
// Replace stubs with high-level C/C++ during decomp.

// NOTE: do not include kyoshin/harness_catalog.hpp here - its CTaskGameEff ->
// CfGameManager chain declares ::cf::CfBdat::spBtlPcListFileData as void*, which conflicts with
// the char* declaration in CMCCrystalBox.hpp. Nothing in this TU needs it.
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

CMakeCrystalWin::CMakeCrystalWin(u32 arg4, u32 arg5)
    : field_08(arg4), field_0C(arg5), mScene(0), mThread(0), mTitleAHelp(0, 0), mModelDisp(0),
      mCrystalBox(0), mLoad(0) {
    field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS;
    field_4361 = 0;
}

CMakeCrystalWin::~CMakeCrystalWin() {}

// Retail 0x80214464 (0x390): opens the window's view and scene, then builds the
// title help, crystal box, model display and loading overlay.
void CMakeCrystalWin::mkCrystalBuildWin() {
    CView* parentView = CTaskGame::getInstance()->unk70;
    mThread = static_cast<CProc*>(CTaskGame::getInstance()->unk6C)->pssCreateView("CMakeCrystalWin", parentView, 0);
    mThread->setRect(gmCurrentView->getRect());
    mThread->setClearColor(ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mThread->setMsgFlag4(false);

    PartyGaugeRecord record(field_0C, 20.0f, 0x20, 0x20, 8);
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), "CMakeCrystalScn", 0xD0000, handle, &record);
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

// Retail 0x802147F4: tear down the crystal window. Removes the render
// callback from the owning scene, releases all four subobjects, flags the
// scene bytes, detaches the child work thread's view and clears it.
void CMakeCrystalWin::mkCrystalTeardown() {
    CDeviceVI::waitForDrawDone();

    CScn* scene = mScene;
    if (scene != 0) {
        // The `if (this)` splits mr r4,r30 / beq / addi r4,+0x4 (MWCC idiom
        // for the IScnRender subobject at +0x04).
        scene->removeRenderCB(this);
    }

    mTitleAHelp.teardown();
    mModelDisp.CleanupFiles();
    mCrystalBox.teardownCrystalBox();
    mLoad.teardownLayout();

    CScn* scene2 = mScene;
    if (scene2 != 0) {
        unregisterEffectScene(scene2);
        // Retail re-reads mScene for every byte store (no CSE across the
        // pointer writes).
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
        static_cast<CProc*>(game->unk6C)->pssDetachView(workID);
        mThread->wkSetEvent(CWorkThread::EVT_NONE);
        mThread = 0;
    }
}


// Retail 0x802148C0: per-frame driver. Runs the state handler for the
// current window state, keeps the child view's rect at the screen size,
// then ticks the four subobjects.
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

// Retail 0x802149C8: returns 0 only when the game is not busy and the crystal
// box is inactive and the window state is a non-zero value below 7.
int CMakeCrystalWin::mkCrystalIsBusyState() {
    if (MenuTutorialIsCreated() != 0) {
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

u32 CMakeCrystalWin::mkCrystalGetWord10() { return (u32)mScene; }

// Retail 0x80212BE8: when the banner, crystal box and loading overlay are all
// ready, dismiss them, mark the window state as 1 and play the crystal sound.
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

// Retail 0x80214AB8: once the title-help banner is idle and the crystal box
// is active, mark the window state as 2.
void CMakeCrystalWin::mkCrystalToState2Idle() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
        }
    }
}

// Retail 0x80214BE8: crystal box browsing. Confirm/cancel move the window
// to state 4/3 once the box settles; the d-pad and page buttons drive the
// box cursor. The banner always shows the box's current action.
void CMakeCrystalWin::mkCrystalToState3Box() {
    if (MenuTutorialIsCreated() == 0) {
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
                mCrystalBox.enterCrystalBoxState8();
                field_4360 = 4;
            }
        } else if (cancel != 0) {
            if (mCrystalBox.isCrystalBoxBusy() != 0) {
                mCrystalBox.advanceCrystalBoxSortMenu(1);
            } else {
                mCrystalBox.advanceCrystalBoxSortMenu(1);
                if (mCrystalBox.getCrystalBoxActive() == 0) {
                    mTitleAHelp.beginClose();
                    mCrystalBox.enterCrystalBoxState4();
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
            mCrystalBox.updateCrystalBoxSysWin();
        } else if (deselect != 0) {
            mCrystalBox.deselectCrystalBoxItem();
        }
        int action = mCrystalBox.getCrystalBoxAction();
        mTitleAHelp.layoutHelpRow((u8)action);
    }
}

// Retail 0x80214D2C: same gate as mkCrystalToState2Idle but flags the secondary
// state byte (field_4361) instead.
void CMakeCrystalWin::mkCrystalSetFlag4361() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            field_4361 = 1;
        }
    }
}

// Retail 0x80214D7C: when the crystal box is active, switch the title-help
// banner to mode 0x37 and set the window state to 5.
void CMakeCrystalWin::mkCrystalToState5Banner() {
    if (mCrystalBox.getCrystalBoxActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x37);
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CHARGE;
    }
}

// Retail 0x80214EC8: crystal box browsing while choosing crystals to craft.
// Confirm closes the banner and moves to state 7, cancel backs out to state
// 6; the d-pad and page buttons drive the box cursor.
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
            mCrystalBox.enterCrystalBoxState6();
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW;
        }
    } else if (cancel != 0) {
        mCrystalBox.advanceCrystalBoxSortMenu(1);
        if (mCrystalBox.getCrystalBoxActive() == 0) {
            mCrystalBox.enterCrystalBoxState13();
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

// Retail 0x80214F58: same gate as mkCrystalToState5Banner but with banner mode 0x34
// and window state 2.
void CMakeCrystalWin::mkCrystalToState2Banner() {
    if (mCrystalBox.getCrystalBoxActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x34);
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
    }
}

// Retail 0x80214FA4: once the title-help banner is idle and the crystal box
// is active, sync the crystal cursor, update the display selection, and show
// the load overlay when either selection index reaches 3.
void CMakeCrystalWin::mkCrystalToState8Box() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mCrystalBox.teardownCrystalBox();
            mModelDisp.setCrystalCursor(mCrystalBox.rebuildCrystalBoxSelTable());

            u8 a = mCrystalBox.getCrystalBoxKindA();
            u8 b = mCrystalBox.getCrystalBoxKindB();
            mModelDisp.UnlinkFileSlot(a, b);
            if ((u32)a >= 3 || (u32)b >= 3) {
                mLoad.startFadeInStep();
            }
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_READY;
        }
    }
}


// Retail 0x80215058: when the model display is ready, show it, advance the
// loading overlay animation, and set the window state to 9.
void CMakeCrystalWin::mkCrystalToState9Ready() {
    if (mModelDisp.CheckReady() != 0) {
        mModelDisp.StartCharge();
        mLoad.startRetryStep();
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_START;
    }
}

// Retail 0x802150A8: once the title-help banner is idle and the model
// display is ready, mark the window state as 0xa.
void CMakeCrystalWin::mkCrystalToStateAReady() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mModelDisp.getCrystalStateA() != 0) {
            field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_A;
        }
    }
}

// Retail 0x802150F8: when the model display is charging (state B), flag the
// window as 0xb and start the banner; always forward the display mode to the
// banner afterwards.
void CMakeCrystalWin::mkCrystalToStateBCharge() {
    if (mModelDisp.getCrystalStateB() != 0) {
        field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_B;
        mTitleAHelp.beginClose();
    }
    int mode = mModelDisp.GetPromptState();
    mTitleAHelp.layoutHelpRow((u8)mode);
}

// Retail 0x80215158: when the title-help banner is idle and the crystal
// model display is charging (state C), rebuild the crystal box and model
// display from stack temps and start the banner; otherwise flag the window
// as not ready.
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
    if (IsMenuState621F0() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mModelDisp.DrawAll(&drawInfo);
    mCrystalBox.drawCrystalBox(&drawInfo);
    mLoad.drawIfVisible(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}
