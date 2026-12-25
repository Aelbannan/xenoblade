#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"

#include "kyoshin/menu/CMenuArtsSet.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "monolib/util/MemManager.hpp"        // mtl::MemManager::allocate
#include "monolib/work/CProcess.hpp"          // CProcess::Regist
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp" // CWorkThreadSystem::getWorkMem
#include <cstddef>
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"

CMenuArtsSet::~CMenuArtsSet() {}

void CMenuArtsSet::Init() {
    cf::CfGameManager::setPresentationFlag(1);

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
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuArtsSet::Move() {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }
    switch (mState) {
    case 0:
        if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
            mList.isReady() != 0) {
            mTitleAHelp.beginOpen();
            mList.beginOpen();
            mState = 1;
            playUISound(0x6d);
        }
        break;
    case 1:
        if (mTitleAHelp.isIdle() != 0 && mList.isIdle() != 0) {
            mState = 2;
        }
        break;
    case 2:
        handleInput();
        break;
    case 3:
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
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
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
        return 0;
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
        if ((pad->mTurboPressButtonFlags & 0x02000000) != 0 && switchChar != 0) {
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mList.selectPrevPc();
            }
        } else if ((pad->mTurboPressButtonFlags & 0x04000000) != 0 && switchChar != 0) {
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mList.selectNextPc();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x00200000) != 0) {
            mList.confirm();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00400000) != 0) {
            if (mList.isBusy() != 0) {
                mList.cancel();
            } else if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mTitleAHelp.beginClose();
                mList.beginClose();
                mState = 3;
            }
        } else if ((pad->mTurboPressButtonFlags & 0x00008004) != 0) {
            mList.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & 0x00010008) != 0) {
            mList.cursorDown();
        } else if ((pad->mTurboPressButtonFlags & 0x00002001) != 0) {
            mList.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & 0x00004002) != 0) {
            mList.cursorRight();
        } else if ((pad->mPad.mPressedButtonFlags & 0x01000000) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.pick();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x10000000) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.clearSlot();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x00800000) != 0 &&
                   mList.isLevelUpOpen() == 0) {
            // Leave the whole main menu.
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else if (mList.isWindowOpen() == 0) {
                CMainMenu* mainMenu = CMainMenu::getInstance();
                if (mainMenu != 0) {
                    mainMenu->requestClose();
                    playUISound(6);
                }
                mState = 4;
                mRemoveRequest = 1;
            }
        }
    } else {
        // Wii Remote: holding the trigger switches character with the d-pad.
        mList.setPcCursorVisible(0);
        if ((pad->mPad.mHeldButtonFlags & 0x00001000) != 0 &&
            mList.isBusy() == 0 &&
            getPartyCount() > 1) {
            if (mTimer > 1.0f) {
                playUISound(2);
            }
            mTimer = 0.0f;
            mList.setPcCursorVisible(1);
            if ((pad->mTurboPressButtonFlags & 0x00002001) != 0) {
                if (mList.isSlotsEmpty() != 0) {
                    mList.openNoArtsMessage();
                } else {
                    mList.selectPrevPc();
                }
            } else if ((pad->mTurboPressButtonFlags & 0x00004002) != 0) {
                if (mList.isSlotsEmpty() != 0) {
                    mList.openNoArtsMessage();
                } else {
                    mList.selectNextPc();
                }
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x00000010) != 0) {
            mList.confirm();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00000020) != 0) {
            if (mList.isBusy() != 0) {
                mList.cancel();
            } else if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else {
                mTitleAHelp.beginClose();
                mList.beginClose();
                mState = 3;
            }
        } else if ((pad->mTurboPressButtonFlags & 0x00008004) != 0) {
            mList.cursorUp();
        } else if ((pad->mTurboPressButtonFlags & 0x00010008) != 0) {
            mList.cursorDown();
        } else if ((pad->mTurboPressButtonFlags & 0x00002001) != 0) {
            mList.cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & 0x00004002) != 0) {
            mList.cursorRight();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00000800) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.pick();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x00000080) != 0) {
            if (mList.isLevelUpOpen() == 0) {
                mList.clearSlot();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x00000400) != 0 &&
                   mList.isLevelUpOpen() == 0) {
            if (mList.isSlotsEmpty() != 0) {
                mList.openNoArtsMessage();
            } else if (mList.isWindowOpen() == 0) {
                CMainMenu* mainMenu = CMainMenu::getInstance();
                if (mainMenu != 0) {
                    mainMenu->requestClose();
                    playUISound(6);
                }
                mState = 4;
                mRemoveRequest = 1;
            }
        }
    }
    u32 helpMode = mList.getKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)helpMode);
}
