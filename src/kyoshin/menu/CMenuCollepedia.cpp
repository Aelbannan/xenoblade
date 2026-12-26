#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/GX.h>
#include "kyoshin/menu/CMenuCollepedia.hpp"
#include "kyoshin/CMainMenu.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <new>

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"

// name-guess
CMenuCollepedia* CMenuCollepedia::sInstance;

CMenuCollepedia::CMenuCollepedia(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mState(COLLEPEDIA_STATE_LOADING), mTimer(0.0f) {}

CMenuCollepedia::~CMenuCollepedia() {}

void CMenuCollepedia::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    char* name = BdatGetStrByTableKey("MNU_collect", "name", 0x9);

    mTitleAHelp = CTitleAHelp(name, 0x50);

    mTitleAHelp.load();

    mCollepedia = CCollepedia();

    mCollepedia.load();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuCollepedia::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mCollepedia.cleanup();

    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

void CMenuCollepedia::Move() {
    switch (mState) {
    case COLLEPEDIA_STATE_LOADING:
        beginOpen();
        break;
    case COLLEPEDIA_STATE_OPENING:
        waitOpen();
        break;
    case COLLEPEDIA_STATE_INPUT:
        handleInput();
        break;
    case COLLEPEDIA_STATE_CLOSING:
        waitClose();
        break;
    default:
        break;
    }
    mBgTex.update();
    mTitleAHelp.updateHelp();
    mCollepedia.update();
}

void CMenuCollepedia::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mCollepedia.draw(&drawInfo);
}

CMenuCollepedia* CMenuCollepedia::create(CProcess* registParent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuCollepedia* menu = new (CWorkThreadSystem::getWorkMem()) CMenuCollepedia(scene);
    CMenuCollepedia::sInstance = menu;
    menu->Regist(registParent, false);
    return CMenuCollepedia::sInstance;
}

bool CMenuCollepedia::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuCollepedia::beginOpen() {
    if (mBgTex.isLoaded() && mTitleAHelp.isInitialized() &&
        mCollepedia.isReady() != 0) {
        if (mCollepedia.canCollect()) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        mTitleAHelp.beginOpen();
        mCollepedia.open();
        mState = COLLEPEDIA_STATE_OPENING;
        playUISound(0x6d);
    }
}

// Starts the input once everything is open.
void CMenuCollepedia::waitOpen() {
    if (mTitleAHelp.isIdle()) {
        if (mCollepedia.isIdle() != 0) {
            mState = COLLEPEDIA_STATE_INPUT;
        }
    }
}

// Input while the menu is open.
void CMenuCollepedia::handleInput() {
    if (CMenuGetItemMulti::isActive()) {
        return;
    }
    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1)) {
        // Classic controller layout.
        if (mCollepedia.canCollect()) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0) {
            mCollepedia.prevPage();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0) {
            mCollepedia.nextPage();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mCollepedia.onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            navigateBack();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mCollepedia.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mCollepedia.cursorDown();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mCollepedia.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mCollepedia.cursorRight();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_X) != 0) {
            closeMenu();
        }
    } else {
        // Wiimote/Nunchuk layout.
        if (mCollepedia.canCollect()) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 && !mCollepedia.isBusy()) {
            // While Z is held, left and right turn the categories.
            mTitleAHelp.layoutHelpRow(0x52);
            if (mTimer > 1.0f) {
                playUISound(2);
            }
            mTimer = 0.0f;
            if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                mCollepedia.prevPage();
            } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                mCollepedia.nextPage();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0) {
            mCollepedia.onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            navigateBack();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mCollepedia.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mCollepedia.cursorDown();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mCollepedia.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mCollepedia.cursorRight();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0) {
            closeMenu();
        }
    }
}

// Closed: the screen goes away.
void CMenuCollepedia::waitClose() {
    if (mTitleAHelp.isIdle()) {
        if (mCollepedia.isIdle() != 0) {
            mRemoveRequest = true;
        }
    }
}

// Closes what is open over the page, else the menu.
void CMenuCollepedia::navigateBack() {
    if (mCollepedia.isWindowOpen()) {
        mCollepedia.onCancel();
    } else {
        if (!mCollepedia.isBusy()) {
            mTitleAHelp.beginClose();
            mCollepedia.close();
            mState = COLLEPEDIA_STATE_CLOSING;
        }
    }
}

// Closes the main menu too.
void CMenuCollepedia::closeMenu() {
    if (!mCollepedia.isBusy()) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mState = COLLEPEDIA_STATE_CLOSED;
        mRemoveRequest = true;
    }
}

