
#include "kyoshin/menu/CMenuTutorialList.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CTaskGame.hpp"       // CTaskGame::getInstance / isFlag01Set
#include "kyoshin/cf/CfGameManager.hpp" // cf::CfGameManager::getCurrentPad
#include "monolib/core/CPadManager.hpp" // CPad::mPressedButtonFlags
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <types.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CBgTexApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

CMenuTutorialList* CMenuTutorialList::sInstance;

CMenuTutorialList::CMenuTutorialList(CScn* scene, u16 choice)
    : mScene(scene), mBgTex(0), mTitleAHelp((char*)0, 0), mTutorialList(0), mTutorial(0, 0),
      mTimer(0.0f), mFlag(CMenuTutorialList::TUTORIAL_LIST_PHASE_OPEN_LIST), mChoice(choice) {}

CMenuTutorialList::~CMenuTutorialList() {}

void CMenuTutorialList::Init() {
    cf::CfGameManager::setPresentationFlag(1);
    pushMenuDepth();

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(
        BdatTouchStringCell("MNU_main", "name", 0x23), 0x73);
    mTitleAHelp.load();

    mTutorialList = CTutorialList(mChoice);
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
        cf::CfGameManager::setPresentationFlag(0);
    }
}

void CMenuTutorialList::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 close;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        close = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        close = (pad->mPressedButtonFlags >> 10) & 1;
    }
    if (close != 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != 0) {
            mainMenu->requestClose();
        }
        playUISound(6);
        mFlag = TUTORIAL_LIST_PHASE_OPEN_SEQ;
        mRemoveRequest = 1;
    }

    switch (mFlag) {
    case TUTORIAL_LIST_PHASE_OPEN_LIST:
        PhaseOpenList();
        break;
    case TUTORIAL_LIST_PHASE_ADVANCE:
        PhaseAdvance();
        break;
    case TUTORIAL_LIST_PHASE_CONFIRM:
        PhaseConfirm();
        break;
    case TUTORIAL_LIST_PHASE_CLOSE:
        PhaseClose();
        break;
    case TUTORIAL_LIST_PHASE_OPEN_SEQ:
        PhaseOpenSeq();
        break;
    case TUTORIAL_LIST_PHASE_TURN_PAGE:
        PhaseTurnPage();
        break;
    case TUTORIAL_LIST_PHASE_HANDLE_INPUT:
        PhaseHandleInput();
        break;
    case TUTORIAL_LIST_PHASE_INTRO_DONE:
        PhaseIntroDone();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mTutorialList.update();
    mTutorial.update();
}

void CMenuTutorialList::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    if (isMenuEnabled() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mTutorialList.draw(&drawInfo);
    mTutorial.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuTutorialList* CMenuTutorialList::create(CProcess* parent, CScn* scene, u16 choice) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuTutorialList* menu = new (CWorkThreadSystem::getWorkMem()) CMenuTutorialList(scene, choice);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

u32 CMenuTutorialList::isCreated() { return sInstance != nullptr; }

// Phase 0 -> 1 (open): once the background, title bar and list data are all
// ready, run the list open sequence (title bar + list) and play the open
// sound, then advance the phase byte.
void CMenuTutorialList::PhaseOpenList() {
    if (mBgTex.isLoaded() != 0) {
        if (mTitleAHelp.isInitialized() != 0) {
            if (mTutorialList.isReady() != 0) {
                mTitleAHelp.beginOpen();
                mTutorialList.beginOpen();
                mFlag = TUTORIAL_LIST_PHASE_ADVANCE;
                playUISound(0x6d);
            }
        }
    }
}

// Phase 1 -> 2 (advance): once the title bar is idle and the list data is
// ready, move to the next phase.
void CMenuTutorialList::PhaseAdvance() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mTutorialList.isIdle() != 0) {
            mFlag = TUTORIAL_LIST_PHASE_CONFIRM;
        }
    }
}

// Input while the list is open.
void CMenuTutorialList::PhaseConfirm() {
    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool left, right, up, down;
    u32 sortToggle, select, cancel;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        left = (turbo & 0x8004) != 0;
        right = ((turbo & 0x10000) | (turbo & 0x8)) != 0;
        up = (turbo & 0x2001) != 0;
        down = (turbo & 0x4002) != 0;
        select = (pressed >> 21) & 1;
        cancel = (pressed >> 22) & 1;
        sortToggle = (pressed >> 24) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        left = (turbo & 0x8004) != 0;
        right = ((turbo & 0x10000) | (turbo & 0x8)) != 0;
        up = (turbo & 0x2001) != 0;
        down = (turbo & 0x4002) != 0;
        select = (pressed >> 4) & 1;
        cancel = (pressed >> 5) & 1;
        sortToggle = (pressed >> 11) & 1;
    }

    if (select) {
        if (mTutorialList.isSortMenuOpen() != 0) {
            mTutorialList.applySort();
        } else {
            mFlag = TUTORIAL_LIST_PHASE_OPEN_SEQ;
            mTutorial = CTutorial(mTutorialList.getSelectedId(), 0);
            mTutorial.load();
        }
    } else if (cancel) {
        if (mTutorialList.isSortMenuOpen() != 0) {
            mTutorialList.closeSortMenu(0);
        } else {
            mTitleAHelp.beginClose();
            mTutorialList.beginClose();
            mFlag = TUTORIAL_LIST_PHASE_CLOSE;
        }
    } else if (left) {
        mTutorialList.cursorUp();
    } else if (right) {
        mTutorialList.cursorDown();
    } else if (up) {
        mTutorialList.pageUp();
    } else if (down) {
        mTutorialList.pageDown();
    } else if (sortToggle) {
        mTutorialList.toggleSortMenu();
    }

    // Refresh the help bar for the current menu state.
    int state = mTutorialList.getKeyHelpId();
    mTitleAHelp.layoutHelpRow(state);
}

void CMenuTutorialList::PhaseClose() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mTutorialList.isIdle() != 0) {
            mRemoveRequest = 1;
        }
    }
}

// Phase handler: once the tutorial data is loaded,
// mark phase 5, play the title/help intro, label the current page via the
// list's page counter, then run the tutorial open sequence.
void CMenuTutorialList::PhaseOpenSeq() {
    if (mTutorial.isReady() != 0) {
        mFlag = TUTORIAL_LIST_PHASE_TURN_PAGE;
        mTitleAHelp.applyPaneTevColorsAlt();
        mTitleAHelp.setNameText(BdatTouchStringCell("MNU_ttrl", "title",
                mTutorialList.getSelectedId()));
        mTutorial.beginOpen();
    }
}

// Phase 5: once the tutorial data is ready, mark phase 6 and repaint the
// title/help labels for the current tutorial phase, then play the page-flip
// sound and advance the list page counter.
void CMenuTutorialList::PhaseTurnPage() {
    if (mTutorial.isIdle() != 0) {
        mFlag = TUTORIAL_LIST_PHASE_HANDLE_INPUT;
        u8 phase = mTutorial.getPageKind();
        switch (phase) {
        default:
            break;
        case 0:
            mTitleAHelp.layoutHelpRow(0x6f);
            break;
        case 1:
            mTitleAHelp.layoutHelpRow(0x70);
            break;
        case 2:
            mTitleAHelp.layoutHelpRow(0x71);
            break;
        case 3:
            mTitleAHelp.layoutHelpRow(0x72);
            break;
        }
        setGameFlag(FLAG_TUTORIAL_READ + mTutorialList.getSelectedId(), 1);
        mTutorialList.refreshRowTexts();
    }
}

// Phase 6: react to confirm/cancel input on the tutorial widget, then repaint
// the title/help labels according to the widget's current phase.
void CMenuTutorialList::PhaseHandleInput() {
    if (mTutorial.isReady() != 0) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 first;
        u32 second;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            first = (pad->mPressedButtonFlags >> 21) & 1;
            second = (pad->mPressedButtonFlags >> 22) & 1;
        } else {
            first = (pad->mPressedButtonFlags >> 4) & 1;
            second = (pad->mPressedButtonFlags >> 5) & 1;
        }
        if (first) {
            mTutorial.nextPage();
            if (mTutorial.isFinished() != 0) {
                mTutorial.beginClose();
                mFlag = TUTORIAL_LIST_PHASE_INTRO_DONE;
            }
        } else if (second) {
            mTutorial.prevPage();
        }

        u8 phase = mTutorial.getPageKind();
        switch (phase) {
        default:
            break;
        case 0:
            mTitleAHelp.layoutHelpRow(0x6f);
            break;
        case 1:
            mTitleAHelp.layoutHelpRow(0x70);
            break;
        case 2:
            mTitleAHelp.layoutHelpRow(0x71);
            break;
        case 3:
            mTitleAHelp.layoutHelpRow(0x72);
            break;
        }
    }
}

// Phase handler: once the tutorial list has finished
// its intro, mark phase 2, repaint the title/help labels, start the tutorial
// and set the help-bar display mode.
void CMenuTutorialList::PhaseIntroDone() {
    if (mTutorial.isIdle() != 0) {
        mFlag = TUTORIAL_LIST_PHASE_CONFIRM;
        mTitleAHelp.applyPaneTevColors();
        mTitleAHelp.setNameText(BdatTouchStringCell("MNU_main", "name", 0x23));
        mTutorial.teardown();
        mTitleAHelp.layoutHelpRow(0x73);
    }
}
