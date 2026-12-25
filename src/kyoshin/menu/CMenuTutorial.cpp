// The screen of one tutorial.

#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CTaskGame.hpp"

#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "monolib/core/CPadManager.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuTutorial* CMenuTutorial::sInstance;

CMenuTutorial::CMenuTutorial(CScn* scene, u32 type)
    : mScene(scene), mTutorial(0, 0), mTitleAHelp(nullptr, 0) {
    mIsInitialised = MENU_TUTORIAL_STATE_PHASE0;
    mType = type;
    mSomething = 0;
    mSavedInputFlags = 0;
    // Bit 1 of the Init flag word decides whether the open event is fired;
    // extracted once and stored, then tested.
    u32 openBit = (gmGameFlags >> 30) & 1;
    mSomething = openBit;
    if (openBit == 0) {
        cf::CfGameManager::setTimeStop(1);
    }

    pushMenuDepth();
    mSavedInputFlags = cf::CfGameManager::getEnabledInputFlags();

    // The buttons that worked before the tutorial work again.
    u32 padFlags =
        cf::CfGameManager::isClassicController(-1) ? 0x00600000 : 0x30;
    cf::CfGameManager::enablePadFlags((u32)-1, false);
    cf::CfGameManager::enablePadFlags(padFlags, true);
}

CMenuTutorial::~CMenuTutorial() {}

void CMenuTutorial::Init() {
    char* name = BdatTouchStringCell("MNU_main", "name", 0x23);

    mTitleAHelp = CTitleAHelp(name, 0x6f);

    mTitleAHelp.load();

    mTutorial = CTutorial(mType, 1);

    mTutorial.load();

    mScene->addRenderCB(this, 0x11, 0);
}

void CMenuTutorial::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mTitleAHelp.teardown();
    mTutorial.teardown();

    sInstance = nullptr;
    cf::CfGameManager::enablePadFlags((u32)-1, false);
    cf::CfGameManager::enablePadFlags(mSavedInputFlags, true);

    popMenuDepth();
    if (mSomething == 0) {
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
    switch (mIsInitialised) {
    case MENU_TUTORIAL_STATE_PHASE0:
        handlePhase0();
        break;
    case MENU_TUTORIAL_STATE_PHASE1:
        handlePhase1();
        break;
    case MENU_TUTORIAL_STATE_PHASE2:
        handlePhase2();
        break;
    case MENU_TUTORIAL_STATE_PHASE3:
        markClosing();
        break;
    }
    mTitleAHelp.updateHelp();
    mTutorial.update();
    return;
}

void CMenuTutorial::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mTutorial.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    return;
}

CMenuTutorial* CMenuTutorial::create(CProcess* owner, CScn* scene, u32 type) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuTutorial* menu = new (CWorkThreadSystem::getWorkMem()) CMenuTutorial(scene, type);
    sInstance = menu;
    menu->Regist(owner, false);
    return sInstance;
}

u32 CMenuTutorial::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuTutorial::handlePhase0() {
    if (mTitleAHelp.isInitialized() != 0 &&
        mTutorial.isReady() != 0) {
        mTitleAHelp.applyPaneTevColorsAlt();
        mTitleAHelp.setNameText(BdatTouchStringCell("MNU_ttrl", "title", mType));

        u8 phase = mTutorial.getPageKind();
        switch (phase) {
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
        mIsInitialised = CMenuTutorial::MENU_TUTORIAL_STATE_PHASE1;
        playUISound(0x6d);
    }
}

// The page is open.
void CMenuTutorial::handlePhase1() {
    if (mTitleAHelp.isIdle() != 0 &&
        mTutorial.isIdle() != 0) {
        mIsInitialised = CMenuTutorial::MENU_TUTORIAL_STATE_PHASE2;
    }
}

// Input while the page is open.
void CMenuTutorial::handlePhase2() {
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
                mTitleAHelp.beginClose();
                mTutorial.beginClose();
                mIsInitialised = CMenuTutorial::MENU_TUTORIAL_STATE_PHASE3;
            }
        } else if (second) {
            mTutorial.prevPage();
        }

        u8 phase = mTutorial.getPageKind();
        switch (phase) {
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

// The page has closed.
void CMenuTutorial::markClosing() {
    if (mTitleAHelp.isIdle() != 0 &&
        mTutorial.isIdle() != 0) {
        mRemoveRequest = 1;
    }
}
