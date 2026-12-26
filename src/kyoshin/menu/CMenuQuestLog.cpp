

#include "kyoshin/menu/CMenuQuestLog.hpp"
#include "kyoshin/CMainMenu.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuQuestLog::CMenuQuestLog(CScn* scene, u32 questId)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mQstLogList(0),
      mQuestId(questId), mState(QUEST_LOG_STATE_INIT) {
    cf::CfGameManager::setTimeStop(1);
    pushMenuDepth();
}

CMenuQuestLog::~CMenuQuestLog() {}

void CMenuQuestLog::Init() {
    mBgTex = CBgTex(0);
    mBgTex.load();

    char* name = BdatGetStrByTableKey("MNU_quest", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 0x3c);
    mTitleAHelp.load();

    mQstLogList = CQstLogList((u16)mQuestId);
    mQstLogList.Load();

    mQstLogInfo = CQstLogInfo();
    mQstLogInfo.loadLayout();

    mScene->addRenderCB(this, 0x10, 0);
}

void CMenuQuestLog::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    mBgTex.release();
    mTitleAHelp.teardown();
    mQstLogList.Teardown();
    mQstLogInfo.release();
    sInstance = nullptr;
    popMenuDepth();
    if (getMenuDepth() == 0)
        cf::CfGameManager::setTimeStop(false);
    CUICfManager::startMapSelectWait();
}

void CMenuQuestLog::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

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
        mState = QUEST_LOG_STATE_CLOSED;
        mRemoveRequest = true;
    }

    switch (mState) {
    case QUEST_LOG_STATE_INIT:
        beginOpen();
        break;
    case QUEST_LOG_STATE_OPENING:
        waitOpen();
        break;
    case QUEST_LOG_STATE_INPUT:
        handleInput();
        break;
    case QUEST_LOG_STATE_CLOSING:
        waitClose();
        break;
    case QUEST_LOG_STATE_LIST_CLOSING:
        loadInfo();
        break;
    case QUEST_LOG_STATE_LOAD_INFO:
        openInfo();
        break;
    case QUEST_LOG_STATE_INFO_OPENING:
        waitInfoOpen();
        break;
    case QUEST_LOG_STATE_INFO_INPUT:
        handleInfoInput();
        break;
    case QUEST_LOG_STATE_INFO_CLOSING:
        returnToList();
        break;
    case QUEST_LOG_STATE_LIST_REOPENING:
        waitListReopen();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mQstLogList.Update();
    mQstLogInfo.update();
}

void CMenuQuestLog::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    {
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mBgTex.draw(&drawInfo);
        mQstLogList.Draw(&drawInfo);
        mQstLogInfo.draw(&drawInfo);
        mTitleAHelp.drawHelp(&drawInfo);
    }
}

CMenuQuestLog* CMenuQuestLog::create(CProcess* owner, CScn* scene, u32 questId) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuQuestLog* obj = new (CWorkThreadSystem::getWorkMem()) CMenuQuestLog(scene, questId);
    CMenuQuestLog::sInstance = obj;
    obj->Regist(owner, false);
    return CMenuQuestLog::sInstance;
}

bool CMenuQuestLog::isCreated() { return sInstance != nullptr; }

void CMenuQuestLog::beginOpen() {
    if (mBgTex.isLoaded()) {
        if (mTitleAHelp.isInitialized()) {
            if (mQstLogList.IsReady()) {
                if (mQstLogInfo.isLoaded()) {
                    mTitleAHelp.beginOpen();
                    mQstLogList.Open();
                    mState = QUEST_LOG_STATE_OPENING;
                    playUISound(0x6d);
                }
            }
        }
    }
}

void CMenuQuestLog::waitOpen() {
    if (mTitleAHelp.isIdle() && mQstLogList.IsIdle())
        mState = QUEST_LOG_STATE_INPUT;
}

// Input while the list is open.
void CMenuQuestLog::handleInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int up, sort, decide, cancel, left, right, down;
    // The bit positions differ between Classic Controller and Wiimote.
    if (cf::CfGameManager::isClassicController(-1)) {
        u32 f = pad->mTurboPressButtonFlags;
        u32 p = pad->mPad.mPressedButtonFlags;
        up = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((f & PAD_INPUT_FLAG_LSTICK_DOWN) | (f & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (f & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (f & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        decide = (p >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (p >> PAD_INPUT_CLASSIC_B) & 1;
        sort = (p >> PAD_INPUT_CLASSIC_Y) & 1;
    } else {
        u32 f = pad->mTurboPressButtonFlags;
        u32 p = pad->mPad.mPressedButtonFlags;
        up = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((f & PAD_INPUT_FLAG_LSTICK_DOWN) | (f & PAD_INPUT_FLAG_DOWN)) != 0;
        left = (f & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (f & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        decide = (p >> PAD_INPUT_CORE_A) & 1;
        cancel = (p >> PAD_INPUT_CORE_B) & 1;
        sort = (p >> PAD_INPUT_FS_C) & 1;
    }

    if (decide) {
        mQstLogList.Confirm();
        if (!mQstLogList.IsIdle()) {
            mTitleAHelp.markReplayClose();
            mQstLogList.Close(0);
            mState = QUEST_LOG_STATE_LIST_CLOSING;
        } else {
            mTitleAHelp.layoutHelpRow(0x3c);
        }
    } else if (cancel) {
        if (mQstLogList.IsSortMenuOpen()) {
            mQstLogList.CloseSortMenu(0);
            mTitleAHelp.layoutHelpRow(0x3c);
        } else {
            mTitleAHelp.beginClose();
            mQstLogList.Close(1);
            mState = QUEST_LOG_STATE_CLOSING;
        }
    } else if (up) {
        mQstLogList.ScrollUp();
    } else if (down) {
        mQstLogList.ScrollDown();
    } else if (left) {
        mQstLogList.PageUp();
    } else if (right) {
        mQstLogList.PageDown();
    } else if (sort) {
        mQstLogList.ToggleSortMenu();
        mTitleAHelp.layoutHelpRow(mQstLogList.IsSortMenuOpen() ? 0x3e : 0x3c);
    }
}

// The list has closed.
void CMenuQuestLog::waitClose() {
    if (mTitleAHelp.isIdle() && mQstLogList.IsIdle())
        mRemoveRequest = true;
}

// The list has closed: load the page of the quest under its cursor.
void CMenuQuestLog::loadInfo() {
    CMenuQuestLog* base = this;
    if (base->mTitleAHelp.isIdle() && base->mQstLogList.IsIdle()) {
        unsigned int value = base->mQstLogList.GetSelectedQuestId();
        base->mQstLogInfo.setQuestId(static_cast<unsigned short>(value));
        base->mQstLogInfo.loadQuestTexts();
        base->mState = QUEST_LOG_STATE_LOAD_INFO;
    }
}

// The page of the quest is there: open it.
void CMenuQuestLog::openInfo() {
    if (mQstLogInfo.isLoaded()) {
        mTitleAHelp.layoutHelpRow(0x3d);
        mTitleAHelp.reopenFromClose();
        mQstLogInfo.open();
        mState = QUEST_LOG_STATE_INFO_OPENING;
    }
}

// The page is open.
void CMenuQuestLog::waitInfoOpen() {
    if (mTitleAHelp.isIdle() && mQstLogInfo.isIdle()) {
        mState = QUEST_LOG_STATE_INFO_INPUT;
    }
}

// Input on the page: only closing.
void CMenuQuestLog::handleInfoInput() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    bool close;
    if (cf::CfGameManager::isClassicController(-1)) {
        close = pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B);
    } else {
        close = pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B);
    }
    if (close) {
        mTitleAHelp.markReplayClose();
        mQstLogInfo.close();
        mState = QUEST_LOG_STATE_INFO_CLOSING;
    }
}

// The page has closed: open the list again.
void CMenuQuestLog::returnToList() {
    if (mTitleAHelp.isIdle() && mQstLogInfo.isIdle()) {
        mTitleAHelp.layoutHelpRow(0x3c);
        mTitleAHelp.reopenFromClose();
        mQstLogList.Open();
        mState = QUEST_LOG_STATE_LIST_REOPENING;
    }
}

// The list is open again.
void CMenuQuestLog::waitListReopen() {
    if (mTitleAHelp.isIdle() && mQstLogList.IsIdle()) {
        mState = QUEST_LOG_STATE_INPUT;
    }
}

CMenuQuestLog* CMenuQuestLog::sInstance = nullptr;
