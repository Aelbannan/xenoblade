// The quest log's list window, with the quest table it shows (QstData).

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQstLogList.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device.hpp"
#include "monolib/util/MemManager.hpp"

#include <stdio.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager.hpp"

// Rows of the sort menu.
CQstLogListEntry sQuestLogEntries[0x20];
u32 sSortEntryCount;
s32 sQuestCount;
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

// Lists the quests of all maps. Those with the state NONE or CLOSED and those of genre 2 are left out.
void QstData::Refresh() {
    mCount = 0;
    for (u16 cat = 1; cat < 0x1B; cat++) {
        u16 id = getFirstQuestId(cat);
        if (id == 0) continue;
        u16 end = getFirstQuestId((u16)(cat + 1));
        for (; id < end; id++) {
            u8 flag = getGameFlag(id + FLAG_QUEST);
            if (flag == QUEST_STATE_NONE || flag == QUEST_STATE_CLOSED) continue;
            u32 kind;
            switch (flag) {
            case QUEST_STATE_ACCEPTED:
                kind = 1;
                break;
            case QUEST_STATE_FINISHED_A:
            case QUEST_STATE_FINISHED_B:
                kind = 3;
                break;
            default:
                kind = 2;
                break;
            }
            u8 state = BdatGetU8Direct(gQuestBdatTables[getQuestMapId(id)], "qst_genre", id);
            if (state == 2) continue;
            u32 show = state == 1;
            if (kind == 3) show = 0;
            u8 order = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "index", cat);
            mList[mCount++] = QstInfo(id, kind, cat, flag, show, state, order);
        }
    }
}

void QstData::Sort(u32 kind, u32 filter) {
    // Nothing to do when the order stays the same.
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
                const QstInfo saved(*pa);
                *pa = QstInfo(*pb);
                *pb = QstInfo(saved);
                changed = false;
            }
        }
        if (changed) break;
    }

    // The maps in their order.
    for (u16 i = 0; i < mCount - 1; i++) {
        bool changed = true;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            QstInfo* pa = &mList[j];
            QstInfo* pb = &mList[j + 1];
            if (pa->mOrder > pb->mOrder) {
                const QstInfo saved(*pa);
                *pa = QstInfo(*pb);
                *pb = QstInfo(saved);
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
                const QstInfo saved(*pa);
                *pa = QstInfo(*pb);
                *pb = QstInfo(saved);
                changed = false;
            }
        }
        if (changed) break;
    }

    // Quests that match come first; then they are counted.
    if (kind != 0) {
        for (u16 i = 0; i < mCount - 1; i++) {
            bool changed = true;
            for (u16 j = 0; j < mCount - 1 - i; j++) {
                QstInfo* pa = &mList[j];
                QstInfo* pb = &mList[j + 1];
                u32 matches, nextMatches;
                if (kind == 4) {
                    matches = filter == pa->mCategory;
                    nextMatches = filter == pb->mCategory;
                } else {
                    matches = kind == pa->mKind;
                    nextMatches = kind == pb->mKind;
                }
                if (matches < nextMatches) {
                    const QstInfo saved(*pa);
                    *pa = QstInfo(*pb);
                    *pb = QstInfo(saved);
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
    if (idx >= 0x400) return nullptr;
    return &mList[idx];
}

// Returns the index of the entry with the given quest id, or 0.
u16 QstData::FindIndex(u16 id) {
    for (u16 i = 0; i < mCount; i++) {
        if (mList[i].mId == id) return i;
    }
    return 0;
}

// Colour of an ordinary row, read from the layout. name-guess
u32 sQuestLogPaneColor = 0xFFFFFFFF;

CQstLogListEntry::CQstLogListEntry(s8 filter, u8 sortKind, const char* text) {
    mFilter = filter;
    mSortKind = sortKind;
    sprintf(mText, "%s", text);
}

CQstLogList::CQstLogList(u16 questId)
    : mArcFile(nullptr), mArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mCur18(nullptr), mScrollBar(0), mLoaded(0), mState(QST_LOG_STATE_CLOSED), mReady(0),
      mIdle(1), mSortMenuOpen(0), mSortCursor(0), mSortTop(0),
      mCursorRow(0), mTopRow(0), mQuestId(questId) {
    for (u32 i = 0; i < 0x20; i++) {
        sQuestLogEntries[(u8)i] = CQstLogListEntry();
    }
    sSortEntryCount = 0;

    mScrollBar = CScrollBar(1);
    mSortMenu = CSortMenu();
    mQstData = QstData();
}

CQstLogList::~CQstLogList() {}

void CQstLogList::LoadArc() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/QstLogList.arc",
                                        this, 0, 0);
    mScrollBar.loadLayoutArc();
    mSortMenu.Init();
    mReady = 0;
}

void CQstLogList::FrameUpdate() {
    if (mLoaded != 0) {
        switch (mState) {
        case QST_LOG_STATE_IN:
            StepIn();
            break;
        case QST_LOG_STATE_INFO_IN:
            StepInfoIn();
            break;
        case QST_LOG_STATE_INFO_OUT:
            StepInfoOut();
            break;
        case QST_LOG_STATE_OUT:
            StepOut();
            break;
        }
        mpLayout->Animate(0);
        mCur18.Update();
        mScrollBar.UpdateDispatch();
        mSortMenu.Move();
    }
}

void CQstLogList::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded != 0) {
        drawLayout(mpLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        mSortMenu.Draw(drawInfo);
        mCur18.DrawLayout(drawInfo);
    }
}

void CQstLogList::Teardown() {
    closeFileHandle(&mArcFile);
    mLoaded = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mCur18.cleanup();
    mScrollBar.Teardown();
    mSortMenu.Term();
    mMemRegion.deleteRegion();
}

int CQstLogList::IsReady() {
    if (mScrollBar.isVisible() == 0) {
        return 0;
    }
    if (mSortMenu.IsReady() != 0) {
        return mReady;
    }
    return 0;
}

int CQstLogList::IsIdle() { return mIdle; }

int CQstLogList::IsSortMenuOpen() { return mSortMenuOpen; }

void CQstLogList::BeginOpen() {
    if (mState == QST_LOG_STATE_CLOSED) {
        mState = QST_LOG_STATE_IN;
        mIdle = 0;
        EnableInAnim();
        MoveCursor();
        nw4r::math::VEC3 pos(214.0f, 118.0f, 0.0f);
        mScrollBar.InitRootPane(&pos);
        mScrollBar.UpdateThumb(10, (u16)sQuestCount);
        mScrollBar.PlaceThumb(mTopRow);
        mScrollBar.requestScrollIn();
    }
}

void CQstLogList::BeginClose(int flag) {
    if (mState == QST_LOG_STATE_OPEN) {
        mState = QST_LOG_STATE_INFO_OUT;
        mIdle = 0;
        EnableInfoAnim();
        mCur18.SetVisible(0);
        mScrollBar.requestScrollOut();
        if (flag != 0) {
            playUISound(6);
        }
    }
}

void CQstLogList::ScrollUp() {
    if (mSortMenuOpen != 0) {
        mSortMenu.CursorUp();
        MoveCursor();
    } else {
        mCursorRow--;
        if (mCursorRow < 0) {
            mCursorRow = 0;
            mTopRow -= 1;
            if (mTopRow < 0) {
                if (sQuestCount >= 10) {
                    mCursorRow = 9;
                    mTopRow = sQuestCount - 10;
                } else {
                    u8 g = sQuestCount - 1;
                    mCursorRow = g;
                    mTopRow = 0;
                    if ((s8)g < 0) {
                        mCursorRow = 0;
                    }
                }
            }
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

void CQstLogList::ScrollDown() {
    if (mSortMenuOpen != 0) {
        mSortMenu.CursorDown();
        MoveCursor();
    } else {
        if (sQuestCount >= 10) {
            mCursorRow++;
            if (mCursorRow >= 10) {
                s16 e = mTopRow + 1;
                mCursorRow = 9;
                mTopRow = e;
                if (e > sQuestCount - 10) {
                    mCursorRow = 0;
                    mTopRow = 0;
                }
            }
        } else {
            mCursorRow++;
            if (mCursorRow >= sQuestCount) {
                mCursorRow = 0;
                mTopRow = 0;
            }
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

void CQstLogList::PageUp() {
    if (mSortMenuOpen != 0) {
        mSortMenu.PageUp();
        MoveCursor();
    } else {
        if (sQuestCount >= 10) {
            mTopRow -= 10;
            if (mTopRow < 0) {
                mCursorRow = mTopRow + 9;
                mTopRow = 0;
                if (mCursorRow < 0) {
                    mCursorRow = 0;
                }
            }
        } else {
            mCursorRow = 0;
            mTopRow = 0;
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

void CQstLogList::PageDown() {
    if (mSortMenuOpen != 0) {
        mSortMenu.PageDown();
        MoveCursor();
    } else {
        if (sQuestCount >= 10) {
            mTopRow += 10;
            if (mTopRow > sQuestCount - 10) {
                u8 b = mTopRow - (sQuestCount - 10);
                mCursorRow = b;
                mTopRow = sQuestCount - 10;
                if ((s8)b >= 10) {
                    mCursorRow = 9;
                }
            }
        } else {
            mCursorRow = sQuestCount - 1;
            mTopRow = 0;
            if (mCursorRow < 0) {
                mCursorRow = 0;
            }
        }
        RefreshRows();
        MoveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

// Opens the sort menu, or closes it without a choice.
void CQstLogList::ToggleSort() {
    if (mSortMenu.IsIdle() == 0) {
        return;
    }
    if (mSortMenuOpen != 0) {
        mCur18.SetVisible(1);
        mSortMenu.Close();
        mSortMenuOpen = 0;
        RefreshHeader();
        MoveCursor();
        playUISound(6);
    } else {
        nw4r::lyt::Pane* root = mpLayout->GetRootPane();
        nw4r::math::VEC3 pos = ScalePaneWorldPos(root->FindPaneByName("nul_sort", true),
                      root->FindPaneByName("nul_proportion", true), root);
        mSortMenu.SetPos(&pos);
        FillSortMenu();
        mCur18.SetVisible(1);
        mSortMenu.Open();
        mSortMenuOpen = 1;
        MoveCursor();
        playUISound(2);
    }
}

// Closes the sort menu.
void CQstLogList::ConfirmSort(int flag) {
    if (mSortMenu.IsIdle() != 0) {
        mCur18.SetVisible(1);
        mSortMenu.Close();
        mSortMenuOpen = 0;
        RefreshHeader();
        MoveCursor();
        if (flag == 0) {
            playUISound(6);
        }
    }
}

// Takes the row of the sort menu, or, in the list, the quest.
void CQstLogList::ApplySortSelection() {
    if (mSortMenuOpen != 0) {
        if (mSortMenu.IsIdle() == 0) {
            return;
        }
        mSortCursor = mSortMenu.GetCursor();
        mSortTop = mSortMenu.GetTop();
        mCursorRow = 0;
        mTopRow = 0;
        ConfirmSort(1);
        RefreshRows();
    } else {
        if (sQuestCount > 0) {
            mIdle = 0;
        }
    }
    playUISound(3);
}

u32 CQstLogList::GetSelectedQuestLo() { return sSelectedQuestId & 0xFFFF; }

void CQstLogList::StepIn() {
    f32 frame = 1.0f;
    if (advanceAnimTransform(mAnimIn, frame) != 0) {
        mState = QST_LOG_STATE_INFO_IN;
        EnableInfoAnim();
    }
}

void CQstLogList::StepInfoIn() {
    f32 frame = 1.0f;
    if (advanceAnimTransform(mAnimInfoIn, frame) != 0) {
        mState = QST_LOG_STATE_OPEN;
        mCur18.SetVisible(1);
        MoveCursor();
        mIdle = 1;
    }
}

void CQstLogList::StepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = QST_LOG_STATE_OUT;
        EnableInAnim();
    }
}

void CQstLogList::StepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = QST_LOG_STATE_CLOSED;
        mIdle = 1;
    }
}

void CQstLogList::EnableInAnim() {
    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, true);
}

void CQstLogList::EnableInfoAnim() {
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimInfoIn, true);
}

// Sorts the quests and shows the ten rows from the first visible one.
void CQstLogList::RefreshRows() {
    u32 questId;
    int row = mSortCursor + mSortTop;
    int filter = sQuestLogEntries[row].mFilter;
    u8 sortKind = sQuestLogEntries[row].mSortKind;
    ClearRows();
    sQuestCount = 0;
    mQstData.Sort(sortKind, (u8)filter);

    int i = 0;
    u16 total = mQstData.GetCount();
    u32 cur = (u16)mTopRow;
    for (; (u16)cur < total; i++, cur++) {
        if (i >= 10) break;
        QstInfo* entry = mQstData.GetInfo(cur);
        questId = entry->mId;
        u32 idx = getQuestMapId(questId);
        u8 res = getGameFlag(questId + FLAG_QUEST);
        DrawRow(gQuestBdatTables[idx], questId,
                      (u8)(i + 1), res, entry->mShow, entry->mState);
        if (i == mCursorRow) {
            sSelectedQuestId = questId;
            sSelectedQuestIndex = idx;
            sSelectedQuestResource = res;
        }
    }
    sQuestCount = total;
    if (mScrollBar.isVisible()) {
        mScrollBar.UpdateThumb(10, (u16)sQuestCount);
    }
}

// Fills one row: title, map, the icon of the quest state (new or finished) and the icon of the
// quest kind. A row to show is red.
void CQstLogList::DrawRow(BdatHeader* name, int questId, int index,
                                                    int flag, u8 show, u8 state) {
    const char* str = BdatGetPtrDirect(name, "title", questId);
    char buf[0x20];
    sprintf(buf, "txt_tit%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, str, nullptr);
    PaneSetVtxColorByName(mpLayout, buf,
                  show != 0 ? 0xC81E1EFFu : sQuestLogPaneColor);

    // The map of the landmark of the person who gives the quest.
    u16 a = BdatGetU16Direct(name, "npc_id", questId);
    u16 b = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "rlt_lnd", a);
    u8 c = BdatGetU8ByTableKey("landmarklist", "mapID", b);
    const char* str2 = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", c);
    sprintf(buf, "txt_map%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, str2, nullptr);
    PaneSetVtxColorByName(mpLayout, buf,
                  show != 0 ? 0xC81E1EFFu : sQuestLogPaneColor);

    sprintf(buf, "pic_icon%02d", index);
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    TPLPalette* stateTex = nullptr;
    switch (flag) {
    case QUEST_STATE_ACCEPTED:
        stateTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_new.tpl", nullptr));
        break;
    case QUEST_STATE_FINISHED_A:
    case QUEST_STATE_FINISHED_B:
        stateTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_cmp.tpl", nullptr));
        break;
    }
    if (stateTex != nullptr) {
        PaneSetTexPalette(pane1, stateTex);
        pane1->SetVisible(true);
    }

    sprintf(buf, "pic_icon%02d_00", index);
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    TPLPalette* typeTex = nullptr;
    switch (state) {
    case 0:
        typeTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt01.tpl", nullptr));
        break;
    case 1:
        typeTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt02.tpl", nullptr));
        break;
    case 3:
        typeTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt03.tpl", nullptr));
        break;
    default:
        break;
    }
    if (typeTex != nullptr) {
        PaneSetTexPalette(pane2, typeTex);
        pane2->SetVisible(true);
    }
}

void CQstLogList::ClearRows() {
    for (u32 i = 1; i <= 10; i++) {
        char buf[0x20];
        sprintf(buf, "txt_tit%02d", (u8)i);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
        sprintf(buf, "txt_map%02d", (u8)i);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
        sprintf(buf, "pic_icon%02d", (u8)i);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            pane->SetVisible(false);
        }
        sprintf(buf, "pic_icon%02d_00", (u8)i);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            pane->SetVisible(false);
        }
    }
}

// Puts the cursor on the row of the sort menu or of the list.
void CQstLogList::MoveCursor() {
    if (mSortMenuOpen != 0) {
        mCur18.setRootPaneTranslate(&mSortMenu.GetCursorPos());
    } else {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d_00", mCursorRow + 1);
        nw4r::lyt::Pane* pane1 =
            mpLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()
                                      ->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, mpLayout->GetRootPane());
        mCur18.setRootPaneTranslate(&pos);
    }
}

void CQstLogList::FillSortMenu() {
    if (mSortMenu.IsReady() == 0) {
        return;
    }
    mSortMenu.Clear();
    for (u8 i = 0; i < (int)sSortEntryCount; i++) {
        mSortMenu.Add(sQuestLogEntries[i].mText);
    }
    mSortMenu.SetSelect(mSortCursor + mSortTop);
}

// Shows the sorting in use.
void CQstLogList::RefreshHeader() {
    LayoutSetTextBoxText(mpLayout, "txt_soat01",
                  sQuestLogEntries[mSortCursor + mSortTop].mText, nullptr);
}

bool CQstLogList::OnFileEvent(CEventFile* event) {
    if (mArcFile == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CQstLogList", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);

        u8* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf30_qst_all.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf30_qst_all_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf30_qst_all_info_in.brlan");
        ApplyFontToTxtPanes(mpLayout->GetRootPane(),
                            CDeviceFont::getFontInfo(1)->getFont());
        EnableInAnim();
        mpLayout->Animate(0);

        mCur18 = CCur18(CUICfManager::getArcResourceAccessor());
        mCur18.initLayout();

        // The fixed sort choices come first, then one per map that has been visited.
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, 0, BdatTouchStringCell("MNU_quest", "name", 0x44));
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, 1, BdatTouchStringCell("MNU_quest", "name", 0x45));
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, 2, BdatTouchStringCell("MNU_quest", "name", 0x46));
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, 3, BdatTouchStringCell("MNU_quest", "name", 0x47));

        BdatHeader* landmarkTable = ::cf::CfBdat::spLandmarkListFileData;
        BdatHeader* mapTable = ::cf::CfBdat::spFldMapListFileData;
        int landmarkCount = CBdat::getMaxRow(landmarkTable);
        u8 count = 0;
        u8 maps[0x40];
        for (u8 mapId = 2; mapId <= 0x1c; mapId++) {
            if (mapId == 6 || mapId == 10 || mapId == 11 || mapId == 14 || mapId == 20 || mapId == 22 || mapId == 25 || mapId == 26 || mapId == 28) {
                continue;
            }
            for (int j = 1; j <= landmarkCount; j++) {
                u8 id = BdatGetU8Direct(landmarkTable, "mapID", j);
                if (id == mapId) {
                    u8 category = BdatGetU8Direct(landmarkTable, "category", j);
                    if (category == 0 && getGameFlag(j + FLAG_LANDMARK) != 0) {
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
            sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(mapId, 4, BdatGetPtrDirect(mapTable, "name", mapId));
        }

        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", BdatTouchStringCell("MNU_quest", "name", 2), nullptr);
        RefreshHeader();

        // Icon of the sort button for the controller in use.
        const char* column = cf::CfGameManager::isClassicController(-1) != 0 ? "fileID_2" : "fileID_1";
        char* texName = MakeTplNameSysFile(BdatGetU16ByTableKey("MNU_kyeassign", column, 0x61));
        TPLPalette* tpl = static_cast<TPLPalette*>(
            CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
        if (tpl != nullptr) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", tpl);
            u16 width = tpl->descriptorArray->textureHeader->width;
            u16 height = tpl->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_soatbtn", true);
            if (pane != nullptr) {
                pane->SetSize(nw4r::lyt::Size(width, height));
            }
        }

        sQuestLogPaneColor = mpLayout->GetRootPane()->FindPaneByName("txt_tit01", true)->GetVtxColor(0);

        mQstData.Refresh();
        RefreshRows();

        // Put the selection on the quest the menu was opened for.
        u16 index = mQstData.FindIndex(mQuestId);
        if (index < 10) {
            mCursorRow = index;
            mTopRow = 0;
        } else {
            mCursorRow = 9;
            mTopRow = index - 9;
        }
        RefreshRows();

        mReady = 1;
        mLoaded = 1;
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
