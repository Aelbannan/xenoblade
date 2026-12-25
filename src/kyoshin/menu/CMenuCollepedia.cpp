
#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/GX.h>
#include "kyoshin/menu/CMenuCollepedia.hpp"
#include "kyoshin/CMainMenu.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CBgTexApi.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <new>

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"

// name-guess
CMenuCollepedia* CMenuCollepedia::sInstance;

CMenuCollepedia::CMenuCollepedia(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mState(COLLEPEDIA_STATE_BEGIN_OPEN), mTimer(0.0f) {}

CMenuCollepedia::~CMenuCollepedia() {}

void CMenuCollepedia::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    char* name = BdatTouchStringCell("MNU_collect", "name", 0x9);

    mTitleAHelp = CTitleAHelp(name, 0x50);

    mTitleAHelp.load();

    mCollepedia = CCollepedia();

    mCollepedia.startLoads();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuCollepedia::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mCollepedia.freeAllRes();

    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

void CMenuCollepedia::Move() {
    switch (mState) {
    case COLLEPEDIA_STATE_BEGIN_OPEN:
        beginOpen();
        break;
    case COLLEPEDIA_STATE_WAIT_OPEN:
        waitOpen();
        break;
    case COLLEPEDIA_STATE_HANDLE_INPUT:
        handleInput();
        break;
    case COLLEPEDIA_STATE_MARK_CLOSING:
        markClosing();
        break;
    default:
        break;
    }
    mBgTex.update();
    mTitleAHelp.updateHelp();
    mCollepedia.doFrameUpd();
}

void CMenuCollepedia::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mCollepedia.drawWindow(&drawInfo);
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

int CMenuCollepedia::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuCollepedia::beginOpen() {
    if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
        mCollepedia.winIsReady() != 0) {
        if (mCollepedia.canClaim() != 0) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        mTitleAHelp.beginOpen();
        mCollepedia.beginOpenS();
        mState = COLLEPEDIA_STATE_WAIT_OPEN;
        playUISound(0x6d);
    }
}

// Starts the input once everything is open. name-guess
void CMenuCollepedia::waitOpen() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mCollepedia.getInputOk() != 0) {
            mState = COLLEPEDIA_STATE_HANDLE_INPUT;
        }
    }
}

// Input while the menu is open.
void CMenuCollepedia::handleInput() {
    if (CMenuGetItemMulti::isActive() != 0) {
        return;
    }
    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Classic controller layout.
        if (mCollepedia.canClaim() != 0) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0) {
            mCollepedia.prevCatPg();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0) {
            mCollepedia.nextCatPg();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mCollepedia.onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            navigateBack();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mCollepedia.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mCollepedia.cursorRight();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mCollepedia.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mCollepedia.cursorDown();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_X) != 0) {
            closeMenu();
        }
    } else {
        // Wiimote/Nunchuk layout.
        if (mCollepedia.canClaim() != 0) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 && mCollepedia.isBusy() == 0) {
            // Holding the trigger pages through categories with the d-pad.
            mTitleAHelp.layoutHelpRow(0x52);
            if (mTimer > 1.0f) {
                playUISound(2);
            }
            mTimer = 0.0f;
            if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                mCollepedia.prevCatPg();
            } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                mCollepedia.nextCatPg();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0) {
            mCollepedia.onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            navigateBack();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mCollepedia.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mCollepedia.cursorRight();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mCollepedia.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mCollepedia.cursorDown();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0) {
            closeMenu();
        }
    }
}

// Asks for the removal of the menu once everything has closed.
void CMenuCollepedia::markClosing() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mCollepedia.getInputOk() != 0) {
            mRemoveRequest = 1;
        }
    }
}

// Navigate the collepedia menu: forward input to the core, or close the
// detail view and return to the list (state 3).
void CMenuCollepedia::navigateBack() {
    if (mCollepedia.isOverlay() != 0) {
        mCollepedia.onCancel();
    } else {
        if (mCollepedia.isBusy() == 0) {
            mTitleAHelp.beginClose();
            mCollepedia.reqCloseVw();
            mState = COLLEPEDIA_STATE_MARK_CLOSING;
        }
    }
}

// Close the collepedia menu: when the core is not blocking, run the close
// sequence (save prompt + close sound) and set state 4.
void CMenuCollepedia::closeMenu() {
    if (mCollepedia.isBusy() == 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mState = COLLEPEDIA_STATE_CLOSED;
        mRemoveRequest = 1;
    }
}

