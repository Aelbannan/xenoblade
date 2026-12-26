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
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBgTex.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfNandManager.hpp"

CMenuSave::CMenuSave(CScn* scene, bool isLoad, bool isEventSave, bool stopsTime)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mSaveLoad(0, 0) {
    mIsLoad = isLoad;
    mIsEventSave = isEventSave;
    mStopsTime = stopsTime;
    mState = MENU_SAVE_STATE_LOADING;
    if (mStopsTime) {
        cf::CfGameManager::setTimeStop(1);
    }
}

CMenuSave::~CMenuSave() {}

// Rows of MNU_sysmes with the title, and the key help.
enum {
    SAVE_MENU_TITLE = 0x48,
    LOAD_MENU_TITLE = 0x49,
    SAVE_MENU_HELP = 0x69,
    LOAD_MENU_HELP = 0x6b,
};

void CMenuSave::Init() {
    if (mStopsTime) {
        cf::CfGameManager::setTimeStop(1);
    }
    if (!mIsLoad) {
        cf::CfNandManager::startCapture();
    }

    mBgTex = CBgTex(0);
    mBgTex.load();

    char* name = BdatGetStrByTableKey("MNU_sysmes", "name", !mIsLoad ? SAVE_MENU_TITLE : LOAD_MENU_TITLE);
    mTitleAHelp = CTitleAHelp(name, !mIsLoad ? SAVE_MENU_HELP : LOAD_MENU_HELP);
    mTitleAHelp.load();

    mSaveLoad = CSaveLoad(mIsLoad, mIsEventSave);
    mSaveLoad.load();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuSave::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mSaveLoad.teardown();

    sInstance = nullptr;

    if (!mIsLoad) {
        cf::CfNandManager::endCapture();
    }
    if (mStopsTime) {
        cf::CfGameManager::setTimeStop(0);
    }
}

void CMenuSave::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    switch (mState) {
    case MENU_SAVE_STATE_LOADING:
        beginOpen();
        break;
    case MENU_SAVE_STATE_OPENING:
        waitOpen();
        break;
    case MENU_SAVE_STATE_INPUT:
        handleInput();
        break;
    case MENU_SAVE_STATE_CLOSING:
        waitClose();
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
    if (!isMenuEnabled()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mSaveLoad.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuSave* CMenuSave::sInstance;

CMenuSave* CMenuSave::create(CProcess* parent, CScn* scene, bool isLoad,
                             bool isEventSave, bool stopsTime) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuSave* menu = new (CWorkThreadSystem::getWorkMem())
        CMenuSave(scene, isLoad, isEventSave, stopsTime);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

void stub_us_802908bc() {}

bool CMenuSave::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuSave::beginOpen() {
    if (mBgTex.isLoaded() &&
        mTitleAHelp.isInitialized() &&
        mSaveLoad.isReady()) {
        u8 helpId = mSaveLoad.getKeyHelpId();
        mTitleAHelp.layoutHelpRow(helpId);
        mTitleAHelp.beginOpen();
        mSaveLoad.open();
        mState = MENU_SAVE_STATE_OPENING;
        playUISound(0x6d);
    }
}

// The menu is open.
void CMenuSave::waitOpen() {
    if (mTitleAHelp.isIdle() &&
        mSaveLoad.isIdle()) {
        mState = MENU_SAVE_STATE_INPUT;
    }
}

// Input while the menu is open.
void CMenuSave::handleInput() {
    if (!mSaveLoad.isReady()) {
        return;
    }

    if (mSaveLoad.isDone()) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
        }
        mState = MENU_SAVE_STATE_CLOSED;
        mRemoveRequest = true;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 erase;
    u32 confirm;
    u32 cancel;
    u32 up;
    u32 down;
    u32 pageUp;
    u32 pageDown;
    u32 leave;
    if (cf::CfGameManager::isClassicController(-1)) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        erase = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_ZR) & 1;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        leave = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_X) & 1;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        erase = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_2) & 1;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        leave = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
    }

    if (confirm) {
        mSaveLoad.confirm();
    } else if (cancel) {
        if (mSaveLoad.isBusy()) {
            mSaveLoad.cancel();
        } else {
            mTitleAHelp.beginClose();
            mSaveLoad.close();
            mState = MENU_SAVE_STATE_CLOSING;
        }
    } else if (erase) {
        mSaveLoad.askDelete();
    } else if (up) {
        mSaveLoad.cursorUp();
    } else if (down) {
        mSaveLoad.cursorDown();
    } else if (pageUp) {
        mSaveLoad.pageUp();
    } else if (pageDown) {
        mSaveLoad.pageDown();
    } else if (leave) {
        if (!mIsEventSave && !mSaveLoad.isBusy()) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != nullptr) {
                mainMenu->requestClose();
            }
            playUISound(6);
            mState = MENU_SAVE_STATE_CLOSED;
            mRemoveRequest = true;
        }
    }

    u8 helpId = mSaveLoad.getKeyHelpId();
    mTitleAHelp.layoutHelpRow(helpId);
}

// Closed: the screen goes away.
void CMenuSave::waitClose() {
    if (mTitleAHelp.isIdle() &&
        mSaveLoad.isIdle()) {
        mRemoveRequest = true;
    }
}
