
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CPassiveSkill.hpp"
#include "kyoshin/menu/CMenuPassiveSkill.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuPassiveSkill.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

CMenuPassiveSkill::CMenuPassiveSkill(CScn* scene)
    : mScnRef(scene), mBgTex(0), mTitleAHelp(nullptr, 0) {
    mState = PASSIVE_SKILL_MENU_STATE_POLL_READY;
    mIdleTimer = 0.0f;
}

CMenuPassiveSkill::~CMenuPassiveSkill() {}

void CMenuPassiveSkill::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    char* name = BdatTouchStringCell("MNU_passive", "name", 1);

    mTitleAHelp = CTitleAHelp(name, 0x5a);

    mTitleAHelp.load();

    mPassiveSkill = UI::CPassiveSkill();

    mPassiveSkill.loadSkillData();

    mScnRef->addRenderCB(this, 0xd, 0);
}

void CMenuPassiveSkill::Term() {
    CDeviceVI::waitForDrawDone();

    mScnRef->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mPassiveSkill.teardown();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuPassiveSkill::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    switch (mState) {
    case PASSIVE_SKILL_MENU_STATE_POLL_READY:
        pollReady();
        break;
    case PASSIVE_SKILL_MENU_STATE_UPDATE:
        update();
        break;
    case PASSIVE_SKILL_MENU_STATE_INPUT:
        dispatchInput();
        break;
    case PASSIVE_SKILL_MENU_STATE_SET_READY:
        setReady();
        break;
    }
    mBgTex.update();
    mTitleAHelp.updateHelp();
    mPassiveSkill.update();
}

void CMenuPassiveSkill::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (isMenuEnabled() == 0) return;

    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mBgTex.draw(&drawInfo);
        mPassiveSkill.draw(&drawInfo);
        mTitleAHelp.drawHelp(&drawInfo);
    }
}

CMenuPassiveSkill* CMenuPassiveSkill::sInstance;

// Only one passive skill menu exists at a time.
CMenuPassiveSkill* CMenuPassiveSkill::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuPassiveSkill* menu = new (CWorkThreadSystem::getWorkMem()) CMenuPassiveSkill(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}
u32 CMenuPassiveSkill::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuPassiveSkill::pollReady() {
    if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
        mPassiveSkill.isReady() != 0) {
        mTitleAHelp.beginOpen();
        mPassiveSkill.open();
        mState = PASSIVE_SKILL_MENU_STATE_UPDATE;

        playUISound(0x6d);

        u8 curState = mPassiveSkill.pickOpenState();
        mTitleAHelp.layoutHelpRow(curState);
    }
}

void stub_us_80265db4() {}

// The menu is open.
void CMenuPassiveSkill::update() {
    if (mTitleAHelp.isIdle() != 0 && mPassiveSkill.isIdle() != 0) {
        mState = PASSIVE_SKILL_MENU_STATE_INPUT;
    }
}

// Input while the menu is open.
void CMenuPassiveSkill::dispatchInput() {
    if (mPassiveSkill.isIdle() == 0) {
        return;
    }

    f32 cap;
    f32 step;
    f32 cur = mIdleTimer;
    step = 1.0f;
    cap = 10.0f;
    f32 sum = cur + step;
    mIdleTimer = sum;
    if (sum > cap) {
        mIdleTimer = cap;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int isClassic = cf::CfGameManager::isClassicController(-1);

    if (isClassic != 0) {
        // -- classic-controller chain --
        int special = 0;
        if (getPartyCount() > 1 && mPassiveSkill.isSysWinOrChoice() == 0) {
            special = 1;
        }
        mPassiveSkill.setArrowsVisible(0);
        u32 turbo = pad->mTurboPressButtonFlags;
        if ((turbo & PAD_INPUT_FLAG_CLASSIC_L) != 0 && special != 0) {
            mPassiveSkill.decCharIdx();
        } else if ((turbo & PAD_INPUT_FLAG_CLASSIC_R) != 0 && special != 0) {
            mPassiveSkill.incCharIdx();
        } else {
            u32 held = pad->mPad.mPressedButtonFlags;
            if ((held & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
                mPassiveSkill.handleInput();
            } else if ((held & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
                advanceState();
            } else if ((turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
                mPassiveSkill.cursorDown();
            } else if (((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0) {
                mPassiveSkill.cursorUp();
            } else if ((turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                mPassiveSkill.cursorRight();
            } else if ((turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                mPassiveSkill.cursorLeft();
            } else if ((held & PAD_INPUT_FLAG_MINUS) != 0) {
                tryOpen();
            } else if ((held & PAD_INPUT_FLAG_CLASSIC_ZR) != 0) {
                mPassiveSkill.confirmAcquire();
            } else if ((held & PAD_INPUT_FLAG_CLASSIC_X) != 0) {
                confirm();
            }
        }
    } else {
        // -- Wii chain --
        mPassiveSkill.setArrowsVisible(0);
        if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 && getPartyCount() > 1 &&
            mPassiveSkill.isSysWinOrChoice() == 0) {
            if (mIdleTimer > 1.0f) {
                playUISound(2);
            }
            mIdleTimer = 0.0f;
            mPassiveSkill.setArrowsVisible(1);
            u32 turboNow = pad->mTurboPressButtonFlags;
            if ((turboNow & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                mPassiveSkill.decCharIdx();
            } else if ((turboNow & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                mPassiveSkill.incCharIdx();
            }
        } else {
            u32 held = pad->mPad.mPressedButtonFlags;
            if ((held & PAD_INPUT_FLAG_CORE_A) != 0) {
                mPassiveSkill.handleInput();
            } else if ((held & PAD_INPUT_FLAG_CORE_B) != 0) {
                advanceState();
            } else {
                u32 turbo = pad->mTurboPressButtonFlags;
                if ((turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0) {
                    mPassiveSkill.cursorDown();
                } else if (((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0) {
                    mPassiveSkill.cursorUp();
                } else if ((turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0) {
                    mPassiveSkill.cursorRight();
                } else if ((turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0) {
                    mPassiveSkill.cursorLeft();
                } else if ((held & PAD_INPUT_FLAG_1) != 0) {
                    tryOpen();
                } else if ((held & PAD_INPUT_FLAG_2) != 0) {
                    mPassiveSkill.confirmAcquire();
                } else if ((held & PAD_INPUT_FLAG_MINUS) != 0) {
                    confirm();
                }
            }
        }
    }

    u8 curState = mPassiveSkill.pickOpenState();
    mTitleAHelp.layoutHelpRow(curState);
}

// The menu has closed.
void CMenuPassiveSkill::setReady() {
    if (mTitleAHelp.isIdle() != 0 && mPassiveSkill.isIdle() != 0) {
        mRemoveRequest = 1;
    }
}

void CMenuPassiveSkill::advanceState() {
    if (mPassiveSkill.isFriendPage() != 0) {
        mPassiveSkill.confirm();
    } else {
        mTitleAHelp.beginClose();
        mPassiveSkill.close();
        mState = PASSIVE_SKILL_MENU_STATE_SET_READY;
    }
}

// Opens once passive skills are unlocked; after a finished game only from scenario 0x38 on.
void CMenuPassiveSkill::tryOpen() {
    bool locked = getGameFlag(FLAG_TUTORIAL + 0x33) == 0;
    if (!locked &&
        (getGameFlag(FLAG_GAME_CLEAR) == 0 || getGameFlag(FLAG_SCENARIO) >= 0x38)) {
        mPassiveSkill.closeDispatch();
    }
}

// Closes the menu and goes back to the main menu, unless a message window is open.
void CMenuPassiveSkill::confirm() {
    if (mPassiveSkill.isSysWinOpened() == 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != 0) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mState = PASSIVE_SKILL_MENU_STATE_CLOSED;
        mRemoveRequest = 1;
    }
}

