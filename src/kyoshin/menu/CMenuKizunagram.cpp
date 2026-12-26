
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
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CFade.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

#include "kyoshin/CLoad.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CTaskGameImports.hpp"

class CScn;
class CTaskGame;

// name-guess
CMenuKizunagram* CMenuKizunagram::sInstance;
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

CMenuKizunagram::CMenuKizunagram(CScn* pScene, int b)
    : mScene(pScene), mTitleAHelp(nullptr, 0), mKizunagram(0), mLoad(0) {

    mState = STATE_LOADING;
    mHelpVisible = 1;
    mShowAll = (u8)b;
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
    mKizunagram.loadKizBindFiles();

    char* name = BdatTouchStringCell("MNU_relate", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 0);
    mTitleAHelp.load();

    mPcKizunagram = CPcKizunagram();
    mPcKizunagram.beginFileRead();

    mScene->addRenderCB(this, 0xd, 1);
    mScene->setDrawEnabled(0);
}

void CMenuKizunagram::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->setDrawEnabled(1);

    mScene->removeRenderCB(this);

    mTitleAHelp.teardown();
    mKizunagram.teardownKizuna();
    mPcKizunagram.term();
    mLoad.term();
    mFade.Unload();

    sInstance = nullptr;
    popMenuDepth();
    if (getMenuDepth() == 0) {
        cf::CfGameManager::setTimeStop(0);
    }
    CUICfManager::queueMiniMap();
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
            leave = (pad->mPressedButtonFlags >> 23) & 1;
        } else {
            leave = (pad->mPressedButtonFlags >> 10) & 1;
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
    case STATE_LOADING: KizunagramBeginFadeIn(); break;
    case STATE_FADE_IN: KizunagramBeginLoadFadeIn(); break;
    case STATE_LOADING_CHART: KizunagramConfirmChartAdvance(); break;
    case STATE_OPENING_CHART: KizunagramOpenCharWindow(); break;
    case STATE_CHART: KizunagramDriveChart(); break;
    case STATE_CLOSING: requestRemove(); break;
    case STATE_CLOSING_CHART: KizunagramAdvanceToPcWin(); break;
    case STATE_OPENING_PAGE: KizunagramAdvanceToState9(); break;
    case STATE_PAGE: KizunagramHandleCharInput(); break;
    case STATE_CLOSING_PAGE: KizunagramAdvanceToState7(); break;
    case STATE_REOPENING_CHART: KizunagramReopenCharWindow(); break;
    }
    mTitleAHelp.updateHelp();
    mKizunagram.tickKizMain();
    mPcKizunagram.updateMainState();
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
    mKizunagram.drawKizLayouts(&drawInfo);
    mPcKizunagram.draw(&drawInfo);
    if (mHelpVisible != 0 || mState >= STATE_OPENING_PAGE) {
        mTitleAHelp.drawHelp(&drawInfo);
    }
    mFade.Draw(&drawInfo);
    mLoad.draw(&drawInfo);
}

CMenuKizunagram* CMenuKizunagram::create(CProcess* parent, CScn* pScene, int b) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuKizunagram* obj = new (CWorkThreadSystem::getWorkMem()) CMenuKizunagram(pScene, b);
    CMenuKizunagram::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuKizunagram::sInstance;
}

bool CMenuKizunagram::isCreated() { return sInstance != nullptr; }

// The fade is there: cover the screen.
void CMenuKizunagram::KizunagramBeginFadeIn() {
    if (mFade.IsReady()) {
        mState = STATE_FADE_IN;
        mFade.FadeIn();
    }
}

// name-guess: the loading picture comes in.
void CMenuKizunagram::KizunagramBeginLoadFadeIn() {
    if (mLoad.isLoadReady() && mFade.IsIdle()) {
        mState = STATE_LOADING_CHART;
        mLoad.fadeIn();
    }
}

// The chart is there: open it.
void CMenuKizunagram::KizunagramConfirmChartAdvance() {
    if (mTitleAHelp.isInitialized() && mKizunagram.kizChartReady() != 0) {
        mTitleAHelp.layoutHelpRow(mKizunagram.kizChartStatus());
        mTitleAHelp.beginOpen();
        mKizunagram.kizStartChart();
        mLoad.fadeOut();
        mFade.FadeOut();
        mState = STATE_OPENING_CHART;
        playUISound(0x6d);
    }
}

// The chart is open.
void CMenuKizunagram::KizunagramOpenCharWindow() {
    if (mTitleAHelp.isIdle() &&
        mKizunagram.kizChartOpen() != 0) {
        mState = STATE_CHART;
    }
}

// Input in the chart: to the page of a character, or away.
void CMenuKizunagram::KizunagramDriveChart() {
    if (mKizunagram.kizChartOpen() == 0) {
        return;
    }
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    // Chart transition flags, then the per-button flags.
    u32 confirm, cancel, toggle;
    u32 up, down, left, right, scaleOn, scaleBack;
    if (cf::CfGameManager::isClassicController(-1)) {
        up = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
        down = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        left = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT));
        right = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        confirm = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        toggle = (pad->mPad.mPressedButtonFlags >> 24) & 1;
        scaleOn = (pad->mPad.mHeldButtonFlags >> 10) & 1;
        scaleBack = (pad->mPad.mHeldButtonFlags >> 9) & 1;
    } else {
        up = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
        down = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        left = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT));
        right = !!(pad->mHeldButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        toggle = (pad->mPad.mPressedButtonFlags >> 11) & 1;
        scaleOn = (pad->mPad.mHeldButtonFlags >> 6) & 1;
        scaleBack = (pad->mPad.mHeldButtonFlags >> 7) & 1;
    }
    if (confirm != 0) {
        // Open the per-character window: only when the chart is idle and the
        // follow-up check passes, close the chart and advance to the page.
        mKizunagram.kizOpenWinNop();
        if (mKizunagram.kizChartBusy() == 0 && mKizunagram.kizHasSelFlag() != 0) {
            mTitleAHelp.markReplayClose();
            mKizunagram.kizCloseChart(0);
            mState = STATE_CLOSING_CHART;
        }
    } else if (cancel != 0) {
        // Closes the chart and the help bar.
        mTitleAHelp.beginClose();
        mKizunagram.kizCloseChart(1);
        mState = STATE_CLOSING;
    } else if (toggle != 0) {
        mHelpVisible = (mHelpVisible ^ 1) != 0;
        mKizunagram.kizToggleHelp();
        if (mHelpVisible != 0) {
            playUISound(0xd);
        } else {
            playUISound(0xe);
        }
    } else if (scaleOn != 0) {
        mKizunagram.kizScaleOn();
    } else if (scaleBack != 0) {
        mKizunagram.kizScaleBack();
    }
    // The chart moves only while no other input moves its cursor.
    mTitleAHelp.layoutHelpRow(mKizunagram.kizChartStatus());
    if (mKizunagram.kizChartBusy() == 0) {
        int idle = 1;
        if (up) {
            mKizunagram.kizMoveUp();
            idle = 0;
        }
        if (down) {
            mKizunagram.kizMoveDown();
            idle = 0;
        }
        if (left) {
            mKizunagram.kizMoveLeft();
            idle = 0;
        }
        if (right) {
            mKizunagram.kizMoveRight();
            idle = 0;
        }
        if (idle) {
            mKizunagram.tickKizMove();
        }
    }
}

// The chart has closed.
void CMenuKizunagram::requestRemove() {
    if (mTitleAHelp.isIdle() &&
        mKizunagram.kizChartOpen() != 0) {
        mRemoveRequest = true;
    }
}

void CMenuKizunagram::KizunagramAdvanceToPcWin() {
    // The page of the character is there: open it in place of the chart.
    if (mTitleAHelp.isIdle() &&
        mKizunagram.kizChartOpen() != 0 &&
        mPcKizunagram.isHidden()) {
        char* name = BdatTouchStringCell("MNU_relate", "name", 2);
        mTitleAHelp.setNameText(name);
        mTitleAHelp.layoutHelpRow(0x59);
        mTitleAHelp.reopenFromClose();
        mPcKizunagram.open();
        mState = STATE_OPENING_PAGE;
    }
}

// The page is open.
void CMenuKizunagram::KizunagramAdvanceToState9() {
    if (mTitleAHelp.isIdle() &&
        mPcKizunagram.isOpen()) {
        mState = STATE_PAGE;
    }
}

// Input on the page of a character.
void CMenuKizunagram::KizunagramHandleCharInput() {
    if (!mPcKizunagram.isOpen()) {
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
        confirm = (pressed >> 21) & 1;
        pageDown = !!(turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        cancel = (pressed >> 22) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = !!(turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
        down = !!(turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        pageUp = !!(turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT));
        confirm = (pressed >> 4) & 1;
        pageDown = !!(turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT));
        cancel = (pressed >> 5) & 1;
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
void CMenuKizunagram::KizunagramAdvanceToState7() {
    if (mTitleAHelp.isIdle() &&
        mPcKizunagram.isOpen()) {
        char* name = BdatTouchStringCell("MNU_relate", "name", 1);
        mTitleAHelp.setNameText(name);
        mTitleAHelp.layoutHelpRow(mKizunagram.kizChartStatus());
        mTitleAHelp.reopenFromClose();
        mKizunagram.kizStartChart();
        mState = STATE_REOPENING_CHART;
    }
}

// The chart is open again.
void CMenuKizunagram::KizunagramReopenCharWindow() {
    if (mTitleAHelp.isIdle() &&
        mKizunagram.kizChartOpen() != 0) {
        mState = STATE_CHART;
    }
}
