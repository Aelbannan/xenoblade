// Skip-timer widget: shown during cutscene skips.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuSkipTimer.hpp"

#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/CBgTexApi.hpp"

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"


CMenuSkipTimer::CMenuSkipTimer(CProcess* parent)
    : mParentRef(parent), mBgTex(0), mTitleAHelp(0, 0), mFlag3(0) {}

CMenuSkipTimer::~CMenuSkipTimer() {}

void CMenuSkipTimer::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);
    mBgTex.BgTex_Acquire_3C14();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_main", "name", 0x35), 0x75);
    mTitleAHelp.CTitleAHelp_load();

    mTimerData = CSkipTimer();
    CSkipTimer_BeginLoad(&mTimerData);

    // Register the widget's IScnRender subobject as a render callback on its
    // parent scene (the base conversion null-checks `this`).
    static_cast<CScn*>(mParentRef)->addRenderCB(this, 0xd, 0);
}

void CMenuSkipTimer::Term() {
    CDeviceVI::waitForDrawDone();

    static_cast<CScn*>(mParentRef)->removeRenderCB(this);

    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    CSkipTimerTeardown(&mTimerData);

    sInstance = 0;
    cf::CfGameManager::setPresentationFlag(0);
}

/* Per-frame update of the skip-timer widget.
 * 1. Bail when CTaskGame is paused or the realtime event bit is busy.
 * 2. On the skip button (config-dependent bit), open the skip-timer panel panel
 *    if it is not already engaged, then play the open cue (sound 0x6).
 * 3. Drive the 5-state FSM (mFlag3) and refresh the bg/help bar/layout each
 *    frame. */
void CMenuSkipTimer::Move() {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Keep the extracted skip-button bit as a plain u32 (0/1): retail compares
    // the extrwi result with cmpwi directly (no bool u8 re-mask).
    u32 pressed;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        pressed = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        pressed = (pad->mPressedButtonFlags >> 10) & 1;
    }

    if (pressed) {
        if (CSkipTimerIsEngaged(&mTimerData) == 0) {
            if (CMainMenu_GetInstancePtr() != 0) {
                ArtsInfo_SetReadyFlag();
                playUISound(6);
            }
            mFlag3 = 4;
            mField54 = 1;
        }
    }

    switch (mFlag3) {
    case 0: SkipTimer_Phase0Init(this); break;
    case 1: SkipTimer_Phase1Mark2(this); break;
    case 2: SkipTimer_Phase2PollPad(this); break;
    case 3: SkipTimer_Phase3Handle(this); break;
    }

    mBgTex.BgTex_Tick_3D54();
    mTitleAHelp.updateHelp();
    CSkipTimerTick(&mTimerData);
}

void CMenuSkipTimer::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
    CSkipTimerDraw(&mTimerData, &drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}


// ---------- Factory: lazily allocate + construct + register the widget ----------

CMenuSkipTimer* CMenuSkipTimer::sInstance;

CMenuSkipTimer* CMenuSkipTimer::create(CProcess* registParent, CProcess* parent) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuSkipTimer* menu = new (CWorkThreadSystem::getWorkMem()) CMenuSkipTimer(parent);
    sInstance = menu;
    menu->Regist(registParent, false);
    return sInstance;
}


// ---------- Idle + advance helpers ----------

// Retail-unmangled C-linkage callees in other TUs. They are emitted by retail
// under their bare func_ names (no Itanium mangling), so they are declared
// extern "C" here (same pattern as CMenuTutorial.cpp). Return types are int so
// the `!= 0` tests compile to cmpwi rather than an rlwinm byte-mask.
// BgTex_* and CSkipTimerFlagButton declarations now come from their
// owning headers (kyoshin/CBgTexApi.hpp / kyoshin/CSkipTimer.hpp).


// engage the skip timer (start anim, flag phase) and play the open sound.
void SkipTimer_Phase0Init(CMenuSkipTimer* skipTimer) {
    if (skipTimer->mBgTex.BgTex_IsLoaded_3E34() != 0 &&
        skipTimer->mTitleAHelp.isInitialized() != 0 &&
        CSkipTimerIsReady(&skipTimer->mTimerData) != 0) {
        skipTimer->mTitleAHelp.func_801C412C();
        CSkipTimerFlagButton(&skipTimer->mTimerData);
        skipTimer->mFlag3 = 1;
        playUISound(0x6d);
    }
}

unsigned long SkipTimer_IsActiveFlag(void) { return CMenuSkipTimer::sInstance != 0; }

// When the title/help bar is idle and the timer widget is mid-anim, mark the
// widget as having reached phase 2 (mFlag3 at 0x150).
void SkipTimer_Phase1Mark2(CMenuSkipTimer* skipTimer) {
    if (skipTimer->mTitleAHelp.func_801C4124() != 0 &&
        CSkipTimerGetSkipButton(&skipTimer->mTimerData) != 0) {
        skipTimer->mFlag3 = 2;
    }
}

/* Advance the skip FSM (retail SkipTimer_Phase2PollPad): while the syswin panel is
 * ready, poll the config-dependent stick/pad bits plus the turbo-button
 * masks and dispatch to the switch-key advance/retreat helpers; if the timer
 * is then active, leave the skip state machine and raise phase 3. */
void SkipTimer_Phase2PollPad(CMenuSkipTimer* skipTimer) {
    if (CSkipTimerIsReady(&skipTimer->mTimerData) == 0) return;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool upM, dnM;
    u32 upBit, dnBit;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 held = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        upM = (turbo & 0x4002) != 0;
        dnM = (turbo & 0x2001) != 0;
        upBit = (held >> 21) & 1;
        dnBit = (held >> 22) & 1;
    } else {
        u32 held = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        upM = (turbo & 0x4002) != 0;
        dnM = (turbo & 0x2001) != 0;
        upBit = (held >> 4) & 1;
        dnBit = (held >> 5) & 1;
    }

    if (upBit) {
        CSkipTimerConfirmSkip(&skipTimer->mTimerData);
    } else if (dnBit) {
        CSkipTimerEngageSkip(&skipTimer->mTimerData);
    } else if (upM) {
        CSkipTimerNextKey(&skipTimer->mTimerData);
    } else if (dnM) {
        CSkipTimerPrevKey(&skipTimer->mTimerData);
    }

    if (isSkipActive(&skipTimer->mTimerData) != 0) {
        skipTimer->mTitleAHelp.beginClose();
        CSkipTimerLeaveSkip(&skipTimer->mTimerData);
        skipTimer->mFlag3 = 3;
    }
}

// Same idle+advance check, but advances to phase 1 (writes mField54 at 0x54).
void SkipTimer_Phase3Handle(CMenuSkipTimer* skipTimer) {
    if (skipTimer->mTitleAHelp.func_801C4124() != 0 &&
        CSkipTimerGetSkipButton(&skipTimer->mTimerData) != 0) {
        skipTimer->mField54 = 1;
    }
}
