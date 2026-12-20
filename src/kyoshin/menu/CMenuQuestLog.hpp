#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_State.hpp"

// IScnRender without a virtual destructor (CMenuQuestLog.cpp defines
// ISCN_RENDER_NO_DTOR): odr-using the inline `virtual ~IScnRender(){}` from this
// TU makes MWCC emit a standalone __dt__10IScnRenderFv strong copy (0x40) here
// and blows the split budget (retail keeps that copy only in CTaskGame.o).
#include "monolib/scn/IScnRender.hpp"

#include "monolib/scn/CScn.hpp"

#include "monolib/work/CProcess.hpp"
#include "kyoshin/IUICf.hpp"

#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CQstLogList.hpp"
#include "kyoshin/CQstLogInfo.hpp"

/* Quest-log menu. IUICf task base (0x00-0x57), the IScnRender render-callback
 * subobject at +0x58, owning scene pointer at +0x5C, then the embedded widgets
 * CBgTex (0x60) / CTitleAHelp (0x80) / CQstLogList (0xB8) / CQstLogInfo
 * (0x2240) and the state byte at 0x2284. */
class CMenuQuestLog : public IUICf, public IScnRender {
public:
    CMenuQuestLog(CProcess* parent, u32 arg2);
    virtual ~CMenuQuestLog();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    CProcess* mScene;         // 0x5C: owning scene/parent process
    CBgTex mBgTex;            // 0x60-0x7F: background layout widget
    CTitleAHelp mTitleAHelp;  // 0x80-0xB7: title/help bar
    CQstLogList mQstLogList;  // 0xB8-0x223F: quest log list widget
    CQstLogInfo mQstLogInfo;  // 0x2240-0x227F: quest log info widget
    u32 mQuestId;             // 0x2280: quest id (ctor arg; passed to the list in Init to position the initial selection)
    u8 mState;                // 0x2284: state machine byte (Move dispatch)

    enum State {
        QUEST_LOG_STATE_INIT = 0,
        QUEST_LOG_STATE_WAIT_LIST = 1,
        QUEST_LOG_STATE_INPUT = 2,
        QUEST_LOG_STATE_READY = 3,
        QUEST_LOG_STATE_SELECT_ENTRY = 4,
        QUEST_LOG_STATE_LOAD_INFO = 5,
        QUEST_LOG_STATE_WAIT_INFO = 6,
        QUEST_LOG_STATE_CLOSE = 7,
        QUEST_LOG_STATE_RESORT = 8,
        QUEST_LOG_STATE_REOPEN = 9,
        QUEST_LOG_STATE_CLOSE_REQUEST = 10
    };
};

// Move() state-machine handlers (states 0-9). US retail strips the member
// mangling, so declare them with C linkage so calls bind the literal retail
// symbols; definitions live in CMenuQuestLog.cpp.
void gateQuestLogList(CMenuQuestLog* questLog);
void openQuestLogMenu(CMenuQuestLog* questLog);
void handleQuestLogInput(CMenuQuestLog* questLog);
void flagQuestLogReady(CMenuQuestLog* questLog);
void selectQuestLogEntry(CMenuQuestLog* questLog);
void startQuestLogInfo(CMenuQuestLog* questLog);
void finishQuestLogInfo(CMenuQuestLog* questLog);
void closeQuestLogMenu(CMenuQuestLog* questLog);
void resortQuestLogList(CMenuQuestLog* questLog);
void reopenQuestLogList(CMenuQuestLog* questLog);

class UnkClass_8011C974 {
public:
    UnkClass_8011C974();

    // TODO: add fields
};

// Quest-log sub-object helpers. Retail uses the unmangled func_ names, so
// declare them with C linkage (a C++ member call would re-mangle the reloc).

// cf::CfPadData view for getCfPadData: pressed-button flags at +0x04 and
// short-press turbo flags at +0x104 (cf::CfPadData itself is incomplete).
struct CQuestLogPadData {
    u8 _00[0x4];
    u32 mPressedButtonFlags;    // +0x04 CPad::mPressedButtonFlags
    u8 _08[0x104 - 0x8];
    u32 mTurboPressButtonFlags; // +0x104
};

// Init() imports (retail unmangled names).
extern "C" const char lbl_eu_804FE518[];   // menu text string pool (split1 .rodata)
// BgTex_Acquire_3C14: CBgTex member (kyoshin/CBgTex.hpp)
// CTitleAHelp::CTitleAHelp_load() is declared in kyoshin/CTitleAHelp.hpp.
// Embedded widgets are torn down through their owning helpers above.

// Widget teardown helpers called by Term (retail unmangled names).
// BgTex_Release_3D9C: CBgTex member (kyoshin/CBgTex.hpp)

// Term tail helpers.
extern "C" void CUICfManager_setTimeout30();

// Singleton pointer for the quest-log menu (.sbss).
extern CMenuQuestLog* spQuestLogMenuInstance[2];

// Global mode bitfield (bit 0x200000 gates the quest-log Move/render paths);
// declared in kyoshin/CTaskGame.hpp, which this TU avoids including (see the
// IScnRender note at the top).
extern u32 gmPauseFlags;

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

// Widget/base helpers with retail-unmangled names (US retail strips these
// member manglings) - C linkage so calls bind the literal retail symbols.
// Queries return int so callers compare with cmpwi directly.
// BgTex_IsLoaded_3E34: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_Tick_3D54: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_Draw_3D7C: CBgTex member (kyoshin/CBgTex.hpp)

// CfGameManager helpers (retail pre-mangled names).
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// Save/skip system busy queries (retail unmangled).
// Declared by kyoshin/CMainMenu.hpp.
extern "C" void ArtsInfo_SetReadyFlag();
// Frame counter post-increment helper (code_80135FDC.cpp).

// Quest-log menu factory (us-8011d7bc), queued by CUICfManager_queueQuestLogMenu.
CMenuQuestLog* createQuestLogMenu(CProcess* owner, CProcess* parent, u32 arg2);
