// Auto-scaffolded catalog TU for kyoshin/menu/CMenuQuestLog
// Replace stubs with high-level C/C++ during decomp.


#include "kyoshin/menu/CMenuQuestLog.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getCurrentPad / isClassicController
#include "kyoshin/code_80135FDC.hpp"     // IsMenuState621F0 / SetWideLocAdjust
#include "monolib/core/CPadManager.hpp"   // CPad::mPressedButtonFlags
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"

// Retail constructor: out-of-line, so the factory (createQuestLogMenu) emits a
// real `bl` to it. The IUICf/CTTask base chain and the IScnRender vptr store
// are emitted by the compiler.
CMenuQuestLog::CMenuQuestLog(CProcess* parent, u32 arg2)
    : mScene(parent), mBgTex(0), mTitleAHelp(0, 0), mQstLogList(0),
      mQuestId(arg2), mState(QUEST_LOG_STATE_INIT) {
    cf::CfGameManager::setPresentationFlag(1);
    code80135FDC_postIncByte_64080();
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
    mBgTex.BgTex_Acquire_3C14();

    char* name = BdatTouchStringCell(lbl_eu_804FE518, lbl_eu_804FE518 + 0xa, 1);
    mTitleAHelp = CTitleAHelp(name, 0x3c);
    mTitleAHelp.CTitleAHelp_load();

    mQstLogList = CQstLogList((u16)mQuestId);
    mQstLogList.LoadArc();

    mQstLogInfo = CQstLogInfo();
    mQstLogInfo.LoadArcHandle();

    // Register the render callback (IScnRender base at +0x58).
    reinterpret_cast<CScn*>(mScene)->addRenderCB(this, 0x10, 0);
}

// ---------------------------------------------------------------------------
// ---- CMenuQuestLog::Term (us-8011d528) -------------------------------------
// Wait for the VI, deregister the render callback (this-adjusting IScnRender
// view at +0x58), tear down the embedded widgets, clear the singleton, then
// re-enable the cf load once if the boot-time byte flag is still clear.
// ---------------------------------------------------------------------------
void CMenuQuestLog::Term() {
    CDeviceVI::waitForDrawDone();
    reinterpret_cast<CScn*>(mScene)->removeRenderCB(this);
    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mQstLogList.Teardown();
    mQstLogInfo.TeardownLayout();
    spQuestLogMenuInstance[0] = 0;
    DecMenuCounter64080();
    if (code80135FDC_getByte_64080() == 0)
        cf::CfGameManager::setPresentationFlag(false);
    CUICfManager_setTimeout30();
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
        CMainMenu* mainMenu = CMainMenu_GetInstancePtr();
        if (mainMenu != 0) {
            mainMenu->requestClose();
        }
        playUISound(6);
        mState = QUEST_LOG_STATE_CLOSE_REQUEST;
        mField54 = 1;
    }

    // State machine (jumptable dispatch on the state byte).
    switch (mState) {
    case QUEST_LOG_STATE_INIT:
        openQuestLogMenu(this);
        break;
    case QUEST_LOG_STATE_WAIT_LIST:
        gateQuestLogList(this);
        break;
    case QUEST_LOG_STATE_INPUT:
        handleQuestLogInput(this);
        break;
    case QUEST_LOG_STATE_READY:
        flagQuestLogReady(this);
        break;
    case QUEST_LOG_STATE_SELECT_ENTRY:
        selectQuestLogEntry(this);
        break;
    case QUEST_LOG_STATE_LOAD_INFO:
        startQuestLogInfo(this);
        break;
    case QUEST_LOG_STATE_WAIT_INFO:
        finishQuestLogInfo(this);
        break;
    case QUEST_LOG_STATE_CLOSE:
        closeQuestLogMenu(this);
        break;
    case QUEST_LOG_STATE_RESORT:
        resortQuestLogList(this);
        break;
    case QUEST_LOG_STATE_REOPEN:
        reopenQuestLogList(this);
        break;
    }

    mBgTex.BgTex_Tick_3D54();
    mTitleAHelp.updateHelp();
    mQstLogList.FrameUpdate();
    mQstLogInfo.StepStateMachine();
}

void CMenuQuestLog::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0)
        return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    {
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mBgTex.BgTex_Draw_3D7C(&drawInfo);
        mQstLogList.Draw(&drawInfo);
        mQstLogInfo.DrawLayoutTail(&drawInfo);
        mTitleAHelp.drawHelp(&drawInfo);
    }
}

// ---------------------------------------------------------------------------
// ---- createQuestLogMenu (us-8011d7bc) ------------------------------------------
// Factory: lazily allocate + construct the single quest-log menu instance and
// register it as a child of `owner`. Returns the stored singleton (or 0 if it
// already exists). Regist is called even when the allocation failed, matching
// retail.
// ---------------------------------------------------------------------------
// CProcess::Regist is declared in monolib/work/CProcess.hpp.

CMenuQuestLog* createQuestLogMenu(CProcess* owner, CProcess* parent, u32 arg2) {
    if (spQuestLogMenuInstance[0] != 0) {
        return 0;
    }
    CMenuQuestLog* obj = new (CWorkThreadSystem::getWorkMem()) CMenuQuestLog(parent, arg2);
    spQuestLogMenuInstance[0] = obj;
    obj->Regist(owner, false);
    return spQuestLogMenuInstance[0];
}

// (spQuestLogMenuInstance != 0) - retail lwz sda21; subic; subfe
extern "C" bool isQuestLogMenuActive() { return spQuestLogMenuInstance[0] != 0; }

// State-machine step for state 1: once the background layout, title help,
// list and info widget are all ready, open the title help + list, set state 1
// and play sound 0x6d.
void openQuestLogMenu(CMenuQuestLog* questLog) {
    if (questLog->mBgTex.BgTex_IsLoaded_3E34()) {
        if (questLog->mTitleAHelp.isInitialized()) {
            if (questLog->mQstLogList.ScrollFlag()) {
                if (questLog->mQstLogInfo.QstLogInfo_GetLoadedMark()) {
                    questLog->mTitleAHelp.func_801C412C();
                    questLog->mQstLogList.BeginSortOpen();
                    questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_WAIT_LIST;
                    playUISound(0x6d);
                }
            }
        }
    }
}

// Gate the quest-log list state: when the help sub-object is idle and the
// list accepts input, raise the state byte to 2.
void gateQuestLogList(CMenuQuestLog* questLog) {
    if (questLog->mTitleAHelp.func_801C4124() && questLog->mQstLogList.IsSortEnabled())
        questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_INPUT;
}

// Retail handleQuestLogInput is a large real handler (us-8011d920); keep this
// placeholder out-of-line so Move's case 2 still emits a real bl.
// State-2 input handler: decodes the pad (classic vs wiimote bit positions)
// and drives the list widget: confirm opens the info pane, up/down scroll,
// cancel/dir/confirm/menu shortcuts, and the sort trigger re-sorts + updates
// the title-help mode depending on whether sorting is available.
void handleQuestLogInput(CMenuQuestLog* questLog) {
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
        questLog->mQstLogList.ApplySortSelection();
        if (!questLog->mQstLogList.IsSortEnabled()) {
            questLog->mTitleAHelp.markReplayClose();
            questLog->mQstLogList.EndSortMode(0);
            questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_SELECT_ENTRY;
        } else {
            questLog->mTitleAHelp.layoutHelpRow(0x3c);
        }
    } else if (trigger2) {
        if (questLog->mQstLogList.IsSortDescending()) {
            questLog->mQstLogList.ConfirmSort(0);
            questLog->mTitleAHelp.layoutHelpRow(0x3c);
        } else {
            questLog->mTitleAHelp.beginClose();
            questLog->mQstLogList.EndSortMode(1);
            questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_READY;
        }
    } else if (cancel) {
        questLog->mQstLogList.ScrollUp();
    } else if (dir) {
        questLog->mQstLogList.ScrollDown();
    } else if (confirm) {
        questLog->mQstLogList.PageUp();
    } else if (menu) {
        questLog->mQstLogList.PageDown();
    } else if (trigger3) {
        questLog->mQstLogList.ToggleSort();
        questLog->mTitleAHelp.layoutHelpRow(questLog->mQstLogList.IsSortDescending() ? 0x3e : 0x3c);
    }
}

// Same gate as gateQuestLogList but toggles the +0x54 byte to 1.
void flagQuestLogReady(CMenuQuestLog* questLog) {
    if (questLog->mTitleAHelp.func_801C4124() && questLog->mQstLogList.IsSortEnabled())
        questLog->mField54 = 1;
}

void selectQuestLogEntry(CMenuQuestLog* questLog)
{
    CMenuQuestLog* base = questLog;
    if (base->mTitleAHelp.func_801C4124() && base->mQstLogList.IsSortEnabled()) {
        unsigned int value = base->mQstLogList.GetSelectedQuestLo();
        base->mQstLogInfo.QstLogInfo_SetQuestIdSlot(static_cast<unsigned short>(value));
        base->mQstLogInfo.LoadCommonArchive();
        base->mState = CMenuQuestLog::QUEST_LOG_STATE_LOAD_INFO;
    }
}

// ---------------------------------------------------------------------------
// ---- startQuestLogInfo (us-8011dbd8) ------------------------------------------
// When the quest log info is done, set the title-help mode to 0x3d, close the
// title help, finish the log info and advance to state 6.
// ---------------------------------------------------------------------------
void startQuestLogInfo(CMenuQuestLog* questLog) {
    if (questLog->mQstLogInfo.QstLogInfo_GetLoadedMark()) {
        questLog->mTitleAHelp.layoutHelpRow(0x3d);
        questLog->mTitleAHelp.reopenFromClose();
        questLog->mQstLogInfo.Start();
        questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_WAIT_INFO;
    }
}

// ---------------------------------------------------------------------------
// ---- finishQuestLogInfo (us-8011dc34) ------------------------------------------
// When the title help is idle and the quest log info is done, advance to
// state 7.
// ---------------------------------------------------------------------------
void finishQuestLogInfo(CMenuQuestLog* questLog) {
    if (questLog->mTitleAHelp.func_801C4124() && questLog->mQstLogInfo.QstLogInfo_GetReadyMark()) {
        questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_CLOSE;
    }
}

// ---------------------------------------------------------------------------
// ---- closeQuestLogMenu (us-8011dc84) ------------------------------------------
// State 7 handler: on a close-button press (classic bit 23 / wii bit 10),
// close the title help, finish the log info and advance to state 8.
// ---------------------------------------------------------------------------
void closeQuestLogMenu(CMenuQuestLog* questLog) {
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
        questLog->mTitleAHelp.markReplayClose();
        questLog->mQstLogInfo.Resume();
        questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_RESORT;
    }
}

// ---------------------------------------------------------------------------
// ---- resortQuestLogList (us-8011dd08) ------------------------------------------
// When the title help is idle and the quest log info is done, set the
// title-help mode to 0x3c, close the title help, re-sort the list and advance
// to state 9.
// ---------------------------------------------------------------------------
void resortQuestLogList(CMenuQuestLog* questLog) {
    if (questLog->mTitleAHelp.func_801C4124() && questLog->mQstLogInfo.QstLogInfo_GetReadyMark()) {
        questLog->mTitleAHelp.layoutHelpRow(0x3c);
        questLog->mTitleAHelp.reopenFromClose();
        questLog->mQstLogList.BeginSortOpen();
        questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_REOPEN;
    }
}

// ---------------------------------------------------------------------------
// ---- reopenQuestLogList (us-8011dd74) ------------------------------------------
// When the title help is idle and sorting is enabled, advance to state 2.
// ---------------------------------------------------------------------------
void reopenQuestLogList(CMenuQuestLog* questLog) {
    if (questLog->mTitleAHelp.func_801C4124() && questLog->mQstLogList.IsSortEnabled()) {
        questLog->mState = CMenuQuestLog::QUEST_LOG_STATE_INPUT;
    }
}

// sbss singleton (retail 0x8: pointer + emitted zero word).
CMenuQuestLog* spQuestLogMenuInstance[2] = { 0, 0 };

// --- hand-built retail data (splits: .rodata 804FE508-804FE6F0,
// .data 8052CC10-8052CD50, .sdata 80661E70-80661E78) ---
// .rodata menu-text pool (BdatTouchStringCell reads +0x0/+0xA in Init).
extern "C" __attribute__((used, aligned(8)))
const char lbl_eu_804FE518[0x10] = "MNU_quest\0name";
// .rodata marker-name table (each 0xF content+null, MWCC zero-pads to 0x10;
// referenced by the .data string-pointer table below).
// .data string-pointer table (28 marker addresses + 8 zero words) and the
// resource table below need the retail names visible here.
// .data marker-pointer table (retail sQuestLogMarkerNames, 28 addresses + zero fill).
struct QuestLogStrTable { const char* p[28]; u32 reserved[8]; };
__attribute__((used, aligned(4)))
struct QuestLogStrTable sQuestLogMarkerNames = {
    {
        "markerlist0000", "markerlist0101", "markerlist0201", "markerlist0301",
        "markerlist0401", "markerlist0402", "markerlist0501", "markerlist0601",
        "markerlist0701", "markerlist0801", "markerlist0901", "markerlist1001",
        "markerlist1101", "markerlist1201", "markerlist1202", "markerlist1301",
        "markerlist1401", "markerlist1501", "markerlist1601", "markerlist1601",
        "markerlist1701", "markerlist1801", "markerlist1901", "markerlist2001",
        "markerlist2101", "markerlist2201", "markerlist2301", "markerlist2401",
    },
    { 0 },
};
// .rodata float table (read cross-TU by CMenuSymbolMark as f32s).
extern "C" __attribute__((used, aligned(8)))
const float lbl_eu_804FE6D8[6] = { -0.2f, 1.81f, -260.26f, -0.18f, 1.76f, -338.3f };

// .data float table (retail sMenuLightColorTable).
extern "C" __attribute__((used, aligned(4)))
float sMenuLightColorTable[6] = { 1.0f, 1.0f, 1.0f, 0.9f, 0.7f, 0.9f };
