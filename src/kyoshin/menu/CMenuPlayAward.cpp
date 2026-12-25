#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CScrollBar.hpp"
#include <stdio.h>
#include "monolib/lib/CLibLayout.hpp"
#include <revolution/gx/GXPixel.h>

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/menu/CMenuPlayAward.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CfPadData.hpp"

CMenuPlayAward::CMenuPlayAward(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mPlayAwardList(0) {
    mPhaseTimer = 0.0f;
    mPhaseState = STATE_LOADING;
}

CMenuPlayAward::~CMenuPlayAward() {}

void CMenuPlayAward::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_update", "info", 0x9), 0x66);
    mTitleAHelp.load();

    mPlayAwardList = CPlayAwardList(0);
    mPlayAwardList.LoadLayouts();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuPlayAward::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mPlayAwardList.ReleaseList();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuPlayAward::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    // The button that closes the menu.
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 close;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        close = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        close = (pad->mPressedButtonFlags >> 10) & 1;
    }
    if (close != 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != 0) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mPhaseState = STATE_CLOSED;
        mRemoveRequest = 1;
    }

    switch (mPhaseState) {
    case STATE_LOADING:
        showHelp();
        break;
    case STATE_OPENING:
        advancePhase();
        break;
    case STATE_SELECT:
        handleInput();
        break;
    case STATE_CLOSING:
        markClosing();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mPlayAwardList.UpdateList();
}

void CMenuPlayAward::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mPlayAwardList.DrawList(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuPlayAward* CMenuPlayAward::sInstance;

CMenuPlayAward* CMenuPlayAward::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuPlayAward* menu = new (CWorkThreadSystem::getWorkMem()) CMenuPlayAward(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// Menus ask whether an award screen is live before drawing it.
u32 CMenuPlayAward::isCreated() { return sInstance != nullptr; }

// Help-bar show: when the background, title/help bar and award list are all
// ready, display the help bar, play its sound, and flag the menu (STATE_OPENING).
void CMenuPlayAward::showHelp() {
    if (mBgTex.isLoaded() != 0
        && mTitleAHelp.isInitialized() != 0
        && mPlayAwardList.IsListReady() != 0) {
        mTitleAHelp.beginOpen();
        mPlayAwardList.RequestOpen();
        mPhaseState = STATE_OPENING;
        playUISound(0x6d);
    }
}

// Help-bar show: when the title/help bar is idle and the award list is in its
// "ready" state, display the help bar (STATE_SELECT).
void CMenuPlayAward::advancePhase() {
    if (mTitleAHelp.isIdle() != 0 && mPlayAwardList.IsIdle() != 0) {
        mPhaseState = STATE_SELECT;
    }
}

void CMenuPlayAward::handleInput() {
    mPhaseTimer += 1.0f;
    if (mPhaseTimer > 10.0f) {
        mPhaseTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    bool up, down, pageUp, pageDown;
    bool pageLeft, left, right;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;   // +0x104
        u32 pressed = pad->mPad.mPressedButtonFlags;       // +0x04
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        left = (pressed >> 21) & 1;
        right = (pressed >> 22) & 1;
        pageLeft = (pressed >> 10) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        left = (pressed >> 4) & 1;
        right = (pressed >> 5) & 1;
        pageLeft = (pressed >> 6) & 1;
    }

    // Left alone does nothing, but only one input counts per frame.
    if (left) {
    } else if (right) {
        mTitleAHelp.beginClose();
        mPlayAwardList.RequestClose();
        mPhaseState = STATE_CLOSING;
    } else if (up) {
        mPlayAwardList.MoveCursorUp();
    } else if (down) {
        mPlayAwardList.MoveCursorDown();
    } else if (pageUp) {
        mPlayAwardList.ScrollPageUp();
    } else if (pageDown) {
        mPlayAwardList.ScrollPageDown();
    } else if (pageLeft) {
        mPlayAwardList.FlipPage();
    }
    s32 page = mPlayAwardList.GetKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)page);
}

void CMenuPlayAward::markClosing() {
    if (mTitleAHelp.isIdle() != 0 && mPlayAwardList.IsIdle() != 0) {
        mRemoveRequest = 1;
    }
}
