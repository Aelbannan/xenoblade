// Auto-scaffolded catalog TU for kyoshin/menu/CMenuKizunagram
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/CUICfManager.hpp"
#include <types.h>
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr
#include <new>
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuKizunagram.hpp"
#include "kyoshin/CKizunagram.hpp"
#include "kyoshin/CPcKizunagramHelpers.hpp"

#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/core/CPadManager.hpp"   // CPad flag words (getCurrentPad)
#include "kyoshin/cf/CfGameManager.hpp"   // cf::CfGameManager::getCurrentPad
#include "kyoshin/cf/CfPadData.hpp"        // cf::CfPadData layout
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CFade.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

#include "kyoshin/CLoad.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CTaskGameImports.hpp"

// CScn / CTaskGame forward declarations (their full headers pull broken
// monolib umbrella headers; keep the pointers opaque, same scheme as
// CMenuBattleEnd / CMenuMapSelectSC).
class CScn;
class CTaskGame;


// Retail-unmangled callee names (US strips mangling for these func_ helpers);
// declared extern "C" so call sites emit the literal retail reloc names.
// Return types are int (not u8) so callers compare with cmpwi directly
// (no byte mask), matching retail.
// memberized: extern "C" int kizChartOpen(CKizunagram* self);

// (memberized: CFade_FadeIn -> CFade::In; declaration moved into class CFade)

// Additional retail-unmangled callee names for the kizuna-gram screen state
// helpers (same scheme as CMenuMapSelectSC / CMakeCrystalWin). Return types
// are int where retail compares r3 with cmpwi directly (no byte mask);
// kizChartStatus returns int; callers mask its result where retail does.
// memberized: extern "C" int kizChartReady(CKizunagram* self);
// memberized: extern "C" void kizStartChart(CKizunagram* self);




// C++-linkage helper - retail emits the mangled form playUISound__FUl.

// Scene/task-system helpers (retail-unmangled callee names).


// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).

// code_80135FDC helpers (retail-unmangled).

// CTitleAHelp / CFade helpers used by Term / cbRenderBefore (retail strips
// the mangling for these member helpers).
// (memberized: CFade_Unload -> CFade::Unload; declaration moved into class CFade)

// CLoad draw/reset helpers.
extern "C" void CLoadTeardownLayout(CLoad* self);
extern "C" void CLoadDrawIfVisible(CLoad* self, nw4r::lyt::DrawInfo* drawInfo);

// Kizuna-chart sub-object helpers (retail-unmangled; CKizunagram unit).
// memberized: extern "C" void kizOpenWinNop(CKizunagram* self);
// memberized: int kizChartBusy(void* self);
// memberized: extern "C" int kizHasSelFlag(CKizunagram* self);
// memberized: extern "C" void kizToggleHelp(CKizunagram* self);
// memberized: extern "C" void kizCursorDir1(CKizunagram* self);
// memberized: extern "C" void kizCursorDir2(CKizunagram* self);
// memberized: extern "C" void kizCursorDir3(CKizunagram* self);
// memberized: extern "C" void kizCursorDir4(CKizunagram* self);
// CPcKizunagram helpers.
// with cmpwi directly (no byte mask), matching retail.

// Move() per-state helper methods are declared in CMenuKizunagram.hpp.

// Move() per-frame sub-object refresh helpers (retail-unmangled).
// memberized: extern "C" void tickKizMain(CKizunagram* self);
extern "C" void CLoadUpdateLayout(CLoad* self);

// Sound helpers used by Move() (retail-unmangled).
// Declared by kyoshin/CMainMenu.hpp.
extern "C" void ArtsInfo_SetReadyFlag();



// Ctor tail helpers (retail-unmangled).
void CTaskGame_deleteLoad();
void MiniMapSetActiveFlag();

// C++-linkage helper - retail emits the mangled form
// SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo.


// name-guess: 0x806647E0 is the sole CMenuKizunagram singleton slot.
CMenuKizunagram* sKizunaInstance;
extern u32 gmPauseFlags;    // global mode bitfield (bit 0x200000 = kizuna gate)


// ---------------------------------------------------------------------------
// CMenuKizunagram::CMenuKizunagram (us-80258ba4) - constructor with two args:
// `pScene` becomes the scene at 0x5C, `b` the byte at
// 0x21E. The IUICf base (vtables, PMF slots, 0x54/0x55 flags) and the
// IScnRender base are built by the compiler; the CTitleAHelp member is a real
// member. The opaque sub-object regions are constructed by hand in ascending
// address order.
// ---------------------------------------------------------------------------
CMenuKizunagram::CMenuKizunagram(CScn* pScene, int b)
    : mScene(pScene), mTitleAHelp(0, 0), mKizunagram(0), mLoad(0) {

    mState = 0;
    mHelpVisible = 1;
    field_0x21E = (u8)b;
    CTaskGame_deleteLoad();
    MiniMapSetActiveFlag();
}

// ---------------------------------------------------------------------------
// ~CMenuKizunagram (us-80258c90). Opaque sub-objects are torn down by hand in
// reverse construction order; the compiler then destroys mTitleAHelp and the
// IUICf / IScnRender bases.
// ---------------------------------------------------------------------------
CMenuKizunagram::~CMenuKizunagram() {}

void CCharVoiceMan_FlushAll();
void MenuSnd_StopAllSlots_89C88();
void CTaskGame_stopVision();

void CMenuKizunagram::Init() {
    CCharVoiceMan_FlushAll();
    MenuSnd_StopAllSlots_89C88();
    CTaskGame_stopVision();
    cf::CfGameManager::setPresentationFlag(1);
    code80135FDC_postIncByte_64080();

    mFade = CFade();
    mFade.StartLoad();

    mLoad = CLoad(0);
    CLoadBeginFileRequest(&mLoad);

    mKizunagram = CKizunagram(field_0x21E);
    mKizunagram.loadKizBindFiles();

    char* name = BdatTouchStringCell("MNU_relate", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 0);
    mTitleAHelp.CTitleAHelp_load();

    mPcKizunagram = CPcKizunagram();
    KizunagramBeginFileRead(&mPcKizunagram);

    mScene->addRenderCB(this, 0xd, 1);
    mScene->setPauseFlag(0);
}

void CMenuKizunagram::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->setPauseFlag(1);

    mScene->removeRenderCB(this);

    mTitleAHelp.teardown();
    mKizunagram.teardownKizuna();
    KizunagramTerm(&mPcKizunagram);
    CLoadTeardownLayout(&mLoad);
    mFade.Unload();

    sKizunaInstance = 0;
    DecMenuCounter64080();
    if (code80135FDC_getByte_64080() == 0) {
        cf::CfGameManager::setPresentationFlag(0);
    }
    CUICfManager_createQueuedMenus();
}

void CMenuKizunagram::Move() {
    // Gate: when the global mode bit (0x200000) is set, skip the kizuna
    // Move body. The `if (A && B) goto body; goto end; end: return; body:`
    // chain (exit label BEFORE the body label) keeps the body off the
    // fallthrough so MWCC emits retail's branch-over-branch: `bne end` for
    // the first disjunct, `beq body; b end` for the second (MWCC_CASES
    // §&&-gate branch-over-branch).
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() == 0 && (gmPauseFlags & 0x200000) == 0) {
        goto body;
    }
    goto end;
end:
    return;
body:
    // Confirm-press (classic bit 23 / wiimote bit 10) while the screen is
    // active skips the intro: play the SE and jump straight to state 8.
    if (mState != 0) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int bit;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            bit = (pad->mPressedButtonFlags >> 23) & 1;
        } else {
            bit = (pad->mPressedButtonFlags >> 10) & 1;
        }
        if (bit != 0) {
            if (CMainMenu_GetInstancePtr() != 0) {
                ArtsInfo_SetReadyFlag();
            }
            playUISound(6);
            mState = 8;
            mField54 = 1;
        }
    }
    // Per-state helpers (0..10), then per-frame sub-object refresh.
    switch (mState) {
    case 0: KizunagramBeginFadeIn(); break;
    case 1: KizunagramBeginLoadFadeIn(); break;
    case 2: KizunagramConfirmChartAdvance(); break;
    case 3: KizunagramOpenCharWindow(); break;
    case 4: KizunagramDriveChart(); break;
    case 5: KizunagramSetPhaseFlag54(); break;
    case 6: KizunagramAdvanceToPcWin(); break;
    case 7: KizunagramAdvanceToState9(); break;
    case 8: KizunagramHandleCharInput(); break;
    case 9: KizunagramAdvanceToState7(); break;
    case 10: KizunagramReopenCharWindow(); break;
    }
    mTitleAHelp.updateHelp();
    mKizunagram.tickKizMain();
    KizunagramUpdateMainState(&mPcKizunagram);
    CLoadUpdateLayout(&mLoad);
    mFade.Update();
}

void CMenuKizunagram::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mKizunagram.drawKizLayouts(&drawInfo);
    KizunagramDraw(&mPcKizunagram, &drawInfo);
    // Draw the title/help bar once the per-character window is past the
    // opening phase (state >= 8) or when its visibility flag is set.
    if (mHelpVisible != 0 || mState >= 8) {
        mTitleAHelp.drawHelp(&drawInfo);
    }
    mFade.Draw(&drawInfo);
    CLoadDrawIfVisible(&mLoad, &drawInfo);
}

// ---------------------------------------------------------------------------
// KizunagramCreateSingleton (us-802594c8) - create the kizuna-gram singleton: returns 0
// when it already exists, otherwise allocates the object (0x220 bytes),
// constructs it, stores the singleton and registers it as a CProcess child
// of `parent`.
// ---------------------------------------------------------------------------
CMenuKizunagram* KizunagramCreateSingleton(CProcess* parent, CScn* pScene, int b) {
    if (sKizunaInstance != 0) {
        return 0;
    }

    CMenuKizunagram* obj = new (CWorkThreadSystem::getWorkMem()) CMenuKizunagram(pScene, b);
    sKizunaInstance = obj;
    obj->Regist(parent, false);
    return sKizunaInstance;
}



// ---------------------------------------------------------------------------
// KizunagramBeginFadeIn (us-80259554)
// When the fade overlay is loaded/ready, mark the screen active (state byte)
// and start the fade-in animation.
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramBeginFadeIn() {
    if (mFade.IsReady() != 0) {
        mState = 1;
        mFade.In();
    }
}

// ---------------------------------------------------------------------------
// KizunagramBeginLoadFadeIn (us-8025959c) - when the loading overlay and the fade are
// both ready, begin the loading overlay's fade-in step and advance to state 2.
// name-guess: named for CLoadStartFadeInStep, the call it makes.
void CMenuKizunagram::KizunagramBeginLoadFadeIn() {
    if (CLoadIsLoadReady(&mLoad) != 0 && mFade.IsVisible() != 0) {
        mState = 2;
        CLoadStartFadeInStep(&mLoad);
    }
}

// ---------------------------------------------------------------------------
// KizunagramConfirmChartAdvance (us-802595f4) - when the title help and kizuna chart are
// ready, sync the chart selection into the help bar, dismiss both, play the
// confirm sound and advance to state 3.
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramConfirmChartAdvance() {
    if (mTitleAHelp.isInitialized() != 0 && mKizunagram.kizChartReady() != 0) {
        mTitleAHelp.layoutHelpRow(mKizunagram.kizChartStatus());
        mTitleAHelp.func_801C412C();
        mKizunagram.kizStartChart();
        CLoadStartRetryStep(&mLoad);
        mFade.FadeOut();
        mState = 3;
        playUISound(0x6d);
    }
}

// ---------------------------------------------------------------------------
// KizunagramOpenCharWindow (us-80259684)
// When the title help is idle and the kizuna chart is open, show the
// per-character window (state 4).
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramOpenCharWindow() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mKizunagram.kizChartOpen() != 0) {
        mState = 4;
    }
}

// ---------------------------------------------------------------------------
// KizunagramDriveChart (us-802596d4) - chart open state: poll classic/wiimote input
// and drive the kizuna-chart window transitions (state 5/6), the help-bar
// visibility toggle, and the per-direction cursor helpers. Then, when the
// chart is not busy, run the turbo-button cursor helpers (or the default
// chart refresh when none fired).
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramDriveChart() {
    if (mKizunagram.kizChartOpen() == 0) {
        return;
    }
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    // Chart transition flags, then the per-button flags.
    u32 openWin, dismiss, toggle;
    u32 heldDir1, heldDir2, heldDir3, heldDir4, cursorA, cursorB;
    if (cf::CfGameManager::isClassicController(-1) == 0) {
        goto wiimote;
    }
    // Classic controller layout (fall-through).
    heldDir1 = !!(pad->mHeldButtonFlags & 0x8004);
    // 0x10008 = bit 16 | bit 3: MWCC splits the over-16-bit mask into
    // rlwinm + rlwimi, matching retail.
    heldDir2 = !!(pad->mHeldButtonFlags & 0x10008);
    heldDir3 = !!(pad->mHeldButtonFlags & 0x2001);
    heldDir4 = !!(pad->mHeldButtonFlags & 0x4002);
    openWin = (pad->mPad.mPressedButtonFlags >> 21) & 1;
    dismiss = (pad->mPad.mPressedButtonFlags >> 22) & 1;
    toggle = (pad->mPad.mPressedButtonFlags >> 24) & 1;
    cursorA = (pad->mPad.mHeldButtonFlags >> 10) & 1;
    cursorB = (pad->mPad.mHeldButtonFlags >> 9) & 1;
    goto merged;
wiimote:
    // Wii Remote layout.
    heldDir1 = !!(pad->mHeldButtonFlags & 0x8004);
    heldDir2 = !!(pad->mHeldButtonFlags & 0x10008);
    heldDir3 = !!(pad->mHeldButtonFlags & 0x2001);
    heldDir4 = !!(pad->mHeldButtonFlags & 0x4002);
    openWin = (pad->mPad.mPressedButtonFlags >> 4) & 1;
    dismiss = (pad->mPad.mPressedButtonFlags >> 5) & 1;
    toggle = (pad->mPad.mPressedButtonFlags >> 11) & 1;
    cursorA = (pad->mPad.mHeldButtonFlags >> 6) & 1;
    cursorB = (pad->mPad.mHeldButtonFlags >> 7) & 1;
merged:
    if (openWin != 0) {
        // Open the per-character window: only when the chart is idle and the
        // follow-up check passes, dismiss the chart and advance to state 6.
        mKizunagram.kizOpenWinNop();
        if (mKizunagram.kizChartBusy() == 0 && mKizunagram.kizHasSelFlag() != 0) {
            mTitleAHelp.markReplayClose();
            mKizunagram.kizCloseChart(0);
            mState = 6;
        }
    } else if (dismiss != 0) {
        // Back out of the chart: dismiss the help bar and go to state 5.
        mTitleAHelp.beginClose();
        mKizunagram.kizCloseChart(1);
        mState = 5;
    } else if (toggle != 0) {
        // Toggle the help-bar visibility flag and play the corresponding SE.
        mHelpVisible = (mHelpVisible ^ 1) != 0;
        mKizunagram.kizToggleHelp();
        if (mHelpVisible != 0) {
            playUISound(0xd);
        } else {
            playUISound(0xe);
        }
    } else if (cursorA != 0) {
        mKizunagram.kizCursorHoldA();
    } else if (cursorB != 0) {
        mKizunagram.kizCursorHoldB();
    }
    // Mirror the chart selection into the help bar, then run the turbo
    // cursor helpers; refresh the chart only when none of them fired.
    mTitleAHelp.layoutHelpRow(mKizunagram.kizChartStatus());
    if (mKizunagram.kizChartBusy() == 0) {
        // changed stays 1 only when no turbo helper fired; the default
        // chart refresh then runs.
        int changed = 1;
        if (heldDir1) {
            mKizunagram.kizCursorDir1();
            changed = 0;
        }
        if (heldDir2) {
            mKizunagram.kizCursorDir2();
            changed = 0;
        }
        if (heldDir3) {
            mKizunagram.kizCursorDir3();
            changed = 0;
        }
        if (heldDir4) {
            mKizunagram.kizCursorDir4();
            changed = 0;
        }
        if (changed) {
            mKizunagram.tickKizMove();
        }
    }
}

// ---------------------------------------------------------------------------
// KizunagramSetPhaseFlag54 (us-80259940)
// When the title help is idle and the kizuna chart is open, set the phase
// flag at 0x54.
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramSetPhaseFlag54() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mKizunagram.kizChartOpen() != 0) {
        mField54 = 1;
    }
}

void CMenuKizunagram::KizunagramAdvanceToPcWin() {
    // Open the per-character window: once the title bar, kizuna chart and PC
    // window are all idle/ready, set the help text from the string pool,
    // animate it, dismiss the chart and advance to state 8.
    if (mTitleAHelp.func_801C4124() != 0 &&
        mKizunagram.kizChartOpen() != 0 &&
        KizunagramIsHidden(&mPcKizunagram) != 0) {
        char* name = BdatTouchStringCell("MNU_relate", "name", 2);
        mTitleAHelp.setNameText(name);
        mTitleAHelp.layoutHelpRow(0x59);
        mTitleAHelp.reopenFromClose();
        KizunagramOpen((CPcKizunagram*)&mPcKizunagram);
        mState = 8;
    }
}

// ---------------------------------------------------------------------------
// KizunagramAdvanceToState9 (us-80259a2c)
// When the title help is idle and the per-character window is open, set the
// screen state to 9.
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramAdvanceToState9() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        KizunagramIsOpen((CPcKizunagram*)&mPcKizunagram) != 0) {
        mState = 9;
    }
}

// ---------------------------------------------------------------------------
// KizunagramHandleCharInput (us-80259a7c) - react to confirm/cancel input while the
// per-character window is open: the classic controller's B/A buttons map to
// bits 10/9 of mPressedButtonFlags, the Wii Remote's to bits 27/26. Turbo
// presses on the classic shoulder/C buttons trigger per-direction cursor
// helpers on the PC window.
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramHandleCharInput() {
    if (KizunagramIsOpen((CPcKizunagram*)&mPcKizunagram) == 0) {
        return;
    }
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    // Declaration order drives MWCC's register colors (a before b);
    // assignment order below drives the load schedule.
    u32 a, b, f1, f2, f3, f4;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        f1 = !!(turbo & 0x8004);
        // 0x10008 = bit 16 | bit 3: MWCC splits the over-16-bit mask into
        // rlwinm + rlwimi, matching retail (cf. KizunagramDriveChart).
        f2 = !!(turbo & 0x10008);
        f3 = !!(turbo & 0x2001);
        b = (pressed >> 21) & 1;
        f4 = !!(turbo & 0x4002);
        a = (pressed >> 22) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        f1 = !!(turbo & 0x8004);
        f2 = !!(turbo & 0x10008);
        f3 = !!(turbo & 0x2001);
        b = (pressed >> 4) & 1;
        f4 = !!(turbo & 0x4002);
        a = (pressed >> 5) & 1;
    }
    if (b) {
        return;
    }
    if (a) {
        mTitleAHelp.markReplayClose();
        KizunagramClose((CPcKizunagram*)&mPcKizunagram);
        mState = 0xa;
    } else if (f1) {
        KizunagramCursorUp((CPcKizunagram*)&mPcKizunagram);
    } else if (f2) {
        KizunagramCursorDown((CPcKizunagram*)&mPcKizunagram);
    } else if (f3) {
        KizunagramCursorPageUp((CPcKizunagram*)&mPcKizunagram);
    } else if (f4) {
        KizunagramCursorPageDown((CPcKizunagram*)&mPcKizunagram);
    }
}

// ---------------------------------------------------------------------------
// KizunagramAdvanceToState7 (us-80259bd0) - when the title help is idle and the
// per-character window is open, set the help bar text from the kizuna chart
// string pool, start its animation, dismiss the chart and advance to state 7.
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramAdvanceToState7() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        KizunagramIsOpen((CPcKizunagram*)&mPcKizunagram) != 0) {
        char* name = BdatTouchStringCell("MNU_relate", "name", 1);
        mTitleAHelp.setNameText(name);
        mTitleAHelp.layoutHelpRow(mKizunagram.kizChartStatus());
        mTitleAHelp.reopenFromClose();
        mKizunagram.kizStartChart();
        mState = 7;
    }
}

// ---------------------------------------------------------------------------
// KizunagramReopenCharWindow (us-80259c68)
// When the title help is idle and the kizuna chart is open, show the
// per-character window (state 4). Same shape as KizunagramOpenCharWindow.
// ---------------------------------------------------------------------------
void CMenuKizunagram::KizunagramReopenCharWindow() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mKizunagram.kizChartOpen() != 0) {
        mState = 4;
    }
}

unsigned long KizunagramIsCreated(void) { return sKizunaInstance != 0; }
