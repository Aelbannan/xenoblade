// The list of the kizuna talks.

#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuKizunaTalkList.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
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
    : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mKizunaTalkList(0), mState(KIZUNA_TALK_LIST_STATE_SHOW) {}

CMenuKizunaTalkList::~CMenuKizunaTalkList() {}

void CMenuKizunaTalkList::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_update", "info", 0x11), 0);

    mTitleAHelp.load();

    mKizunaTalkList = CKizunaTalkList(0);

    (&mKizunaTalkList)->initTalkList();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuKizunaTalkList::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    (&mKizunaTalkList)->teardownTalkList();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

// Per-frame update of the kizuna talk-list screen. Gate on the task/busy
// flags, read the cancel (B) button (classic vs wiimote bit), then drive the
// 4-state FSM and refresh the bg / help bar / list each frame.
void CMenuKizunaTalkList::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;

    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 cancel;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        cancel = (pad->mPressedButtonFlags & 0x800000) != 0;
    } else {
        cancel = (pad->mPressedButtonFlags & 0x400) != 0;
    }

    if (cancel != 0) {
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != 0) {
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
    case KIZUNA_TALK_LIST_STATE_READY:
        waitReady();
        break;
    case KIZUNA_TALK_LIST_STATE_INPUT:
        handleInput();
        break;
    case KIZUNA_TALK_LIST_STATE_PHASE3_FLAG:
        finish();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    (&mKizunaTalkList)->updateTalkList();
}

void CMenuKizunaTalkList::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    (&mKizunaTalkList)->drawTalkList(&drawInfo);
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
        (&mKizunaTalkList)->hasVisibleTalks() != 0) {
        mTitleAHelp.beginOpen();
        (&mKizunaTalkList)->showTalkList();
        mState = KIZUNA_TALK_LIST_STATE_READY;
        playUISound(0x6d);
    }
}

// The list is open.
void CMenuKizunaTalkList::waitReady() {
    if (mTitleAHelp.isIdle() != 0 &&
        (&mKizunaTalkList)->needsTalkRebuild() != 0) {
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

    // Classic controllers shift the menu-trigger bit to bit 9 of the pressed
    // flags; Wiimote/Nunchuk use bit 26. The four directional buttons
    // (up/down/page-up/page-down) are read from the turbo flags.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & 0x8004) != 0;
        down = (turbo & 0x10008) != 0;
        pageUp = (turbo & 0x2001) != 0;
        pageDown = (turbo & 0x4002) != 0;
        trig = (pressed >> 22) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        up = (turbo & 0x8004) != 0;
        down = (turbo & 0x10008) != 0;
        pageUp = (turbo & 0x2001) != 0;
        pageDown = (turbo & 0x4002) != 0;
        trig = (pressed >> 5) & 1;
    }

    if (trig) {
        mTitleAHelp.beginClose();
        (&mKizunaTalkList)->hideTalkList();
        mState = KIZUNA_TALK_LIST_STATE_PHASE3_FLAG;
    } else if (up) {
        (&mKizunaTalkList)->scrollTalkListUp();
    } else if (down) {
        (&mKizunaTalkList)->scrollTalkListDown();
    } else if (pageUp) {
        (&mKizunaTalkList)->pageTalkListUp();
    } else if (pageDown) {
        (&mKizunaTalkList)->pageTalkListDown();
    }
}

void CMenuKizunaTalkList::finish() {
    if (mTitleAHelp.isIdle() != 0 &&
        (&mKizunaTalkList)->needsTalkRebuild() != 0) {
        mRemoveRequest = 1;
    }
}