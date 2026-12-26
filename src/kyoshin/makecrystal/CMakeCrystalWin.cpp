
#include "monolib.mch"
#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/makecrystal/CMakeCrystalWin.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"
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
void CMakeCrystalWin::init() {
    mView = CTaskGame::getInstance()->getThread()->pssCreateView("CMakeCrystalWin", CTaskGame::getInstance()->getView(), 0);
    mView->setRect(cf::CfGameManager::getMainView()->getRect());
    mView->setClearColor(ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mView->setColorClear(false);

    ScnInitParam param(mMenuScene, 20.0f, 0x20, 0x20, 8);
    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), "CMakeCrystalScn", 0xD0000, mtl::MemManager::getHandleMEM2(), &param);
    mScene->setView(mView, 0);
    mScene->mVirtualLight->initLights2();
    CTaskGameEff::registerScene(mScene);

    mTitleAHelp = CTitleAHelp(BdatGetStrByTableKey("MNU_crystal", "info", 1), 0x30);
    mTitleAHelp.load();
    mCrystalBox = CMCCrystalBox(0);
    mCrystalBox.loadFiles();
    mModelDisp = CModelDispMakeCrystal(mScene);
    mModelDisp.LoadFiles();
    mLoad = CLoad(1);
    mLoad.load();
    mScene->addRenderCB(this, 0xd, 0);
}

// Closes the crystal window: removes the render callback from the scene, releases the
// four parts, and detaches and clears the child work thread's view.
void CMakeCrystalWin::term() {
    CDeviceVI::waitForDrawDone();

    CScn* scene = mScene;
    if (scene != nullptr) {
        scene->removeRenderCB(this);
    }

    mTitleAHelp.teardown();
    mModelDisp.UnloadFiles();
    mCrystalBox.term();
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
void CMakeCrystalWin::update() {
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
    mModelDisp.Update();
    mCrystalBox.update();
    mLoad.update();
}

bool CMakeCrystalWin::isFinished() { return mFinished; }

// The menu can only be closed while the crystals and the characters are chosen, with no message or tutorial open.
int CMakeCrystalWin::isBusy() {
    if (CMenuTutorial::isCreated()) {
        return 1;
    }
    if (mCrystalBox.isSysWinOpen() != 0) {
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
        if (mCrystalBox.isReady()) {
            if (mLoad.isLoadReady()) {
                mTitleAHelp.beginOpen();
                mCrystalBox.open();
                mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_OPENING;
                playUISound(0x6d);
            }
        }
    }
}

void CMakeCrystalWin::stepOpening() {
    if (mTitleAHelp.isIdle()) {
        if (mCrystalBox.isActive() != 0) {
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
        int toTabs;
        int left;
        int right;
        int sort;
        int detail;
        if (cf::CfGameManager::isClassicController(-1)) {
            u32 buttons = pad->mTurboPressButtonFlags;
            confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
            cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
            up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
            left = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
            right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_Y) & 1;
            detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
            toTabs = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
        } else {
            u32 buttons = pad->mTurboPressButtonFlags;
            confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
            cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
            up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
            down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
            left = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
            right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
            sort = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_FS_C) & 1;
            detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
            toTabs = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_1) & 1;
        }

        if (confirm != 0) {
            mCrystalBox.confirm();
            if (mCrystalBox.isActive() == 0) {
                mCrystalBox.openPairSelect();
                mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_PAIR_OPENING;
            }
        } else if (cancel != 0) {
            if (mCrystalBox.isSubMenuOpen()) {
                mCrystalBox.cancel(1);
            } else {
                mCrystalBox.cancel(1);
                if (mCrystalBox.isActive() == 0) {
                    mTitleAHelp.beginClose();
                    mCrystalBox.close();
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
            mCrystalBox.toggleSortMenu();
        } else if (detail != 0) {
            mCrystalBox.inspectSkills();
        } else if (toTabs != 0) {
            mCrystalBox.goToRankTabs();
        }
        int helpId = mCrystalBox.getKeyHelpId();
        mTitleAHelp.layoutHelpRow((u8)helpId);
    }
}

void CMakeCrystalWin::stepClosing() {
    if (mTitleAHelp.isIdle()) {
        if (mCrystalBox.isActive() != 0) {
            mFinished = 1;
        }
    }
}

void CMakeCrystalWin::stepPairOpening() {
    if (mCrystalBox.isActive() != 0) {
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
        confirm = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        u32 buttons = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (buttons & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((buttons & PAD_INPUT_FLAG_LSTICK_DOWN) | (buttons & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (buttons & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        confirm = (pressed >> PAD_INPUT_CORE_A) & 1;
        right = (buttons & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
    }

    if (confirm != 0) {
        mCrystalBox.confirm();
        if (mCrystalBox.isActive() == 0) {
            mTitleAHelp.layoutHelpRow(0);
            mCrystalBox.leave();
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_CLOSING;
        }
    } else if (cancel != 0) {
        mCrystalBox.cancel(1);
        if (mCrystalBox.isActive() == 0) {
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
    if (mCrystalBox.isActive() != 0) {
        mTitleAHelp.layoutHelpRow(0x34);
        mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_BOX_SELECT;
    }
}

// The box has closed: loads the crafting scene for the chosen crystals and characters.
void CMakeCrystalWin::stepBoxClosing() {
    if (mTitleAHelp.isIdle()) {
        if (mCrystalBox.isActive() != 0) {
            mCrystalBox.term();
            mModelDisp.setParamTable(mCrystalBox.takePlacedCrystals());

            u8 mainMember = mCrystalBox.getMainMember();
            u8 partner = mCrystalBox.getPartner();
            mModelDisp.SetMembers(mainMember, partner);
            if ((u32)mainMember >= 3 || (u32)partner >= 3) {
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
    int helpId = mModelDisp.GetKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)helpId);
}

// The scene is over: starts anew with the crystal box, or closes the window.
void CMakeCrystalWin::stepModelClosing() {
    if (mTitleAHelp.isIdle()) {
        if (mModelDisp.isAgain()) {
            mState = CMakeCrystalWin::MAKE_CRYSTAL_STATE_LOADING;
            mModelDisp.UnloadFiles();

            mCrystalBox = CMCCrystalBox(0);
            mCrystalBox.loadFiles();
            mModelDisp = CModelDispMakeCrystal(mScene);
            mModelDisp.LoadFiles();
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
    mModelDisp.Draw(&drawInfo);
    mCrystalBox.draw(&drawInfo);
    mLoad.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}
