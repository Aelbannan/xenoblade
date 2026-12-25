#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"

#include "kyoshin/menu/CMenuArtsSet.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <cstddef>
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"

CMenuArtsSet::~CMenuArtsSet() {}

void CMenuArtsSet::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    char* name = BdatTouchStringCell("MNU_battle", "name", 0x16);
    mTitleAHelp = CTitleAHelp(name, 0);
    mTitleAHelp.load();

    mList = CArtsList();
    mList.startLoad();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuArtsSet::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    mBgTex.release();
    mTitleAHelp.teardown();
    mList.teardown();
    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

void CMenuArtsSet::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    switch (mState) {
    case STATE_LOADING:
        if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
            mList.isReady() != 0) {
            mTitleAHelp.beginOpen();
            mList.beginOpen();
            mState = STATE_OPENING;
            playUISound(0x6d);
        }
        break;
    case STATE_OPENING:
        if (mTitleAHelp.isIdle() != 0 && mList.isIdle() != 0) {
            mState = STATE_SELECT;
        }
        break;
    case STATE_SELECT:
        handleInput();
        break;
    case STATE_CLOSING:
        if (mTitleAHelp.isIdle() != 0 && mList.isIdle() != 0) {
            mRemoveRequest = 1;
        }
        break;
    }
    mBgTex.update();
    mTitleAHelp.updateHelp();
    mList.update();
}

void CMenuArtsSet::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mList.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuArtsSet* CMenuArtsSet::sInstance;

CMenuArtsSet* CMenuArtsSet::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuArtsSet* menu = new (CWorkThreadSystem::getWorkMem()) CMenuArtsSet(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

u32 CMenuArtsSet::isCreated() {
    return sInstance != nullptr;
}

// The same actions for the classic controller and for the Wii Remote with Nunchuk.
void CMenuArtsSet::handleInput() {
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }

    // Idle timer ramp, clamped at its end value.
    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Classic controller: the shoulder buttons switch character while
        // the list is idle and more than one character is in the party.
        int switchChar = 0;
        if (mList.isBusy() == 0 &&
            getPartyCount() > 1) {
            switchChar = 1;
        }
        mList.setPcCursorVisible(0);
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0 && switchChar != 0) {
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mList.selectPrevPc();
            }
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0 && switchChar != 0) {
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mList.selectNextPc();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mList.confirm();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            if (mList.isBusy() != 0) {
                mList.cancel();
            } else if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mTitleAHelp.beginClose();
                mList.beginClose();
                mState = STATE_CLOSING;
            }
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mList.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mList.cursorDown();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mList.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mList.cursorRight();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.pick();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.clearSlot();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_X) != 0 &&
                   mList.isLevelUpOpen() == 0) {
            // Leave the whole main menu.
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else if (mList.isWindowOpen() == 0) {
                CMainMenu* mainMenu = CMainMenu::getInstance();
                if (mainMenu != nullptr) {
                    mainMenu->requestClose();
                    playUISound(6);
                }
                mState = STATE_CLOSED;
                mRemoveRequest = 1;
            }
        }
    } else {
        // Wii Remote: holding the trigger switches character with the d-pad.
        mList.setPcCursorVisible(0);
        if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 &&
            mList.isBusy() == 0 &&
            getPartyCount() > 1) {
            if (mTimer > 1.0f) {
                playUISound(2);
            }
            mTimer = 0.0f;
            mList.setPcCursorVisible(1);
            if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                if (mList.isSlotsEmpty() != 0) {
                    mList.openNoArtsMessage();
                } else {
                    mList.selectPrevPc();
                }
            } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                if (mList.isSlotsEmpty() != 0) {
                    mList.openNoArtsMessage();
                } else {
                    mList.selectNextPc();
                }
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0) {
            mList.confirm();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            if (mList.isBusy() != 0) {
                mList.cancel();
            } else if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mTitleAHelp.beginClose();
                mList.beginClose();
                mState = STATE_CLOSING;
            }
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
            mList.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0) {
            mList.cursorDown();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
            mList.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
            mList.cursorRight();
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_FS_C) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.pick();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_2) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.clearSlot();
            }
        } else if ((pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0 &&
                   mList.isLevelUpOpen() == 0) {
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else if (mList.isWindowOpen() == 0) {
                CMainMenu* mainMenu = CMainMenu::getInstance();
                if (mainMenu != nullptr) {
                    mainMenu->requestClose();
                    playUISound(6);
                }
                mState = STATE_CLOSED;
                mRemoveRequest = 1;
            }
        }
    }
    u32 helpMode = mList.getKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)helpMode);
}
