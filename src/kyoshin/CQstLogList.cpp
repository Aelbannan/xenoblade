// The quest log's list window, with the quest table it shows (QstData).

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CQstLogList.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device.hpp"
#include "monolib/util/MemManager.hpp"

#include <stdio.h>
#include "kyoshin/CUICfManager.hpp"

// Rows of the sort menu.
CQstLogListEntry sQuestLogEntries[0x20];
u32 sSortEntryCount;
s32 sQuestCount;
u32 sSelectedQuestId;
u32 sSelectedQuestMap;
u32 sSelectedQuestState;

QstData::QstData() {
    mCount = 0;
    mFilterCount = 0;
    mSortKind = 0xff;
    mSortFilter = 0xff;
}

QstData::~QstData() {}

// Lists the quests of all maps. Those with the state NONE or CLOSED and those of QUEST_GENRE_HIDDEN are left out.
void QstData::Refresh() {
    mCount = 0;
    for (u16 mapId = 1; mapId < 0x1B; mapId++) {
        u16 id = getFirstQuestId(mapId);
        if (id == 0) continue;
        u16 end = getFirstQuestId((u16)(mapId + 1));
        for (; id < end; id++) {
            u8 questState = getGameFlag(id + FLAG_QUEST);
            if (questState == QUEST_STATE_NONE || questState == QUEST_STATE_CLOSED) continue;
            u32 kind;
            switch (questState) {
            case QUEST_STATE_ACCEPTED:
                kind = SORT_NEW;
                break;
            case QUEST_STATE_FINISHED_A:
            case QUEST_STATE_FINISHED_B:
                kind = SORT_FINISHED;
                break;
            default:
                kind = SORT_RUNNING;
                break;
            }
            u8 genre = BdatGetU8Direct(gQuestBdatTables[getQuestMapId(id)], "qst_genre", id);
            if (genre == QUEST_GENRE_HIDDEN) continue;
            u32 isRed = genre == QUEST_GENRE_STORY;
            if (kind == SORT_FINISHED) isRed = 0;
            u8 mapOrder = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "index", mapId);
            mList[mCount++] = QstInfo(id, kind, mapId, questState, isRed, genre, mapOrder);
        }
    }
}

void QstData::Sort(u32 kind, u32 filter) {
    // Nothing to do when the order stays the same.
    if (kind == SORT_MAP) {
        if (mSortFilter == filter) return;
        mSortKind = kind;
        mSortFilter = filter;
    } else {
        if (mSortKind == kind) return;
        mSortKind = kind;
        mSortFilter = 0;
    }
    mFilterCount = -1;   // all of them, unless they are counted below

    // The ids in their order.
    for (u16 i = 0; i < mCount - 1; i++) {
        bool sorted = true;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            QstInfo* info = &mList[j];
            QstInfo* next = &mList[j + 1];
            if (info->mId > next->mId) {
                const QstInfo saved(*info);
                *info = QstInfo(*next);
                *next = QstInfo(saved);
                sorted = false;
            }
        }
        if (sorted) break;
    }

    // The maps in their order.
    for (u16 i = 0; i < mCount - 1; i++) {
        bool sorted = true;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            QstInfo* info = &mList[j];
            QstInfo* next = &mList[j + 1];
            if (info->mMapOrder > next->mMapOrder) {
                const QstInfo saved(*info);
                *info = QstInfo(*next);
                *next = QstInfo(saved);
                sorted = false;
            }
        }
        if (sorted) break;
    }

    // The red ones first.
    for (u16 i = 0; i < mCount - 1; i++) {
        bool sorted = true;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            QstInfo* info = &mList[j];
            QstInfo* next = &mList[j + 1];
            if (info->mIsRed < next->mIsRed) {
                const QstInfo saved(*info);
                *info = QstInfo(*next);
                *next = QstInfo(saved);
                sorted = false;
            }
        }
        if (sorted) break;
    }

    // Quests that match come first; then they are counted.
    if (kind != SORT_ALL) {
        for (u16 i = 0; i < mCount - 1; i++) {
            bool sorted = true;
            for (u16 j = 0; j < mCount - 1 - i; j++) {
                QstInfo* info = &mList[j];
                QstInfo* next = &mList[j + 1];
                u32 matches, nextMatches;
                if (kind == SORT_MAP) {
                    matches = filter == info->mMapId;
                    nextMatches = filter == next->mMapId;
                } else {
                    matches = kind == info->mKind;
                    nextMatches = kind == next->mKind;
                }
                if (matches < nextMatches) {
                    const QstInfo saved(*info);
                    *info = QstInfo(*next);
                    *next = QstInfo(saved);
                    sorted = false;
                }
            }
            if (sorted) break;
        }

        mFilterCount = 0;
        for (u16 k = 0; k < mCount; k++) {
            const QstInfo* info = &mList[k];
            u32 fits;
            if (kind == SORT_MAP) {
                fits = filter == info->mMapId;
            } else {
                fits = kind == info->mKind;
            }
            if (fits == 0) break;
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
      mCur18(nullptr), mScrollBar(0), mLoaded(false), mState(QST_LOG_STATE_CLOSED), mReady(false),
      mIdle(true), mSortMenuOpen(false), mSortCursor(0), mSortTop(0),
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

void CQstLogList::Load() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/QstLogList.arc",
                                        this, 0, 0);
    mScrollBar.loadLayoutArc();
    mSortMenu.Init();
    mReady = false;
}

void CQstLogList::Update() {
    if (mLoaded) {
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
    if (mLoaded) {
        drawLayout(mpLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        mSortMenu.Draw(drawInfo);
        mCur18.DrawLayout(drawInfo);
    }
}

void CQstLogList::Teardown() {
    closeFileHandle(&mArcFile);
    mLoaded = false;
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

bool CQstLogList::IsReady() {
    if (!mScrollBar.isReady()) {
        return false;
    }
    if (mSortMenu.IsReady()) {
        return mReady;
    }
    return false;
}

bool CQstLogList::IsIdle() { return mIdle; }

bool CQstLogList::IsSortMenuOpen() { return mSortMenuOpen; }

void CQstLogList::Open() {
    if (mState == QST_LOG_STATE_CLOSED) {
        mState = QST_LOG_STATE_IN;
        mIdle = false;
        EnableInAnim();
        MoveCursor();
        nw4r::math::VEC3 pos(214.0f, 118.0f, 0.0f);
        mScrollBar.setRootPaneTranslate(&pos);
        mScrollBar.UpdateThumb(10, (u16)sQuestCount);
        mScrollBar.PlaceThumb(mTopRow);
        mScrollBar.requestScrollIn();
    }
}

void CQstLogList::Close(int hasSound) {
    if (mState == QST_LOG_STATE_OPEN) {
        mState = QST_LOG_STATE_INFO_OUT;
        mIdle = false;
        EnableInfoAnim();
        mCur18.SetVisible(0);
        mScrollBar.requestScrollOut();
        if (hasSound != 0) {
            playUISound(6);
        }
    }
}

void CQstLogList::ScrollUp() {
    if (mSortMenuOpen) {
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
                    u8 lastRow = sQuestCount - 1;
                    mCursorRow = lastRow;
                    mTopRow = 0;
                    if ((s8)lastRow < 0) {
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
    if (mSortMenuOpen) {
        mSortMenu.CursorDown();
        MoveCursor();
    } else {
        if (sQuestCount >= 10) {
            mCursorRow++;
            if (mCursorRow >= 10) {
                s16 nextTop = mTopRow + 1;
                mCursorRow = 9;
                mTopRow = nextTop;
                if (nextTop > sQuestCount - 10) {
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
    if (mSortMenuOpen) {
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
    if (mSortMenuOpen) {
        mSortMenu.PageDown();
        MoveCursor();
    } else {
        if (sQuestCount >= 10) {
            mTopRow += 10;
            if (mTopRow > sQuestCount - 10) {
                u8 row = mTopRow - (sQuestCount - 10);
                mCursorRow = row;
                mTopRow = sQuestCount - 10;
                if ((s8)row >= 10) {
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
void CQstLogList::ToggleSortMenu() {
    if (!mSortMenu.IsIdle()) {
        return;
    }
    if (mSortMenuOpen) {
        mCur18.SetVisible(1);
        mSortMenu.Close();
        mSortMenuOpen = false;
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
        mSortMenuOpen = true;
        MoveCursor();
        playUISound(2);
    }
}

// Closes the sort menu.
void CQstLogList::CloseSortMenu(int isSilent) {
    if (mSortMenu.IsIdle()) {
        mCur18.SetVisible(1);
        mSortMenu.Close();
        mSortMenuOpen = false;
        RefreshHeader();
        MoveCursor();
        if (isSilent == 0) {
            playUISound(6);
        }
    }
}

// Takes the row of the sort menu, or, in the list, the quest.
void CQstLogList::Confirm() {
    if (mSortMenuOpen) {
        if (!mSortMenu.IsIdle()) {
            return;
        }
        mSortCursor = mSortMenu.GetCursor();
        mSortTop = mSortMenu.GetTop();
        mCursorRow = 0;
        mTopRow = 0;
        CloseSortMenu(1);
        RefreshRows();
    } else {
        if (sQuestCount > 0) {
            mIdle = false;
        }
    }
    playUISound(3);
}

u32 CQstLogList::GetSelectedQuestId() { return sSelectedQuestId & 0xFFFF; }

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
        mIdle = true;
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
        mIdle = true;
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
    u32 index = (u16)mTopRow;
    for (; (u16)index < total; i++, index++) {
        if (i >= 10) break;
        QstInfo* info = mQstData.GetInfo(index);
        questId = info->mId;
        u32 mapId = getQuestMapId(questId);
        u8 questState = getGameFlag(questId + FLAG_QUEST);
        DrawRow(gQuestBdatTables[mapId], questId,
                      (u8)(i + 1), questState, info->mIsRed, info->mGenre);
        if (i == mCursorRow) {
            sSelectedQuestId = questId;
            sSelectedQuestMap = mapId;
            sSelectedQuestState = questState;
        }
    }
    sQuestCount = total;
    if (mScrollBar.isReady()) {
        mScrollBar.UpdateThumb(10, (u16)sQuestCount);
    }
}

// Fills one row: title, map, the icon of the quest state (new or finished) and that of the genre.
void CQstLogList::DrawRow(BdatHeader* table, int questId, int index,
                          int questState, u8 isRed, u8 genre) {
    const char* title = BdatGetStrDirect(table, "title", questId);
    char buf[0x20];
    sprintf(buf, "txt_tit%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, title, nullptr);
    PaneSetVtxColorByName(mpLayout, buf,
                  isRed != 0 ? 0xC81E1EFFu : sQuestLogPaneColor);

    // The map of the landmark of the person who gives the quest.
    u16 npcId = BdatGetU16Direct(table, "npc_id", questId);
    u16 landmark = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "rlt_lnd", npcId);
    u8 mapId = BdatGetU8ByTableKey("landmarklist", "mapID", landmark);
    const char* mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", mapId);
    sprintf(buf, "txt_map%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, mapName, nullptr);
    PaneSetVtxColorByName(mpLayout, buf,
                  isRed != 0 ? 0xC81E1EFFu : sQuestLogPaneColor);

    sprintf(buf, "pic_icon%02d", index);
    nw4r::lyt::Pane* statePane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    TPLPalette* stateTex = nullptr;
    switch (questState) {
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
        PaneSetTexPalette(statePane, stateTex);
        statePane->SetVisible(true);
    }

    sprintf(buf, "pic_icon%02d_00", index);
    nw4r::lyt::Pane* genrePane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    TPLPalette* genreTex = nullptr;
    switch (genre) {
    case QUEST_GENRE_NORMAL:
        genreTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt01.tpl", nullptr));
        break;
    case QUEST_GENRE_STORY:
        genreTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt02.tpl", nullptr));
        break;
    case 3:
        genreTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt03.tpl", nullptr));
        break;
    default:
        break;
    }
    if (genreTex != nullptr) {
        PaneSetTexPalette(genrePane, genreTex);
        genrePane->SetVisible(true);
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
    if (mSortMenuOpen) {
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
    if (!mSortMenu.IsReady()) {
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
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, QstData::SORT_ALL, BdatGetStrByTableKey("MNU_quest", "name", 0x44));
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, QstData::SORT_NEW, BdatGetStrByTableKey("MNU_quest", "name", 0x45));
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, QstData::SORT_RUNNING, BdatGetStrByTableKey("MNU_quest", "name", 0x46));
        sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(-1, QstData::SORT_FINISHED, BdatGetStrByTableKey("MNU_quest", "name", 0x47));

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
            sQuestLogEntries[sSortEntryCount++] = CQstLogListEntry(mapId, QstData::SORT_MAP, BdatGetStrDirect(mapTable, "name", mapId));
        }

        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", BdatGetStrByTableKey("MNU_quest", "name", 2), nullptr);
        RefreshHeader();

        // Icon of the sort button for the controller in use.
        const char* column = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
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

        mReady = true;
        mLoaded = true;
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
