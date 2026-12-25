// The save and load screen.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuSave.hpp"

#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/GX.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CBgTexApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfNandManager.hpp"

CMenuSave::CMenuSave(CScn* scene, bool isLoad, bool cantCancel, bool setsPresentation)
    : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mSaveLoad(0, 0) {
    mIsLoad = isLoad;
    mCantCancel = cantCancel;
    mSetsPresentation = setsPresentation;
    mState = MENU_SAVE_STATE_OPEN;
    if (mSetsPresentation) {
        cf::CfGameManager::setPresentationFlag(1);
    }
}

CMenuSave::~CMenuSave() {}

// MNU_sysmes title row and title-bar help id for the save (mIsLoad == 0)
// and load variants of this screen.
enum {
    SAVE_MENU_TITLE = 0x48,
    LOAD_MENU_TITLE = 0x49,
    SAVE_MENU_HELP = 0x69,
    LOAD_MENU_HELP = 0x6b,
};

void CMenuSave::Init() {
    if (mSetsPresentation != 0) {
        cf::CfGameManager::setPresentationFlag(1);
    }
    if (mIsLoad == 0) {
        cf::CfNandManager::allocCaptureBufs();
    }

    mBgTex = CBgTex(0);
    mBgTex.load();

    char* name = BdatTouchStringCell("MNU_sysmes", "name", mIsLoad == 0 ? SAVE_MENU_TITLE : LOAD_MENU_TITLE);
    mTitleAHelp = CTitleAHelp(name, mIsLoad == 0 ? SAVE_MENU_HELP : LOAD_MENU_HELP);
    mTitleAHelp.load();

    mSaveLoad = CSaveLoad(mIsLoad, mCantCancel);
    mSaveLoad.loadSaveData();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuSave::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mSaveLoad.reset();

    sInstance = nullptr;

    if (mIsLoad == 0) {
        cf::CfNandManager::destroy();
    }
    if (mSetsPresentation != 0) {
        cf::CfGameManager::setPresentationFlag(0);
    }
}

void CMenuSave::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    switch (mState) {
    case MENU_SAVE_STATE_OPEN:
        openSaveMenu();
        break;
    case MENU_SAVE_STATE_ADVANCE:
        advanceSaveMenuPhase();
        break;
    case MENU_SAVE_STATE_INPUT:
        handleSaveMenuInput();
        break;
    case MENU_SAVE_STATE_FLAG_READY:
        flagSaveMenuReady();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mSaveLoad.update();
}

void CMenuSave::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mSaveLoad.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuSave* CMenuSave::sInstance;

CMenuSave* CMenuSave::create(CProcess* parent, CScn* scene, bool isLoad,
                             bool cantCancel, bool setsPresentation) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuSave* menu = new (CWorkThreadSystem::getWorkMem())
        CMenuSave(scene, isLoad, cantCancel, setsPresentation);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

void stub_us_802908bc() {}

u32 CMenuSave::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuSave::openSaveMenu() {
    if (mBgTex.isLoaded() != 0 &&
        mTitleAHelp.isInitialized() != 0 &&
        mSaveLoad.isReady() != 0) {
        u8 slot = mSaveLoad.getHelpKind();
        mTitleAHelp.layoutHelpRow(slot);
        mTitleAHelp.beginOpen();
        mSaveLoad.open();
        mState = MENU_SAVE_STATE_ADVANCE;
        playUISound(0x6d);
    }
}

// The menu is open.
void CMenuSave::advanceSaveMenuPhase() {
    if (mTitleAHelp.isIdle() != 0 &&
        mSaveLoad.getIdle() != 0) {
        mState = MENU_SAVE_STATE_INPUT;
    }
}

// Input while the menu is open.
void CMenuSave::handleSaveMenuInput() {
    if (mSaveLoad.isReady() == 0) {
        return;
    }

    if (mSaveLoad.getDone() != 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != 0) {
            mainMenu->requestClose();
        }
        mState = MENU_SAVE_STATE_CLOSED;
        mRemoveRequest = 1;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 erase;
    u32 confirm;
    u32 cancel;
    u32 up;
    u32 down;
    u32 pageUp;
    u32 pageDown;
    u32 finish;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        erase = (pad->mPad.mPressedButtonFlags >> 28) & 1;
        confirm = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        finish = (pad->mPad.mPressedButtonFlags >> 23) & 1;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        erase = (pad->mPad.mPressedButtonFlags >> 7) & 1;
        confirm = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        finish = (pad->mPad.mPressedButtonFlags >> 10) & 1;
    }

    if (confirm) {
        mSaveLoad.confirm();
    } else if (cancel) {
        if (mSaveLoad.isBusy() != 0) {
            mSaveLoad.cancel();
        } else {
            mTitleAHelp.beginClose();
            mSaveLoad.close();
            mState = MENU_SAVE_STATE_FLAG_READY;
        }
    } else if (erase) {
        mSaveLoad.openDel();
    } else if (up) {
        mSaveLoad.curUp();
    } else if (down) {
        mSaveLoad.curDown();
    } else if (pageUp) {
        mSaveLoad.pageUp();
    } else if (pageDown) {
        mSaveLoad.pageDown();
    } else if (finish) {
        if (mCantCancel == 0 && mSaveLoad.isBusy() == 0) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != 0) {
                mainMenu->requestClose();
            }
            playUISound(6);
            mState = MENU_SAVE_STATE_CLOSED;
            mRemoveRequest = 1;
        }
    }

    u8 helpKind = mSaveLoad.getHelpKind();
    mTitleAHelp.layoutHelpRow(helpKind);
}

void CMenuSave::flagSaveMenuReady() {
    if (mTitleAHelp.isIdle() != 0 &&
        mSaveLoad.getIdle() != 0) {
        mRemoveRequest = 1;
    }
}
