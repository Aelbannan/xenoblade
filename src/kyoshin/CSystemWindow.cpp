// CSystemWindow and CSysWinSelect are one file: their thunks stand together behind the code of both.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CSystemWindow.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CSysWinSelect.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/gx/GXPixel.h>
#include <string.h>
#include "kyoshin/CUICfManager.hpp"

// name-guess
CSystemWindow* spSystemWindow;

CSystemWindow::CSystemWindow(CScn* scene, u32 kind, const char* str1, const char* str2)
    : mScene(scene), mSysWin(0), mState(SYS_WIN_STATE_WAIT_READY), mSysWinKind(kind), mWasTimeStopped(0) {
    if (str1)
        strcpy(mStr1, str1);
    else
        mStr1[0] = 0;
    if (str2)
        strcpy(mStr2, str2);
    else
        mStr2[0] = 0;
}

CSystemWindow::~CSystemWindow() {}

void CSystemWindow::Init() {
    mWasTimeStopped = (gmGameFlags & GAME_FLAG_TIME_STOP) != 0;
    if (mWasTimeStopped == 0)
        cf::CfGameManager::setTimeStop(true);

    mScene->addRenderCB(this, 0xd, 0);

    mSysWin = CSysWin(mSysWinKind);

    mSysWin.loadSystemArc();
}

void CSystemWindow::Term() {
    CDeviceVI::waitForDrawDone();
    mSysWin.termLayout();

    spSystemWindow = nullptr;

    mScene->removeRenderCB(this);

    if (mWasTimeStopped == 0)
        cf::CfGameManager::setTimeStop(false);
}

void CSystemWindow::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;

    switch (mState) {
    case SYS_WIN_STATE_WAIT_READY: {
        // The window is loaded: shows the texts.
        if (mSysWin.isReady()) {
            mState = SYS_WIN_STATE_WAIT_ACTIVE;
            mSysWin.setTexts(&mStr1[0], &mStr2[0]);
            mSysWin.setButtonHelp(1);
            mSysWin.open();
        }
        break;
    }
    case SYS_WIN_STATE_WAIT_ACTIVE:
        if (mSysWin.isIdle()) {
            mState = SYS_WIN_STATE_WAIT_CONFIRM;
        }
        break;
    case SYS_WIN_STATE_WAIT_CONFIRM: {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int confirmBtn;
        // A, of the Classic Controller or of the Wii Remote.
        if (cf::CfGameManager::isClassicController(-1))
            confirmBtn = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        else
            confirmBtn = (pad->mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        if (confirmBtn != 0) {
            mState = SYS_WIN_STATE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    }
    case SYS_WIN_STATE_CLOSING:
        // The window is closed.
        if (mSysWin.isIdle()) {
            mIsBlocking = false;
            mRemoveRequest = true;
        }
        break;
    }

    mSysWin.dispatchPhase();
}

void CSystemWindow::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
}

// Returns 0 when the window is already open.
CSystemWindow* CSystemWindow::create(CProcess* parent, CScn* scene, u32 kind, const char* str1,
                                     const char* str2) {
    if (spSystemWindow != nullptr) return nullptr;

    u32 workMem = CWorkThreadSystem::getWorkMem();
    CSystemWindow* obj =
        new (workMem) CSystemWindow(scene, kind, str1, str2);
    spSystemWindow = obj;
    obj->Regist(parent, 0);
    return spSystemWindow;
}

CSystemWindow* CSystemWindow::getInstance() {
    return spSystemWindow;
}

// name-guess
CSysWinSelect* spSysWinSelect = nullptr;

CSysWinSelect::CSysWinSelect(CScn* scene, const char* question, const char* answer1, const char* answer2)
    : mScene(scene), mSysWin(0), mCur18(nullptr), mState(SYS_WIN_SELECT_STATE_WAIT_READY), mCursorSel(1), field_24E(0) {
    if (question != nullptr) {
        strcpy(mQuestion, question);
    } else {
        mQuestion[0] = 0;
    }
    if (answer1 != nullptr) {
        strcpy(mAnswer1, answer1);
    } else {
        mAnswer1[0] = 0;
    }
    if (answer2 != nullptr) {
        strcpy(mAnswer2, answer2);
    } else {
        mAnswer2[0] = 0;
    }
}

CSysWinSelect::~CSysWinSelect() {}

void CSysWinSelect::Init() {
    mScene->addRenderCB(this, 0xd, 0);
    mSysWin.loadSystemArc();

    mCur18 = CCur18(CUICfManager::getArcResourceAccessor());
    mCur18.initLayout();
}

void CSysWinSelect::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mSysWin.termLayout();
    mCur18.cleanup();
    spSysWinSelect = nullptr;
}

void CSysWinSelect::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;

    switch (mState) {
    case SYS_WIN_SELECT_STATE_WAIT_READY:
        // The window is loaded: shows the question and both answers.
        if (mSysWin.isReady()) {
            mState = SYS_WIN_SELECT_STATE_WAIT_ACTIVE;
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            mSysWin.setTexts(mQuestion, nullptr);
            mSysWin.setAnswers(mAnswer1, mAnswer2);
            mSysWin.setButtonHelp(0);
            mSysWin.open();
        }
        break;
    case SYS_WIN_SELECT_STATE_WAIT_ACTIVE:
        // Window open: put the cursor on the current choice and show it.
        if (mSysWin.isIdle()) {
            mState = SYS_WIN_SELECT_STATE_INPUT;
            nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mCursorSel);
            mCur18.setRootPaneTranslate(&pos);
            mCur18.SetVisible(1);
        }
        break;
    case SYS_WIN_SELECT_STATE_INPUT:
        handleInput();
        break;
    case SYS_WIN_SELECT_STATE_CLOSING:
        // The window is closed.
        if (mSysWin.isIdle()) {
            mIsBlocking = false;
            mRemoveRequest = true;
        }
        break;
    }

    mSysWin.dispatchPhase();
    mCur18.Update();
}

void CSysWinSelect::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
    mCur18.DrawLayout(&drawInfo);
}

// Returns 0 when the window is already open.
CSysWinSelect* CSysWinSelect::create(CProcess* parent, CScn* scene, const char* question,
                                  const char* answer1, const char* answer2) {
    if (spSysWinSelect != nullptr)
        return nullptr;

    CSysWinSelect* obj = new (CWorkThreadSystem::getWorkMem())
        CSysWinSelect(scene, question, answer1, answer2);
    spSysWinSelect = obj;
    obj->Regist(parent, 0);
    return spSysWinSelect;
}

void CSysWinSelect::handleInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int confirm, up, down;
    if (cf::CfGameManager::isClassicController(-1)) {
        // Classic Controller.
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
    } else {
        // Wii Remote.
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
    }

    if (confirm != 0) {
        // The number of the answer, 1 or 2, is the result.
        mState = CSysWinSelect::SYS_WIN_SELECT_STATE_CLOSING;
        mSysWin.close();
        mSelectNum = (s8)mCursorSel + 1;
        mCur18.SetVisible(0);
        playUISound(3);
    } else if (up != 0) {
        // From the first answer to the last.
        mCursorSel = (u8)(mCursorSel - 1);
        if ((s8)mCursorSel < 0) mCursorSel = 1;
        nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, mCursorSel);
        mCur18.setRootPaneTranslate(&cursorPos);
        playUISound(1);
    } else if (down != 0) {
        // From the last answer to the first.
        mCursorSel = (u8)(mCursorSel + 1);
        if ((s8)mCursorSel > 1) mCursorSel = 0;
        nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, mCursorSel);
        mCur18.setRootPaneTranslate(&cursorPos);
        playUISound(1);
    }
}

