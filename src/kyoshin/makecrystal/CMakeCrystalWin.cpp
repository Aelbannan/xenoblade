#define IWORK_EVENT_INLINE_DTOR

// Auto-scaffolded catalog TU for kyoshin/makecrystal/CMakeCrystalWin
// Replace stubs with high-level C/C++ during decomp.

// NOTE: do not include kyoshin/harness_catalog.hpp here - its CTaskGameEff ->
// CfGameManager chain declares ::cf::CfBdat::spBtlPcListFileData as void*, which conflicts with
// the char* declaration in CMCCrystalBox.hpp. Nothing in this TU needs it.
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

CMakeCrystalWin::CMakeCrystalWin(u32 arg4, u32 arg5)
    : field_08(arg4), field_0C(arg5), mScene(0), mThread(0), mTitleAHelp(0, 0), mModelDisp(0),
      mCrystalBox(0), mLoad(0) {
    field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS;
    field_4361 = 0;
}

CMakeCrystalWin::~CMakeCrystalWin() {}

extern "C" void mkCrystalBuildWin(){}

// Retail 0x802147F4: tear down the crystal window. Removes the render
// callback from the owning scene, releases all four subobjects, flags the
// scene bytes, detaches the child work thread's view and clears it.
extern "C" void mkCrystalTeardown(CMakeCrystalWin* win) {
    CDeviceVI::waitForDrawDone();

    CScn* scene = win->mScene;
    if (scene != 0) {
        // The `if (win)` splits mr r4,r30 / beq / addi r4,+0x4 (MWCC idiom
        // for the IScnRender subobject at +0x04).
        scene->removeRenderCB(win);
    }

    win->mTitleAHelp.teardown();
    win->mModelDisp.CleanupFiles();
    win->mCrystalBox.teardownCrystalBox();
    CLoadTeardownLayout(&win->mLoad);

    CScn* scene2 = win->mScene;
    if (scene2 != 0) {
        unregisterEffectScene(scene2);
        // Retail re-reads mScene for every byte store (no CSE across the
        // pointer writes).
        win->mScene->unk_3E4 = 1;
        win->mScene->SetRemove();
        win->mScene = 0;
    }

    CWorkThread* thread = win->mThread;
    if (thread != 0) {
        WORK_ID workID = thread->mWorkID;
        CTaskGame* game = CTaskGame::getInstance();
        // CTaskGame+0x6C holds the parent process passed to the ctor (typed
        // CWorkThread* by __ct__9CTaskGameFP5CViewP11CWorkThreadi).
        static_cast<CProc*>(game->unk6C)->pssDetachView(workID);
        win->mThread->wkSetEvent(CWorkThread::EVT_NONE);
        win->mThread = 0;
    }
}


// Retail 0x802148C0: per-frame driver. Runs the state handler for the
// current window state, keeps the child view's rect at the screen size,
// then ticks the four subobjects.
extern "C" void mkCrystalTick(CMakeCrystalWin* win) {
    switch (win->field_4360) {
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS: mkCrystalDismissToState1(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_IDLE: mkCrystalToState2Idle(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT: mkCrystalToState3Box(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_FLAG4361: mkCrystalSetFlag4361(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_CLOSE: mkCrystalToState5Banner(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CHARGE: mkCrystalToState6Box(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_REOPEN: mkCrystalToState2Banner(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW: mkCrystalToState8Box(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_READY: mkCrystalToState9Ready(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_START: mkCrystalToStateAReady(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_A: mkCrystalToStateBCharge(win); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_B: mkCrystalRebuildOnChargeC(win); break;
    }
    if (win->mThread != 0) {
        CPartyStateWinRectSrc* obj =
            reinterpret_cast<CPartyStateWinRectSrc*>(gmCurrentView);
        CPartyStateS16Pair zero;
        zero.x = 0;
        zero.y = 0;
        CPartyStateS16Quad quad;
        reinterpret_cast<CView*>(win->mThread)->setRect(
            *reinterpret_cast<ml::CRect16*>(
                PartyStateWin_BuildS16Quad(&quad, &zero, &obj->mPair1C8)));
    }
    win->mTitleAHelp.updateHelp();
    win->mModelDisp.TickAll();
    win->mCrystalBox.updateCrystalBoxState();
    CLoadUpdateLayout(&win->mLoad);
}

u32 mkCrystalGetFlag4361(void* win) { return ((CMakeCrystalWin*)win)->field_4361; }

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

u32 mkCrystalGetWord10(void* win) { return (u32)((CMakeCrystalWin*)win)->mScene; }

// Retail 0x80212BE8: when the banner, crystal box and loading overlay are all
// ready, dismiss them, mark the window state as 1 and play the crystal sound.
void mkCrystalDismissToState1(CMakeCrystalWin* win) {
    if (win->mTitleAHelp.isInitialized() != 0) {
        if (win->mCrystalBox.isCrystalBoxReady() != 0) {
            if (CLoadIsLoadReady(&win->mLoad) != 0) {
                win->mTitleAHelp.func_801C412C();
                win->mCrystalBox.openCrystalBox();
                win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_IDLE;
                playUISound(0x6d);
            }
        }
    }
}

// Retail 0x80214AB8: once the title-help banner is idle and the crystal box
// is active, mark the window state as 2.
void mkCrystalToState2Idle(CMakeCrystalWin* win) {
    if (win->mTitleAHelp.func_801C4124() != 0) {
        if (win->mCrystalBox.getCrystalBoxActive() != 0) {
            win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
        }
    }
}

// Retail 0x80214BE8: crystal box browsing. Confirm/cancel move the window
// to state 4/3 once the box settles; the d-pad and page buttons drive the
// box cursor. The banner always shows the box's current action.
void mkCrystalToState3Box(CMakeCrystalWin* win) {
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
            handleCrystalBoxConfirm(&win->mCrystalBox);
            if (win->mCrystalBox.getCrystalBoxActive() == 0) {
                win->mCrystalBox.enterCrystalBoxState8();
                win->field_4360 = 4;
            }
        } else if (cancel != 0) {
            if (win->mCrystalBox.isCrystalBoxBusy() != 0) {
                win->mCrystalBox.advanceCrystalBoxSortMenu(1);
            } else {
                win->mCrystalBox.advanceCrystalBoxSortMenu(1);
                if (win->mCrystalBox.getCrystalBoxActive() == 0) {
                    win->mTitleAHelp.beginClose();
                    win->mCrystalBox.enterCrystalBoxState4();
                    win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_FLAG4361;
                }
            }
        } else if (prev != 0) {
            win->mCrystalBox.stepCrystalBoxCursorPrev();
        } else if (next != 0) {
            win->mCrystalBox.stepCrystalBoxCursorNext();
        } else if (pageBack != 0) {
            win->mCrystalBox.stepCrystalBoxPageBack();
        } else if (pageFwd != 0) {
            win->mCrystalBox.pageCrystalBoxCursorFwd();
        } else if (sort != 0) {
            win->mCrystalBox.toggleCrystalSortMenu();
        } else if (sysWin != 0) {
            win->mCrystalBox.updateCrystalBoxSysWin();
        } else if (deselect != 0) {
            win->mCrystalBox.deselectCrystalBoxItem();
        }
        int action = win->mCrystalBox.getCrystalBoxAction();
        win->mTitleAHelp.layoutHelpRow((u8)action);
    }
}

// Retail 0x80214D2C: same gate as mkCrystalToState2Idle but flags the secondary
// state byte (field_4361) instead.
void mkCrystalSetFlag4361(CMakeCrystalWin* win) {
    if (win->mTitleAHelp.func_801C4124() != 0) {
        if (win->mCrystalBox.getCrystalBoxActive() != 0) {
            win->field_4361 = 1;
        }
    }
}

// Retail 0x80214D7C: when the crystal box is active, switch the title-help
// banner to mode 0x37 and set the window state to 5.
void mkCrystalToState5Banner(CMakeCrystalWin* win) {
    if (win->mCrystalBox.getCrystalBoxActive() != 0) {
        win->mTitleAHelp.layoutHelpRow(0x37);
        win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CHARGE;
    }
}

// Retail 0x80214EC8: crystal box browsing while choosing crystals to craft.
// Confirm closes the banner and moves to state 7, cancel backs out to state
// 6; the d-pad and page buttons drive the box cursor.
void mkCrystalToState6Box(CMakeCrystalWin* win) {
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
        handleCrystalBoxConfirm(&win->mCrystalBox);
        if (win->mCrystalBox.getCrystalBoxActive() == 0) {
            win->mTitleAHelp.layoutHelpRow(0);
            win->mCrystalBox.enterCrystalBoxState6();
            win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_SHOW;
        }
    } else if (cancel != 0) {
        win->mCrystalBox.advanceCrystalBoxSortMenu(1);
        if (win->mCrystalBox.getCrystalBoxActive() == 0) {
            win->mCrystalBox.enterCrystalBoxState13();
            win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BANNER_REOPEN;
        }
    } else if (prev != 0) {
        win->mCrystalBox.stepCrystalBoxCursorPrev();
    } else if (next != 0) {
        win->mCrystalBox.stepCrystalBoxCursorNext();
    } else if (pageBack != 0) {
        win->mCrystalBox.stepCrystalBoxPageBack();
    } else if (pageFwd != 0) {
        win->mCrystalBox.pageCrystalBoxCursorFwd();
    }
}

// Retail 0x80214F58: same gate as mkCrystalToState5Banner but with banner mode 0x34
// and window state 2.
void mkCrystalToState2Banner(CMakeCrystalWin* win) {
    if (win->mCrystalBox.getCrystalBoxActive() != 0) {
        win->mTitleAHelp.layoutHelpRow(0x34);
        win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
    }
}

// Retail 0x80214FA4: once the title-help banner is idle and the crystal box
// is active, sync the crystal cursor, update the display selection, and show
// the load overlay when either selection index reaches 3.
void mkCrystalToState8Box(CMakeCrystalWin* win) {
    if (win->mTitleAHelp.func_801C4124() != 0) {
        if (win->mCrystalBox.getCrystalBoxActive() != 0) {
            win->mCrystalBox.teardownCrystalBox();
            u32 cursor = (u32)win->mCrystalBox.rebuildCrystalBoxSelTable();
            win->mModelDisp.setCrystalCursor(cursor);

            u8 a = win->mCrystalBox.getCrystalBoxKindA();
            u8 b = win->mCrystalBox.getCrystalBoxKindB();
            win->mModelDisp.UnlinkFileSlot(a, b);
            if ((u32)a >= 3 || (u32)b >= 3) {
                CLoadStartFadeInStep(&win->mLoad);
            }
            win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_READY;
        }
    }
}


// Retail 0x80215058: when the model display is ready, show it, advance the
// loading overlay animation, and set the window state to 9.
void mkCrystalToState9Ready(CMakeCrystalWin* win) {
    if (win->mModelDisp.CheckReady() != 0) {
        win->mModelDisp.StartCharge();
        CLoadStartRetryStep(&win->mLoad);
        win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_START;
    }
}

// Retail 0x802150A8: once the title-help banner is idle and the model
// display is ready, mark the window state as 0xa.
void mkCrystalToStateAReady(CMakeCrystalWin* win) {
    if (win->mTitleAHelp.func_801C4124() != 0) {
        if (win->mModelDisp.getCrystalStateA() != 0) {
            win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_A;
        }
    }
}

// Retail 0x802150F8: when the model display is charging (state B), flag the
// window as 0xb and start the banner; always forward the display mode to the
// banner afterwards.
void mkCrystalToStateBCharge(CMakeCrystalWin* win) {
    if (win->mModelDisp.getCrystalStateB() != 0) {
        win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CHARGE_B;
        win->mTitleAHelp.beginClose();
    }
    int mode = win->mModelDisp.GetPromptState();
    win->mTitleAHelp.layoutHelpRow((u8)mode);
}

// Retail 0x80215158: when the title-help banner is idle and the crystal
// model display is charging (state C), rebuild the crystal box and model
// display from stack temps and start the banner; otherwise flag the window
// as not ready.
void mkCrystalRebuildOnChargeC(CMakeCrystalWin* win) {
    if (win->mTitleAHelp.func_801C4124() != 0) {
        if (win->mModelDisp.getCrystalStateC() != 0) {
            win->field_4360 = CMakeCrystalWin::MAKE_CRYSTAL_STATE_DISMISS;
            win->mModelDisp.CleanupFiles();

            // Rebuild the crystal box
            // MWCC assigns stack slots in reverse declaration order, so the
            // CModelDispMakeCrystal temp (retail +0x8) is declared last.
            u8 boxTemp[0x1508];    // CMCCrystalBox temp at +0x2DE0
            u8 dispTemp[0x2DD8];   // CModelDispMakeCrystal temp at +0x8
            __ct__13CMCCrystalBoxFUc(reinterpret_cast<CMCCrystalBox*>(boxTemp), 0);
            win->mCrystalBox = *reinterpret_cast<const CMCCrystalBox*>(boxTemp);
            reinterpret_cast<CMCCrystalBox*>(boxTemp)->CMCCrystalBox::~CMCCrystalBox();
            win->mCrystalBox.initCrystalBoxResources();

            // Rebuild the model display the same way (temp constructed with
            // the owning scene, copied in, destroyed).
            __ct__21CModelDispMakeCrystalFP4CScn(reinterpret_cast<CModelDispMakeCrystal*>(dispTemp), win->mScene);
            win->mModelDisp = *reinterpret_cast<const CModelDispMakeCrystal*>(dispTemp);
            reinterpret_cast<CModelDispMakeCrystal*>(dispTemp)->CModelDispMakeCrystal::~CModelDispMakeCrystal();
            win->mModelDisp.InitFiles();
            win->mTitleAHelp.layoutHelpRow(0x30);
        } else {
            win->field_4361 = 1;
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
    CLoadDrawIfVisible(&mLoad, &drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}
