// The screen with the list of the heart-to-hearts.

#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuKizunaTalkList.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CBgTex.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfPadData.hpp"

CMenuKizunaTalkList::CMenuKizunaTalkList(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mKizunaTalkList(0), mState(KIZUNA_TALK_LIST_STATE_LOADING) {}

CMenuKizunaTalkList::~CMenuKizunaTalkList() {}

void CMenuKizunaTalkList::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatGetStrByTableKey("MNU_update", "info", 0x11), 0);

    mTitleAHelp.load();

    mKizunaTalkList = CKizunaTalkList(0);

    mKizunaTalkList.load();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuKizunaTalkList::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mKizunaTalkList.teardown();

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
    if (cf::CfGameManager::isClassicController(-1)) {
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
        mRemoveRequest = true;
    }

    switch (mState) {
    case KIZUNA_TALK_LIST_STATE_LOADING:
        beginOpen();
        break;
    case KIZUNA_TALK_LIST_STATE_OPENING:
        waitOpen();
        break;
    case KIZUNA_TALK_LIST_STATE_INPUT:
        handleInput();
        break;
    case KIZUNA_TALK_LIST_STATE_CLOSING:
        waitClose();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mKizunaTalkList.update();
}

void CMenuKizunaTalkList::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mKizunaTalkList.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuKizunaTalkList* CMenuKizunaTalkList::sInstance;

// nullptr when the screen is open already.
CMenuKizunaTalkList* CMenuKizunaTalkList::create(CProcess* registParent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuKizunaTalkList* menu = new (CWorkThreadSystem::getWorkMem()) CMenuKizunaTalkList(scene);
    sInstance = menu;
    menu->Regist(registParent, false);
    return sInstance;
}

bool CMenuKizunaTalkList::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuKizunaTalkList::beginOpen() {
    if (mBgTex.isLoaded() &&
        mTitleAHelp.isInitialized() &&
        mKizunaTalkList.isReady()) {
        mTitleAHelp.beginOpen();
        mKizunaTalkList.beginOpen();
        mState = KIZUNA_TALK_LIST_STATE_OPENING;
        playUISound(0x6d);
    }
}

// Starts the input once everything is open.
void CMenuKizunaTalkList::waitOpen() {
    if (mTitleAHelp.isIdle() &&
        mKizunaTalkList.isIdle()) {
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
    int cancel;

    // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        up = (turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (turbo & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (turbo & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
    }

    if (cancel) {
        mTitleAHelp.beginClose();
        mKizunaTalkList.beginClose();
        mState = KIZUNA_TALK_LIST_STATE_CLOSING;
    } else if (up) {
        mKizunaTalkList.cursorUp();
    } else if (down) {
        mKizunaTalkList.cursorDown();
    } else if (pageUp) {
        mKizunaTalkList.pageUp();
    } else if (pageDown) {
        mKizunaTalkList.pageDown();
    }
}

// Closed: the screen goes away.
void CMenuKizunaTalkList::waitClose() {
    if (mTitleAHelp.isIdle() &&
        mKizunaTalkList.isIdle()) {
        mRemoveRequest = true;
    }
}