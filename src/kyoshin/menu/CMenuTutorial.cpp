// The screen of one tutorial.

#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CTaskGame.hpp"

#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/core/CPadManager.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuTutorial* CMenuTutorial::sInstance;

CMenuTutorial::CMenuTutorial(CScn* scene, u32 tutorialId)
    : mScene(scene), mTutorial(0, 0), mTitleAHelp(nullptr, 0) {
    mState = MENU_TUTORIAL_STATE_LOADING;
    mTutorialId = tutorialId;
    mTimeWasStopped = 0;
    mSavedInputFlags = 0;
    u32 timeStopped = (gmGameFlags & GAME_FLAG_TIME_STOP) != 0;
    mTimeWasStopped = timeStopped;
    if (timeStopped == 0) {
        cf::CfGameManager::setTimeStop(1);
    }

    pushMenuDepth();
    mSavedInputFlags = cf::CfGameManager::getEnabledInputFlags();

    // Only the A and B buttons work.
    u32 padFlags = cf::CfGameManager::isClassicController(-1)
                       ? PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B
                       : PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B;
    cf::CfGameManager::enablePadFlags((u32)-1, false);
    cf::CfGameManager::enablePadFlags(padFlags, true);
}

CMenuTutorial::~CMenuTutorial() {}

void CMenuTutorial::Init() {
    char* name = BdatGetStrByTableKey("MNU_main", "name", 0x23);

    mTitleAHelp = CTitleAHelp(name, 0x6f);

    mTitleAHelp.load();

    mTutorial = CTutorial(mTutorialId, 1);

    mTutorial.load();

    mScene->addRenderCB(this, 0x11, 0);
}

void CMenuTutorial::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mTitleAHelp.teardown();
    mTutorial.teardown();

    sInstance = nullptr;
    // The buttons that worked before the tutorial work again.
    cf::CfGameManager::enablePadFlags((u32)-1, false);
    cf::CfGameManager::enablePadFlags(mSavedInputFlags, true);

    popMenuDepth();
    if (mTimeWasStopped == 0) {
        if (getMenuDepth() == 0) {
            cf::CfGameManager::setTimeStop(0);
        }
        CUICfManager::startMapSelectWait();
    }
}

void CMenuTutorial::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    switch (mState) {
    case MENU_TUTORIAL_STATE_LOADING:
        beginOpen();
        break;
    case MENU_TUTORIAL_STATE_OPENING:
        waitOpen();
        break;
    case MENU_TUTORIAL_STATE_INPUT:
        handleInput();
        break;
    case MENU_TUTORIAL_STATE_CLOSING:
        waitClose();
        break;
    }
    mTitleAHelp.updateHelp();
    mTutorial.update();
}

void CMenuTutorial::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mTutorial.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuTutorial* CMenuTutorial::create(CProcess* owner, CScn* scene, u32 tutorialId) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuTutorial* menu = new (CWorkThreadSystem::getWorkMem()) CMenuTutorial(scene, tutorialId);
    sInstance = menu;
    menu->Regist(owner, false);
    return sInstance;
}

bool CMenuTutorial::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuTutorial::beginOpen() {
    if (mTitleAHelp.isInitialized() &&
        mTutorial.isReady()) {
        mTitleAHelp.applyPaneTevColorsAlt();
        mTitleAHelp.setNameText(BdatGetStrByTableKey("MNU_ttrl", "title", mTutorialId));

        u8 pageKind = mTutorial.getPageKind();
        switch (pageKind) {
        case CTutorial::PAGE_FIRST:
            mTitleAHelp.layoutHelpRow(0x6f);
            break;
        case CTutorial::PAGE_MIDDLE:
            mTitleAHelp.layoutHelpRow(0x70);
            break;
        case CTutorial::PAGE_ONLY:
            mTitleAHelp.layoutHelpRow(0x71);
            break;
        case CTutorial::PAGE_LAST:
            mTitleAHelp.layoutHelpRow(0x72);
            break;
        }
        mTitleAHelp.beginOpen();
        mTutorial.beginOpen();
        mState = MENU_TUTORIAL_STATE_OPENING;
        playUISound(0x6d);
    }
}

// The page is open.
void CMenuTutorial::waitOpen() {
    if (mTitleAHelp.isIdle() &&
        mTutorial.isIdle()) {
        mState = MENU_TUTORIAL_STATE_INPUT;
    }
}

// Input while the page is open.
void CMenuTutorial::handleInput() {
    if (mTutorial.isReady()) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 confirm;
        u32 cancel;
        if (cf::CfGameManager::isClassicController(-1)) {
            confirm = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
            cancel = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        } else {
            confirm = (pad->mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
            cancel = (pad->mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        }
        if (confirm) {
            mTutorial.nextPage();
            if (mTutorial.isFinished()) {
                mTitleAHelp.beginClose();
                mTutorial.beginClose();
                mState = MENU_TUTORIAL_STATE_CLOSING;
            }
        } else if (cancel) {
            mTutorial.prevPage();
        }

        u8 pageKind = mTutorial.getPageKind();
        switch (pageKind) {
        default:
            break;
        case CTutorial::PAGE_FIRST:
            mTitleAHelp.layoutHelpRow(0x6f);
            break;
        case CTutorial::PAGE_MIDDLE:
            mTitleAHelp.layoutHelpRow(0x70);
            break;
        case CTutorial::PAGE_ONLY:
            mTitleAHelp.layoutHelpRow(0x71);
            break;
        case CTutorial::PAGE_LAST:
            mTitleAHelp.layoutHelpRow(0x72);
            break;
        }
    }
}

// Closed: the screen goes away.
void CMenuTutorial::waitClose() {
    if (mTitleAHelp.isIdle() &&
        mTutorial.isIdle()) {
        mRemoveRequest = true;
    }
}
