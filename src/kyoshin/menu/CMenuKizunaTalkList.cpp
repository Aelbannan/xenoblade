// The list of the kizuna talks.

#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuKizunaTalkList.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>

#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CBgTexApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfPadData.hpp"

CMenuKizunaTalkList::CMenuKizunaTalkList(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mKizunaTalkList(0), mState(KIZUNA_TALK_LIST_STATE_SHOW) {}

CMenuKizunaTalkList::~CMenuKizunaTalkList() {}

void CMenuKizunaTalkList::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_update", "info", 0x11), 0);

    mTitleAHelp.load();

    mKizunaTalkList = CKizunaTalkList(0);

    mKizunaTalkList.initTalkList();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuKizunaTalkList::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mKizunaTalkList.teardownTalkList();

    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

// Runs the list; the cancel button closes it.
void CMenuKizunaTalkList::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 cancel;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        cancel = (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_X) != 0;
    } else {
        cancel = (pad->mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0;
    }

    if (cancel != 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mState = KIZUNA_TALK_LIST_STATE_CLOSED;
        mRemoveRequest = 1;
    }

    switch (mState) {
    case KIZUNA_TALK_LIST_STATE_SHOW:
        show();
        break;
    case KIZUNA_TALK_LIST_STATE_WAIT_OPEN:
        waitOpen();
        break;
    case KIZUNA_TALK_LIST_STATE_INPUT:
        handleInput();
        break;
    case KIZUNA_TALK_LIST_STATE_FINISH:
        finish();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mKizunaTalkList.updateTalkList();
}

void CMenuKizunaTalkList::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mKizunaTalkList.drawTalkList(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuKizunaTalkList* CMenuKizunaTalkList::sInstance;

// Only one kizuna talk-list screen exists at a time. Returns the stored
// instance (or 0 if one already exists).
CMenuKizunaTalkList* CMenuKizunaTalkList::create(CProcess* registParent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuKizunaTalkList* menu = new (CWorkThreadSystem::getWorkMem()) CMenuKizunaTalkList(scene);
    sInstance = menu;
    menu->Regist(registParent, false);
    return sInstance;
}

u32 CMenuKizunaTalkList::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuKizunaTalkList::show() {
    if (mBgTex.isLoaded() != 0 &&
        mTitleAHelp.isInitialized() != 0 &&
        mKizunaTalkList.hasVisibleTalks() != 0) {
        mTitleAHelp.beginOpen();
        mKizunaTalkList.showTalkList();
        mState = KIZUNA_TALK_LIST_STATE_WAIT_OPEN;
        playUISound(0x6d);
    }
}

// Starts the input once everything is open. name-guess
void CMenuKizunaTalkList::waitOpen() {
    if (mTitleAHelp.isIdle() != 0 &&
        mKizunaTalkList.needsTalkRebuild() != 0) {
        mState = KIZUNA_TALK_LIST_STATE_INPUT;
    }
}

// Input while the list is open.
void CMenuKizunaTalkList::handleInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    bool up;
    bool down;
    bool pageUp;
    bool pageDown;
    int trig;

    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        trig = (pad->mPad.mPressedButtonFlags >> 22) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        trig = (pad->mPad.mPressedButtonFlags >> 5) & 1;
    }

    if (trig) {
        mTitleAHelp.beginClose();
        mKizunaTalkList.hideTalkList();
        mState = KIZUNA_TALK_LIST_STATE_FINISH;
    } else if (up) {
        mKizunaTalkList.scrollTalkListUp();
    } else if (down) {
        mKizunaTalkList.scrollTalkListDown();
    } else if (pageUp) {
        mKizunaTalkList.pageTalkListUp();
    } else if (pageDown) {
        mKizunaTalkList.pageTalkListDown();
    }
}

void CMenuKizunaTalkList::finish() {
    if (mTitleAHelp.isIdle() != 0 &&
        mKizunaTalkList.needsTalkRebuild() != 0) {
        mRemoveRequest = 1;
    }
}