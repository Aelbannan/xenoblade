
#include "monolib.mch"
#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/makecrystal/CMakeCrystalWin.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CPartyStateWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CTaskManager.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/CTaskGameEff.hpp"

CMakeCrystalWin::CMakeCrystalWin(CMenuMakeCrystal* menu, CScn* menuScene)
    : mMenu(menu), mMenuScene(menuScene), mScene(nullptr), mView(nullptr), mTitleAHelp(nullptr, 0), mModelDisp(nullptr),
      mCrystalBox(0), mLoad(0) {
    mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_LOADING;
    mFinished = 0;
}

CMakeCrystalWin::~CMakeCrystalWin() {}

// Opens the window's view and scene, then builds the title help, crystal box, model
// display and loading overlay.
void CMakeCrystalWin::mkCrystalBuildWin() {
    mView = CTaskGame::getInstance()->getThread()->pssCreateView("CMakeCrystalWin", CTaskGame::getInstance()->getView(), 0);
    mView->setRect(cf::CfGameManager::getMainView()->getRect());
    mView->setClearColor(ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mView->setColorClear(false);

    ScnInitParam param(mMenuScene, 20.0f, 0x20, 0x20, 8);
    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), "CMakeCrystalScn", 0xD0000, mtl::MemManager::getHandleMEM2(), &param);
    mScene->swapViewParam(mView, 0);
    mScene->mVirtualLight->initLights2();
    CTaskGameEff::registerScene(mScene);

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_crystal", "info", 1), 0x30);
    mTitleAHelp.load();
    mCrystalBox = CMCCrystalBox(0);
    mCrystalBox.initCrystalBoxResources();
    mModelDisp = CModelDispMakeCrystal(mScene);
    mModelDisp.InitFiles();
    mLoad = CLoad(1);
    mLoad.load();
    mScene->addRenderCB(this, 0xd, 0);
}

// Closes the crystal window: removes the render callback from the scene, releases the
// four parts, and detaches and clears the child work thread's view.
void CMakeCrystalWin::mkCrystalTeardown() {
    CDeviceVI::waitForDrawDone();

    CScn* scene = mScene;
    if (scene != nullptr) {
        scene->removeRenderCB(this);
    }

    mTitleAHelp.teardown();
    mModelDisp.CleanupFiles();
    mCrystalBox.teardownCrystalBox();
    mLoad.term();

    CScn* scene2 = mScene;
    if (scene2 != nullptr) {
        CTaskGameEff::unregisterScene(scene2);
        mScene->mStopped = 1;
        mScene->SetRemove();
        mScene = nullptr;
    }

    CView* view = mView;
    if (view != nullptr) {
        WORK_ID workID = view->mWorkID;
        CTaskGame* game = CTaskGame::getInstance();
        game->mThread->pssDetachView(workID);
        mView->wkSetEvent(CWorkThread::EVT_EXIT);
        mView = nullptr;
    }
}

// Runs the current state, then updates the view and the parts.
void CMakeCrystalWin::mkCrystalTick() {
    switch (mState) {
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_LOADING: stepLoading(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_OPENING: stepOpening(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT: handleBoxInput(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_CLOSING: stepClosing(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_PAIR_OPENING: stepPairOpening(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_PAIR_SELECT: handlePairInput(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_PAIR_CLOSING: stepPairClosing(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CLOSING: stepBoxClosing(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_LOADING: stepModelLoading(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_OPENING: stepModelOpening(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL: stepModel(); break;
    case CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_CLOSING: stepModelClosing(); break;
    }
    if (mView != nullptr) {
        mView->setRect(ml::CRect16(ml::CPnt16(0, 0), gmCurrentView->mRectData.mViewSize));
    }
    mTitleAHelp.updateHelp();
    mModelDisp.TickAll();
    mCrystalBox.updateCrystalBoxState();
    mLoad.update();
}

bool CMakeCrystalWin::isFinished() { return mFinished; }

// Returns 0 only when the game is not busy, the crystal box is inactive and the window
// state is between 1 and 6.
int CMakeCrystalWin::mkCrystalIsBusyState() {
    if (CMenuTutorial::isCreated()) {
        return 1;
    }
    if (mCrystalBox.getCrystalBoxSysWin() != 0) {
        return 1;
    }
    u8 state = mState;
    int result = 1;
    if (state < CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CLOSING &&
        state != CMakeCrystalWin::MAKE_CRYSTAL_STATE_LOADING) {
        result = 0;
    }
    return result;
}

CScn* CMakeCrystalWin::getScene() { return mScene; }

// Opens the window when everything has loaded.
void CMakeCrystalWin::stepLoading() {
    if (mTitleAHelp.isInitialized()) {
        if (mCrystalBox.isCrystalBoxReady()) {
            if (mLoad.isLoadReady()) {
                mTitleAHelp.beginOpen();
                mCrystalBox.openCrystalBox();
                mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_OPENING;
                playUISound(0x6d);
            }
        }
    }
}

void CMakeCrystalWin::stepOpening() {
    if (mTitleAHelp.isIdle()) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
        }
    }
}

// Input in the crystal box. Once the crystals are chosen the two characters are.
void CMakeCrystalWin::handleBoxInput() {
    if (!CMenuTutorial::isCreated()) {
        cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        int confirm;
        int cancel;
        int up;
        int down;
        int deselect;
        int left;
        int right;
        int sort;
        int detail;
        if (cf::CfGameManager::isClassicController(-1)) {
            u32 buttons = pad->mTurboPressButtonFlags;
            confirm = (pad->mPad.mPressedButtonFlags >> 21) & 1;
            cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
            up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
            left = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
            right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
            detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
            deselect = (pad->mPad.mPressedButtonFlags >> 10) & 1;
        } else {
            u32 buttons = pad->mTurboPressButtonFlags;
            confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
            cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
            up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
            left = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
            right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
            detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
            deselect = (pad->mPad.mPressedButtonFlags >> 6) & 1;
        }

        if (confirm != 0) {
            mCrystalBox.handleCrystalBoxConfirm();
            if (mCrystalBox.getCrystalBoxActive() == 0) {
                mCrystalBox.openPairSelect();
                mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_PAIR_OPENING;
            }
        } else if (cancel != 0) {
            if (mCrystalBox.isCrystalBoxBusy()) {
                mCrystalBox.cancelCrystalBox(1);
            } else {
                mCrystalBox.cancelCrystalBox(1);
                if (mCrystalBox.getCrystalBoxActive() == 0) {
                    mTitleAHelp.beginClose();
                    mCrystalBox.closeCrystalBox();
                    mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_CLOSING;
                }
            }
        } else if (up != 0) {
            mCrystalBox.cursorUp();
        } else if (down != 0) {
            mCrystalBox.cursorDown();
        } else if (left != 0) {
            mCrystalBox.cursorLeft();
        } else if (right != 0) {
            mCrystalBox.cursorRight();
        } else if (sort != 0) {
            mCrystalBox.toggleCrystalSortMenu();
        } else if (detail != 0) {
            mCrystalBox.showSkillHelp();
        } else if (deselect != 0) {
            mCrystalBox.deselectCrystalBoxItem();
        }
        int action = mCrystalBox.getCrystalBoxAction();
        mTitleAHelp.layoutHelpRow((u8)action);
    }
}

void CMakeCrystalWin::stepClosing() {
    if (mTitleAHelp.isIdle()) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mFinished = 1;
        }
    }
}

void CMakeCrystalWin::stepPairOpening() {
    if (mCrystalBox.getCrystalBoxActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x37);
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_PAIR_SELECT;
    }
}

// Input while the two characters are chosen.
void CMakeCrystalWin::handlePairInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int cancel;
    int confirm;
    int up;
    int down;
    int left;
    int right;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 buttons = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (pressed >> 21) & 1;
        right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pressed >> 22) & 1;
    } else {
        u32 buttons = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (pressed >> 4) & 1;
        right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pressed >> 5) & 1;
    }

    if (confirm != 0) {
        mCrystalBox.handleCrystalBoxConfirm();
        if (mCrystalBox.getCrystalBoxActive() == 0) {
            mTitleAHelp.layoutHelpRow(0);
            mCrystalBox.leaveCrystalBox();
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CLOSING;
        }
    } else if (cancel != 0) {
        mCrystalBox.cancelCrystalBox(1);
        if (mCrystalBox.getCrystalBoxActive() == 0) {
            mCrystalBox.closePairSelect();
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_PAIR_CLOSING;
        }
    } else if (up != 0) {
        mCrystalBox.cursorUp();
    } else if (down != 0) {
        mCrystalBox.cursorDown();
    } else if (left != 0) {
        mCrystalBox.cursorLeft();
    } else if (right != 0) {
        mCrystalBox.cursorRight();
    }
}

// Back in the crystal box.
void CMakeCrystalWin::stepPairClosing() {
    if (mCrystalBox.getCrystalBoxActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x34);
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
    }
}

// The box has closed: loads the crafting scene for the chosen crystals and characters.
void CMakeCrystalWin::stepBoxClosing() {
    if (mTitleAHelp.isIdle()) {
        if (mCrystalBox.getCrystalBoxActive() != 0) {
            mCrystalBox.teardownCrystalBox();
            mModelDisp.setEntries(mCrystalBox.rebuildCrystalBoxSelTable());

            u8 a = mCrystalBox.getMainMember();
            u8 b = mCrystalBox.getPartner();
            mModelDisp.SetMembers(a, b);
            if ((u32)a >= 3 || (u32)b >= 3) {
                mLoad.fadeIn();
            }
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_LOADING;
        }
    }
}

void CMakeCrystalWin::stepModelLoading() {
    if (mModelDisp.IsReady()) {
        mModelDisp.Start();
        mLoad.fadeOut();
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_OPENING;
    }
}

void CMakeCrystalWin::stepModelOpening() {
    if (mTitleAHelp.isIdle()) {
        if (mModelDisp.isIdle()) {
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL;
        }
    }
}

// The crafting scene runs.
void CMakeCrystalWin::stepModel() {
    if (mModelDisp.isEnded()) {
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_MODEL_CLOSING;
        mTitleAHelp.beginClose();
    }
    int mode = mModelDisp.GetKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)mode);
}

// The scene is over: starts anew with the crystal box, or closes the window.
void CMakeCrystalWin::stepModelClosing() {
    if (mTitleAHelp.isIdle()) {
        if (mModelDisp.isAgain()) {
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_LOADING;
            mModelDisp.CleanupFiles();

            mCrystalBox = CMCCrystalBox(0);
            mCrystalBox.initCrystalBoxResources();
            mModelDisp = CModelDispMakeCrystal(mScene);
            mModelDisp.InitFiles();
            mTitleAHelp.layoutHelpRow(0x30);
        } else {
            mFinished = 1;
        }
    }
}

// Draws the four parts of the window.
void CMakeCrystalWin::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mModelDisp.DrawAll(&drawInfo);
    mCrystalBox.drawCrystalBox(&drawInfo);
    mLoad.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}
