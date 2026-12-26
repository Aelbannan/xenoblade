#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CScrollBar.hpp"
#include <stdio.h>
#include "monolib/lib/CLibLayout.hpp"
#include <revolution/gx/GXPixel.h>

#include "kyoshin/MenuUtil.hpp"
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
#include "kyoshin/cf/CfPadData.hpp"

CMenuPlayAward::CMenuPlayAward(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mPlayAwardList(0) {
    mTimer = 0.0f;
    mState = STATE_LOADING;
}

CMenuPlayAward::~CMenuPlayAward() {}

void CMenuPlayAward::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatGetStrByTableKey("MNU_update", "info", 0x9), 0x66);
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
    cf::CfGameManager::setTimeStop(0);
}

void CMenuPlayAward::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    // The button that closes the menu.
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 close;
    if (cf::CfGameManager::isClassicController(-1)) {
        close = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_X) & 1;
    } else {
        close = (pad->mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
    }
    if (close != 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mState = STATE_CLOSED;
        mRemoveRequest = true;
    }

    switch (mState) {
    case STATE_LOADING:
        beginOpen();
        break;
    case STATE_OPENING:
        waitOpen();
        break;
    case STATE_INPUT:
        handleInput();
        break;
    case STATE_CLOSING:
        waitClose();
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
    if (!isMenuEnabled()) return;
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
bool CMenuPlayAward::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuPlayAward::beginOpen() {
    if (mBgTex.isLoaded()
        && mTitleAHelp.isInitialized()
        && mPlayAwardList.IsListReady()) {
        mTitleAHelp.beginOpen();
        mPlayAwardList.RequestOpen();
        mState = STATE_OPENING;
        playUISound(0x6d);
    }
}

// Starts the input once everything is open.
void CMenuPlayAward::waitOpen() {
    if (mTitleAHelp.isIdle() && mPlayAwardList.IsIdle()) {
        mState = STATE_INPUT;
    }
}

void CMenuPlayAward::handleInput() {
    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    bool up, down, pageUp, pageDown;
    bool flipPage, confirm, cancel;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        confirm = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
        flipPage = (pressed >> PAD_INPUT_MINUS) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        confirm = (pressed >> PAD_INPUT_CORE_A) & 1;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
        flipPage = (pressed >> PAD_INPUT_1) & 1;
    }

    // The confirm button does nothing, but only one input counts per frame.
    if (confirm) {
    } else if (cancel) {
        mTitleAHelp.beginClose();
        mPlayAwardList.RequestClose();
        mState = STATE_CLOSING;
    } else if (up) {
        mPlayAwardList.MoveCursorUp();
    } else if (down) {
        mPlayAwardList.MoveCursorDown();
    } else if (pageUp) {
        mPlayAwardList.ScrollPageUp();
    } else if (pageDown) {
        mPlayAwardList.ScrollPageDown();
    } else if (flipPage) {
        mPlayAwardList.FlipPage();
    }
    s32 helpId = mPlayAwardList.GetKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)helpId);
}

// Closed: the screen goes away.
void CMenuPlayAward::waitClose() {
    if (mTitleAHelp.isIdle() && mPlayAwardList.IsIdle()) {
        mRemoveRequest = true;
    }
}
