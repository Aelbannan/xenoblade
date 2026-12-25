#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CScrollBar.hpp"
#include <stdio.h>   // sprintf (award pane names)
#include "monolib/lib/CLibLayout.hpp"
#include <revolution/gx/GXPixel.h>  // GXSetZMode

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/code_80135FDC.hpp" // AnimRewindFrame / advanceAnimTransform (anim frame advance)
#include "kyoshin/cf/CfGameManager.hpp" // cf::CfGameManager::getCurrentPad / getCfPadData
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
#include "monolib/core/CPadManager.hpp" // CPad::mPressedButtonFlags
#include "kyoshin/menu/CMenuPlayAward.hpp"
#include "monolib/work/CEventFile.hpp" // CEventFile (event->mFileHandle in OnFileEvent)
#include "monolib/device/CDeviceFile.hpp"  // CDeviceFile::readFile / readCommonArchiveFile
#include "monolib/device/CDeviceVI.hpp"       // CDeviceVI::waitForDrawDone
#include "monolib/util/MemManager.hpp"        // mtl::MemManager::allocate
#include "monolib/work/CProcess.hpp"          // CProcess::Regist
#include "monolib/work/CWorkThreadSystem.hpp" // CWorkThreadSystem::getWorkMem
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CfPadData.hpp"

CMenuPlayAward::CMenuPlayAward(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mPlayAwardList(0) {
    mPhaseTimer = 0.0f;
    mPhaseState = 0;
}

CMenuPlayAward::~CMenuPlayAward() {}

void CMenuPlayAward::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_update", "info", 0x9), 0x66);
    mTitleAHelp.load();

    mPlayAwardList = CPlayAwardList(0);
    mPlayAwardList.LoadLayouts();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuPlayAward::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mPlayAwardList.ReleaseList();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuPlayAward::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    // The button that closes the menu.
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
            playUISound(6);
        }
        mPhaseState = 4;
        mRemoveRequest = 1;
    }

    switch (mPhaseState) {
    case 0:
        PlayAward_Phase0_ShowHelp();
        break;
    case 1:
        PlayAward_Phase1_Advance();
        break;
    case 2:
        PlayAward_Phase2_HandleInput();
        break;
    case 3:
        PlayAward_Phase3_RequestClose();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mPlayAwardList.UpdateList();
}

void CMenuPlayAward::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mPlayAwardList.DrawList(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuPlayAward* CMenuPlayAward::sInstance;

CMenuPlayAward* CMenuPlayAward::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuPlayAward* menu = new (CWorkThreadSystem::getWorkMem()) CMenuPlayAward(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// Menus ask whether an award screen is live before drawing it.
u32 CMenuPlayAward::isCreated() { return sInstance != nullptr; }

// Help-bar show: when the background, title/help bar and award list are all
// ready, display the help bar, play its sound, and flag the menu (mPhaseState = 1).
void CMenuPlayAward::PlayAward_Phase0_ShowHelp() {
    if (mBgTex.isLoaded() != 0
        && mTitleAHelp.isInitialized() != 0
        && mPlayAwardList.IsListReady() != 0) {
        mTitleAHelp.beginOpen();
        mPlayAwardList.RequestOpen();
        mPhaseState = 1;
        playUISound(0x6d);
    }
}

// Help-bar show: when the title/help bar is idle and the award list is in its
// "ready" state, display the help bar (mPhaseState = 2).
void CMenuPlayAward::PlayAward_Phase1_Advance() {
    if (mTitleAHelp.isIdle() != 0 && mPlayAwardList.IsIdle() != 0) {
        mPhaseState = 2;
    }
}

void CMenuPlayAward::PlayAward_Phase2_HandleInput() {
    mPhaseTimer += 1.0f;
    if (mPhaseTimer > 10.0f) {
        mPhaseTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    bool up, down, pageUp, pageDown;
    bool pageLeft, left, right;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;   // +0x104
        u32 pressed = pad->mPad.mPressedButtonFlags;       // +0x04
        up = (turbo & 0x8004) != 0;
        down = (turbo & 0x10008) != 0;
        pageUp = (turbo & 0x2001) != 0;
        pageDown = (turbo & 0x4002) != 0;
        left = (pressed >> 21) & 1;
        right = (pressed >> 22) & 1;
        pageLeft = (pressed >> 10) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & 0x8004) != 0;
        down = (turbo & 0x10008) != 0;
        pageUp = (turbo & 0x2001) != 0;
        pageDown = (turbo & 0x4002) != 0;
        left = (pressed >> 4) & 1;
        right = (pressed >> 5) & 1;
        pageLeft = (pressed >> 6) & 1;
    }

    // Only one input counts per frame.
    if (left) {
        // nothing -- blocks the remaining input handlers
    } else if (right) {
        mTitleAHelp.beginClose();
        mPlayAwardList.RequestClose();
        mPhaseState = 3;
    } else if (up) {
        mPlayAwardList.MoveCursorUp();
    } else if (down) {
        mPlayAwardList.MoveCursorDown();
    } else if (pageUp) {
        mPlayAwardList.ScrollPageUp();
    } else if (pageDown) {
        mPlayAwardList.ScrollPageDown();
    } else if (pageLeft) {
        mPlayAwardList.FlipPage();
    }
    s32 page = mPlayAwardList.GetKeyHelpId();
    mTitleAHelp.layoutHelpRow((u8)page);
}

void CMenuPlayAward::PlayAward_Phase3_RequestClose() {
    if (mTitleAHelp.isIdle() != 0 && mPlayAwardList.IsIdle() != 0) {
        mRemoveRequest = 1;
    }
}
