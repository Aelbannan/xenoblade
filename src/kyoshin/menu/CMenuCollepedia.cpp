
#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/GX.h>
#include "kyoshin/menu/CMenuCollepedia.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance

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
    cf::CfGameManager::setPresentationFlag(1);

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
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuCollepedia::Move() {
    switch (mState) {
    case COLLEPEDIA_STATE_BEGIN_OPEN:
        Colle_BeginOpen();
        break;
    case COLLEPEDIA_STATE_OPEN_MENU:
        Colle_OpenMenu();
        break;
    case COLLEPEDIA_STATE_HANDLE_INPUT:
        Colle_HandleInput();
        break;
    case COLLEPEDIA_STATE_MARK_CLOSING:
        Colle_MarkClosing();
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
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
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
void CMenuCollepedia::Colle_BeginOpen() {
    if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
        (&mCollepedia)->winIsReady() != 0) {
        if ((&mCollepedia)->canClaim() != 0) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        mTitleAHelp.beginOpen();
        (&mCollepedia)->beginOpenS();
        mState = COLLEPEDIA_STATE_OPEN_MENU;
        playUISound(0x6d);
    }
}

// Advance the collepedia menu: once the title bar is idle and the collepedia
// core is ready, open the menu (state 2).
void CMenuCollepedia::Colle_OpenMenu() {
    if (mTitleAHelp.isIdle() != 0) {
        if ((&mCollepedia)->getInputOk() != 0) {
            mState = COLLEPEDIA_STATE_HANDLE_INPUT;
        }
    }
}

// Input while the menu is open.
void CMenuCollepedia::Colle_HandleInput() {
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
        if ((&mCollepedia)->canClaim() != 0) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mTurboPressButtonFlags & 0x02000000) != 0) {
            (&mCollepedia)->prevCatPg();
        } else if ((pad->mTurboPressButtonFlags & 0x04000000) != 0) {
            (&mCollepedia)->nextCatPg();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00200000) != 0) {
            (&mCollepedia)->onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00400000) != 0) {
            Colle_NavigateBack();
        } else if ((pad->mTurboPressButtonFlags & 0x8004) != 0) {
            (&mCollepedia)->cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & 0x10008) != 0) {
            (&mCollepedia)->cursorRight();
        } else if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
            (&mCollepedia)->cursorUp();
        } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
            (&mCollepedia)->cursorDown();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00800000) != 0) {
            Colle_CloseMenu();
        }
    } else {
        // Wiimote/Nunchuk layout.
        if ((&mCollepedia)->canClaim() != 0) {
            mTitleAHelp.layoutHelpRow(0x50);
        } else {
            mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mPad.mHeldButtonFlags & 0x1000) != 0 && (&mCollepedia)->isBusy() == 0) {
            // Holding the trigger pages through categories with the d-pad.
            mTitleAHelp.layoutHelpRow(0x52);
            if (mTimer > 1.0f) {
                playUISound(2);
            }
            mTimer = 0.0f;
            if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
                (&mCollepedia)->prevCatPg();
            } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
                (&mCollepedia)->nextCatPg();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x10) != 0) {
            (&mCollepedia)->onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & 0x20) != 0) {
            Colle_NavigateBack();
        } else if ((pad->mTurboPressButtonFlags & 0x8004) != 0) {
            (&mCollepedia)->cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & 0x10008) != 0) {
            (&mCollepedia)->cursorRight();
        } else if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
            (&mCollepedia)->cursorUp();
        } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
            (&mCollepedia)->cursorDown();
        } else if ((pad->mPad.mPressedButtonFlags & 0x400) != 0) {
            Colle_CloseMenu();
        }
    }
}

// Same idle+advance check as Colle_OpenMenu, but marks the menu as closing
// (mRemoveRequest = 1) instead of opening.
void CMenuCollepedia::Colle_MarkClosing() {
    if (mTitleAHelp.isIdle() != 0) {
        if ((&mCollepedia)->getInputOk() != 0) {
            mRemoveRequest = 1;
        }
    }
}

// Navigate the collepedia menu: forward input to the core, or close the
// detail view and return to the list (state 3).
void CMenuCollepedia::Colle_NavigateBack() {
    if ((&mCollepedia)->isOverlay() != 0) {
        (&mCollepedia)->onCancel();
    } else {
        if ((&mCollepedia)->isBusy() == 0) {
            mTitleAHelp.beginClose();
            (&mCollepedia)->reqCloseVw();
            mState = COLLEPEDIA_STATE_MARK_CLOSING;
        }
    }
}

// Close the collepedia menu: when the core is not blocking, run the close
// sequence (save prompt + close sound) and set state 4.
void CMenuCollepedia::Colle_CloseMenu() {
    if ((&mCollepedia)->isBusy() == 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != 0) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mState = COLLEPEDIA_STATE_CLOSED;
        mRemoveRequest = 1;
    }
}

