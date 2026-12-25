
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
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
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
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    int state = mState;
    switch (state) {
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
    // Draw only while the game task is idle and the realtime-event busy bit
    // (bit 21 of the shared mode word) is clear.
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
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
    f32 cur;
    cur = mIdleTimer;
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
        if ((turbo & 0x02000000) != 0 && special != 0) {
            mPassiveSkill.decCharIdx();
        } else if ((turbo & 0x04000000) != 0 && special != 0) {
            mPassiveSkill.incCharIdx();
        } else {
            u32 held = pad->mPad.mPressedButtonFlags;
            if ((held & 0x00200000) != 0) {
                mPassiveSkill.handleInput();
            } else if ((held & 0x00400000) != 0) {
                advanceState();
            } else if ((turbo & 0x8004) != 0) {
                mPassiveSkill.cursorDown();
            } else if (((turbo & 0x00010000) | (turbo & 0x00000008)) != 0) {
                mPassiveSkill.cursorUp();
            } else if ((turbo & 0x2001) != 0) {
                mPassiveSkill.cursorRight();
            } else if ((turbo & 0x4002) != 0) {
                mPassiveSkill.cursorLeft();
            } else if ((held & 0x00000400) != 0) {
                tryOpen();
            } else if ((held & 0x10000000) != 0) {
                mPassiveSkill.confirmAcquire();
            } else if ((held & 0x00800000) != 0) {
                confirm();
            }
        }
    } else {
        // -- Wii chain --
        mPassiveSkill.setArrowsVisible(0);
        u32 first = pad->mPad.mHeldButtonFlags;
        if ((first & 0x00001000) != 0 && getPartyCount() > 1 &&
            mPassiveSkill.isSysWinOrChoice() == 0) {
            // Reset the idle timer (sound op 2 when it had run past the F4
            // threshold), re-arm the state byte and handle the turbo masks.
            if (mIdleTimer > 1.0f) {
                playUISound(2);
            }
            mIdleTimer = 0.0f;
            mPassiveSkill.setArrowsVisible(1);
            u32 turboNow = pad->mTurboPressButtonFlags;
            if ((turboNow & 0x2001) != 0) {
                mPassiveSkill.decCharIdx();
            } else if ((turboNow & 0x4002) != 0) {
                mPassiveSkill.incCharIdx();
            }
        } else {
            u32 held = pad->mPad.mPressedButtonFlags;
            if ((held & 0x00000010) != 0) {
                mPassiveSkill.handleInput();
            } else if ((held & 0x00000020) != 0) {
                advanceState();
            } else {
                u32 turbo = pad->mTurboPressButtonFlags;
                if ((turbo & 0x8004) != 0) {
                    mPassiveSkill.cursorDown();
                } else if (((turbo & 0x00010000) | (turbo & 0x00000008)) != 0) {
                    mPassiveSkill.cursorUp();
                } else if ((turbo & 0x2001) != 0) {
                    mPassiveSkill.cursorRight();
                } else if ((turbo & 0x4002) != 0) {
                    mPassiveSkill.cursorLeft();
                } else if ((held & 0x00000040) != 0) {
                    tryOpen();
                } else if ((held & 0x00000080) != 0) {
                    mPassiveSkill.confirmAcquire();
                } else if ((held & 0x00000400) != 0) {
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

// Confirm/close handler: if the passive-skill window still has a pending
// transition, leave it alone; otherwise back out to the previous screen,
// stopping the movie player first if one is active.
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

