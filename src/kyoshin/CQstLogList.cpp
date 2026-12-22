// The quest log's list window, with the quest table it shows (QstData).

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
extern "C" {
    void func_80138078(int);
}
#include "kyoshin/CQstLogList.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device.hpp"
#include "monolib/util/MemManager.hpp"

#include <stdio.h>
#include "kyoshin/code_80135FDC_State.hpp"

// Rows of the sort menu, and the row count.
CQstLogListEntry sQuestLogEntries[0x20];
u32 sQuestEntryCount;
s32 sQuestListScrollBase;
u32 sSelectedQuestId;
u32 sSelectedQuestIndex;
u32 sSelectedQuestResource;

QstData::QstData() {
    mCount = 0;
    mFilterCount = 0;
    mSortKind = 0xff;
    mSortFilter = 0xff;
}

QstData::~QstData() {}

// Rebuild the 0x400-entry quest-info table from the game's quest catalog.
// Categories 1..0x1A (ranges from GetU16PairEntry) each contribute their quests;
// entries whose kind is 0 / 0xC8 are skipped.
void QstData::Refresh() {
    mCount = 0;
    for (u16 cat = 1; cat < 0x1B; cat++) {
        u16 id = GetU16PairEntry(cat);
        if (id == 0) continue;
        u16 end = GetU16PairEntry((u16)(cat + 1));
        for (; id < end; id++) {
            u8 flag = CtrlRemote_TouchBitByArg(id + 0x220);
            if (flag == 0 || flag == 0xC8) continue;
            u32 kind;
            switch (flag) {
            case 1:
                kind = 1;
                break;
            case 0xFE:
            case 0xFF:
                kind = 3;
                break;
            default:
                kind = 2;
                break;
            }
            u8 state = BdatGetU8Direct(gQuestBdatTables[SearchThresholdIdx(id)], "qst_genre", id);
            if (state == 2) continue;
            u32 show = state == 1;
            if (kind == 3) show = 0;
            u8 order = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "index", cat);
            mList[mCount++] = QstInfo(id, kind, cat, flag, show, state, order);
        }
    }
}

void QstData::Sort(u32 kind, u32 filter) {
    // Select/re-select the sort column. kind==4 uses the quest-level filter
    // (mSortFilter); otherwise kind is the column (mSortKind). If the selection
    // didn't change, there is nothing to re-sort.
    if (kind == 4) {
        if (mSortFilter == filter) return;
        mSortKind = kind;
        mSortFilter = filter;
    } else {
        if (mSortKind == kind) return;
        mSortKind = kind;
        mSortFilter = 0;
    }
    mFilterCount = -1;   // "unsorted" marker until the count is recomputed

    // Pass 1: bubble sort quest entries by quest id ascending.
    for (u16 i = 0; i < mCount - 1; i++) {
        bool changed = true;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            QstInfo* pa = &mList[j];
            QstInfo* pb = &mList[j + 1];
            if (pa->mId > pb->mId) {
                const QstInfo tmp(*pa);
                *pa = QstInfo(*pb);
                *pb = QstInfo(tmp);
                changed = false;
            }
        }
        if (changed) break;
    }

    // Pass 2: bubble sort by category order ascending.
    for (u16 i = 0; i < mCount - 1; i++) {
        bool changed = true;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            QstInfo* pa = &mList[j];
            QstInfo* pb = &mList[j + 1];
            if (pa->mOrder > pb->mOrder) {
                const QstInfo tmp(*pa);
                *pa = QstInfo(*pb);
                *pb = QstInfo(tmp);
                changed = false;
            }
        }
        if (changed) break;
    }

    // Pass 3: bubble sort by show flag descending.
    for (u16 i = 0; i < mCount - 1; i++) {
        bool changed = true;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            QstInfo* pa = &mList[j];
            QstInfo* pb = &mList[j + 1];
            if (pa->mShow < pb->mShow) {
                const QstInfo tmp(*pa);
                *pa = QstInfo(*pb);
                *pb = QstInfo(tmp);
                changed = false;
            }
        }
        if (changed) break;
    }

    // When a column filter is active, bubble the matching entries to the front
    // (sort by match flag ascending, so matches land first), then count them.
    if (kind != 0) {
        for (u16 i = 0; i < mCount - 1; i++) {
            bool changed = true;
            for (u16 j = 0; j < mCount - 1 - i; j++) {
                QstInfo* pa = &mList[j];
                QstInfo* pb = &mList[j + 1];
                u32 m1, m2;
                if (kind == 4) {
                    m1 = filter == pa->mCategory;
                    m2 = filter == pb->mCategory;
                } else {
                    m1 = kind == pa->mKind;
                    m2 = kind == pb->mKind;
                }
                if (m1 < m2) {
                    const QstInfo tmp(*pa);
                    *pa = QstInfo(*pb);
                    *pb = QstInfo(tmp);
                    changed = false;
                }
            }
            if (changed) break;
        }

        mFilterCount = 0;
        for (u16 k = 0; k < mCount; k++) {
            const QstInfo* p = &mList[k];
            u32 m;
            if (kind == 4) {
                m = filter == p->mCategory;
            } else {
                m = kind == p->mKind;
            }
            if (m == 0) break;
            mFilterCount++;
        }
    }
}

u16 QstData::GetCount() {
    return mFilterCount >= 0 ? mFilterCount : mCount;
}

QstInfo* QstData::GetInfo(u16 idx) {
    if (idx >= 0x400) return 0;
    return &mList[idx];
}

// Returns the index of the entry with the given quest id, or 0.
u16 QstData::FindIndex(u16 id) {
    for (u16 i = 0; i < mCount; i++) {
        if (mList[i].mId == id) return i;
    }
    return 0;
}


// name-guess: quest-pane vertex colour cached by this TU from the layout.
u32 sQuestLogPaneColor = 0xFFFFFFFF;

CQstLogListEntry::CQstLogListEntry(s8 filter, u8 sortKind, const char* text) {
    mFilter = filter;
    mSortKind = sortKind;
    sprintf(mText, "%s", text);
}

// Quest-log list constructor. Members come up in declaration order (the
// CSortMenu/QstData wrappers run the retail ctor calls); the three re-init
// blocks are assignments from temporaries, like the menu Init functions.
CQstLogList::CQstLogList(u16 arg2)
    : mFileHandle(0), mArcResAcc(0), mpLayout(0), mpAnim0(0), mpAnim1(0),
      mCur18(0), mScrollBar(0), field_0x170(0), field_0x174(0), field_0x178(0),
      mSortEnabled(1), mSortDescending(0), field_0x17B(0), field_0x17C(0),
      field_0x17D(0), field_0x17E(0), field_0x180(arg2) {
    for (u32 i = 0; i < 0x20; i++) {
        sQuestLogEntries[(u8)i] = CQstLogListEntry();
    }
    sQuestEntryCount = 0;

    // CScrollBar's implicit operator= is emitted out of line (weak
    // __as__10CScrollBarFRC10CScrollBar) because the class is polymorphic.
    mScrollBar = CScrollBar(1);
    mSortMenu = CSortMenu();
    mQstData = QstData();
}

CQstLogList::~CQstLogList() {}

// Loads the quest-log arc file into the mem2 handle,
// then primes the scroll bar and sort menu layouts.
void CQstLogList::LoadArc() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/QstLogList.arc",
                                        this, 0, 0);
    mScrollBar.loadLayoutArc();
    mSortMenu.Init();
    field_0x178 = 0;
}

// Per-frame update while the quest-log list is loaded: run the active open/
// close animation step, then advance layout, cursor, scroll bar and sort menu.
void CQstLogList::FrameUpdate() {
    if (field_0x170 != 0) {
        switch (field_0x174) {
        case 1:
            StepOpenAnim();
            break;
        case 2:
            StepSortAnim();
            break;
        case 4:
            RewindSortAnim();
            break;
        case 5:
            RewindOpenAnim();
            break;
        }
        mpLayout->Animate(0);
        mCur18.Update();
        mScrollBar.UpdateDispatch();
        mSortMenu.Move();
    }
}

// Draws the layout plus the scroll bar, sort menu and cursor when the
// quest-log layout is loaded (field_0x170).
void CQstLogList::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (field_0x170 != 0) {
        drawLayout(mpLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        mSortMenu.Draw(drawInfo);
        mCur18.DrawLayout(drawInfo);
    }
}

// Unload the quest-log screen: close the arc file handle, delete the layout,
// release the resource accessor and tear down cursor/scroll bar/sort menu.
void CQstLogList::Teardown() {
    closeFileHandle(&mFileHandle);
    field_0x170 = 0;
    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mCur18.cleanup();
    mScrollBar.Teardown();
    mSortMenu.Term();
    mMemRegion.deleteRegion();
}

// Returns the quest-list's own "layout loaded" byte only when the scroll bar
// AND the sort menu are both visible (mirrors CSortMenu::IsReady's
// scrollbar-gate pattern).
int CQstLogList::ScrollFlag() {
    if (mScrollBar.isVisible() == 0) {
        return 0;
    }
    if (mSortMenu.IsReady() != 0) {
        return field_0x178;
    }
    return 0;
}

int CQstLogList::IsSortEnabled() { return mSortEnabled; }

int CQstLogList::IsSortDescending() { return mSortDescending; }

// Sort-menu open-in animation start (one-shot on mode 0): switch animations,
// prime the scroll bar geometry and request scroll-in.
void CQstLogList::BeginSortOpen() {
    if (field_0x174 == 0) {
        field_0x174 = 1;
        mSortEnabled = 0;
        ShowOpenAnim();
        MoveCursor();
        nw4r::math::VEC3 pos(214.0f, 118.0f, 0.0f);
        mScrollBar.InitRootPane(&pos);
        mScrollBar.UpdateThumb(10, (u16)sQuestListScrollBase);
        mScrollBar.PlaceThumb((u16)field_0x17E);
        mScrollBar.requestScrollIn();
    }
}

// Sort-menu exit callback: when the sort menu is closing (mode 3) switch to
// mode 4, disable sorting and request scroll-bar out.
void CQstLogList::EndSortMode(int flag) {
    if (field_0x174 == 3) {
        field_0x174 = 4;
        mSortEnabled = 0;
        ShowSortAnim();
        mCur18.SetVisible(0);
        mScrollBar.requestScrollOut();
        if (flag != 0) {
            playUISound(6);
        }
    }
}

// Quest-log scroll up. With the sort menu open, scroll up through its
// options; otherwise step the row index (field_0x17D) back, wrapping through
// the scroll position (field_0x17E) against the shared boundary.
void CQstLogList::ScrollUp() {
    if (mSortDescending != 0) {
        mSortMenu.CursorUp();
        MoveCursor();
    } else {
        u8 d = field_0x17D - 1;
        field_0x17D = (s8)d;
        if ((s8)d < 0) {
            field_0x17D = 0;
            field_0x17E -= 1;
            if (field_0x17E < 0) {
                if (sQuestListScrollBase >= 10) {
                    field_0x17D = 9;
                    field_0x17E = sQuestListScrollBase - 10;
                } else {
                    u8 g = (u8)(sQuestListScrollBase - 1);
                    field_0x17D = (s8)g;
                    field_0x17E = 0;
                    if ((s8)g < 0) {
                        field_0x17D = 0;
                    }
                }
            }
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb((u16)field_0x17E);
    }
    playUISound(1);
}

// Quest-log scroll down. With the sort menu open, scroll down through its
// options instead; otherwise advance the row index (field_0x17D), wrapping
// through the scroll position (field_0x17E) against the shared boundary
// (sQuestListScrollBase).
void CQstLogList::ScrollDown() {
    if (mSortDescending != 0) {
        mSortMenu.CursorDown();
        MoveCursor();
    } else {
        if (sQuestListScrollBase >= 10) {
            u8 d = field_0x17D + 1;
            field_0x17D = (s8)d;
            if ((s8)d >= 10) {
                s16 e = field_0x17E + 1;
                field_0x17D = 9;
                field_0x17E = e;
                if (e > sQuestListScrollBase - 10) {
                    field_0x17D = 0;
                    field_0x17E = 0;
                }
            }
        } else {
            u8 d = field_0x17D + 1;
            field_0x17D = (s8)d;
            if ((s8)d >= sQuestListScrollBase) {
                field_0x17D = 0;
                field_0x17E = 0;
            }
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb((u16)field_0x17E);
    }
    playUISound(1);
}

// Quest-log page up. With the sort menu open, page up through its options;
// otherwise step the scroll position (field_0x17E) back by a page of 10.
void CQstLogList::PageUp() {
    if (mSortDescending != 0) {
        mSortMenu.PageUp();
        MoveCursor();
    } else {
        if (sQuestListScrollBase >= 10) {
            s16 v = field_0x17E - 10;
            field_0x17E = v;
            if (v < 0) {
                field_0x17D = (s8)(v + 9);
                field_0x17E = 0;
                if (field_0x17D < 0) {
                    field_0x17D = 0;
                }
            }
        } else {
            field_0x17D = 0;
            field_0x17E = 0;
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb((u16)field_0x17E);
    }
    playUISound(1);
}

// Quest-log page down. With the sort menu open, page down through its
// options; otherwise step the scroll position forward by a page of 10.
void CQstLogList::PageDown() {
    if (mSortDescending != 0) {
        mSortMenu.PageDown();
        MoveCursor();
    } else {
        if (sQuestListScrollBase >= 10) {
            s16 v = field_0x17E + 10;
            field_0x17E = v;
            if (v > sQuestListScrollBase - 10) {
                u8 b = (u8)(v - (sQuestListScrollBase - 10));
                field_0x17D = (s8)b;
                field_0x17E = sQuestListScrollBase - 10;
                if ((s8)b >= 10) {
                    field_0x17D = 9;
                }
            }
        } else {
            field_0x17D = (s8)(sQuestListScrollBase - 1);
            field_0x17E = 0;
            if (field_0x17D < 0) {
                field_0x17D = 0;
            }
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb((u16)field_0x17E);
    }
    playUISound(1);
}

// Quest-log sort toggle. With the sort menu active, closing the menu (current
// direction descending) resets the direction and rebuilds; otherwise the
// sort-menu cursor is positioned under the list and the direction is enabled.
void CQstLogList::ToggleSort() {
    if (mSortMenu.IsIdle() == 0) {
        return;
    }
    if (mSortDescending != 0) {
        mCur18.SetVisible(1);
        mSortMenu.Close();
        mSortDescending = 0;
        RefreshHeader();
        MoveCursor();
        playUISound(6);
    } else {
        // Four live values here (self/pool base/root/pane1) drive the
        // retail r28-r31 allocation.
        // Nested-call argument form (right-to-left eval): pane1 is
        // evaluated first and must survive the second FindPaneByName call,
        // reproducing the retail r29/r30/r31 assignment.
        nw4r::lyt::Pane* root = mpLayout->GetRootPane();
        nw4r::math::VEC3 pos = ScalePaneWorldPos(root->FindPaneByName("nul_sort", true),
                      root->FindPaneByName("nul_proportion", true), root);
        mSortMenu.SetPos(&pos);
        FillSortMenu();
        mCur18.SetVisible(1);
        mSortMenu.Open();
        mSortDescending = 1;
        MoveCursor();
        playUISound(2);
    }
}

// Sort-menu confirm/select: rebuilds the quest list (QstLogList_RefreshHeader) and
// re-sorts (QstLogList_MoveCursor) when the sort menu reports an active button.
void CQstLogList::ConfirmSort(int flag) {
    if (mSortMenu.IsIdle() != 0) {
        mCur18.SetVisible(1);
        mSortMenu.Close();
        mSortDescending = 0;
        RefreshHeader();
        MoveCursor();
        if (flag == 0) {
            playUISound(6);
        }
    }
}

// Sort-menu confirm: adopt the selected page/entry indices into the list,
// reset the row cursor and rebuild; otherwise clear sorting once entries exist.
void CQstLogList::ApplySortSelection() {
    if (mSortDescending != 0) {
        if (mSortMenu.IsIdle() == 0) {
            return;
        }
        field_0x17B = mSortMenu.GetCursor();
        field_0x17C = mSortMenu.GetTop();
        field_0x17D = 0;
        field_0x17E = 0;
        ConfirmSort(1);
        RefreshRows();
    } else {
        if (sQuestListScrollBase > 0) {
            mSortEnabled = 0;
        }
    }
    playUISound(3);
}

// retail: lwz r0,sSelectedQuestId@sda21; clrlwi r3,r0,16 = (u16)global
u32 CQstLogList::GetSelectedQuestLo() { return sSelectedQuestId & 0xFFFF; }

void CQstLogList::StepOpenAnim() {
    f32 frame = 1.0f;
    nw4r::lyt::AnimTransform* anim = mpAnim0;
    if (advanceAnimTransform(anim, frame) != 0) {
        field_0x174 = 2;
        ShowSortAnim();
    }
}

void CQstLogList::StepSortAnim() {
    f32 frame = 1.0f;
    nw4r::lyt::AnimTransform* anim = mpAnim1;
    if (advanceAnimTransform(anim, frame) != 0) {
        field_0x174 = 3;
        mCur18.SetVisible(1);
        MoveCursor();
        mSortEnabled = 1;
    }
}

void CQstLogList::RewindSortAnim() {
    if (AnimRewindFrame(mpAnim1, 1.0f) != 0) {
        field_0x174 = 5;
        ShowOpenAnim();
    }
}

void CQstLogList::RewindOpenAnim() {
    if (AnimRewindFrame(mpAnim0, 1.0f) != 0) {
        field_0x174 = 0;
        mSortEnabled = 1;
    }
}

void CQstLogList::ShowOpenAnim() {
    mpLayout->SetAnimationEnable(mpAnim1, false);
    mpLayout->SetAnimationEnable(mpAnim0, true);
}

void CQstLogList::ShowSortAnim() {
    mpLayout->SetAnimationEnable(mpAnim0, false);
    mpLayout->SetAnimationEnable(mpAnim1, true);
}

// Scroll-bar/page refresh helper (retail name unmangled - extern "C" keeps
// the bl relocs from the scroll/page handlers bound to the retail symbol).
void CQstLogList::RefreshRows() {
    u32 questId;
    int row = field_0x17B + field_0x17C;
    int filter = sQuestLogEntries[row].mFilter;
    u8 sortKind = sQuestLogEntries[row].mSortKind;
    ClearRows();
    sQuestListScrollBase = 0;
    mQstData.Sort(sortKind, (u8)filter);

    // Rebuild the visible rows from the quest-info buffer, starting at the
    // current scroll position; stop after ten rows or the list end.
    int i = 0;
    u16 total = mQstData.GetCount();
    u32 cur = (u16)field_0x17E;
    for (; (u16)cur < total; i++, cur++) {
        if (i >= 10) break;
        QstInfo* entry = mQstData.GetInfo((u16)cur);
        questId = entry->mId;
        u32 idx = SearchThresholdIdx(questId);
        u8 res = (u8)CtrlRemote_TouchBitByArg(questId + 0x220);
        DrawRow((const char*)gQuestBdatTables[idx], questId,
                      (u8)(i + 1), res, entry->mShow, entry->mState);
        if (i == field_0x17D) {
            sSelectedQuestId = questId;
            sSelectedQuestIndex = idx;
            sSelectedQuestResource = res;
        }
    }
    sQuestListScrollBase = total;
    if (mScrollBar.isVisible()) {
        mScrollBar.UpdateThumb(10, (u16)sQuestListScrollBase);
    }
}

// One quest-row display update: name pane, detail-pane text chain and the
// icon pane. mode selects the icon resource key (0xFE/0xFF = unused-row
// state, 1 = the active row's texture); a6 picks the color pool; a7 picks
// the icon pane's resource key.
void CQstLogList::DrawRow(const char* name, int questId, int index,
                                                    int mode, u8 a6, u8 a7) {
    char buf[0x20];
    const char* str = BdatGetPtrDirect(name, "title", questId);
    sprintf(buf, "txt_tit%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, (char*)str, 0);
    PaneSetVtxColorByName(mpLayout, buf,
                  a6 != 0 ? 0xC81E1EFFu : sQuestLogPaneColor);

    // Detail text: BDAT lookup chain (name -> column A -> column B -> row
    // string) formatted into the second pane.
    u16 a = BdatGetU16Direct(name, "npc_id", questId);
    u16 b = BdatGetU16Direct((const char*)::cf::CfBdat::spFldNpcListFileData, "rlt_lnd", a);
    u8 c = BdatGetU8ByTableKey("landmarklist", "mapID", b);
    const char* str2 = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", c);
    sprintf(buf, "txt_map%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, (char*)str2, 0);
    PaneSetVtxColorByName(mpLayout, buf,
                  a6 != 0 ? 0xC81E1EFFu : sQuestLogPaneColor);

    sprintf(buf, "pic_icon%02d", index);
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    const char* str3 = 0;
    // Row-state icon: mode 1 = active-row texture, 0xFE/0xFF = unused-row
    // state. Goto-chain keeps the mode==1 body in the fall-through like
    // retail (if-else-if emits bne-skips with the wrong block order).
    if ((u32)(mode - 0xFE) <= 1) goto modeFE;
    if (mode == 1) goto modeOne;
    goto iconDone;
modeOne:
    str3 = (const char*)mArcResAcc->GetResource(
        0x74696D67u, "mf00_reg00_new.tpl", 0);
    goto iconDone;
modeFE:
    str3 = (const char*)mArcResAcc->GetResource(
        0x74696D67u, "mf00_reg00_cmp.tpl", 0);
iconDone:
    if (str3 != 0) {
        PaneSetTexPalette(pane1, (TPLPalette*)str3);
        setPaneVisible(pane1, 1);
    }

    sprintf(buf, "pic_icon%02d_00", index);
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    const char* str4 = 0;
    switch (a7) {
    case 0:
        str4 = (const char*)mArcResAcc->GetResource(
            0x74696D67u, "mf00_reg00_qt01.tpl", 0);
        break;
    case 1:
        str4 = (const char*)mArcResAcc->GetResource(
            0x74696D67u, "mf00_reg00_qt02.tpl", 0);
        break;
    case 3:
        str4 = (const char*)mArcResAcc->GetResource(
            0x74696D67u, "mf00_reg00_qt03.tpl", 0);
        break;
    default:
        break;
    }
    if (str4 != 0) {
        PaneSetTexPalette(pane2, (TPLPalette*)str4);
        setPaneVisible(pane2, 1);
    }
}

// Resets the ten quest-row panes: formats each pane name, clears its text
// and hides empty panes.
void CQstLogList::ClearRows() {
    char buf[0x20];
    u32 i = 1;
    do {
        sprintf(buf, "txt_tit%02d", (u8)i);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
        sprintf(buf, "txt_map%02d", (u8)i);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
        sprintf(buf, "pic_icon%02d", (u8)i);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            setPaneVisible(pane, 0);
        }
        sprintf(buf, "pic_icon%02d_00", (u8)i);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            setPaneVisible(pane, 0);
        }
    } while (++i <= 10);
}

// Rebuild the quest list display: with the sort menu open, copy its selection
// state into the cursor; otherwise format the quest icon pane name, position
// the icon against the proportion pane and move the cursor to it.
// Locals are declared buf/pos/tmp so the stack slots land at the retail
// offsets (buf 0x20, pos 0x14, tmp 0x08) keeping r29/r30/r31 live (stmw).
void CQstLogList::MoveCursor() {
    char buf[0x20];
    if (mSortDescending != 0) {
        mCur18.setRootPaneTranslate(&mSortMenu.GetCursorPos());
    } else {
        sprintf(buf, "pic_icon%02d_00", field_0x17D + 1);
        nw4r::lyt::Pane* pane1 =
            mpLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()
                                      ->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, mpLayout->GetRootPane());
        mCur18.setRootPaneTranslate(&pos);
    }
}

// Re-populate the embedded sort menu's array from the shared quest text table
// (one entry per logged quest) and select the current page.
void CQstLogList::FillSortMenu() {
    if (mSortMenu.IsReady() == 0) {
        return;
    }
    mSortMenu.Clear();
    for (u8 i = 0; i < (int)sQuestEntryCount; i++) {
        mSortMenu.Add(sQuestLogEntries[i].mText);
    }
    mSortMenu.SetSelect((u8)(field_0x17B + field_0x17C));
}

// Rebuild the quest list display from the sort-menu/quest state: formats the
// quest text pane name and loads the entry text (LayoutSetTextBoxText).
void CQstLogList::RefreshHeader() {
    LayoutSetTextBoxText(mpLayout, "txt_soat01",
                  sQuestLogEntries[field_0x17B + field_0x17C].mText, 0);
}

// File-load completion callback: builds the quest-log layout from the
// freshly-loaded arc, primes the shared quest-text table with the four fixed
// rows plus every quest type present in the BDAT quest table (sorted by its
// sort key), then sizes the quest panes from the 'timg' message resource.
bool CQstLogList::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CQstLogList", 0);
        Class_8045F858 regionGuard(&mMemRegion);

        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf30_qst_all.brlyt");
        bindLayoutAnimTransform(mpLayout, &mpAnim0, mArcResAcc, "mf30_qst_all_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mpAnim1, mArcResAcc, "mf30_qst_all_info_in.brlan");
        ApplyFontToTxtPanes(mpLayout->GetRootPane(),
                            static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1))->getFont());
        ShowOpenAnim();
        mpLayout->Animate(0);

        mCur18 = CCur18(CUICfManager_getArcResourceAccessor());
        mCur18.initLayout();

        // The fixed sort choices come first, then one per map that has been visited.
        sQuestLogEntries[sQuestEntryCount++] = CQstLogListEntry(-1, 0, BdatTouchStringCell("MNU_quest", "name", 0x44));
        sQuestLogEntries[sQuestEntryCount++] = CQstLogListEntry(-1, 1, BdatTouchStringCell("MNU_quest", "name", 0x45));
        sQuestLogEntries[sQuestEntryCount++] = CQstLogListEntry(-1, 2, BdatTouchStringCell("MNU_quest", "name", 0x46));
        sQuestLogEntries[sQuestEntryCount++] = CQstLogListEntry(-1, 3, BdatTouchStringCell("MNU_quest", "name", 0x47));

        BdatHeader* landmarkTable = ::cf::CfBdat::spLandmarkListFileData;
        BdatHeader* mapTable = ::cf::CfBdat::spFldMapListFileData;
        u8 maps[0x40];
        int landmarkCount = Bdat_GetMaxRow_B1EC(landmarkTable);
        u8 count = 0;
        for (u8 mapId = 2; mapId <= 0x1c; mapId++) {
            if (mapId == 6 || mapId == 10 || mapId == 11 || mapId == 14 || mapId == 20 || mapId == 22 || mapId == 25 || mapId == 26 || mapId == 28) {
                continue;
            }
            for (int j = 1; j <= landmarkCount; j++) {
                u8 id = BdatGetU8Direct(landmarkTable, "mapID", j);
                if (id == mapId) {
                    u8 category = BdatGetU8Direct(landmarkTable, "category", j);
                    if (category == 0 && CtrlRemote_TouchBitByArg(j + 0x20c8) != 0) {
                        maps[count++] = mapId;
                        break;
                    }
                }
            }
        }

        // Bubble-sort the maps by the map list's display order.
        for (u8 pass = 0; pass < count; pass++) {
            int swapped = 0;
            for (u8 k = 0; k < count - 1 - pass; k++) {
                u8 keyA = BdatGetU8Direct(mapTable, "index", maps[k]);
                u8 keyB = BdatGetU8Direct(mapTable, "index", maps[k + 1]);
                if (keyA > keyB) {
                    maps[k] ^= maps[k + 1];
                    maps[k + 1] ^= maps[k];
                    maps[k] ^= maps[k + 1];
                    swapped = 1;
                }
            }
            if (!swapped) break;
        }

        for (u8 k = 0; k < count; k++) {
            u8 mapId = maps[k];
            sQuestLogEntries[sQuestEntryCount++] = CQstLogListEntry(mapId, 4, BdatGetPtrDirect(mapTable, "name", mapId));
        }

        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", BdatTouchStringCell("MNU_quest", "name", 2), 0);
        RefreshHeader();

        // Icon of the sort button for the controller in use.
        const char* column = cf::CfGameManager::isClassicController(-1) != 0 ? "fileID_2" : "fileID_1";
        char* texName = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", column, 0x61));
        TPLPalette* tpl = static_cast<TPLPalette*>(
            CUICfManager_getArcResourceAccessor()->GetResource('timg', texName, 0));
        if (tpl != 0) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", tpl);
            u16 width = tpl->descriptorArray->textureHeader->width;
            u16 height = tpl->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_soatbtn", true);
            if (pane != 0) {
                pane->SetSize(nw4r::lyt::Size(width, height));
            }
        }

        sQuestLogPaneColor = mpLayout->GetRootPane()->FindPaneByName("txt_tit01", true)->GetVtxColor(0);

        mQstData.Refresh();
        RefreshRows();

        // Put the selection on the quest the menu was opened for.
        u16 index = mQstData.FindIndex(field_0x180);
        if (index < 10) {
            field_0x17D = index;
            field_0x17E = 0;
        } else {
            field_0x17D = 9;
            field_0x17E = index - 9;
        }
        RefreshRows();

        field_0x178 = 1;
        field_0x170 = 1;
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
