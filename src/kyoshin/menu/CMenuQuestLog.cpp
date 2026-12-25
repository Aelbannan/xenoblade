// Auto-scaffolded catalog TU for kyoshin/menu/CMenuQuestLog
// Replace stubs with high-level C/C++ during decomp.


#include "kyoshin/menu/CMenuQuestLog.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getCurrentPad / isClassicController
#include "kyoshin/code_80135FDC.hpp"     // isMenuEnabled / SetWideLocAdjust
#include "monolib/core/CPadManager.hpp"   // CPad::mPressedButtonFlags
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CUICfManager.hpp"

// Retail constructor: out-of-line, so the factory (CMenuQuestLog::create) emits a
// real `bl` to it. The IUICf/CTTask base chain and the IScnRender vptr store
// are emitted by the compiler.
CMenuQuestLog::CMenuQuestLog(CScn* scene, u32 arg2)
    : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mQstLogList(0),
      mQuestId(arg2), mState(QUEST_LOG_STATE_INIT) {
    cf::CfGameManager::setPresentationFlag(1);
    pushMenuDepth();
}

CMenuQuestLog::~CMenuQuestLog() {}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::Init (us-8011d08c) -------------------------------------
// Re-initialise each embedded widget by assigning a freshly constructed
// temporary (same pattern as CMenuCollepedia::Init), then register the
// render-callback sub-object on the owning scene.
// ---------------------------------------------------------------------------
void CMenuQuestLog::Init() {
    mBgTex = CBgTex(0);
    mBgTex.load();

    char* name = BdatTouchStringCell("MNU_quest", "name", 1);
    mTitleAHelp = CTitleAHelp(name, 0x3c);
    mTitleAHelp.load();

    mQstLogList = CQstLogList((u16)mQuestId);
    mQstLogList.LoadArc();

    mQstLogInfo = CQstLogInfo();
    mQstLogInfo.loadLayout();

    // Register the render callback (IScnRender base at +0x58).
    mScene->addRenderCB(this, 0x10, 0);
}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::Term (us-8011d528) -------------------------------------
// Wait for the VI, deregister the render callback (this-adjusting IScnRender
// view at +0x58), tear down the embedded widgets, clear the singleton, then
// re-enable the cf load once if the boot-time byte flag is still clear.
// ---------------------------------------------------------------------------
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
        cf::CfGameManager::setPresentationFlag(false);
    CUICfManager::startMapSelectWait();
}

void CMenuQuestLog::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;

    // Close request: classic controller bit 23 / wii bit 10 plays the close
    // sound and flags the closing state.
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
        mState = QUEST_LOG_STATE_CLOSE_REQUEST;
        mRemoveRequest = 1;
    }

    // State machine (jumptable dispatch on the state byte).
    switch (mState) {
    case QUEST_LOG_STATE_INIT:
        open();
        break;
    case QUEST_LOG_STATE_WAIT_LIST:
        gateList();
        break;
    case QUEST_LOG_STATE_INPUT:
        handleInput();
        break;
    case QUEST_LOG_STATE_READY:
        flagReady();
        break;
    case QUEST_LOG_STATE_SELECT_ENTRY:
        selectEntry();
        break;
    case QUEST_LOG_STATE_LOAD_INFO:
        startInfo();
        break;
    case QUEST_LOG_STATE_WAIT_INFO:
        finishInfo();
        break;
    case QUEST_LOG_STATE_CLOSE:
        closeInfo();
        break;
    case QUEST_LOG_STATE_RESORT:
        resortList();
        break;
    case QUEST_LOG_STATE_REOPEN:
        reopenList();
        break;
    }

    mBgTex.update();
    mTitleAHelp.updateHelp();
    mQstLogList.FrameUpdate();
    mQstLogInfo.update();
}

void CMenuQuestLog::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0)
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

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::create (us-8011d7bc) ------------------------------------------
// Factory: lazily allocate + construct the single quest-log menu instance and
// register it as a child of `owner`. Returns the stored singleton (or 0 if it
// already exists). Regist is called even when the allocation failed, matching
// retail.
// ---------------------------------------------------------------------------
// CProcess::Regist is declared in monolib/work/CProcess.hpp.

CMenuQuestLog* CMenuQuestLog::create(CProcess* owner, CScn* scene, u32 arg2) {
    if (sInstance != nullptr) {
        return 0;
    }
    CMenuQuestLog* obj = new (CWorkThreadSystem::getWorkMem()) CMenuQuestLog(scene, arg2);
    CMenuQuestLog::sInstance = obj;
    obj->Regist(owner, false);
    return CMenuQuestLog::sInstance;
}

bool CMenuQuestLog::isCreated() { return sInstance != nullptr; }

// State-machine step for state 1: once the background layout, title help,
// list and info widget are all ready, open the title help + list, set state 1
// and play sound 0x6d.
void CMenuQuestLog::open() {
    if (mBgTex.isLoaded()) {
        if (mTitleAHelp.isInitialized()) {
            if (mQstLogList.IsReady()) {
                if (mQstLogInfo.isLoaded()) {
                    mTitleAHelp.beginOpen();
                    mQstLogList.BeginOpen();
                    mState = QUEST_LOG_STATE_WAIT_LIST;
                    playUISound(0x6d);
                }
            }
        }
    }
}

// Gate the quest-log list state: when the help sub-object is idle and the
// list accepts input, raise the state byte to 2.
void CMenuQuestLog::gateList() {
    if (mTitleAHelp.isIdle() && mQstLogList.IsIdle())
        mState = QUEST_LOG_STATE_INPUT;
}

// Retail CMenuQuestLog::handleInput is a large real handler (us-8011d920); keep this
// placeholder out-of-line so Move's case 2 still emits a real bl.
// State-2 input handler: decodes the pad (classic vs wiimote bit positions)
// and drives the list widget: confirm opens the info pane, up/down scroll,
// cancel/dir/confirm/menu shortcuts, and the sort trigger re-sorts + updates
// the title-help mode depending on whether sorting is available.
void CMenuQuestLog::handleInput() {
    CQuestLogPadData* pad = (CQuestLogPadData*)cf::CfGameManager::getCfPadData();
    int cancel, trigger3, trigger1, trigger2, confirm, menu, dir;
    // The bit positions differ between Classic Controller and Wiimote.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 f = pad->mTurboPressButtonFlags;
        u32 p = pad->mPressedButtonFlags;
        cancel = (f & 0x8004) != 0;
        dir = ((f & 0x10000) | (f & 0x8)) != 0;
        confirm = (f & 0x2001) != 0;
        menu = (f & 0x4002) != 0;
        trigger1 = (p >> 21) & 1;
        trigger2 = (p >> 22) & 1;
        trigger3 = (p >> 24) & 1;
    } else {
        u32 f = pad->mTurboPressButtonFlags;
        u32 p = pad->mPressedButtonFlags;
        cancel = (f & 0x8004) != 0;
        dir = ((f & 0x10000) | (f & 0x8)) != 0;
        confirm = (f & 0x2001) != 0;
        menu = (f & 0x4002) != 0;
        trigger1 = (p >> 4) & 1;
        trigger2 = (p >> 5) & 1;
        trigger3 = (p >> 11) & 1;
    }

    if (trigger1) {
        mQstLogList.ApplySortSelection();
        if (!mQstLogList.IsIdle()) {
            mTitleAHelp.markReplayClose();
            mQstLogList.BeginClose(0);
            mState = QUEST_LOG_STATE_SELECT_ENTRY;
        } else {
            mTitleAHelp.layoutHelpRow(0x3c);
        }
    } else if (trigger2) {
        if (mQstLogList.IsSortMenuOpen()) {
            mQstLogList.ConfirmSort(0);
            mTitleAHelp.layoutHelpRow(0x3c);
        } else {
            mTitleAHelp.beginClose();
            mQstLogList.BeginClose(1);
            mState = QUEST_LOG_STATE_READY;
        }
    } else if (cancel) {
        mQstLogList.ScrollUp();
    } else if (dir) {
        mQstLogList.ScrollDown();
    } else if (confirm) {
        mQstLogList.PageUp();
    } else if (menu) {
        mQstLogList.PageDown();
    } else if (trigger3) {
        mQstLogList.ToggleSort();
        mTitleAHelp.layoutHelpRow(mQstLogList.IsSortMenuOpen() ? 0x3e : 0x3c);
    }
}

// Same gate as CMenuQuestLog::gateList but toggles the +0x54 byte to 1.
void CMenuQuestLog::flagReady() {
    if (mTitleAHelp.isIdle() && mQstLogList.IsIdle())
        mRemoveRequest = 1;
}

void CMenuQuestLog::selectEntry()
{
    CMenuQuestLog* base = this;
    if (base->mTitleAHelp.isIdle() && base->mQstLogList.IsIdle()) {
        unsigned int value = base->mQstLogList.GetSelectedQuestLo();
        base->mQstLogInfo.setQuestId(static_cast<unsigned short>(value));
        base->mQstLogInfo.loadQuestTexts();
        base->mState = QUEST_LOG_STATE_LOAD_INFO;
    }
}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::startInfo (us-8011dbd8) ------------------------------------------
// When the quest log info is done, set the title-help mode to 0x3d, close the
// title help, finish the log info and advance to state 6.
// ---------------------------------------------------------------------------
void CMenuQuestLog::startInfo() {
    if (mQstLogInfo.isLoaded()) {
        mTitleAHelp.layoutHelpRow(0x3d);
        mTitleAHelp.reopenFromClose();
        mQstLogInfo.open();
        mState = QUEST_LOG_STATE_WAIT_INFO;
    }
}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::finishInfo (us-8011dc34) ------------------------------------------
// When the title help is idle and the quest log info is done, advance to
// state 7.
// ---------------------------------------------------------------------------
void CMenuQuestLog::finishInfo() {
    if (mTitleAHelp.isIdle() && mQstLogInfo.isIdle()) {
        mState = QUEST_LOG_STATE_CLOSE;
    }
}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::closeInfo (us-8011dc84) ------------------------------------------
// State 7 handler: on a close-button press (classic bit 23 / wii bit 10),
// close the title help, finish the log info and advance to state 8.
// ---------------------------------------------------------------------------
void CMenuQuestLog::closeInfo() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Close-button press: classic-controller bits 22-23 vs wii bits 4-5,
    // normalized to bool (retail's rlwinm + subic/subfe shape).
    bool close;
    if (cf::CfGameManager::isClassicController(-1)) {
        close = pad->mPressedButtonFlags & 0x600000;
    } else {
        close = pad->mPressedButtonFlags & 0x30;
    }
    if (close) {
        mTitleAHelp.markReplayClose();
        mQstLogInfo.close();
        mState = QUEST_LOG_STATE_RESORT;
    }
}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::resortList (us-8011dd08) ------------------------------------------
// When the title help is idle and the quest log info is done, set the
// title-help mode to 0x3c, close the title help, re-sort the list and advance
// to state 9.
// ---------------------------------------------------------------------------
void CMenuQuestLog::resortList() {
    if (mTitleAHelp.isIdle() && mQstLogInfo.isIdle()) {
        mTitleAHelp.layoutHelpRow(0x3c);
        mTitleAHelp.reopenFromClose();
        mQstLogList.BeginOpen();
        mState = QUEST_LOG_STATE_REOPEN;
    }
}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::reopenList (us-8011dd74) ------------------------------------------
// When the title help is idle and sorting is enabled, advance to state 2.
// ---------------------------------------------------------------------------
void CMenuQuestLog::reopenList() {
    if (mTitleAHelp.isIdle() && mQstLogList.IsIdle()) {
        mState = QUEST_LOG_STATE_INPUT;
    }
}

// sbss singleton (retail 0x8: pointer + emitted zero word).
CMenuQuestLog* CMenuQuestLog::sInstance = nullptr;
