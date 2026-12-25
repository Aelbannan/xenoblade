
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuOption.hpp"
#include "kyoshin/CMainMenu.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CBgTexApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfPadData.hpp"

// name-guess
CMenuOption* CMenuOption::sInstance = nullptr;

CMenuOption::CMenuOption(CScn* scene, u32 kind)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mOption(0) {
    mState = MENU_OPTION_STATE_ADVANCE_PHASE1;
    mOptionKind = kind;
}

CMenuOption::~CMenuOption() {}

void CMenuOption::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    char* name = BdatTouchStringCell("MNU_main", "name", 0x3b);
    mTitleAHelp = CTitleAHelp(name, 0x6c);
    mTitleAHelp.load();

    mOption = COption(mOptionKind);
    mOption.rebuildWidgets();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuOption::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mOption.teardown();

    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

void CMenuOption::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    switch (mState) {
    case MENU_OPTION_STATE_ADVANCE_PHASE1: advanceOptionPhase1(); break;
    case MENU_OPTION_STATE_ADVANCE_PHASE2: advanceOptionPhase2(); break;
    case MENU_OPTION_STATE_INPUT: handleOptionInput(); break;
    case MENU_OPTION_STATE_FLAG_PHASE1: flagOptionPhase1(); break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mOption.tickState();
}

void CMenuOption::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0)
        return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mOption.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuOption* CMenuOption::create(CProcess* registParent, CScn* scene, u32 kind) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuOption* obj = new (CWorkThreadSystem::getWorkMem()) CMenuOption(scene, kind);
    CMenuOption::sInstance = obj;
    obj->Regist(registParent, false);
    return CMenuOption::sInstance;
}

u32 CMenuOption::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuOption::advanceOptionPhase1() {
    if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
        mOption.isWindowReady() != 0) {
        mTitleAHelp.beginOpen();
        mOption.beginScrollSetup();
        mState = MENU_OPTION_STATE_ADVANCE_PHASE2;
        playUISound(0x6d);
    }
}

// The menu is open.
void CMenuOption::advanceOptionPhase2() {
    if (mTitleAHelp.isIdle() != 0 && mOption.getLiveFlag() != 0) {
        mState = MENU_OPTION_STATE_INPUT;
    }
}

// Input while the menu is open.
void CMenuOption::handleOptionInput() {
    if (mOption.isWindowReady() == 0) {
        return;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    // Classic controllers shift the directional/confirm trigger bits of the
    // pressed flags; Wiimote/Nunchuk use different positions. The four
    // directional buttons are read from the turbo-press flags.
    bool up;
    bool down;
    bool pageUp;
    bool pageDown;
    int pageRight;
    int left;
    int right;
    int pageLeft;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        left = (pressed >> 21) & 1;
        right = (pressed >> 22) & 1;
        pageLeft = (pressed >> 28) & 1;
        pageRight = (pressed >> 23) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        left = (pressed >> 4) & 1;
        right = (pressed >> 5) & 1;
        pageLeft = (pressed >> 7) & 1;
        pageRight = (pressed >> 10) & 1;
    }

    if (left) {
        mOption.handleLeft();
    } else if (right) {
        mOption.handleRightAccept(0);
    } else if (up) {
        mOption.cursorUp();
    } else if (down) {
        mOption.cursorDown();
    } else if (pageUp) {
        mOption.pageUp();
    } else if (pageDown) {
        mOption.pageDown();
    } else if (pageLeft) {
        mOption.openConfigDialog();
    } else if (pageRight) {
        mOption.handleRightAccept(1);
    }

    int navCode = mOption.getNavCode();
    mTitleAHelp.layoutHelpRow((u8)navCode);

    if (mOption.getConfirmGate() != 0) {
        if (mOption.getSecondConfirm() != 0) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != nullptr) {
                mainMenu->requestClose();
            }
            mState = MENU_OPTION_STATE_CLOSED;
            mRemoveRequest = 1;
        } else {
            mTitleAHelp.beginClose();
            mOption.confirmSelection();
            mState = MENU_OPTION_STATE_FLAG_PHASE1;
        }
    }
}

// The menu has closed.
void CMenuOption::flagOptionPhase1() {
    if (mTitleAHelp.isIdle() != 0 && mOption.getLiveFlag() != 0) {
        mRemoveRequest = 1;
    }
}

