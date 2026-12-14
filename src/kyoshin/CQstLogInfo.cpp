// Auto-scaffolded catalog TU for kyoshin/CQstLogInfo
// Replace stubs with high-level C/C++ during decomp.

// Inline-empty ~IWorkEvent: the ctor's cleanup action references the (link-deduped)
// weak copy, and ~CQstLogInfo elides the base call (retail shape).
#define IWORK_EVENT_INLINE_DTOR
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CQstLogInfo.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "nw4r/lyt/lyt_textBox.h"

#include <stdio.h>

// Compiler-owned quest-log data tables.  The pointer values and their
// pointee strings are exactly the retail .data/.rodata objects emitted by
// this TU; writing them as ordinary initializers lets MWCC build the pool.
char* sQstLogTplNames[] = {
    "/common/jp/bdat_qs0000.bin",
    "/common/jp/bdat_qs0101.bin",
    "/common/jp/bdat_qs0201.bin",
    "/common/jp/bdat_qs0301.bin",
    "/common/jp/bdat_qs0401.bin",
    "/common/jp/bdat_qs0402.bin",
    "/common/jp/bdat_qs0501.bin",
    "/common/jp/bdat_qs0601.bin",
    "/common/jp/bdat_qs0701.bin",
    "/common/jp/bdat_qs0801.bin",
    "/common/jp/bdat_qs0901.bin",
    "/common/jp/bdat_qs1001.bin",
    "/common/jp/bdat_qs1101.bin",
    "/common/jp/bdat_qs1201.bin",
    "/common/jp/bdat_qs1202.bin",
    "/common/jp/bdat_qs1301.bin",
    "/common/jp/bdat_qs1401.bin",
    "/common/jp/bdat_qs1501.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1701.bin",
    "/common/jp/bdat_qs1801.bin",
    "/common/jp/bdat_qs1901.bin",
    "/common/jp/bdat_qs2001.bin",
    "/common/jp/bdat_qs2101.bin",
    "/common/jp/bdat_qs2201.bin",
    "/common/jp/bdat_qs2301.bin",
    "/common/jp/bdat_qs2401.bin",
    0,
    0,
};

char* sQstLogBdatColumnNames[] = {
    "MNU_qt0000",
    "MNU_qt0101",
    "MNU_qt0201",
    "MNU_qt0301",
    "MNU_qt0401",
    "MNU_qt0402",
    "MNU_qt0501",
    "MNU_qt0601",
    "MNU_qt0701",
    "MNU_qt0801",
    "MNU_qt0901",
    "MNU_qt1001",
    "MNU_qt1101",
    "MNU_qt1201",
    "MNU_qt1202",
    "MNU_qt1301",
    "MNU_qt1401",
    "MNU_qt1501",
    "MNU_qt1601",
    "MNU_qt1601",
    "MNU_qt1701",
    "MNU_qt1801",
    "MNU_qt1901",
    "MNU_qt2001",
    "MNU_qt2101",
    "MNU_qt2201",
    "MNU_qt2301",
    "MNU_qt2401",
};

#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"


int CQstLogInfo::QstLogInfo_GetLoadedMark() { return mLoadedFlag; }

int CQstLogInfo::QstLogInfo_GetReadyMark() { return mReadyFlag; }

// Start the quest-log state machine: set mState=1, clear mReadyFlag,
// run the state step and play sound 0x6d. Guarded by the state.
void CQstLogInfo::Start() {
    if (mState == 0) {
        mState = 1;
        mReadyFlag = 0;
        SwapAnimEnablePair();
        playUISound(0x6d);
    }
}

// Continue the quest-log machine when idle-at-step-3: set mState=4,
// clear mReadyFlag, step and play sound 6.
void CQstLogInfo::Resume() {
    if (mState == 3) {
        mState = 4;
        mReadyFlag = 0;
        SwapAnimEnableDual();
        playUISound(6);
    }
}

void CQstLogInfo::QstLogInfo_SetQuestIdSlot(u16 val) { mQuestIdSlot = val; }

// Destructor: destroys the embedded scratch region, then frees the object
// when the deleting-dtor flag is set (standard MWCC pattern).
CQstLogInfo::~CQstLogInfo() {}

// Constructor: IWorkEvent base, the mMemRegion member ctor, then the
// zero/default field init.
CQstLogInfo::CQstLogInfo() : mMemRegion() {
    mFileHandle = nullptr;
    mCommonArcHandle = nullptr;
    mArcResAcc = 0;
    mLayout = nullptr;
    mInAnimTransform = nullptr;
    mInfoInAnimTransform = nullptr;
    mTagProcessor = 0;
    mLayoutActive = 0;
    mState = 0;
    mLoadedFlag = 0;
    mReadyFlag = 1;
    mQuestIdSlot = 0;
    mBdatTable = 0;
}

// us-8022b5a8 - CQstLogInfo::AdvanceState1To2
// If the mInAnimTransform animation finishes, transition to state 2.
void CQstLogInfo::AdvanceState1To2() {
    f32 frame = 1.0f;
    nw4r::lyt::AnimTransform* anim = mInAnimTransform;
    if (advanceAnimTransform(anim, frame) != 0) {
        mState = 2;
        SwapAnimEnableDual();
    }
}

// us-8022b5f4 - CQstLogInfo::AdvanceState2To3
// If the mInfoInAnimTransform animation finishes, transition to state 3 and set mReadyFlag.
void CQstLogInfo::AdvanceState2To3() {
    f32 frame = 1.0f;
    nw4r::lyt::AnimTransform* anim = mInfoInAnimTransform;
    if (advanceAnimTransform(anim, frame) != 0) {
        mState = 3;
        mReadyFlag = 1;
    }
}

// us-8022b640 - CQstLogInfo::RewindState4To5
// If the mInfoInAnimTransform animation is done (via AnimRewindFrame), transition to state 5.
void CQstLogInfo::RewindState4To5() {
    if (AnimRewindFrame(mInfoInAnimTransform, 1.0f) != 0) {
        mState = 5;
        SwapAnimEnablePair();
    }
}

// us-8022b68c - CQstLogInfo::RewindState5To0
// If the mInAnimTransform animation is done (via AnimRewindFrame), reset to state 0.
void CQstLogInfo::RewindState5To0() {
    if (AnimRewindFrame(mInAnimTransform, 1.0f) != 0) {
        mState = 0;
        mReadyFlag = 1;
    }
}

// us-8022b2f8 - CQstLogInfo::LoadArcHandle
// Load the quest-log arc into a mem2 file handle, then clear the loaded flag.
void CQstLogInfo::LoadArcHandle() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/QstLogInfo.arc", this, 0, 0);
    mLoadedFlag = 0;
}

// Same SetAnimationEnable shape as CQstLogList::QstLogList_ShowOpenAnim (FULL_MATCH).
void CQstLogInfo::SwapAnimEnablePair() {
    mLayout->SetAnimationEnable(mInfoInAnimTransform, false);
    mLayout->SetAnimationEnable(mInAnimTransform, true);
}

void CQstLogInfo::SwapAnimEnableDual() {
    mLayout->SetAnimationEnable(mInAnimTransform, false);
    mLayout->SetAnimationEnable(mInfoInAnimTransform, true);
}

// State machine driver: while the quest-log info is active, dispatch on the
// current state (1/2/4/5) to the per-state animation handlers, then advance
// the layout animation by one frame.
void CQstLogInfo::StepStateMachine() {
    if (mLayoutActive == 0) return;
    switch (mState) {
    case 1: AdvanceState1To2(); break;
    case 2: AdvanceState2To3(); break;
    case 4: RewindState4To5(); break;
    case 5: RewindState5To0(); break;
    }
    mLayout->Animate(0);
}

// Quest-log teardown: release the bdat handle, close the two arc handles,
// delete the layout + tag processor, release the resource accessor and tear
// down the scratch region.
void CQstLogInfo::TeardownLayout() {
    CBdat::getEntry(2);
    closeFileHandle(&mFileHandle);
    closeFileHandle(&mCommonArcHandle);
    mLayoutActive = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (mTagProcessor != 0) {
        delete (CTagProcessor*)mTagProcessor;
        mTagProcessor = 0;
    }
    releaseArcResourceAccessor((nw4r::lyt::ArcResourceAccessor*)mArcResAcc);
    mMemRegion.deleteRegion();
}

// Loads the quest-category arc: maps mQuestIdSlot through the quest-name table
// (sQstLogTplNames) and reads the common archive file into mCommonArcHandle,
// clearing the loaded flag mLoadedFlag.
void CQstLogInfo::LoadCommonArchive() {
    mCommonArcHandle = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap_GetField44(),
        sQstLogTplNames[SearchThresholdIdx(mQuestIdSlot)], // name-guess: .data[0x78] of 30 quest TPL names ("t05.tpl", "mf00_reg20_cat06.tpl", …)
        this, 0, 0);
    mLoadedFlag = 0;
}

// Full quest-log refresh: reset the log to the current quest id, then run the
// name / description / pane-color / icon chain of sub-updates.
void CQstLogInfo::RefreshQuestDisplay() {
    ClearAllLogPanes();
    u8 v = (u8)CtrlRemote_TouchBitByArg(mQuestIdSlot + 0x220);
    u32 idx = SearchThresholdIdx(mQuestIdSlot);
    UpdateNameIconPane((const char*)gQuestBdatTables[idx], mQuestIdSlot, v);
    UpdateClearReasonPane((const char*)gQuestBdatTables[idx], mQuestIdSlot);
    UpdateExpRewardPane((const char*)mBdatTable, mQuestIdSlot);
    UpdateBandObjectives((const char*)gQuestBdatTables[idx], mQuestIdSlot, v);
    UpdateTypeObjectives((const char*)gQuestBdatTables[idx], mQuestIdSlot, v);
}

// Name-pane + icon update for one quest entry: BDAT text lookup into the
// layout, root-pane icon lookup, then a 'timg' texture resource select by the
// quest-category column, applied to the icon pane.
void CQstLogInfo::UpdateNameIconPane(const char* table, u32 key, u8 v) {
    char* str = BdatGetPtrDirect(table, "title", key);
    LayoutSetTextBoxFmtValue(mLayout, "txt_tit", str, 0);
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "pic_icon_tit", true);
    u8 kind = BdatGetU8Direct((const void*)table, "qst_genre", key);
    TPLPalette* res = 0;
    switch (kind) {
    case 0:
        res = (TPLPalette*)((nw4r::lyt::ArcResourceAccessor*)mArcResAcc)
                  ->GetResource(0x74696D67, "mf00_reg00_qt01.tpl", 0);
        break;
    case 1:
        res = (TPLPalette*)((nw4r::lyt::ArcResourceAccessor*)mArcResAcc)
                  ->GetResource(0x74696D67, "mf00_reg00_qt02.tpl", 0);
        break;
    case 3:
        res = (TPLPalette*)((nw4r::lyt::ArcResourceAccessor*)mArcResAcc)
                  ->GetResource(0x74696D67, "mf00_reg00_qt03.tpl", 0);
        break;
    }
    if (res != 0) {
        PaneSetTexPalette(pane, res);
        setPaneVisible(pane, 1);
    }
}

// Sets the quest-log "txt_clear" pane from the BDAT table `table`: looks up
// the "purpose" column of row `key` (0x78), pushes it through the UTF-8
// conversion (GetBdatNameByNumId) into the pane, then picks the follow-up text
// ("cleared"/"uncleared"/level-up variants) by quest state and category and
// updates the "txt_clear_reason" pane at 0xab.
void CQstLogInfo::UpdateClearReasonPane(const char* table, u32 key) {
    u16 v = BdatGetU16Direct(table, "npc_id", key);
    const char* numName = GetBdatNameByNumId(BdatGetPtrDirect(
        (const char*)::cf::CfBdat::spFldNpcListFileData, "name", v));
    LayoutSetTextBoxFmtValue(mLayout, "txt_man", numName, 0);
    int flag = 0;
    if (v >= 0x36C && v <= 0x36E || v == 0x38C || v == 0x391 || v == 0x393) {
        flag = 1;
    }
    char* str;
    if (flag != 0) {
        str = BdatTouchStringCell("MNU_quest", "name", 0x35);
    } else {
        if (BdatGetU8Direct((const void*)table, "qst_genre", key) != 1) {
            u16 v2 = BdatGetU16Direct((const char*)::cf::CfBdat::spFldNpcListFileData,
                                   "rlt_lnd", v);
            str = BdatTouchStringCell("landmarklist", "name", v2);
        } else {
            str = BdatTouchStringCell("MNU_quest", "name", 0x35);
        }
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_map", str, 0);
}

// Sets the quest-log "txt_exp" pane from the BDAT table `table`: looks up
// the "purpose" column of row `key` and writes the result into the layout
// (mTagProcessor selects the pane color/state).
void CQstLogInfo::UpdateExpRewardPane(const char* table, u32 key) {
    char* str = BdatGetPtrDirect(table, "purpose", key);
    LayoutSetTextBoxFmtValue(mLayout, "txt_exp", str, mTagProcessor);
}

// Quest-log objective/sub-objective update. For each of the four level bands
// (0x6f / 0x79 / 0x83 / 0xfc) it formats a pane name from the band-specific
// format, looks the row up in the BDAT quest table, and binds the found text
// into the layout; the odd/even variant of each format picks the column. The
// kind != 1 path repeats the fixed rows (loop over i) and binds them by name.
void CQstLogInfo::UpdateBandObjectives(const char* table, u32 key, u8 v) {
    char bufE8[0x20];
    char bufC8[0x20];
    char bufA8[0x20];
    char buf88[0x20];
    char buf68[0x20];
    char buf48[0x20];
    char buf28[0x20];
    char buf8[0x20];
    if (BdatGetU8Direct((const void*)table, "order_succ_A", key) == 1) {
        char* s = BdatGetPtrDirect((const void*)mBdatTable,
                                "info_prog", key);
        LayoutSetTextBoxFmtValue(mLayout, "txt_subtit01", s,
                      mTagProcessor);
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          "txt_subtit01", true), 1);
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          "pic_chbx01", true), 1);
        if (v > 1) {
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                              "pic_ch01", true), 1);
        }
        u32 idx = 1;
        if (v >= 0x6F) {
            u32 odd = ((s32)v >= 0xFC ? v - 1 : v) & 1;
            if (odd) {
                sprintf(bufE8, "type_succ_A2");
            } else {
                sprintf(bufE8, "type_succ_B2");
            }
            u32 val = BdatGetU16Direct(table, bufE8, key);
            if ((u16)val != 0) {
                if (odd) {
                    sprintf(bufE8, "info_succ_A1");
                } else {
                    sprintf(bufE8, "info_succ_B1");
                }
                char* s2 = BdatGetPtrDirect((const void*)mBdatTable,
                                         bufE8, key);
                sprintf(bufE8, "txt_subtit%02d", 2);
                LayoutSetTextBoxFmtValue(mLayout, bufE8, s2, mTagProcessor);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  bufE8, true), 1);
                sprintf(bufE8, "pic_chbx%02d", 2);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  bufE8, true), 1);
                if (v >= 0x79) {
                    sprintf(bufE8, "pic_ch%02d", 2);
                    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                      bufE8, true), 1);
                }
                idx = 2;
            }
        }
        if (v >= 0x79) {
            u32 odd = ((s32)v >= 0xFC ? v - 1 : v) & 1;
            if (odd) {
                sprintf(bufC8, "type_succ_A3");
            } else {
                sprintf(bufC8, "type_succ_B3");
            }
            u32 val = BdatGetU16Direct(table, bufC8, key);
            if ((u16)val != 0) {
                if (odd) {
                    sprintf(bufC8, "info_succ_A2");
                } else {
                    sprintf(bufC8, "info_succ_B2");
                }
                char* s2 = BdatGetPtrDirect((const void*)mBdatTable,
                                         bufC8, key);
                sprintf(bufC8, "txt_subtit%02d", idx + 1);
                LayoutSetTextBoxFmtValue(mLayout, bufC8, s2, mTagProcessor);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  bufC8, true), 1);
                sprintf(bufC8, "pic_chbx%02d", idx + 1);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  bufC8, true), 1);
                if (v >= 0x83) {
                    sprintf(bufC8, "pic_ch%02d", idx + 1);
                    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                      bufC8, true), 1);
                }
                idx++;
            }
        }
        if (v >= 0x83) {
            u32 odd = ((s32)v >= 0xFC ? v - 1 : v) & 1;
            if (odd) {
                sprintf(bufA8, "type_succ_A4");
            } else {
                sprintf(bufA8, "type_succ_B4");
            }
            u32 val = BdatGetU16Direct(table, bufA8, key);
            if ((u16)val != 0) {
                if (odd) {
                    sprintf(bufA8, "info_succ_A3");
                } else {
                    sprintf(bufA8, "info_succ_B3");
                }
                char* s2 = BdatGetPtrDirect((const void*)mBdatTable,
                                         bufA8, key);
                sprintf(bufA8, "txt_subtit%02d", idx + 1);
                LayoutSetTextBoxFmtValue(mLayout, bufA8, s2, mTagProcessor);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  bufA8, true), 1);
                sprintf(bufA8, "pic_chbx%02d", idx + 1);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  bufA8, true), 1);
                if (v >= 0xFC) {
                    sprintf(bufA8, "pic_ch%02d", idx + 1);
                    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                      bufA8, true), 1);
                }
                idx++;
            }
        }
        if (v >= 0xFC) {
            if (BdatGetU8Direct((const void*)table, "no_report", key) == 0) {
                char* s2 = BdatGetPtrDirect((const void*)mBdatTable,
                                         "info_report", key);
                sprintf(buf88, "txt_subtit%02d", idx + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf88, s2, mTagProcessor);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  buf88, true), 1);
                sprintf(buf88, "pic_chbx%02d", idx + 1);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  buf88, true), 1);
                if (v >= 0xFE) {
                    sprintf(buf88, "pic_ch%02d", idx + 1);
                    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                      buf88, true), 1);
                }
                idx++;
            }
        }
        if (v >= 0xFE) {
            char* s2 = (v & 1) != 0
                ? BdatGetPtrDirect((const void*)mBdatTable,
                                "info_end_B", key)
                : BdatGetPtrDirect((const void*)mBdatTable,
                                "info_end_A", key);
            sprintf(buf68, "txt_subtit%02d", idx + 1);
            LayoutSetTextBoxFmtValue(mLayout, buf68, s2, mTagProcessor);
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                              buf68, true), 1);
        }
    } else {
        char* s = BdatGetPtrDirect((const void*)mBdatTable,
                                "info_prog", key);
        LayoutSetTextBoxFmtValue(mLayout, "txt_subtit01", s,
                      mTagProcessor);
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          "txt_subtit01", true), 1);
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          "pic_chbx01", true), 1);
        u32 odd = ((s32)v >= 0xFC ? v - 1 : v) & 1;
        CFlagBuffer* queryBuf = UIWin_BuildFlagBuf(key);
        u32 notOdd = !odd;
        if (UIWin_QueryItemAvail((CItemQuery*)queryBuf, notOdd, 0) != 0) {
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                              "pic_ch01", true), 1);
        }
        u32 idx = 1;
        for (u8 i = 0; i < 3; i++) {
            if (odd) {
                sprintf(buf48, "type_succ_A%d", i + 2);
            } else {
                sprintf(buf48, "type_succ_B%d", i + 2);
            }
            u32 val = BdatGetU16Direct(table, buf48, key);
            if ((u16)val != 0) {
                if (odd) {
                    sprintf(buf48, "info_succ_A%d", i + 1);
                } else {
                    sprintf(buf48, "info_succ_B%d", i + 1);
                }
                char* s2 = BdatGetPtrDirect((const void*)mBdatTable,
                                         buf48, key);
                sprintf(buf48, "txt_subtit%02d", idx + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf48, s2, mTagProcessor);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  buf48, true), 1);
                sprintf(buf48, "pic_chbx%02d", idx + 1);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  buf48, true), 1);
                if (i == 3) {
                    if (v >= 0xFC) {
                        sprintf(buf48, "pic_ch%02d", idx + 1);
                        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                          buf48, true), 1);
                        idx++;
                    }
                } else {
                    if (UIWin_QueryItemAvail((CItemQuery*)queryBuf, notOdd, i + 1) != 0) {
                        sprintf(buf48, "pic_ch%02d", idx + 1);
                        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                          buf48, true), 1);
                    }
                    idx++;
                }
            }
        }
        if (v >= 0xFC) {
            if (BdatGetU8Direct((const void*)table, "no_report", key) == 0) {
                char* s2 = BdatGetPtrDirect((const void*)mBdatTable,
                                         "info_report", key);
                sprintf(buf28, "txt_subtit%02d", idx + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf28, s2, mTagProcessor);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  buf28, true), 1);
                sprintf(buf28, "pic_chbx%02d", idx + 1);
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                  buf28, true), 1);
                if (v >= 0xFE) {
                    sprintf(buf28, "pic_ch%02d", idx + 1);
                    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                                      buf28, true), 1);
                }
                idx++;
            }
        }
        if (v >= 0xFE) {
            char* s2 = (v & 1) != 0
                ? BdatGetPtrDirect((const void*)mBdatTable,
                                "info_end_B", key)
                : BdatGetPtrDirect((const void*)mBdatTable,
                                "info_end_A", key);
            sprintf(buf8, "txt_subtit%02d", idx + 1);
            LayoutSetTextBoxFmtValue(mLayout, buf8, s2, mTagProcessor);
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                              buf8, true), 1);
        }
    }
}

// Quest-log objective/sub-objective update with per-band pane binding (see
// CQstLogInfo::UpdateBandObjectives for the v >= 0xFE band). The two loops are identical except
// for their pane-name formats and buffers; the switch maps the BDAT quest
// type (v1) to the table that supplies the objective text.
void CQstLogInfo::UpdateTypeObjectives(const char* table, u32 key, u8 v) {
    char buf8[0x20];
    char buf28[0x20];
    char buf48[0x20];
    char buf68[0x20];
    char* str = 0;
    if (v >= 0xFE) {
        u8 kind = BdatGetU8Direct((const void*)table, "reward_mes", key);
        if (kind == 1) {
            LayoutSetTextBoxFmtValue(mLayout, "txt_item01",
                          BdatTouchStringCell("MNU_quest",
                                        "name", 0x33), 0);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp01", 0);
            return;
        }
        u16 a = BdatGetU16Direct(table, "reward_exp", key);
        u16 b = BdatGetU16Direct(table, "reward_money", key);
        setLayoutTextBoxNumber(mLayout, "txt_gold00", b * 10);
        setLayoutTextBoxNumber(mLayout, "txt_exp01", a * 10);
        u32 odd = v & 1;
        for (u8 i = 0; i < 3; i++) {
            if (odd) {
                sprintf(buf48, "reward_B%d", i + 1);
            } else {
                sprintf(buf48, "reward_A%d", i + 1);
            }
            u32 val = BdatGetU16Direct(table, buf48, key);
            if ((u16)val != 0) {
                u16 v1 = BdatGetItemType((u16)val);
                u16 v2 = BdatGetItemId((u16)val);
                switch ((u16)v1) {
                case 2:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmWpnListFileData,
                                        "name", (u16)v2);
                    break;
                case 3:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spBtlSkillListFileData,
                                        "name", (u16)v2);
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmEquipListFileData,
                                        "name", (u16)v2);
                    break;
                case 9:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmCrystalListFileData,
                                        "name", (u16)v2);
                    break;
                case 10:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmCollectListFileData,
                                        "name", (u16)v2);
                    break;
                case 11:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmMaterialListFileData,
                                        "name", (u16)v2);
                    break;
                case 12:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmValuableListFileData,
                                        "name", (u16)v2);
                    break;
                case 13:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmArtsListFileData,
                                        "name", (u16)v2);
                    break;
                default:
                    break;
                }
                sprintf(buf48, "txt_item%02d", i + 1);
                if ((u16)v1 == 3) {
                    u8 x = BdatGetU8Direct((const void*)::cf::CfBdat::spItmItemListFileData,
                                         "rankType", (u16)val);
                    const char* itemTable = "MNU_item";
                    sprintf(buf68, "%s%s", str,
                            BdatTouchStringCell(itemTable,
                                          "name",
                                          0x1e - (x - 1)));
                } else {
                    sprintf(buf68, "%s", str);
                }
                LayoutSetTextBoxText(mLayout, buf48, buf68, 0);
            } else if (i == 0) {
                str = BdatTouchStringCell("MNU_quest",
                                    "name", 0x33);
                LayoutSetTextBoxFmtValue(mLayout, "txt_item01", str, 0);
            }
        }
    } else {
        u8 kind = BdatGetU8Direct((const void*)table, "reward_mes", key);
        if (kind == 3) {
            LayoutSetTextBoxFmtValue(mLayout, "txt_item01",
                          BdatTouchStringCell("MNU_quest",
                                        "name", 0x32), 0);
            u16 a = BdatGetU16Direct(table, "reward_exp", key);
            u16 b = BdatGetU16Direct(table, "reward_money", key);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", b * 10);
            setLayoutTextBoxNumber(mLayout, "txt_exp01", a * 10);
            return;
        }
        if (kind == 1) {
            LayoutSetTextBoxFmtValue(mLayout, "txt_item01",
                          BdatTouchStringCell("MNU_quest",
                                        "name", 0x33), 0);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp01", 0);
            return;
        }
        u16 a = BdatGetU16Direct(table, "reward_exp", key);
        u16 b = BdatGetU16Direct(table, "reward_money", key);
        setLayoutTextBoxNumber(mLayout, "txt_gold00", b * 10);
        setLayoutTextBoxNumber(mLayout, "txt_exp01", a * 10);
        u32 odd = v & 1;
        for (u8 i = 0; i < 3; i++) {
            if (v == 1) {
                sprintf(buf8, "reward_A%d", i + 1);
            } else if (v >= 0xFC) {
                if (odd) {
                    sprintf(buf8, "reward_B%d", i + 1);
                } else {
                    sprintf(buf8, "reward_A%d", i + 1);
                }
            } else {
                if (odd) {
                    sprintf(buf8, "reward_A%d", i + 1);
                } else {
                    sprintf(buf8, "reward_B%d", i + 1);
                }
            }
            u32 val = BdatGetU16Direct(table, buf8, key);
            if ((u16)val != 0) {
                u16 v1 = BdatGetItemType((u16)val);
                u16 v2 = BdatGetItemId((u16)val);
                switch ((u16)v1) {
                case 2:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmWpnListFileData,
                                        "name", (u16)v2);
                    break;
                case 3:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spBtlSkillListFileData,
                                        "name", (u16)v2);
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmEquipListFileData,
                                        "name", (u16)v2);
                    break;
                case 9:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmCrystalListFileData,
                                        "name", (u16)v2);
                    break;
                case 10:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmCollectListFileData,
                                        "name", (u16)v2);
                    break;
                case 11:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmMaterialListFileData,
                                        "name", (u16)v2);
                    break;
                case 12:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmValuableListFileData,
                                        "name", (u16)v2);
                    break;
                case 13:
                    str = BdatGetPtrDirect((const void*)::cf::CfBdat::spItmArtsListFileData,
                                        "name", (u16)v2);
                    break;
                default:
                    break;
                }
                sprintf(buf8, "txt_item%02d", i + 1);
                if ((u16)v1 == 3) {
                    u8 x = BdatGetU8Direct((const void*)::cf::CfBdat::spItmItemListFileData,
                                         "rankType", (u16)val);
                    const char* itemTable = "MNU_item";
                    sprintf(buf28, "%s%s", str,
                            BdatTouchStringCell(itemTable,
                                          "name",
                                          0x1e - (x - 1)));
                } else {
                    sprintf(buf28, "%s", str);
                }
                LayoutSetTextBoxText(mLayout, buf8, buf28, 0);
            } else if (i == 0) {
                str = BdatTouchStringCell("MNU_quest",
                                    "name", 0x33);
                LayoutSetTextBoxFmtValue(mLayout, "txt_item01", str, 0);
            }
        }
    }
}

// Quest-log reset: clears every quest-name / objective / status pane back to
// the empty string (pool+0x2a2) and resets the state panes' visibility.
void CQstLogInfo::ClearAllLogPanes() {
    LayoutSetTextBoxFmtValue(mLayout, "txt_tit", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_man", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_map", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_exp", "", 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_icon_tit", true), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit01", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit02", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit03", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit04", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit05", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit06", "", 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_chbx01", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_chbx02", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_chbx03", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_chbx04", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_chbx05", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_chbx06", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_ch01", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_ch02", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_ch03", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_ch04", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_ch05", true), 0);
    setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                      "pic_ch06", true), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item01", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item02", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item03", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold00", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_exp01", "", 0);
}

// File-load completion callback for the two quest-log arc handles. The
// quest-log arc (mFileHandle) builds the layout; the common archive
// (mCommonArcHandle) primes the quest-category BDAT table (mBdatTable) and refreshes
// the whole log display.
bool CQstLogInfo::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x10000,
                                "CQstLogInfo", 0);
        Class_8045F858 guard(&mMemRegion);
        u8* fileData = (u8*)mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = (u32)new (CLibLayout::getAllocHandle()) CTagProcessor();
        mArcResAcc = (u32)CLibLayout::createArcResourceAccessor();
        ((nw4r::lyt::ArcResourceAccessor*)mArcResAcc)->Attach(
            fileData, "arc");
        buildLayout(&mLayout, (nw4r::lyt::ArcResourceAccessor*)mArcResAcc,
                      "mf30_qst_dtl.brlyt");
        bindLayoutAnimTransform(mLayout, &mInAnimTransform,
                      (nw4r::lyt::ArcResourceAccessor*)mArcResAcc,
                      "mf30_qst_dtl_in.brlan");
        bindLayoutAnimTransform(mLayout, &mInfoInAnimTransform,
                      (nw4r::lyt::ArcResourceAccessor*)mArcResAcc,
                      "mf30_qst_dtl_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
            ((IDeviceFontInfo*)CDeviceFont::getFontInfo(1, mLayout))->getFont());

        char* questName = (char*)CUICfManager_getPackedFont9C();
        if (questName != 0) {
            setLayoutTextBoxFont(mLayout, "txt_gold00", (u32)questName);
            setLayoutTextBoxFont(mLayout, "txt_gold01", (u32)questName);
            setLayoutTextBoxFont(mLayout, "txt_exp01", (u32)questName);
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_gold01",
                      BdatTouchStringCell("MNU_item",
                                    "name", 3), 0);
        this->SwapAnimEnablePair();
        mLayout->Animate(0);
        char buf[0x18];
        for (u8 i = 1; i <= 6; i++) {
            sprintf(buf, "txt_subtit%02d", i);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
                buf, true);
            static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(
                (nw4r::ut::WideTagProcessor*)mTagProcessor);
        }
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
            "txt_exp", true);
        static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(
            (nw4r::ut::WideTagProcessor*)mTagProcessor);
        mLoadedFlag = 1;
        mLayoutActive = 1;
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return 1;
    } else if (mCommonArcHandle == event->mFileHandle) {
        CBdat::setBdatEntry(2, mCommonArcHandle->getData());
        Bdat_GetTable_AA34();
        mBdatTable = (u32)getFP(sQstLogBdatColumnNames[SearchThresholdIdx(mQuestIdSlot)]); // name-guess: .data[0x70] of BDAT column strings ("d%s", "eva_rate", "pc_arts", …)
        this->RefreshQuestDisplay();
        mLoadedFlag = 1;
        mCommonArcHandle = 0;
        return 1;
    }
    return 0;
}

// retail: if (mLayoutActive) tail drawLayout(mLayout, drawInfo passthrough, 0, 1)
void CQstLogInfo::DrawLayoutTail(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLayoutActive == 0) return;
    drawLayout(mLayout, drawInfo, 0, 1);
}
