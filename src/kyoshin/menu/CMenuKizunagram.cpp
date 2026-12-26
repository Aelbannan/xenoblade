
#include "kyoshin/CUICfManager.hpp"
#include <types.h>
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CMainMenu.hpp"
#include <new>
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuKizunagram.hpp"
#include "kyoshin/CKizunagram.hpp"
#include "kyoshin/menu/MenuSnd.hpp"

#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CFade.hpp"

#include "kyoshin/CLoad.hpp"
#include "kyoshin/MenuUtil.hpp"

class CScn;
class CTaskGame;

// name-guess
CMenuKizunagram* CMenuKizunagram::sInstance;
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

CMenuKizunagram::CMenuKizunagram(CScn* pScene, int showAll)
    : mScene(pScene), mTitleAHelp(nullptr, 0), mKizunagram(0), mLoad(0) {

    mState = STATE_LOADING;
    mHelpVisible = 1;
    mShowAll = (u8)showAll;
    CTaskGame::deleteLoad();
    CMenuMiniMap2::requestClose();
}

CMenuKizunagram::~CMenuKizunagram() {}

void CMenuKizunagram::Init() {
    cf::CCharVoiceMan::flushAll();
    MenuSndManager::stopAll();
    CTaskGame::stopVoice();
    cf::CfGameManager::setTimeStop(1);
    pushMenuDepth();

    mFade = CFade();
    mFade.StartLoad();

    mLoad = CLoad(0);
    mLoad.load();

    mKizunagram = CKizunagram(mShowAll);
    mKizunagram.load();

    char* name = BdatGetStrByTableKey("MNU_relate", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 0);
    mTitleAHelp.load();

    mPcKizunagram = CPcKizunagram();
    mPcKizunagram.load();

    mScene->addRenderCB(this, 0xd, 1);
    mScene->setDrawEnabled(0);
}

void CMenuKizunagram::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->setDrawEnabled(1);

    mScene->removeRenderCB(this);

    mTitleAHelp.teardown();
    mKizunagram.unload();
    mPcKizunagram.term();
    mLoad.term();
    mFade.Unload();

    sInstance = nullptr;
    popMenuDepth();
    if (getMenuDepth() == 0) {
        cf::CfGameManager::setTimeStop(0);
    }
    CUICfManager::createMiniMap();
}

void CMenuKizunagram::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    // X, or minus on the Wii Remote, closes the main menu too.
    if (mState != STATE_LOADING) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int leave;
        if (cf::CfGameManager::isClassicController(-1)) {
            leave = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_X) & 1;
        } else {
            leave = (pad->mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
        }
        if (leave != 0) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != nullptr) {
                mainMenu->requestClose();
            }
            playUISound(6);
            mState = STATE_OPENING_PAGE;
            mRemoveRequest = true;
        }
    }
    switch (mState) {
    case STATE_LOADING: stepLoading(); break;
    case STATE_FADE_IN: stepFadeIn(); break;
    case STATE_LOADING_CHART: stepLoadingChart(); break;
    case STATE_OPENING_CHART: stepOpeningChart(); break;
    case STATE_CHART: stepChart(); break;
    case STATE_CLOSING: stepClosing(); break;
    case STATE_CLOSING_CHART: stepClosingChart(); break;
    case STATE_OPENING_PAGE: stepOpeningPage(); break;
    case STATE_PAGE: stepPage(); break;
    case STATE_CLOSING_PAGE: stepClosingPage(); break;
    case STATE_REOPENING_CHART: stepReopeningChart(); break;
    }
    mTitleAHelp.updateHelp();
    mKizunagram.update();
    mPcKizunagram.update();
    mLoad.update();
    mFade.Update();
}

void CMenuKizunagram::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mKizunagram.draw(&drawInfo);
    mPcKizunagram.draw(&drawInfo);
    if (mHelpVisible != 0 || mState >= STATE_OPENING_PAGE) {
        mTitleAHelp.drawHelp(&drawInfo);
    }
    mFade.Draw(&drawInfo);
    mLoad.draw(&drawInfo);
}

CMenuKizunagram* CMenuKizunagram::create(CProcess* parent, CScn* pScene, int showAll) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuKizunagram* obj = new (CWorkThreadSystem::getWorkMem()) CMenuKizunagram(pScene, showAll);
    CMenuKizunagram::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuKizunagram::sInstance;
}

bool CMenuKizunagram::isCreated() { return sInstance != nullptr; }

// The fade is there: cover the screen.
void CMenuKizunagram::stepLoading() {
    if (mFade.IsReady()) {
        mState = STATE_FADE_IN;
        mFade.FadeIn();
    }
}

// name-guess: the loading picture comes in.
void CMenuKizunagram::stepFadeIn() {
    if (mLoad.isLoadReady() && mFade.IsIdle()) {
        mState = STATE_LOADING_CHART;
        mLoad.fadeIn();
    }
}

// The chart is there: open it.
void CMenuKizunagram::stepLoadingChart() {
    if (mTitleAHelp.isInitialized() && mKizunagram.isReady()) {
        mTitleAHelp.layoutHelpRow(mKizunagram.getHelpRow());
        mTitleAHelp.beginOpen();
        mKizunagram.open();
        mLoad.fadeOut();
        mFade.FadeOut();
        mState = STATE_OPENING_CHART;
        playUISound(0x6d);
    }
}

// The chart is open.
void CMenuKizunagram::stepOpeningChart() {
    if (mTitleAHelp.isIdle() &&
        mKizunagram.isIdle()) {
        mState = STATE_CHART;
    }
}

// Input in the chart: to the page of the party, or away.
void CMenuKizunagram::stepChart() {
    if (!mKizunagram.isIdle()) {
        return;
    }
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 confirm, cancel, toggle;
    u32 up, down, left, right, scaleOn, scaleBack;
    if (cf::CfGameManager::isClassicController(-1)) {
        up = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
        down = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        left = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT));
        right = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        toggle = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_Y) & 1;
        scaleOn = (pad->mPad.mHeldButtonFlags >> PAD_INPUT_MINUS) & 1;
        scaleBack = (pad->mPad.mHeldButtonFlags >> PAD_INPUT_PLUS) & 1;
    } else {
        up = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
        down = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        left = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT));
        right = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        toggle = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_FS_C) & 1;
        scaleOn = (pad->mPad.mHeldButtonFlags >> PAD_INPUT_1) & 1;
        scaleBack = (pad->mPad.mHeldButtonFlags >> PAD_INPUT_2) & 1;
    }
    if (confirm != 0) {
        // On the party: close the chart and go to the page of the party.
        mKizunagram.onConfirm();
        if (!mKizunagram.isBusy() && mKizunagram.isOnParty()) {
            mTitleAHelp.markReplayClose();
            mKizunagram.close(0);
            mState = STATE_CLOSING_CHART;
        }
    } else if (cancel != 0) {
        // Closes the chart and the help bar.
        mTitleAHelp.beginClose();
        mKizunagram.close(1);
        mState = STATE_CLOSING;
    } else if (toggle != 0) {
        mHelpVisible = (mHelpVisible ^ 1) != 0;
        mKizunagram.toggleInfo();
        if (mHelpVisible != 0) {
            playUISound(0xd);
        } else {
            playUISound(0xe);
        }
    } else if (scaleOn != 0) {
        mKizunagram.scaleOn();
    } else if (scaleBack != 0) {
        mKizunagram.scaleBack();
    }
    // The chart moves only while no other input moves its cursor.
    mTitleAHelp.layoutHelpRow(mKizunagram.getHelpRow());
    if (!mKizunagram.isBusy()) {
        int idle = 1;
        if (up) {
            mKizunagram.moveUp();
            idle = 0;
        }
        if (down) {
            mKizunagram.moveDown();
            idle = 0;
        }
        if (left) {
            mKizunagram.moveLeft();
            idle = 0;
        }
        if (right) {
            mKizunagram.moveRight();
            idle = 0;
        }
        if (idle) {
            mKizunagram.updateSnap();
        }
    }
}

// The chart has closed: the menu can go.
void CMenuKizunagram::stepClosing() {
    if (mTitleAHelp.isIdle() &&
        mKizunagram.isIdle()) {
        mRemoveRequest = true;
    }
}

void CMenuKizunagram::stepClosingChart() {
    // The page of the party is there: open it in place of the chart.
    if (mTitleAHelp.isIdle() &&
        mKizunagram.isIdle() &&
        mPcKizunagram.isReady()) {
        char* name = BdatGetStrByTableKey("MNU_relate", "name", 2);
        mTitleAHelp.setNameText(name);
        mTitleAHelp.layoutHelpRow(0x59);
        mTitleAHelp.reopenFromClose();
        mPcKizunagram.open();
        mState = STATE_OPENING_PAGE;
    }
}

// The page is open.
void CMenuKizunagram::stepOpeningPage() {
    if (mTitleAHelp.isIdle() &&
        mPcKizunagram.isIdle()) {
        mState = STATE_PAGE;
    }
}

// Input on the page of the party.
void CMenuKizunagram::stepPage() {
    if (!mPcKizunagram.isIdle()) {
        return;
    }
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 cancel, confirm, up, down, pageUp, pageDown;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = !!(turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
        down = !!(turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        pageUp = !!(turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT));
        confirm = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        pageDown = !!(turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = !!(turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
        down = !!(turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        pageUp = !!(turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT));
        confirm = (pressed >> PAD_INPUT_CORE_A) & 1;
        pageDown = !!(turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
    }
    if (confirm) {
        return;
    }
    if (cancel) {
        mTitleAHelp.markReplayClose();
        mPcKizunagram.close();
        mState = STATE_CLOSING_PAGE;
    } else if (up) {
        mPcKizunagram.cursorUp();
    } else if (down) {
        mPcKizunagram.cursorDown();
    } else if (pageUp) {
        mPcKizunagram.cursorPageUp();
    } else if (pageDown) {
        mPcKizunagram.cursorPageDown();
    }
}

// The page has closed: open the chart again.
void CMenuKizunagram::stepClosingPage() {
    if (mTitleAHelp.isIdle() &&
        mPcKizunagram.isIdle()) {
        char* name = BdatGetStrByTableKey("MNU_relate", "name", 1);
        mTitleAHelp.setNameText(name);
        mTitleAHelp.layoutHelpRow(mKizunagram.getHelpRow());
        mTitleAHelp.reopenFromClose();
        mKizunagram.open();
        mState = STATE_REOPENING_CHART;
    }
}

// The chart is open again.
void CMenuKizunagram::stepReopeningChart() {
    if (mTitleAHelp.isIdle() &&
        mKizunagram.isIdle()) {
        mState = STATE_CHART;
    }
}
