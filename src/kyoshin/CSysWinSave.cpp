// kyoshin/CSysWinSave - system window "save" process (singleton).

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CSysWinSave.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <new>
#include <revolution/gx/GXPixel.h>

// name-guess
CSysWinSave* CSysWinSave::sInstance = nullptr;

CSysWinSave::~CSysWinSave() {}

void CSysWinSave::Init() {
    cf::CfGameManager::setTimeStop(true);

    mScene->addRenderCB(this, 0xd, 0);

    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x4000,
                            "CSysWinSave", 0);

    CLayoutRegionScope guard(&mMemRegion);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mSysWin.loadSystemArc();

    mCur18 = CCur18(CUICfManager::getArcResourceAccessor());
    mCur18.initLayout();

    mMemRegion.validateHeap();
}

void CSysWinSave::Term() {
    CDeviceVI::waitForDrawDone();
    mSysWin.termLayout();
    mCur18.cleanup();
    mMemRegion.deleteRegion();
    sInstance = nullptr;

    mScene->removeRenderCB(this);

    if (mCursor != 0)
        cf::CfGameManager::setTimeStop(false);
}

void CSysWinSave::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;

    switch (mState) {
    case SYS_WIN_SAVE_STATE_INIT: {
        // Window just became ready: load the three save-panel messages and
        // start the open animation.
        if (mSysWin.isReady()) {
            mState = SYS_WIN_SAVE_STATE_WAIT_ACTIVE;
            char* choiceA;
            char* question = BdatGetStrByTableKey("MNU_sysmes", "name", 0x4e);
            choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x4f);
            char* choiceB = BdatGetStrByTableKey("MNU_sysmes", "name", 0x50);
            mSysWin.setKindContent(question, nullptr);
            mSysWin.setTwoTextValues(choiceA, choiceB);
            mSysWin.applyKind(0);
            mSysWin.open();
        }
        break;
    }
    case SYS_WIN_SAVE_STATE_WAIT_ACTIVE:
        if (mSysWin.isIdle()) {
            mState = SYS_WIN_SAVE_STATE_INPUT;
            mCur18.SetVisible(1);
            mCur18.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin, mCursor));
        }
        break;
    case SYS_WIN_SAVE_STATE_INPUT:
        // Input handling for the open dialog.
        HandleInput();
        break;
    case SYS_WIN_SAVE_STATE_CLOSING:
        // Closing transition finished - hand control back to the UI.
        if (mSysWin.isIdle()) {
            if (mCursor == 0)
                CUICfManager::createSaveMenu(1, 1);
            mIsBlocking = false;
            mRemoveRequest = true;
        }
        break;
    }

    mSysWin.dispatchPhase();
    mCur18.Update();
}

void CSysWinSave::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSysWin.drawLayout(&drawInfo);
    mCur18.DrawLayout(&drawInfo);
}

CSysWinSave* CSysWinSave::create(CProcess* registerParent, CScn* scene) {
    if (sInstance != nullptr)
        return nullptr;

    CSysWinSave* obj = new (CWorkThreadSystem::getWorkMem())
        CSysWinSave(scene);
    sInstance = obj;
    obj->Regist(registerParent, false);
    return sInstance;
}

bool CSysWinSave::isCreated() {
    return sInstance != nullptr;
}

void CSysWinSave::HandleInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 confirm;
    u32 cancel;
    u32 up;
    u32 down;
    if (cf::CfGameManager::isClassicController(-1)) {
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
    } else {
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
    }

    if (confirm) {
        mState = SYS_WIN_SAVE_STATE_CLOSING;
        mSysWin.close();
        mCur18.SetVisible(0);
        playUISound(3);
    } else if (cancel) {
        mState = SYS_WIN_SAVE_STATE_CLOSING;
        mSysWin.close();
        mCur18.SetVisible(0);
        mCursor = 1;
        playUISound(6);
    } else if (up) {
        mCursor = mCursor - 1;
        if (mCursor < 0) {
            mCursor = 1;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mCursor);
        mCur18.setRootPaneTranslate(&pos);
        playUISound(1);
    } else if (down) {
        mCursor = mCursor + 1;
        if (mCursor > 1) {
            mCursor = 0;
        }
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mCursor);
        mCur18.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

