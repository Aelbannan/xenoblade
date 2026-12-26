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
#include "kyoshin/CBgTex.hpp"

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"

CMenuSkipTimer::CMenuSkipTimer(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mState(STATE_LOADING) {}

CMenuSkipTimer::~CMenuSkipTimer() {}

void CMenuSkipTimer::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatGetStrByTableKey("MNU_main", "name", 0x35), 0x75);
    mTitleAHelp.load();

    mSkipTimer = CSkipTimer();
    mSkipTimer.load();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuSkipTimer::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mSkipTimer.term();

    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

// The menu button closes the main menu along with this screen.
void CMenuSkipTimer::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 leave;
    if (cf::CfGameManager::isClassicController(-1)) {
        leave = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_X) & 1;
    } else {
        leave = (pad->mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
    }

    if (leave) {
        if (!mSkipTimer.isBusy()) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != nullptr) {
                mainMenu->requestClose();
                playUISound(6);
            }
            mState = STATE_CLOSED;
            mRemoveRequest = true;
        }
    }

    switch (mState) {
    case STATE_LOADING: beginOpen(); break;
    case STATE_OPENING: waitOpen(); break;
    case STATE_INPUT: handleInput(); break;
    case STATE_CLOSING: waitClose(); break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mSkipTimer.update();
}

void CMenuSkipTimer::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mSkipTimer.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuSkipTimer* CMenuSkipTimer::sInstance;

CMenuSkipTimer* CMenuSkipTimer::create(CProcess* registParent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuSkipTimer* menu = new (CWorkThreadSystem::getWorkMem()) CMenuSkipTimer(scene);
    sInstance = menu;
    menu->Regist(registParent, false);
    return sInstance;
}

bool CMenuSkipTimer::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuSkipTimer::beginOpen() {
    if (mBgTex.isLoaded() &&
        mTitleAHelp.isInitialized() &&
        mSkipTimer.isReady()) {
        mTitleAHelp.beginOpen();
        mSkipTimer.open();
        mState = STATE_OPENING;
        playUISound(0x6d);
    }
}

// Starts the input once everything is open.
void CMenuSkipTimer::waitOpen() {
    if (mTitleAHelp.isIdle() &&
        mSkipTimer.isIdle()) {
        mState = STATE_INPUT;
    }
}

void CMenuSkipTimer::handleInput() {
    if (!mSkipTimer.isReady()) return;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool next, prev;
    u32 confirm, cancel;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        next = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        prev = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        u32 pressed = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        next = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        prev = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (pressed >> PAD_INPUT_CORE_A) & 1;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
    }

    if (confirm) {
        mSkipTimer.confirm();
    } else if (cancel) {
        mSkipTimer.cancel();
    } else if (next) {
        mSkipTimer.nextHour();
    } else if (prev) {
        mSkipTimer.prevHour();
    }

    if (mSkipTimer.isDone()) {
        mTitleAHelp.beginClose();
        mSkipTimer.close();
        mState = STATE_CLOSING;
    }
}

// Closed: the screen goes away.
void CMenuSkipTimer::waitClose() {
    if (mTitleAHelp.isIdle() &&
        mSkipTimer.isIdle()) {
        mRemoveRequest = true;
    }
}
