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

CSystemWindow::CSystemWindow(CScn* scene, u32 opt, const char* str1, const char* str2)
    : mScene(scene), mSysWin(0), mState(SYS_WIN_STATE_WAIT_READY), mSysWinKind(opt), mWasPresentation(0) {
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
    mWasPresentation = (gmGameFlags >> 30) & 1;
    if (mWasPresentation == 0)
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

    if (mWasPresentation == 0)
        cf::CfGameManager::setTimeStop(false);
}

void CSystemWindow::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

    switch (mState) {
    case SYS_WIN_STATE_WAIT_READY: {
        // Window just became ready: load strings and start animation.
        if (mSysWin.isReady()) {
            mState = SYS_WIN_STATE_WAIT_ACTIVE;
            mSysWin.setKindContent(&mStr1[0], &mStr2[0]);
            mSysWin.applyKind(1);
            mSysWin.open();
        }
        break;
    }
    case SYS_WIN_STATE_WAIT_ACTIVE:
        // Wait for the system window to become active.
        if (mSysWin.isIdle()) {
            mState = SYS_WIN_STATE_WAIT_CONFIRM;
        }
        break;
    case SYS_WIN_STATE_WAIT_CONFIRM: {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        int confirmBtn;
        // In co-op, the player-specific button (Classic A); otherwise Wiimote A.
        if (cf::CfGameManager::isClassicController(-1) != 0)
            confirmBtn = (pad->mPressedButtonFlags >> 21) & 1;
        else
            confirmBtn = (pad->mPressedButtonFlags >> 4) & 1;
        if (confirmBtn != 0) {
            mState = SYS_WIN_STATE_CLOSING;
            mSysWin.close();
            playUISound(3);
        }
        break;
    }
    case SYS_WIN_STATE_CLOSING:
        // Closing transition finished - hand control back to the UI.
        if (mSysWin.isIdle()) {
            mIsBlocking = 0;
            mRemoveRequest = 1;
        }
        break;
    }

    mSysWin.dispatchPhase();
}

void CSystemWindow::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
}

// Returns 0 when the window is already open.
CSystemWindow* CSystemWindow::create(CProcess* parent, CScn* scene, u32 opt, const char* str1,
                                     const char* str2) {
    if (spSystemWindow != nullptr) return nullptr;

    u32 workMem = CWorkThreadSystem::getWorkMem();
    CSystemWindow* obj =
        new (workMem) CSystemWindow(scene, opt, str1, str2);
    spSystemWindow = obj;
    obj->Regist(parent, 0);
    return spSystemWindow;
}

CSystemWindow* CSystemWindow::getInstance() {
    return spSystemWindow;
}

// name-guess
CSysWinSelect* spSysWinSelect = nullptr;

CSysWinSelect::CSysWinSelect(CScn* scene, const char* textA, const char* textB, const char* textC)
    : mScene(scene), mSysWin(0), mCur18(nullptr), mState(SYS_WIN_SELECT_STATE_WAIT_READY), mCursorSel(1), field_24E(0) {
    if (textA != nullptr) {
        strcpy(mStrA, textA);
    } else {
        mStrA[0] = 0;
    }
    if (textB != nullptr) {
        strcpy(mStrB, textB);
    } else {
        mStrB[0] = 0;
    }
    if (textC != nullptr) {
        strcpy(mStrC, textC);
    } else {
        mStrC[0] = 0;
    }
}

CSysWinSelect::~CSysWinSelect() {}

void CSysWinSelect::Init() {
    mScene->addRenderCB(this, 0xd, 0);
    mSysWin.loadSystemArc();

    // Rebuild the cursor against the UI archive, then build its layout.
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
    // Bail out if the task is busy or the global render flag is set.
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

    switch (mState) {
    case SYS_WIN_SELECT_STATE_WAIT_READY:
        // The window is loaded: shows the question and both answers.
        if (mSysWin.isReady()) {
            mState = SYS_WIN_SELECT_STATE_WAIT_ACTIVE;
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            mSysWin.setKindContent(mStrA, nullptr);
            mSysWin.setTwoTextValues(mStrB, mStrC);
            mSysWin.applyKind(0);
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
        // Closing transition finished - hand control back to the UI.
        if (mSysWin.isIdle()) {
            mIsBlocking = 0;
            mRemoveRequest = 1;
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
    if (isMenuEnabled() == 0)
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
    mCur18.DrawLayout(&drawInfo);
}

// Returns 0 when the window is already open.
CSysWinSelect* CSysWinSelect::create(CProcess* parent, CScn* scene, const char* str1,
                                  const char* str2, const char* str3) {
    if (spSysWinSelect != nullptr)
        return nullptr;

    CSysWinSelect* obj = new (CWorkThreadSystem::getWorkMem())
        CSysWinSelect(scene, str1, str2, str3);
    spSysWinSelect = obj;
    obj->Regist(parent, 0);
    return spSysWinSelect;
}

void CSysWinSelect::handleInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int confirm, up, down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Co-op: D-pad rows read from the turbo-press flags, confirm from bit 21.
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> 21) & 1;
    } else {
        // Single-player: confirm is bit 4.
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
    }

    if (confirm != 0) {
        // Confirm: close the window and record the chosen row index.
        mState = CSysWinSelect::SYS_WIN_SELECT_STATE_CLOSING;
        mSysWin.close();
        mSelectNum = (s8)mCursorSel + 1;
        mCur18.SetVisible(0);
        playUISound(3);
    } else if (up != 0) {
        // Up: move the cursor up one row, wrapping below 0 to 1.
        mCursorSel = (u8)(mCursorSel - 1);
        if ((s8)mCursorSel < 0) mCursorSel = 1;
        nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, mCursorSel);
        mCur18.setRootPaneTranslate(&cursorPos);
        playUISound(1);
    } else if (down != 0) {
        // Down: move the cursor down one row, wrapping over 1 to 0.
        mCursorSel = (u8)(mCursorSel + 1);
        if ((s8)mCursorSel > 1) mCursorSel = 0;
        nw4r::math::VEC3 cursorPos = CSysWin::getPaneScreenPos(&mSysWin, mCursorSel);
        mCur18.setRootPaneTranslate(&cursorPos);
        playUISound(1);
    }
}

