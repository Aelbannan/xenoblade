#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

// Shared data pools (retail names; global scope - no C++ mangling).
// const float: MWCC hoists the SDA21 load into the prologue (pos 2) like
// retail; a plain extern float schedules the load late (MWCC_CASES:8787).
extern char lbl_eu_8050A0B4[];  // quest-log string pool (split1 .rodata)
extern char* sQstLogTplNames[];  // quest TPL-name table (30 entries, split1 .data)

class CFileHandle;
class CEventFile;
class CQstLogInfo;

// C-linkage imports used by CQstLogInfo::LoadCommonArchive (retail names are unmangled).
#include "kyoshin/KyoshinHeap.hpp"
// Random / name-table helpers (retail unmangled).
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Real C++ linkage helpers defined in CQstLogInfo.cpp (retail symbols carry
// these manglings).
extern void* gQuestBdatTables[0x1C];  // per-table quest Bdat pointers (CfBdat.cpp)
// Pane helpers (retail unmangled).

// BDAT text / name helpers (retail unmangled).
// UIWin_BuildFlagBuf is owned by kyoshin/CUIWindowManager.hpp.

// Layout-build helpers (retail unmangled).
// BDAT manager (C-linkage free function; the CBdat:: form would mangle).
extern "C" void* Bdat_GetTable_AA34();

// BDAT table handles used by the quest-log sub-updates (.sbss).
// Quest-category name table indexed by SearchThresholdIdx (split1 .data).
extern char* sQstLogBdatColumnNames[];

class CQstLogInfo;

/* Quest-log info panel; receives its arcs through IWorkEvent::OnFileEvent. */
class CQstLogInfo : public IWorkEvent {
public:
    CQstLogInfo();
    virtual ~CQstLogInfo();
    virtual bool OnFileEvent(CEventFile* event);

    void Start();
    void Resume();
    void AdvanceState1To2();
    void AdvanceState2To3();
    void RewindState4To5();
    void RewindState5To0();
    void LoadArcHandle();
    void SwapAnimEnablePair();
    void SwapAnimEnableDual();
    void StepStateMachine();
    void TeardownLayout();
    void LoadCommonArchive();
    void RefreshQuestDisplay();
    void UpdateNameIconPane(const char* table, u32 key, u8 v);
    void UpdateClearReasonPane(const char* table, u32 key);
    void UpdateExpRewardPane(const char* table, u32 key);
    void UpdateBandObjectives(const char* table, u32 key, u8 v);
    void UpdateTypeObjectives(const char* table, u32 key, u8 v);
    void ClearAllLogPanes();
    void DrawLayoutTail(nw4r::lyt::DrawInfo* drawInfo);

    int QstLogInfo_GetLoadedMark();
    int QstLogInfo_GetReadyMark();
    void QstLogInfo_SetQuestIdSlot(u16 val);

    UnkClass_8045F564 mMemRegion;             // 0x04 - scratch region (0x10 bytes)
    CFileHandle* mFileHandle;                 // 0x14 - loaded quest-log arc handle
    CFileHandle* mCommonArcHandle;               // 0x18 - common-archive handle (readCommonArchiveFile)
    u32 mArcResAcc;                              // 0x1C - ArcResourceAccessor* (raw)
    nw4r::lyt::Layout* mLayout;                  // 0x20 - quest-log detail layout (mf30_qst_dtl.brlyt)
    nw4r::lyt::AnimTransform* mInAnimTransform;  // 0x24 - mf30_qst_dtl_in.brlan animation
    nw4r::lyt::AnimTransform* mInfoInAnimTransform; // 0x28 - mf30_qst_dtl_info_in.brlan animation
    u32 mTagProcessor;                           // 0x2C - CTagProcessor* (raw)
    u8 mLayoutActive;                            // 0x30 - layout built/active flag (guards Step/Draw)
    s32 mState;                                  // 0x34 - animation state machine state (0..5)
    u8 mLoadedFlag;                              // 0x38 - arc loaded flag (QstLogInfo_GetLoadedMark)
    u8 mReadyFlag;                               // 0x39 - ready/idle flag (QstLogInfo_GetReadyMark)
    u16 mQuestIdSlot;                            // 0x3A - selected quest id (QstLogInfo_SetQuestIdSlot)
    u32 mBdatTable;                              // 0x3C - getFP-resolved quest-category BDAT table (raw)
};
