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

/*
 * Constructor (retail unmangled `__ct__CMakeCrystalWin`). Written as a
 * C-ABI global like __ct__CSystemWindow because the retail symbol carries no
 * class-length mangling. Sets the primary + IScnRender sub-vtables, stores
 * the two ctor args, zeroes the scene/thread slots, then constructs the four
 * subobjects (CTitleAHelp/CModelDispMakeCrystal/CMCCrystalBox/CLoad) and
 * clears the two state bytes.
 */
extern "C" CMakeCrystalWin* __ct__CMakeCrystalWin(CMakeCrystalWin* _this, u32 arg4, u32 arg5) {
    _this->field_08 = arg4;
    _this->field_0C = arg5;
    _this->mVtbl = (u32)lbl_eu_80535B70;
    _this->mScnRenderVtbl = (u32)lbl_eu_80535B70 + 0x88;
    _this->mScene = 0;
    _this->mThread = 0;
    __ct__11CTitleAHelpFPcUc(&_this->mTitleAHelp, 0, 0);
    __ct__21CModelDispMakeCrystalFP4CScn(reinterpret_cast<CModelDispMakeCrystal*>(&_this->mModelDispArea[0]), 0);
    __ct__13CMCCrystalBoxFUc(&_this->mCrystalBox, 0);
    __ct__CLoad(&_this->mLoad, 0);
    _this->field_4360 = 0;
    _this->field_4361 = 0;
    return _this;
}

/*
 * Destructor. Written as a free function with an explicit flags parameter
 * (same scheme as CMenuSave's dtor), because callers in CMenuMakeCrystal.cpp
 * still invoke the flat retail name. The four embedded objects are destroyed
 * with real qualified C++ dtor calls in reverse construction order, then
 * conditional operator delete when flags > 0. Qualified calls preserve the
 * direct bl to each subobject dtor.
 */
extern "C" CMakeCrystalWin* __dt__15CMakeCrystalWinFv(CMakeCrystalWin* _this, int flags) {
    if (_this != 0) {
        _this->mLoad.CLoad::~CLoad();
        _this->mCrystalBox.CMCCrystalBox::~CMCCrystalBox();
        reinterpret_cast<CModelDispMakeCrystal*>(&_this->mModelDispArea)->CModelDispMakeCrystal::~CModelDispMakeCrystal();
        _this->mTitleAHelp.CTitleAHelp::~CTitleAHelp();
        if (flags > 0) {
            operator delete(_this);
        }
    }
    return _this;
}

extern "C" void mkCrystalBuildWin(){}

// Retail 0x802147F4: tear down the crystal window. Removes the render
// callback from the owning scene, releases all four subobjects, flags the
// scene bytes, detaches the child work thread's view and clears it.
extern "C" void mkCrystalTeardown(CMakeCrystalWin* self) {
    CDeviceVI::waitForDrawDone();

    CScn* scene = self->mScene;
    if (scene != 0) {
        // The `if (self)` splits mr r4,r30 / beq / addi r4,+0x4 (MWCC idiom
        // for the IScnRender subobject at +0x04).
        IScnRender* render = reinterpret_cast<IScnRender*>(self);
        if (self != 0) {
            render = reinterpret_cast<IScnRender*>(&self->mScnRenderVtbl);
        }
        scene->removeRenderCB(render);
    }

    self->mTitleAHelp.teardown();
    MakeCrystal_CleanupFiles(reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea[0]));
    self->mCrystalBox.teardownCrystalBox();
    CLoadTeardownLayout(&self->mLoad);

    CScn* scene2 = self->mScene;
    if (scene2 != 0) {
        unregisterEffectScene(scene2);
        // Retail re-reads mScene for every byte store (no CSE across the
        // pointer writes).
        self->mScene->unk_3E4 = 1;
        self->mScene->SetRemove();
        self->mScene = 0;
    }

    CWorkThread* thread = self->mThread;
    if (thread != 0) {
        WORK_ID workID = thread->mWorkID;
        CTaskGame* game = CTaskGame::getInstance();
        // CTaskGame+0x6C holds the parent process passed to the ctor (typed
        // CWorkThread* by __ct__9CTaskGameFP5CViewP11CWorkThreadi).
        static_cast<CProc*>(game->unk6C)->pssDetachView(workID);
        self->mThread->wkSetEvent(CWorkThread::EVT_NONE);
        self->mThread = 0;
    }
}


// Retail 0x802148C0: per-frame driver. Runs the state handler for the
// current window state, keeps the child view's rect at the screen size,
// then ticks the four subobjects.
extern "C" void mkCrystalTick(CMakeCrystalWin* self) {
    switch (self->field_4360) {
    case 0: mkCrystalDismissToState1(self); break;
    case 1: mkCrystalToState2Idle(self); break;
    case 2: mkCrystalToState3Box(self); break;
    case 3: mkCrystalSetFlag4361(self); break;
    case 4: mkCrystalToState5Banner(self); break;
    case 5: mkCrystalToState6Box(self); break;
    case 6: mkCrystalToState2Banner(self); break;
    case 7: mkCrystalToState8Box(self); break;
    case 8: mkCrystalToState9Ready(self); break;
    case 9: mkCrystalToStateAReady(self); break;
    case 10: mkCrystalToStateBCharge(self); break;
    case 11: mkCrystalRebuildOnChargeC(self); break;
    }
    if (self->mThread != 0) {
        CPartyStateWinRectSrc* obj =
            reinterpret_cast<CPartyStateWinRectSrc*>(gmCurrentView);
        CPartyStateS16Pair zero;
        zero.x = 0;
        zero.y = 0;
        CPartyStateS16Quad quad;
        reinterpret_cast<CView*>(self->mThread)->setRect(
            *reinterpret_cast<ml::CRect16*>(
                PartyStateWin_BuildS16Quad(&quad, &zero, &obj->mPair1C8)));
    }
    self->mTitleAHelp.updateHelp();
    MakeCrystal_TickAll(reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea[0]));
    self->mCrystalBox.updateCrystalBoxState();
    CLoadUpdateLayout(&self->mLoad);
}

u32 mkCrystalGetFlag4361(void* self) { return ((CMakeCrystalWin*)self)->field_4361; }

// Retail 0x802149C8: returns 0 only when the game is not busy and the crystal
// box is inactive and the window state is a non-zero value below 7.
int CMakeCrystalWin::mkCrystalIsBusyState() {
    if (MenuTutorialIsCreated() != 0) {
        return 1;
    }
    if (this->mCrystalBox.getCrystalBoxSysWin() != 0) {
        return 1;
    }
    u8 state = this->field_4360;
    int result = 1;
    if (state < 7 && state != 0) {
        result = 0;
    }
    return result;
}

u32 mkCrystalGetWord10(void* self) { return (u32)((CMakeCrystalWin*)self)->mScene; }

// Retail 0x80212BE8: when the banner, crystal box and loading overlay are all
// ready, dismiss them, mark the window state as 1 and play the crystal sound.
void mkCrystalDismissToState1(CMakeCrystalWin* self) {
    if (self->mTitleAHelp.isInitialized() != 0) {
        if (self->mCrystalBox.isCrystalBoxReady() != 0) {
            if (CLoadIsLoadReady(&self->mLoad) != 0) {
                self->mTitleAHelp.func_801C412C();
                self->mCrystalBox.openCrystalBox();
                self->field_4360 = 1;
                playUISound(0x6d);
            }
        }
    }
}

// Retail 0x80214AB8: once the title-help banner is idle and the crystal box
// is active, mark the window state as 2.
void mkCrystalToState2Idle(CMakeCrystalWin* self) {
    if (self->mTitleAHelp.func_801C4124() != 0) {
        if (self->mCrystalBox.getCrystalBoxActive() != 0) {
            self->field_4360 = 2;
        }
    }
}

// Retail 0x80214BE8: crystal box browsing. Confirm/cancel move the window
// to state 4/3 once the box settles; the d-pad and page buttons drive the
// box cursor. The banner always shows the box's current action.
void mkCrystalToState3Box(CMakeCrystalWin* self) {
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
            handleCrystalBoxConfirm(&self->mCrystalBox);
            if (self->mCrystalBox.getCrystalBoxActive() == 0) {
                self->mCrystalBox.enterCrystalBoxState8();
                self->field_4360 = 4;
            }
        } else if (cancel != 0) {
            if (self->mCrystalBox.isCrystalBoxBusy() != 0) {
                self->mCrystalBox.advanceCrystalBoxSortMenu(1);
            } else {
                self->mCrystalBox.advanceCrystalBoxSortMenu(1);
                if (self->mCrystalBox.getCrystalBoxActive() == 0) {
                    self->mTitleAHelp.beginClose();
                    self->mCrystalBox.enterCrystalBoxState4();
                    self->field_4360 = 3;
                }
            }
        } else if (prev != 0) {
            self->mCrystalBox.stepCrystalBoxCursorPrev();
        } else if (next != 0) {
            self->mCrystalBox.stepCrystalBoxCursorNext();
        } else if (pageBack != 0) {
            self->mCrystalBox.stepCrystalBoxPageBack();
        } else if (pageFwd != 0) {
            self->mCrystalBox.pageCrystalBoxCursorFwd();
        } else if (sort != 0) {
            self->mCrystalBox.toggleCrystalSortMenu();
        } else if (sysWin != 0) {
            self->mCrystalBox.updateCrystalBoxSysWin();
        } else if (deselect != 0) {
            self->mCrystalBox.deselectCrystalBoxItem();
        }
        int action = self->mCrystalBox.getCrystalBoxAction();
        self->mTitleAHelp.layoutHelpRow((u8)action);
    }
}

// Retail 0x80214D2C: same gate as mkCrystalToState2Idle but flags the secondary
// state byte (field_4361) instead.
void mkCrystalSetFlag4361(CMakeCrystalWin* self) {
    if (self->mTitleAHelp.func_801C4124() != 0) {
        if (self->mCrystalBox.getCrystalBoxActive() != 0) {
            self->field_4361 = 1;
        }
    }
}

// Retail 0x80214D7C: when the crystal box is active, switch the title-help
// banner to mode 0x37 and set the window state to 5.
void mkCrystalToState5Banner(CMakeCrystalWin* self) {
    if (self->mCrystalBox.getCrystalBoxActive() != 0) {
        self->mTitleAHelp.layoutHelpRow(0x37);
        self->field_4360 = 5;
    }
}

// Retail 0x80214EC8: crystal box browsing while choosing crystals to craft.
// Confirm closes the banner and moves to state 7, cancel backs out to state
// 6; the d-pad and page buttons drive the box cursor.
void mkCrystalToState6Box(CMakeCrystalWin* self) {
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
        handleCrystalBoxConfirm(&self->mCrystalBox);
        if (self->mCrystalBox.getCrystalBoxActive() == 0) {
            self->mTitleAHelp.layoutHelpRow(0);
            self->mCrystalBox.enterCrystalBoxState6();
            self->field_4360 = 7;
        }
    } else if (cancel != 0) {
        self->mCrystalBox.advanceCrystalBoxSortMenu(1);
        if (self->mCrystalBox.getCrystalBoxActive() == 0) {
            self->mCrystalBox.enterCrystalBoxState13();
            self->field_4360 = 6;
        }
    } else if (prev != 0) {
        self->mCrystalBox.stepCrystalBoxCursorPrev();
    } else if (next != 0) {
        self->mCrystalBox.stepCrystalBoxCursorNext();
    } else if (pageBack != 0) {
        self->mCrystalBox.stepCrystalBoxPageBack();
    } else if (pageFwd != 0) {
        self->mCrystalBox.pageCrystalBoxCursorFwd();
    }
}

// Retail 0x80214F58: same gate as mkCrystalToState5Banner but with banner mode 0x34
// and window state 2.
void mkCrystalToState2Banner(CMakeCrystalWin* self) {
    if (self->mCrystalBox.getCrystalBoxActive() != 0) {
        self->mTitleAHelp.layoutHelpRow(0x34);
        self->field_4360 = 2;
    }
}

// Retail 0x80214FA4: once the title-help banner is idle and the crystal box
// is active, sync the crystal cursor, update the display selection, and show
// the load overlay when either selection index reaches 3.
void mkCrystalToState8Box(CMakeCrystalWin* self) {
    if (self->mTitleAHelp.func_801C4124() != 0) {
        if (self->mCrystalBox.getCrystalBoxActive() != 0) {
            self->mCrystalBox.teardownCrystalBox();
            u32 cursor = (u32)self->mCrystalBox.rebuildCrystalBoxSelTable();
            reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea[0])->setCrystalCursor(cursor);

            u8 a = self->mCrystalBox.getCrystalBoxKindA();
            u8 b = self->mCrystalBox.getCrystalBoxKindB();
            MakeCrystal_UnlinkFileSlot(reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea[0]), a, b);
            if ((u32)a >= 3 || (u32)b >= 3) {
                CLoadStartFadeInStep(&self->mLoad);
            }
            self->field_4360 = 8;
        }
    }
}


// Retail 0x80215058: when the model display is ready, show it, advance the
// loading overlay animation, and set the window state to 9.
void mkCrystalToState9Ready(CMakeCrystalWin* self) {
    if (MakeCrystal_CheckReady(reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea)) != 0) {
        MakeCrystal_StartCharge(reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea));
        CLoadStartRetryStep(&self->mLoad);
        self->field_4360 = 9;
    }
}

// Retail 0x802150A8: once the title-help banner is idle and the model
// display is ready, mark the window state as 0xa.
void mkCrystalToStateAReady(CMakeCrystalWin* self) {
    if (self->mTitleAHelp.func_801C4124() != 0) {
        if (reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea)->getCrystalStateA() != 0) {
            self->field_4360 = 0xa;
        }
    }
}

// Retail 0x802150F8: when the model display is charging (state B), flag the
// window as 0xb and start the banner; always forward the display mode to the
// banner afterwards.
void mkCrystalToStateBCharge(CMakeCrystalWin* self) {
    if (reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea)->getCrystalStateB() != 0) {
        self->field_4360 = 0xb;
        self->mTitleAHelp.beginClose();
    }
    int mode = MakeCrystal_GetPromptState(reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea));
    self->mTitleAHelp.layoutHelpRow((u8)mode);
}

// Retail 0x80215158: when the title-help banner is idle and the crystal
// model display is charging (state C), rebuild the crystal box and model
// display from stack temps and start the banner; otherwise flag the window
// as not ready.
void mkCrystalRebuildOnChargeC(CMakeCrystalWin* self) {
    if (self->mTitleAHelp.func_801C4124() != 0) {
        if (reinterpret_cast<CModelDispMakeCrystal*>(&self->mModelDispArea[0])->getCrystalStateC() != 0) {
            self->field_4360 = 0;
            MakeCrystal_CleanupFiles(reinterpret_cast<CModelDispMakeCrystal*>(self->mModelDispArea));

            // Rebuild the crystal box
            // MWCC assigns stack slots in reverse declaration order, so the
            // CModelDispMakeCrystal temp (retail +0x8) is declared last.
            u8 boxTemp[0x1508];    // CMCCrystalBox temp at +0x2DE0
            u8 dispTemp[0x2DD8];   // CModelDispMakeCrystal temp at +0x8
            __ct__13CMCCrystalBoxFUc(reinterpret_cast<CMCCrystalBox*>(boxTemp), 0);
            MakeCrystalCopyBox(&self->mCrystalBox, reinterpret_cast<const CMCCrystalBox*>(boxTemp));
            reinterpret_cast<CMCCrystalBox*>(boxTemp)->CMCCrystalBox::~CMCCrystalBox();
            self->mCrystalBox.initCrystalBoxResources();

            // Rebuild the model display the same way (temp constructed with
            // the owning scene, copied in, destroyed).
            __ct__21CModelDispMakeCrystalFP4CScn(reinterpret_cast<CModelDispMakeCrystal*>(dispTemp), self->mScene);
            MakeCrystalCopyDispArea(&self->mModelDispArea[0], &dispTemp[0]);
            reinterpret_cast<CModelDispMakeCrystal*>(dispTemp)->CModelDispMakeCrystal::~CModelDispMakeCrystal();
            MakeCrystal_InitFiles(reinterpret_cast<CModelDispMakeCrystal*>(self->mModelDispArea));
            self->mTitleAHelp.layoutHelpRow(0x30);
        } else {
            self->field_4361 = 1;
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
    MakeCrystal_DrawAll(reinterpret_cast<CModelDispMakeCrystal*>(&mModelDispArea[0]), &drawInfo);
    mCrystalBox.drawCrystalBox(&drawInfo);
    CLoadDrawIfVisible(&mLoad, &drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

void cbRenderBefore__15CMakeCrystalWinFP4CScn(void*);

void mkCrystalRenderBeforeThunk(void* self) { ((void(*)(void*))cbRenderBefore__15CMakeCrystalWinFP4CScn)((char*)self - 0x4); }

void mkCrystalDtorThunk04(void* self) { ((void(*)(void*))__dt__15CMakeCrystalWinFv)((char*)self - 0x4); }
