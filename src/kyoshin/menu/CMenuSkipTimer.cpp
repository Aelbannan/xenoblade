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

CMenuSkipTimer::CMenuSkipTimer(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mState(STATE_LOADING) {}

CMenuSkipTimer::~CMenuSkipTimer() {}

void CMenuSkipTimer::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_main", "name", 0x35), 0x75);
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
    u32 pressed;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        pressed = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        pressed = (pad->mPressedButtonFlags >> 10) & 1;
    }

    if (pressed) {
        if (mSkipTimer.isBusy() == 0) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != nullptr) {
                mainMenu->requestClose();
                playUISound(6);
            }
            mState = STATE_CLOSED;
            mRemoveRequest = 1;
        }
    }

    switch (mState) {
    case STATE_LOADING: updateLoading(); break;
    case STATE_OPENING: updateOpening(); break;
    case STATE_SELECT: updateSelect(); break;
    case STATE_CLOSING: updateClosing(); break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mSkipTimer.update();
}

void CMenuSkipTimer::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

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

u32 CMenuSkipTimer::isCreated() { return sInstance != nullptr; }

void CMenuSkipTimer::updateLoading() {
    if (mBgTex.isLoaded() != 0 &&
        mTitleAHelp.isInitialized() != 0 &&
        mSkipTimer.isReady() != 0) {
        mTitleAHelp.beginOpen();
        mSkipTimer.open();
        mState = STATE_OPENING;
        playUISound(0x6d);
    }
}

void CMenuSkipTimer::updateOpening() {
    if (mTitleAHelp.isIdle() != 0 &&
        mSkipTimer.isIdle() != 0) {
        mState = STATE_SELECT;
    }
}

void CMenuSkipTimer::updateSelect() {
    if (mSkipTimer.isReady() == 0) return;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool next, prev;
    u32 confirm, cancel;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 held = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        next = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        prev = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (held >> 21) & 1;
        cancel = (held >> 22) & 1;
    } else {
        u32 held = pad->mPad.mPressedButtonFlags;
        u32 turbo = pad->mTurboPressButtonFlags;
        next = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        prev = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (held >> 4) & 1;
        cancel = (held >> 5) & 1;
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

    if (mSkipTimer.isDone() != 0) {
        mTitleAHelp.beginClose();
        mSkipTimer.close();
        mState = STATE_CLOSING;
    }
}

void CMenuSkipTimer::updateClosing() {
    if (mTitleAHelp.isIdle() != 0 &&
        mSkipTimer.isIdle() != 0) {
        mRemoveRequest = 1;
    }
}
