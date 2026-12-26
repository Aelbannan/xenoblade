
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuOption.hpp"
#include "kyoshin/CMainMenu.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CBgTex.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfPadData.hpp"

// name-guess
CMenuOption* CMenuOption::sInstance = nullptr;

CMenuOption::CMenuOption(CScn* scene, u32 kind)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mOption(0) {
    mState = MENU_OPTION_STATE_LOADING;
    mOptionKind = kind;
}

CMenuOption::~CMenuOption() {}

void CMenuOption::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    char* name = BdatGetStrByTableKey("MNU_main", "name", 0x3b);
    mTitleAHelp = CTitleAHelp(name, 0x6c);
    mTitleAHelp.load();

    mOption = COption(mOptionKind);
    mOption.load();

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
    case MENU_OPTION_STATE_LOADING: beginOpen(); break;
    case MENU_OPTION_STATE_OPENING: waitOpen(); break;
    case MENU_OPTION_STATE_INPUT: handleInput(); break;
    case MENU_OPTION_STATE_CLOSING: waitClose(); break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mOption.update();
}

void CMenuOption::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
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

bool CMenuOption::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuOption::beginOpen() {
    if (mBgTex.isLoaded() && mTitleAHelp.isInitialized() &&
        mOption.isReady()) {
        mTitleAHelp.beginOpen();
        mOption.open();
        mState = MENU_OPTION_STATE_OPENING;
        playUISound(0x6d);
    }
}

// The menu is open.
void CMenuOption::waitOpen() {
    if (mTitleAHelp.isIdle() && mOption.isIdle()) {
        mState = MENU_OPTION_STATE_INPUT;
    }
}

// Input while the menu is open.
void CMenuOption::handleInput() {
    if (!mOption.isReady()) {
        return;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    bool up;
    bool down;
    bool left;
    bool right;
    int leave;
    int confirm;
    int cancel;
    int reset;
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        confirm = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
        reset = (pressed >> PAD_INPUT_CLASSIC_ZR) & 1;
        leave = (pressed >> PAD_INPUT_CLASSIC_X) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        confirm = (pressed >> PAD_INPUT_CORE_A) & 1;
        cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
        reset = (pressed >> PAD_INPUT_2) & 1;
        leave = (pressed >> PAD_INPUT_MINUS) & 1;
    }

    if (confirm) {
        mOption.confirm();
    } else if (cancel) {
        mOption.cancel(0);
    } else if (up) {
        mOption.cursorUp();
    } else if (down) {
        mOption.cursorDown();
    } else if (left) {
        mOption.cursorLeft();
    } else if (right) {
        mOption.cursorRight();
    } else if (reset) {
        mOption.openResetDialog();
    } else if (leave) {
        mOption.cancel(1);
    }

    int helpRow = mOption.getHelpRow();
    mTitleAHelp.layoutHelpRow((u8)helpRow);

    if (mOption.isFinished()) {
        if (mOption.isMainMenuClosing()) {
            CMainMenu* mainMenu = CMainMenu::getInstance();
            if (mainMenu != nullptr) {
                mainMenu->requestClose();
            }
            mState = MENU_OPTION_STATE_CLOSED;
            mRemoveRequest = true;
        } else {
            mTitleAHelp.beginClose();
            mOption.close();
            mState = MENU_OPTION_STATE_CLOSING;
        }
    }
}

// Closed: the screen goes away.
void CMenuOption::waitClose() {
    if (mTitleAHelp.isIdle() && mOption.isIdle()) {
        mRemoveRequest = true;
    }
}

