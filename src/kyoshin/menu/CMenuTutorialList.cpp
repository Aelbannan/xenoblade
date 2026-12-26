
#include "kyoshin/menu/CMenuTutorialList.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <types.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CBgTex.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

CMenuTutorialList* CMenuTutorialList::sInstance;

CMenuTutorialList::CMenuTutorialList(CScn* scene, u16 tutorialId)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mTutorialList(0), mTutorial(0, 0),
      mTimer(0.0f), mState(MENU_TUTORIAL_LIST_STATE_LOADING), mTutorialId(tutorialId) {}

CMenuTutorialList::~CMenuTutorialList() {}

void CMenuTutorialList::Init() {
    cf::CfGameManager::setTimeStop(1);
    pushMenuDepth();

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(
        BdatGetStrByTableKey("MNU_main", "name", 0x23), 0x73);
    mTitleAHelp.load();

    mTutorialList = CTutorialList(mTutorialId);
    mTutorialList.load();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuTutorialList::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mTutorialList.teardown();
    mTutorial.teardown();

    sInstance = nullptr;

    popMenuDepth();
    if (getMenuDepth() == 0) {
        cf::CfGameManager::setTimeStop(0);
    }
}

void CMenuTutorialList::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 close;
    if (cf::CfGameManager::isClassicController(-1)) {
        close = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_X) & 1;
    } else {
        close = (pad->mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
    }
    if (close != 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
        }
        playUISound(6);
        mState = MENU_TUTORIAL_LIST_STATE_TUTORIAL_LOADING;
        mRemoveRequest = true;
    }

    switch (mState) {
    case MENU_TUTORIAL_LIST_STATE_LOADING:
        beginOpen();
        break;
    case MENU_TUTORIAL_LIST_STATE_OPENING:
        waitOpen();
        break;
    case MENU_TUTORIAL_LIST_STATE_INPUT:
        handleInput();
        break;
    case MENU_TUTORIAL_LIST_STATE_CLOSING:
        waitClose();
        break;
    case MENU_TUTORIAL_LIST_STATE_TUTORIAL_LOADING:
        openTutorial();
        break;
    case MENU_TUTORIAL_LIST_STATE_TUTORIAL_OPENING:
        waitTutorialOpen();
        break;
    case MENU_TUTORIAL_LIST_STATE_TUTORIAL_INPUT:
        handleTutorialInput();
        break;
    case MENU_TUTORIAL_LIST_STATE_TUTORIAL_CLOSING:
        waitTutorialClose();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mTutorialList.update();
    mTutorial.update();
}

void CMenuTutorialList::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (!isMenuEnabled()) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mTutorialList.draw(&drawInfo);
    mTutorial.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuTutorialList* CMenuTutorialList::create(CProcess* parent, CScn* scene, u16 tutorialId) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuTutorialList* menu = new (CWorkThreadSystem::getWorkMem()) CMenuTutorialList(scene, tutorialId);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

bool CMenuTutorialList::isCreated() { return sInstance != nullptr; }

// Opens the list when everything is loaded.
void CMenuTutorialList::beginOpen() {
    if (mBgTex.isLoaded()) {
        if (mTitleAHelp.isInitialized()) {
            if (mTutorialList.isReady()) {
                mTitleAHelp.beginOpen();
                mTutorialList.beginOpen();
                mState = MENU_TUTORIAL_LIST_STATE_OPENING;
                playUISound(0x6d);
            }
        }
    }
}

// The list is open.
void CMenuTutorialList::waitOpen() {
    if (mTitleAHelp.isIdle()) {
        if (mTutorialList.isIdle()) {
            mState = MENU_TUTORIAL_LIST_STATE_INPUT;
        }
    }
}

// Input while the list is open.
void CMenuTutorialList::handleInput() {
    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool up, down, pageUp, pageDown;
    u32 sortToggle, select, cancel;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
        sortToggle = (pressed >> PAD_INPUT_CLASSIC_Y) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((turbo & PAD_INPUT_FLAG_LSTICK_DOWN) | (turbo & PAD_INPUT_FLAG_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pressed >> PAD_INPUT_CORE_A) & 1;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
        sortToggle = (pressed >> PAD_INPUT_FS_C) & 1;
    }

    if (select) {
        if (mTutorialList.isSortMenuOpen()) {
            mTutorialList.applySort();
        } else {
            mState = MENU_TUTORIAL_LIST_STATE_TUTORIAL_LOADING;
            mTutorial = CTutorial(mTutorialList.getSelectedId(), 0);
            mTutorial.load();
        }
    } else if (cancel) {
        if (mTutorialList.isSortMenuOpen()) {
            mTutorialList.closeSortMenu(0);
        } else {
            mTitleAHelp.beginClose();
            mTutorialList.beginClose();
            mState = MENU_TUTORIAL_LIST_STATE_CLOSING;
        }
    } else if (up) {
        mTutorialList.cursorUp();
    } else if (down) {
        mTutorialList.cursorDown();
    } else if (pageUp) {
        mTutorialList.pageUp();
    } else if (pageDown) {
        mTutorialList.pageDown();
    } else if (sortToggle) {
        mTutorialList.toggleSortMenu();
    }

    int helpId = mTutorialList.getKeyHelpId();
    mTitleAHelp.layoutHelpRow(helpId);
}

// Closed: the screen goes away.
void CMenuTutorialList::waitClose() {
    if (mTitleAHelp.isIdle()) {
        if (mTutorialList.isIdle()) {
            mRemoveRequest = true;
        }
    }
}

// Shows the title of the chosen tutorial and opens it.
void CMenuTutorialList::openTutorial() {
    if (mTutorial.isReady()) {
        mState = MENU_TUTORIAL_LIST_STATE_TUTORIAL_OPENING;
        mTitleAHelp.applyPaneTevColorsAlt();
        mTitleAHelp.setNameText(BdatGetStrByTableKey("MNU_ttrl", "title",
                mTutorialList.getSelectedId()));
        mTutorial.beginOpen();
    }
}

// The tutorial is open: shows the help for its page and marks it as read.
void CMenuTutorialList::waitTutorialOpen() {
    if (mTutorial.isIdle()) {
        mState = MENU_TUTORIAL_LIST_STATE_TUTORIAL_INPUT;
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
        setGameFlag(FLAG_TUTORIAL_READ + mTutorialList.getSelectedId(), 1);
        mTutorialList.refreshRowTexts();
    }
}

// Turns the pages; after the last one the tutorial closes.
void CMenuTutorialList::handleTutorialInput() {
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
                mTutorial.beginClose();
                mState = MENU_TUTORIAL_LIST_STATE_TUTORIAL_CLOSING;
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

// The tutorial is closed: goes back to the list.
void CMenuTutorialList::waitTutorialClose() {
    if (mTutorial.isIdle()) {
        mState = MENU_TUTORIAL_LIST_STATE_INPUT;
        mTitleAHelp.applyPaneTevColors();
        mTitleAHelp.setNameText(BdatGetStrByTableKey("MNU_main", "name", 0x23));
        mTutorial.teardown();
        mTitleAHelp.layoutHelpRow(0x73);
    }
}
