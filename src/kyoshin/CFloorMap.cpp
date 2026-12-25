#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CFloorMap.hpp"
#include <cstdio>

#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CFade.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include <stdlib.h>
#include "kyoshin/CUICfManager.hpp"

u8 sCurrentMapId;
BdatHeader* spFloorDataTable;
CColorS10 sFloorRowColor0(0xFFFFFFFF);
CColorS10 sFloorRowColor1(0xFFFFFFFF);
CColorS10 sFoundRowColor0(0xA08C23FF);
CColorS10 sFoundRowColor1(0xD9C043FF);
// Per-map "markerlistNNNN" BDAT table names, indexed by map id - 1.
const char* markerNameTable[28] = {
    "markerlist0000", "markerlist0101", "markerlist0201", "markerlist0301",
    "markerlist0401", "markerlist0402", "markerlist0501", "markerlist0601",
    "markerlist0701", "markerlist0801", "markerlist0901", "markerlist1001",
    "markerlist1101", "markerlist1201", "markerlist1202", "markerlist1301",
    "markerlist1401", "markerlist1501", "markerlist1601", "markerlist1601",
    "markerlist1701", "markerlist1801", "markerlist1901", "markerlist2001",
    "markerlist2101", "markerlist2201", "markerlist2301", "markerlist2401",
};
const u16 sMapIdToBdatRow[0x1E] = { 0, 0, 1, 23, 46, 72, 83, 104, 126, 155, 0, 177, 188, 215, 227, 232, 251, 277, 294, 309, 0, 337, 0, 363, 386, 410, 425, 0, 431, 0 };

CFloorMapWinLayout::~CFloorMapWinLayout() {}

// The window that explains the ten icons.
void CFloorMapWinLayout::BuildLayoutBaseArc() {
    buildLayout(&mpLayout, mpArcResAcc, "mf03_map01_win01.brlyt");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    const char* text = BdatTouchStringCell("MNU_map", "name", 0xB);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic00", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0xC);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic01", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0xD);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic02", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0xE);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic03", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0xF);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic04", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0x10);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic05", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0x11);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic06", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0x12);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic07", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0x13);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic08", text, 0);
    text = BdatTouchStringCell("MNU_map", "name", 0x14);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic09", text, 0);
}

// name-guess: CFloorCur::initLayout
void CFloorCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs03.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf00_reg00_curs03_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOn, mArcResAcc, "mf00_reg00_curs03_on.brlan");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    mpLayout->GetRootPane()->FindPaneByName("nul_curs01", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_curs02", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_pcpos", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_arw00", 1)->SetVisible(false);

    mpLayout->SetAnimationEnable(mAnimOn, false);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mpLayout->Animate(0);
}
// Shows the floor name on the cursor. Not in the retail image, since every caller has it inline; "txt_flr" stands in the
// string pool right after the strings of CFloorCur::initLayout.
// name-guess: CFloorCur::setFloorName
void CFloorCur::setFloorName(const char* name) {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_flr", name, 0);
}

// name-guess: CFloorMarker::initLayout
void CFloorMarker::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs03.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf00_reg00_curs03_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOn, mArcResAcc, "mf00_reg00_curs03_on.brlan");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    mpLayout->GetRootPane()->FindPaneByName("nul_curs00", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_curs01", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_curs02", 1)->SetVisible(false);

    mpLayout->SetAnimationEnable(mAnimOn, false);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mpLayout->Animate(0);
}

// name-guess: CLandCur::initLayout
void CLandCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs03.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf00_reg00_curs03_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOn, mArcResAcc, "mf00_reg00_curs03_on.brlan");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    mpLayout->GetRootPane()->FindPaneByName("nul_curs00", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_curs02", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_pcpos", 1)->SetVisible(false);

    mpLayout->SetAnimationEnable(mAnimOn, false);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mpLayout->Animate(0);
}

// name-guess: CTargetCur::initLayout
void CTargetCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs03.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf00_reg00_curs03_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOn, mArcResAcc, "mf00_reg00_curs03_on.brlan");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    mpLayout->GetRootPane()->FindPaneByName("nul_curs00", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_curs01", 1)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_pcpos", 1)->SetVisible(false);

    mpLayout->SetAnimationEnable(mAnimOn, false);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mpLayout->Animate(0);
}

// The layouts are loaded by Init.
CFloorMapCursor::CFloorMapCursor(CScrollBar* scrollBar, nw4r::lyt::ArcResourceAccessor* acc, u8 floor)
    : mpLayout(NULL), mArcResAcc(acc), mPlayerFloorId(floor), mFloorIndex(0), mCursorRow(-1), mTopRow(0),
      mListVisible(true), mFloorCount(0), mpScrollBar(scrollBar) {}

CFloorMapCursor::~CFloorMapCursor() {}

// name-guess: CFloorMapCursor::Init. Loads the layouts of the list and its four cursors.
void CFloorMapCursor::Init() {
    buildLayout(&mpLayout, mArcResAcc, "mf03_map01_win.brlyt");

    // Font bind onto the loaded layout's root pane.
    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    // Read the floor-row pane's two material colours; the found-floor colours
    // take their alpha from them.
    sFloorRowColor0 = PaneMatGetS16QuadByName(mpLayout, "pic_flr01", 0);
    sFloorRowColor1 = PaneMatGetS16QuadByName(mpLayout, "pic_flr01", 1);
    sFoundRowColor0.a = sFloorRowColor0.a;
    sFoundRowColor1.a = sFloorRowColor1.a;

    // Re-seat each row cursor on the shared accessor and load its layout.
    mFloorCur = CFloorCur(mArcResAcc);
    mFloorCur.initLayout();
    mFloorMarker = CFloorMarker(mArcResAcc);
    mFloorMarker.initLayout();
    mLandCur = CLandCur(mArcResAcc);
    mLandCur.initLayout();
    mTargetCur = CTargetCur(mArcResAcc);
    mTargetCur.initLayout();

    // Rebuild the derived views.
    RefreshFloorRows();
    RebuildMarkers();
}

// name-guess: CFloorMapCursor::UpdateFloorCur. Puts the floor cursor on the current floor and shows the floor name and
// the map title. Not in the retail image, since both callers have it inline; its strings "pic_flr%02d", "nul_proportion"
// and "txt_tit" stand between those of Init and CursorUp.
// name-guess: SetCurToFloorPane. Puts a cursor on the pane of the current floor.
void CFloorMapCursor::SetCurToFloorPane(CFloorCur& cur) {
    char buf[0x20];
    sprintf(buf, "pic_flr%02d", mFloorIndex + 1);
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    nw4r::lyt::Pane* scalePane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    pos.x = pos.x * scalePane->GetScale().x;
    CFloorMapSetSlotPos(cur.mpLayout, pos);
}

void CFloorMapCursor::UpdateFloorCur() {
    SetCurToFloorPane(mFloorCur);

    mFloorCur.setFloorName(mEntries[mFloorIndex].mName);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit",
                  BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", sCurrentMapId), 0);
}

// name-guess: CFloorMapCursor::UpdateLandCur. Puts the landmark cursor on the current row and moves the scroll bar. Not
// in the retail image, since every caller has it inline.
void CFloorMapCursor::UpdateLandCur() {
    char buf[0x20];
    sprintf(buf, "txt_land%02d", mCursorRow);
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    nw4r::lyt::Pane* scalePane =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    pos.x *= scalePane->GetScale().x;
    CFloorMapSetSlotPos(mLandCur.mpLayout, pos);
}

void CFloorMapCursor::CursorUp() {
    u8 count = mEntries[mFloorIndex].mRowCount;
    // Page up by one row; wrap to the previous page once the row index
    // underflows, then to the last page/row of the floor.
    mCursorRow--;
    if (mCursorRow < 0) {
        mCursorRow = 0;
        mTopRow--;
        if (mTopRow < 0) {
            if (count >= 5) {
                mCursorRow = 4;
                mTopRow = count - 5;
            } else {
                mCursorRow = count - 1;
                mTopRow = 0;
                if (mCursorRow < 0) {
                    mCursorRow = 0;
                }
            }
        }
    }
    RefreshCursorRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb((u16)mTopRow);
}

// Move the map cursor down one row on the current page, wrapping through
// pages and resetting to the first row once the last visible row is passed.
void CFloorMapCursor::CursorDown() {
    u8 count = mEntries[mFloorIndex].mRowCount;
    if (count >= 5) {
        mCursorRow = mCursorRow + 1;
        if (mCursorRow >= 5) {
            mCursorRow = 4;
            mTopRow = mTopRow + 1;
            if (mTopRow > count - 5) {
                mCursorRow = 0;
                mTopRow = 0;
            }
        }
    } else {
        mCursorRow = mCursorRow + 1;
        if (mCursorRow >= count) {
            mCursorRow = 0;
            mTopRow = 0;
        }
    }
    RefreshCursorRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb((u16)mTopRow);
}

// name-guess: CFloorMapCursor::CursorPageUp. Five rows up, at most to the first row. Not in the retail image, since
// CFloorMap::CursorPageUp has it inline.
void CFloorMapCursor::CursorPageUp() {
    u8 count = mEntries[mFloorIndex].mRowCount;
    if (count >= 5) {
        mTopRow -= 5;
        if (mTopRow < 0) {
            mCursorRow = mTopRow + 4;
            mTopRow = 0;
            if (mCursorRow < 0)
                mCursorRow = 0;
        }
    } else {
        mCursorRow = 0;
        mTopRow = 0;
    }
    RefreshCursorRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb((u16)mTopRow);
}

void CFloorMapCursor::CursorPageDown() {
    CFloorMapFloorEntry* entries = mEntries;
    u8 count = mEntries[mFloorIndex].mRowCount;
    if (count >= 5) {
        // Page down by one row; wrap to the next page once the row index
        // passes the last visible row on this page.
        u8 nb = (u8)(mTopRow + 5);
        mTopRow = nb;
        if ((s8)nb > (s32)(count - 5)) {
            u8 na = (u8)(nb - (count - 5));
            mCursorRow = na;
            mTopRow = (u8)(count - 5);
            if ((s8)na >= 5)
                mCursorRow = 4;
        }
    } else {
        mCursorRow = count - 1;
        mTopRow = 0;
        if (mCursorRow < 0)
            mCursorRow = 0;
    }
    RefreshCursorRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb((u16)mTopRow);
}

// Selects the row of a landmark, with a sound when the cursor moves.
void CFloorMapCursor::SetCursorState(u16 val) {
    if (!val) {
        mCursorRow = -1;
        mTopRow = 0;
        return;
    }
    u8 count;
    u8 i;
    u8 oldA;
    u8 oldB;
    i = 0;
    oldA = mCursorRow;
    oldB = mTopRow;
    count = GetCurFloorRowCount();

    while (i < count) {
        if (val == mEntries[mFloorIndex].mRows[i].id) {
            if (i >= 5) {
                mCursorRow = 4;
                mTopRow = i - 4;
            } else {
                mCursorRow = i;
                mTopRow = 0;
            }
            RefreshCursorRows();
            UpdateLandCur();
            mpScrollBar->PlaceThumb((u16)mTopRow);
            break;
        }
        i++;
    }
    if (oldA != mCursorRow || oldB != mTopRow)
        playUISound(1);
}

// Reads the floors of the map, highest first, and shows the ones that were visited. Puts the cursors on the current
// floor.
void CFloorMapCursor::RefreshFloorRows() {
    char buf2[0x20];
    char buf3[0x20];

    u8 count = CBdat::getMaxRow(spFloorDataTable);
    mFloorCount = count;

    int fi = (s8)(count - 1);
    for (u8 i = 1; i <= count; i++) {
        CFloorMapFloorEntry* e = &mEntries[(s8)fi];
        fi--;
        e->mFloorId = i;
        e->mHeight = BdatGetS16Direct(spFloorDataTable, "height", i);
        e->mName = BdatGetPtrDirect(spFloorDataTable, "floorname", i);
        e->mRowCount = 0;
    }

    // Name the floor panes bottom-up; floors present in the current map use
    // the found-color table, the rest the default table.
    for (u8 k = count; k >= 1; k--) {
        int found = 0;
        for (u32 idx = 0; idx < 0x240; idx++) {
            if (GetMinimapCellFlag(sCurrentMapId, count - (k - 1), idx + 1)) {
                found = 1;
                break;
            }
        }
        sprintf(buf2, "pic_flr%02d", k);
        if (found)
            PaneMatSetTevColorsByName(mpLayout, buf2, &sFoundRowColor0, &sFoundRowColor1);
        else
            PaneMatSetTevColorsByName(mpLayout, buf2, &sFloorRowColor0, &sFloorRowColor1);
    }

    // Show the first `count` row panes; each pane's low flag bit is set when
    // its index is below the floor count.
    for (u8 k = 0; k < 10; k++) {
        sprintf(buf3, "pic_flr%02d", k + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf3, 1);
        pane->SetVisible(k < count);
    }

    // Select the floor of the player, or floor 1 when it is not known.
    for (u8 i = 0; i < count; i++) {
        if (mPlayerFloorId == 0) {
            if (mEntries[i].mFloorId == 1) {
                mFloorIndex = i;
                break;
            }
        } else if (mPlayerFloorId == mEntries[i].mFloorId) {
            mFloorIndex = i;
            break;
        }
    }

    // Position the floor cursor and show the floor/map names.
    SetCurToFloorPane(mFloorCur);
    mFloorCur.setFloorName(mEntries[mFloorIndex].mName);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit",
                  BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", sCurrentMapId), 0);

    // Mark the floor of the player.
    if (mPlayerFloorId != 0) {
        SetCurToFloorPane(mFloorMarker);
    }

    if (sCurrentMapId != gCurFldMapRow)
        mFloorMarker.mVisible = 0;

    // Maps 0x13 to 0x15, 0x17, 0x18 and 0x1B have other pictures.
    bool flag = false;
    switch (sCurrentMapId) {
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x17:
    case 0x18:
    case 0x1B:
        flag = true;
        break;
    }

    nw4r::lyt::Pane* paneA =
        mpLayout->GetRootPane()->FindPaneByName("pic_god00", 1);
    paneA->SetVisible(!flag);
    nw4r::lyt::Pane* paneB =
        mpLayout->GetRootPane()->FindPaneByName("pic_god01", 1);
    paneB->SetVisible(flag);
}

// name-guess: IsLandmarkInScenario. Whether the story is in the range S_FLG_MIN1 to S_FLG_MAX1 of a landmark, whose name
// is red then.
static inline bool IsLandmarkInScenario(BdatHeader* fp, u16 row) {
    if (row == 0)
        return true;
    if (getGimmickGlobal()->mFlags & 0x48000)
        return true;
    u16 left = BdatGetU16Direct(fp, "S_FLG_MIN1", row);
    u16 right = BdatGetU16Direct(fp, "S_FLG_MAX1", row);
    u16 scenario = getGameFlag(FLAG_SCENARIO);
    return left <= scenario && scenario <= right;
}

// Not in the retail image: only its constants 1.0f and 0.0f are left in the pool, ahead of those of RebuildMarkers.
f32 FloorMap_UnitScale(f32 value) {
    if (value > 1.0f) return 1.0f;
    if (value < 0.0f) return 0.0f;
    return value;
}

// Reads the landmarks of the map and puts each into the list of its floor.
void CFloorMapCursor::RebuildMarkers() {
    CFloorMapMarkerEntry entries[32];

    BdatHeader* fp = CBdat::getInstance()->getFP("landmarklist");
    u16 count = (u16)CBdat::getMaxRow(fp);

    u16 n = 0;
    for (u16 i = 1; i <= count; i++) {
        if (getGameFlag(FLAG_LANDMARK + i) == 0) continue;
        u8 mapId = BdatGetU8Direct(fp, "mapID", i);
        if (mapId != sCurrentMapId) continue;
        if (BdatGetU8Direct(fp, "category", i) == 2) continue;

        CFloorMapMarkerEntry* e = &entries[n];
        e->id = i;
        n++;
        e->type = BdatGetU8Direct(fp, "category", i);
        e->pos.x = (f32)BdatGetS16Direct(fp, "posX", i);
        e->pos.y = (f32)BdatGetS16Direct(fp, "posY", i);
        e->pos.z = (f32)BdatGetS16Direct(fp, "posZ", i);
        e->name = BdatGetPtrDirect(fp, "name", i);

        // Marker is always shown for entry 0 or when either global gimmick
        // flag is set; otherwise only while the current scroll position lies
        // inside the marker's [left,right] range.
        e->flag = IsLandmarkInScenario(fp, i);
    }

    // Merge: walk the floors from the top down; the first floor whose height
    // is above the marker's y receives the marker appended to its list.
    for (u8 j = 0; j < n; j++) {
        CFloorMapMarkerEntry* e = &entries[j];
        f32 y = e->pos.y;
        for (s8 k = (s8)(mFloorCount - 1); k >= 0; k--) {
            CFloorMapFloorEntry* blk = &mEntries[k];
            if (y < (f32)blk->mHeight) {
                CFloorMapMarkerEntry* rec = &blk->mRows[blk->mRowCount];
                blk->mRowCount++;
                rec->id = e->id;
                rec->type = e->type;
                rec->pos.x = e->pos.x;
                rec->pos.y = e->pos.y;
                rec->pos.z = e->pos.z;
                rec->name = e->name;
                rec->flag = e->flag;
                break;
            }
        }
    }

    RefreshCursorRows();

    UpdateLandCur();

    ResetScrollBar();
    mpScrollBar->requestScrollIn();
}

// Shows the five rows of the page. Marked landmarks are red.
void CFloorMapCursor::RefreshCursorRows() {
    CFloorMapFloorEntry* floor = &mEntries[mFloorIndex];
    u8 count = floor->mRowCount;
    char buf[0x20];
    for (u32 i = 0; i < 5; i++) {
        sprintf(buf, "txt_land%02d", (u8)i);
        s32 row = mTopRow + (u8)i;
        if (row >= count) {
            // No marker on this visible row: show the default blank label.
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
        } else {
            CFloorMapMarkerEntry* rec = &floor->mRows[row];
            LayoutSetTextBoxFmtValue(mpLayout, buf, rec->name, 0);
            u32 color = -1;
            if (rec->flag != 0 || getGameFlag(0x3212) != 0)
                color = 0xC85050FF;
            PaneSetVtxColorByName(mpLayout, buf, color);
        }
    }
}

CFloorMapLayoutBlock::~CFloorMapLayoutBlock() {}

// Loads the labels of the areas and fills one for every discovered area of the map.
// name-guess: GetLandmarkWorldPos
static inline ml::CVec3 GetLandmarkWorldPos(u16 row) {
    ml::CVec3 pos;
    cf::CfBdat::getPosXYZ(pos, row);
    return pos;
}

// Landmark row position (x, y, z columns) copied into a map vector.
static inline void getLandmarkPos(nw4r::math::VEC3& out, u16 row) {
    ml::CVec3 tmp;
    cf::CfBdat::getPosXYZ(tmp, row);
    out.x = tmp.x;
    out.y = tmp.y;
    out.z = tmp.z;
}

// name-guess: ProjectToMapPane. Position on the map picture of a position in the world; returned by value.
static inline nw4r::math::VEC3 ProjectToMapPane(const nw4r::math::VEC3& src, const nw4r::math::VEC3& origin, f32 rate) {
    nw4r::math::VEC3 pos = src;
    pos.x /= rate;
    pos.z /= rate;
    pos.x *= 1.5f;
    pos.z *= 1.5f;
    pos.x = origin.x + pos.x;
    pos.y = origin.y - pos.z;
    pos.z = 0.0f;
    return pos;
}

void CFloorMapLayoutBlock::RefreshLayoutBlock() {
    wchar_t text[0x20];
    char buf[0x20];

    // Load all 20 layouts and bind each row pane's device font.
    for (u8 i = 0; i < 20; i++) {
        slots[i].layout = NULL;
        slots[i].posY = 0;
        buildLayout(&slots[i].layout, accessor, "mf03_map01_area.brlyt");
        nw4r::lyt::Pane* root = slots[i].layout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(root, fontObj->getFont());
    }

    BdatHeader* fp = CBdat::getInstance()->getFP("landmarklist");
    u16 count = CBdat::getMaxRow(fp);
    this->count = 0;

    // One area label per discovered area landmark of this map.
    for (u16 i = 1; i <= count; i++) {
        if (getGameFlag(i + FLAG_LANDMARK) == 0)
            continue;
        u8 mapId = BdatGetU8Direct(fp, "mapID", i);
        if (mapId != sCurrentMapId)
            continue;
        if (BdatGetU8Direct(fp, "category", i) != 2)
            continue;

        CFloorMapLayoutSlot* e = &slots[this->count++];

        nw4r::math::VEC3 pos = *static_cast<const nw4r::math::VEC3*>(GetLandmarkWorldPos(i));
        e->posY = pos.y;

        char* name = BdatGetPtrDirect(fp, "name", i);
        LayoutSetTextBoxFmtValue(e->layout, "txt_area01", name, 0);

        // Dimmed label while the area's scenario range is not reached yet.
        u32 color = 0xFFFFFFFF;
        if (IsLandmarkInScenario(fp, i) || getGameFlag(0x3212) != 0)
            color = 0xC85050FF;
        PaneSetVtxColorByName(e->layout, "txt_area01", color);

        // Project onto this map's pane coordinates.
        s16 x = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 y = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
        nw4r::math::VEC3 origin(x, y, 0.0f);
        f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        rate *= 0.1f;
        pos = ProjectToMapPane(pos, origin, rate);

        // Per-area pixel nudge from the landmark table.
        pos.x += (s8)BdatGetS8Direct(fp, "UI_posX", i);
        pos.y += (s8)BdatGetS8Direct(fp, "UI_posY", i);
        e->layout->GetRootPane()->FindPaneByName("nul_all", true)->SetTranslate(pos);

        // Measure the label and show the backing plate that fits its width.
        sprintf(buf, "%s", name);
        Utf8ToWcsCopyFix(buf, text, 0x20);
        u8 len = 0;
        while (text[len++] != 0) {
        }
        nw4r::lyt::Size size = TagProcMeasureText(
            static_cast<nw4r::lyt::TextBox*>(e->layout->GetRootPane()->FindPaneByName("txt_area01", true)),
            text);

        e->layout->GetRootPane()->FindPaneByName("pic_areabs00", true)->SetVisible(false);
        e->layout->GetRootPane()->FindPaneByName("pic_areabs01", true)->SetVisible(false);
        e->layout->GetRootPane()->FindPaneByName("pic_areabs02", true)->SetVisible(false);
        if (size.width >= 130.0f) {
            e->layout->GetRootPane()->FindPaneByName("pic_areabs00", true)->SetVisible(true);
        } else if (size.width >= 75.0f) {
            e->layout->GetRootPane()->FindPaneByName("pic_areabs01", true)->SetVisible(true);
        } else {
            e->layout->GetRootPane()->FindPaneByName("pic_areabs02", true)->SetVisible(true);
        }
    }
}

CFloorMapMarkerLayout::~CFloorMapMarkerLayout() {}

// name-guess: FloorMap_CreateNamedPane. Creates a visible empty pane with a name. Not in the retail image, since
// OnFileEvent has it inline; each name is ready there before the allocation, as the argument of an inline call is.
nw4r::lyt::Pane* FloorMap_CreateNamedPane(const char* name) {
    nw4r::lyt::Pane* pane = new (CLibLayout::getAllocHandle()) nw4r::lyt::Pane();
    pane->SetName(name);
    pane->SetVisible(true);
    return pane;
}

// name-guess: CFloorMapMarkerLayout::BuildMarkerLayout. Builds the marker layout with one group pane for every kind of
// marker. Not in the retail image, since OnFileEvent has it inline; its strings stand in this order (ico_kizuna before
// ico_qst2) ahead of those of ReleaseMarkers.
void CFloorMapMarkerLayout::BuildMarkerLayout() {
    buildLayout(&mpLayout, mpArcResAcc, "mf03_map01_mask.brlyt");
    pane = FloorMap_CreateNamedPane("ico_root");
    mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1)->AppendChild(pane);
    pane->AppendChild(FloorMap_CreateNamedPane("ico_land"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_mapjump"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_mine"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_shop"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_elevator"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_kizuna"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_qst2"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_qst1"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_scene"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_cam"));
    pane->AppendChild(FloorMap_CreateNamedPane("ico_pc"));
}

// name-guess: CFloorMapMarkerLayout::ReleaseGroup. Deletes the markers of a group, or of all groups when name is NULL.
// Not in the retail image: both callers repeat it for every group, with the test of the constant name.
inline void CFloorMapMarkerLayout::ReleaseGroup(const char* name) {
    nw4r::lyt::Pane* group = NULL;
    if (name != NULL) {
        group = pane->FindPaneByName(name, true);
        if (group == NULL)
            return;
    }
    nw4r::lyt::Pane::PaneList& kids = (group != NULL) ? group->GetChildList() : pane->GetChildList();
    for (nw4r::lyt::Pane::PaneList::Iterator it = kids.GetBeginIter(); it != kids.GetEndIter();) {
        nw4r::lyt::Pane::PaneList::Iterator next = it;
        ++next;
        nw4r::lyt::Pane* marker = mpLayout->GetRootPane()->FindPaneByName(it->GetName(), 1);
        if (marker != NULL && marker->GetParent() != NULL) {
            marker->GetParent()->RemoveChild(marker);
            // Destroy in place; CLibLayout owns the storage and frees it.
            marker->~Pane();
            CLibLayout::deleteTextboxOrPicture(marker);
        }
        it = next;
    }
}

// Release the marker layout built by CFloorMapMarkerLayout::BuildMarkerLayout: every group's
// marker panes, the panes directly under ico_root, the ico_root pane itself,
// then the layout.
void CFloorMapMarkerLayout::ReleaseMarkers() {
    ReleaseGroup("ico_land");
    ReleaseGroup("ico_mapjump");
    ReleaseGroup("ico_mine");
    ReleaseGroup("ico_shop");
    ReleaseGroup("ico_elevator");
    ReleaseGroup("ico_qst2");
    ReleaseGroup("ico_qst1");
    ReleaseGroup("ico_kizuna");
    ReleaseGroup("ico_scene");
    ReleaseGroup("ico_cam");
    ReleaseGroup("ico_pc");
    ReleaseGroup(NULL);

    nw4r::lyt::Pane* root = mpLayout->GetRootPane()->FindPaneByName("ico_root", 1);
    if (root != NULL && root->GetParent() != NULL) {
        root->GetParent()->RemoveChild(root);
        root->~Pane();
        CLibLayout::deleteTextboxOrPicture(root);
    }

    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
}

// Shows another floor: deletes all markers, uncovers the parts of the map that were visited and places the markers of
// the floor.
void CFloorMapMarkerLayout::ReloadMarkerPanes(u8 floorId) {
    mFloorId = floorId;

    ReleaseGroup("ico_land");
    ReleaseGroup("ico_mapjump");
    ReleaseGroup("ico_mine");
    ReleaseGroup("ico_shop");
    ReleaseGroup("ico_elevator");
    ReleaseGroup("ico_qst2");
    ReleaseGroup("ico_qst1");
    ReleaseGroup("ico_kizuna");
    ReleaseGroup("ico_scene");
    ReleaseGroup("ico_rot");
    ReleaseGroup("ico_cam");
    ReleaseGroup("ico_pc");

    for (u32 idx = 1; idx <= 0x240; idx++) {
        int found = GetMinimapCellFlag(sCurrentMapId, mFloorId, idx);
        char buf[0x20];
        sprintf(buf, "pic_mask%02d", (u16)idx);
        nw4r::lyt::Pane* pane =
            ((nw4r::lyt::Layout*)mpLayout)->GetRootPane()->FindPaneByName(buf, 1);
        pane->SetVisible(found == 0);
    }

    PlacePlayerMarkerScaled();
    PlacePlayerMarker();
    PlaceWorldMarker();
    PlaceLandmarks();
    PlaceTypedMarkers();
    PlaceMarkers();
    PlaceMarkersD();
    PlaceMarkersC();
    PlaceMarkersB();
}

// Places the marker of a landmark when it is discovered and on this floor.
void CFloorMapMarkerLayout::PlaceFloorMarker(u32 idx, u8 /* type */, const nw4r::math::VEC3& /* rowPos */) {
    char buf[0x20];
    ml::CVec3 pos;
    nw4r::math::VEC3 center;
    ml::CVec3 work;
    ml::CVec3 tmp;

    BdatHeader* fp = CBdat::getInstance()->getFP("landmarklist");
    u8 mapId = BdatGetU8Direct(fp, "mapID", idx);
    if (mapId != sCurrentMapId) return;
    if (getGameFlag(idx + FLAG_LANDMARK) == 0) return;

    cf::CfBdat::getPosXYZ(tmp, idx);
    pos = tmp;
    f32 py = pos.y;

    u8 i;
    u8 count;
    u8 found = 0;
    count = (u8)CBdat::getMaxRow(spFloorDataTable);
    for (i = 1; i <= count; i++) {
        if (BdatGetS16Direct(spFloorDataTable, "height", i) > py) {
            if (i == mFloorId) found = 1;
            break;
        }
    }
    if (!found) return;

    // Project onto the map pane coordinate system for the current world.
    s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
    s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
    center.x = vx;
    center.y = vy;
    center.z = 0.0f;
    f32 denom = (f32)BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
    denom *= 0.1f;

    work = pos;
    work.x /= denom;
    work.z /= denom;
    work.x *= 1.5f;
    work.z *= 1.5f;
    work.x = center.x + work.x;
    work.y = center.y - work.z;
    work.z = 0.0f;

    sprintf(buf, "pic_land%d", idx);

    nw4r::lyt::Pane* pic = CreateMarkerPicture(0xE, work.x, work.y, -1, buf);
    pane->FindPaneByName("ico_land", true)->AppendChild(pic);
}

nw4r::math::VEC3 CFloorMapMarkerLayout::ResolveMapPos() {
    nw4r::math::VEC3 result;
    nw4r::math::VEC3 origin;

    f32 zero = 0.0f;
    result.x = zero;
    result.y = zero;
    result.z = zero;

    if (mpLayout == NULL)
        return result;

    if ((u8)gCurFldMapRow == sCurrentMapId) {
        // Current world: take the live player position.
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player == NULL)
            return result;
        ml::CVec3* pos = ((cf::CfObject*)player)->getPosVector();
        result.x = pos->x;
        result.y = pos->y;
        result.z = pos->z;
    } else {
        // Other world: use this map's spawn point, when one exists.
        u16 idx = sMapIdToBdatRow[sCurrentMapId];
        if (idx != 0) {
            ml::CVec3 landmarkPos;
            cf::CfBdat::getPosXYZ(landmarkPos, idx);
            result.x = landmarkPos.x;
            result.y = landmarkPos.y;
            result.z = landmarkPos.z;
        }
    }

    s16 val1 = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
    s16 val2 = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);

    origin.x = val1;
    origin.y = val2;
    origin.z = 0.0f;
    f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
    rate *= 0.1f;
    result = ProjectToMapPane(result, origin, rate);

    nw4r::lyt::Pane* found = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    result.x *= found->GetScale().x;
    result += mpLayout->GetRootPane()->GetTranslate();
    return result;
}

// Row of the first landmark under the cursor. It is the number at the end of the pane's name.
u32 CFloorMapMarkerLayout::PickMarkerRow() {
    char buf2[0x20];

    nw4r::lyt::Pane* pane = this->pane->FindPaneByName("ico_land", 1);

    // Hit when the cursor circle and the marker circle overlap.
    f32 cursorRadius = 12.0f;
    f32 markerRadius = 12.0f;
    f32 d = cursorRadius + markerRadius;
    f32 threshold = d * d;

    for (nw4r::lyt::Pane::PaneList::Iterator it = pane->GetChildList().GetBeginIter();
         it != pane->GetChildList().GetEndIter(); ++it) {
        nw4r::lyt::Pane* pane2 = this->pane->FindPaneByName(it->GetName(), 1);

        // Map position of the marker: parent-chain translate, x scaled by
        // the zoom pane, plus the layout root's translate.
        nw4r::math::VEC3 out = GetPaneTranslate(pane2);
        nw4r::lyt::Pane* scalePane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        out.x *= scalePane->GetScale().x;
        out += mpLayout->GetRootPane()->GetTranslate();

        f32 dx = -out.x;
        f32 dy = -out.y;
        f32 dist2 = dx * dx + dy * dy;
        if (dist2 <= threshold) {
            sprintf(buf2, "%s", it->GetName());

            // Keep only the digits of the name, at most four.
            char digits[4] = {0};
            u8 outIdx = 0;
            for (u8 in = 0; buf2[in] != 0; in++) {
                if (buf2[in] >= '0' && buf2[in] <= '9') {
                    digits[outIdx++] = buf2[in];
                    if (outIdx >= 4) break;
                }
            }
            return (u16)atoi(digits);
        }
    }
    return 0;
}

nw4r::lyt::Pane* CFloorMapMarkerLayout::CreateMarkerPicture(u32 iconId, f32 x, f32 y, u32 color, const char* paneName) {
    if (!iconId) return NULL;
    if (!paneName) return NULL;

    char* result = BdatTouchStringCell("SYS_iconlist", "filename_1", iconId);

    char buf[0x20];
    sprintf(buf, "%s.tpl", result);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* picture = static_cast<TPLPalette*>(accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf, NULL));

    if (!picture) return NULL;

    nw4r::lyt::Pane* pic = CLibLayout::createPicture(picture);
    nw4r::lyt::Pane* pane = pic;
    pane->SetName(paneName);

    pane->SetTranslate(nw4r::math::VEC3(x, y, 0.0f));
    PaneSetVtxColorAll(pane, color);
    pane->SetVisible(true);
    pane->SetScale(nw4r::math::VEC2(0.8f, 0.8f));

    return pic;
}

// Places the markers of the passages to other maps.
void CFloorMapMarkerLayout::PlaceMarkersB() {
    BdatHeader* fp = CBdat::getFP("MNU_mappoint");
    int count = (int)CBdat::getMaxRow(fp);

    for (u16 i = 1; i <= count; i++) {
        u8 j;
        u8 count2;
        u8 found;
        u8 mapId = BdatGetU8Direct(fp, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 rnd = (u16)getGameFlag(FLAG_SCENARIO);
        u16 left = BdatGetU16Direct(fp, "sflg1", (int)i);
        u16 right = BdatGetU16Direct(fp, "eflg1", (int)i);
        if (rnd < left || right < rnd) continue;

        u8 c1 = BdatGetU8Direct(fp, "COL6_FLG1_NO1", i);
        u8 c2 = BdatGetU8Direct(fp, "COL6_FLG1", i);
        if (getGameFlag((u32)c1 + FLAG_COL6_POINTS) < c2) continue;

        u8 c3 = BdatGetU8Direct(fp, "COL6_FLG1_NO2", i);
        u8 c4 = BdatGetU8Direct(fp, "COL6_FLG2", i);
        if (getGameFlag((u32)c3 + FLAG_COL6_POINTS) < c4) continue;

        u8 v365 = BdatGetU8Direct(fp, "COL6_FLG1_NO3", i);
        if (v365 != 0 && getGameFlag((u32)v365 + FLAG_COL6_K) == 0) continue;

        u32 v373 = BdatGetU16Direct(fp, "quest_FLG", (int)i);
        if ((u16)v373 != 0 && getGameFlag((u32)(u16)v373 + FLAG_QUEST) != 0xFE) continue;

        s16 x = BdatGetS16Direct(fp, "posX", i);
        s16 y = BdatGetS16Direct(fp, "posY", i);
        s16 z = BdatGetS16Direct(fp, "posZ", i);

        f32 fx = (f32)x;
        f32 fy = (f32)y;
        f32 fz = (f32)z;
        nw4r::math::VEC3 pos(fx, fy, fz);

        // Skip markers whose world y sits below the first map row taller than
        // it, unless that row is exactly the row currently displayed.
        found = 0;
        count2 = (u8)CBdat::getMaxRow(spFloorDataTable);
        for (j = 1; j <= count2; j++) {
            s16 h = BdatGetS16Direct(spFloorDataTable, "height", j);
            if ((f32)h > fy) {
                if (j == mFloorId) found = 1;
                break;
            }
        }
        if (!found) continue;

        if (BdatGetU8Direct(fp, "type", i) != 5) continue;

        char buf[0x20];
        sprintf(buf, "pic_mapjump%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);

        // Project onto the map pane coordinate system of the current world.
        nw4r::math::VEC3 origin(vx, vy, 0.0f);
        f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        rate *= 0.1f;
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x3, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* pane2 = pane->FindPaneByName("ico_mapjump", 1);
        pane2->AppendChild(picture);
    }
}

// Places the markers of the mines.
void CFloorMapMarkerLayout::PlaceMarkersC() {
    BdatHeader* fp = CBdat::getFP("MNU_mappoint");
    int count = (int)CBdat::getMaxRow(fp);

    for (u16 i = 1; i <= count; i++) {
        u8 j;
        u8 count2;
        u8 found;
        u8 mapId = BdatGetU8Direct(fp, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 rnd = (u16)getGameFlag(FLAG_SCENARIO);
        u16 left = BdatGetU16Direct(fp, "sflg1", (int)i);
        u16 right = BdatGetU16Direct(fp, "eflg1", (int)i);
        if (rnd < left || right < rnd) continue;

        u8 c1 = BdatGetU8Direct(fp, "COL6_FLG1_NO1", i);
        u8 c2 = BdatGetU8Direct(fp, "COL6_FLG1", i);
        if (getGameFlag((u32)c1 + FLAG_COL6_POINTS) < c2) continue;

        u8 c3 = BdatGetU8Direct(fp, "COL6_FLG1_NO2", i);
        u8 c4 = BdatGetU8Direct(fp, "COL6_FLG2", i);
        if (getGameFlag((u32)c3 + FLAG_COL6_POINTS) < c4) continue;

        u8 v365 = BdatGetU8Direct(fp, "COL6_FLG1_NO3", i);
        if (v365 != 0 && getGameFlag((u32)v365 + FLAG_COL6_K) == 0) continue;

        u32 v373 = BdatGetU16Direct(fp, "quest_FLG", (int)i);
        if ((u16)v373 != 0 && getGameFlag((u32)(u16)v373 + FLAG_QUEST) != 0xFE) continue;

        s16 x = BdatGetS16Direct(fp, "posX", i);
        s16 y = BdatGetS16Direct(fp, "posY", i);
        s16 z = BdatGetS16Direct(fp, "posZ", i);

        f32 fx = (f32)x;
        f32 fy = (f32)y;
        f32 fz = (f32)z;
        nw4r::math::VEC3 pos(fx, fy, fz);

        // Skip markers whose world y sits below the first map row taller than
        // it, unless that row is exactly the row currently displayed.
        found = 0;
        count2 = (u8)CBdat::getMaxRow(spFloorDataTable);
        for (j = 1; j <= count2; j++) {
            s16 h = BdatGetS16Direct(spFloorDataTable, "height", j);
            if ((f32)h > fy) {
                if (j == mFloorId) found = 1;
                break;
            }
        }
        if (!found) continue;

        if (BdatGetU8Direct(fp, "type", i) != 3) continue;

        char buf[0x20];
        sprintf(buf, "pic_mine%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);

        // Project onto the map pane coordinate system of the current world.
        nw4r::math::VEC3 origin(vx, vy, 0.0f);
        f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        rate *= 0.1f;
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x10, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* pane2 = pane->FindPaneByName("ico_mine", 1);
        pane2->AppendChild(picture);
    }
}

// Places the markers of the shops.
void CFloorMapMarkerLayout::PlaceMarkersD() {
    BdatHeader* fp = CBdat::getFP("MNU_mappoint");
    int count = (int)CBdat::getMaxRow(fp);

    for (u16 i = 1; i <= count; i++) {
        u8 j;
        u8 count2;
        u8 found;
        u8 mapId = BdatGetU8Direct(fp, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 rnd = (u16)getGameFlag(FLAG_SCENARIO);
        u16 left = BdatGetU16Direct(fp, "sflg1", (int)i);
        u16 right = BdatGetU16Direct(fp, "eflg1", (int)i);
        if (rnd < left || right < rnd) continue;

        u8 c1 = BdatGetU8Direct(fp, "COL6_FLG1_NO1", i);
        u8 c2 = BdatGetU8Direct(fp, "COL6_FLG1", i);
        if (getGameFlag((u32)c1 + FLAG_COL6_POINTS) < c2) continue;

        u8 c3 = BdatGetU8Direct(fp, "COL6_FLG1_NO2", i);
        u8 c4 = BdatGetU8Direct(fp, "COL6_FLG2", i);
        if (getGameFlag((u32)c3 + FLAG_COL6_POINTS) < c4) continue;

        u8 v365 = BdatGetU8Direct(fp, "COL6_FLG1_NO3", i);
        if (v365 != 0 && getGameFlag((u32)v365 + FLAG_COL6_K) == 0) continue;

        u32 v373 = BdatGetU16Direct(fp, "quest_FLG", (int)i);
        if ((u16)v373 != 0 && getGameFlag((u32)(u16)v373 + FLAG_QUEST) != 0xFE) continue;

        s16 x = BdatGetS16Direct(fp, "posX", i);
        s16 y = BdatGetS16Direct(fp, "posY", i);
        s16 z = BdatGetS16Direct(fp, "posZ", i);

        f32 fx = (f32)x;
        f32 fy = (f32)y;
        f32 fz = (f32)z;
        nw4r::math::VEC3 pos(fx, fy, fz);

        // Skip markers whose world y sits below the first map row taller than
        // it, unless that row is exactly the row currently displayed.
        found = 0;
        count2 = (u8)CBdat::getMaxRow(spFloorDataTable);
        for (j = 1; j <= count2; j++) {
            s16 h = BdatGetS16Direct(spFloorDataTable, "height", j);
            if ((f32)h > fy) {
                if (j == mFloorId) found = 1;
                break;
            }
        }
        if (!found) continue;

        if (BdatGetU8Direct(fp, "type", i) != 4) continue;

        char buf[0x20];
        sprintf(buf, "pic_shop%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);

        // Project onto the map pane coordinate system of the current world.
        nw4r::math::VEC3 origin(vx, vy, 0.0f);
        f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        rate *= 0.1f;
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0xC, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* pane2 = pane->FindPaneByName("ico_shop", 1);
        pane2->AppendChild(picture);
    }
}

// Places the markers of the elevators.
void CFloorMapMarkerLayout::PlaceMarkers() {
    BdatHeader* fp = CBdat::getFP("MNU_mappoint");
    int count = (int)CBdat::getMaxRow(fp);

    for (u16 i = 1; i <= count; i++) {
        u8 j;
        u8 count2;
        u8 found;
        u8 mapId = BdatGetU8Direct(fp, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 rnd = (u16)getGameFlag(FLAG_SCENARIO);
        u16 left = BdatGetU16Direct(fp, "sflg1", (int)i);
        u16 right = BdatGetU16Direct(fp, "eflg1", (int)i);
        if (rnd < left || right < rnd) continue;

        u8 c1 = BdatGetU8Direct(fp, "COL6_FLG1_NO1", i);
        u8 c2 = BdatGetU8Direct(fp, "COL6_FLG1", i);
        if (getGameFlag((u32)c1 + FLAG_COL6_POINTS) < c2) continue;

        u8 c3 = BdatGetU8Direct(fp, "COL6_FLG1_NO2", i);
        u8 c4 = BdatGetU8Direct(fp, "COL6_FLG2", i);
        if (getGameFlag((u32)c3 + FLAG_COL6_POINTS) < c4) continue;

        u8 v365 = BdatGetU8Direct(fp, "COL6_FLG1_NO3", i);
        if (v365 != 0 && getGameFlag((u32)v365 + FLAG_COL6_K) == 0) continue;

        u32 v373 = BdatGetU16Direct(fp, "quest_FLG", (int)i);
        if ((u16)v373 != 0 && getGameFlag((u32)(u16)v373 + FLAG_QUEST) != 0xFE) continue;

        s16 x = BdatGetS16Direct(fp, "posX", i);
        s16 y = BdatGetS16Direct(fp, "posY", i);
        s16 z = BdatGetS16Direct(fp, "posZ", i);

        f32 fx = (f32)x;
        f32 fy = (f32)y;
        f32 fz = (f32)z;
        nw4r::math::VEC3 pos(fx, fy, fz);

        // Skip markers whose world y sits below the first map row taller than
        // it, unless that row is exactly the row currently displayed.
        found = 0;
        count2 = (u8)CBdat::getMaxRow(spFloorDataTable);
        for (j = 1; j <= count2; j++) {
            s16 h = BdatGetS16Direct(spFloorDataTable, "height", j);
            if ((f32)h > fy) {
                if (j == mFloorId) found = 1;
                break;
            }
        }
        if (!found) continue;

        if (BdatGetU8Direct(fp, "type", i) != 6) continue;

        char buf[0x20];
        sprintf(buf, "pic_elevator%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);

        // Project onto the map pane coordinate system of the current world.
        nw4r::math::VEC3 origin(vx, vy, 0.0f);
        f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        rate *= 0.1f;
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x18, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* pane2 = pane->FindPaneByName("ico_elevator", 1);
        pane2->AppendChild(picture);
    }
}

// name-guess: CFloorMapMarkerLayout::PlaceNpcMarkers. Places the markers of the persons whose landmark is discovered.
// Not in the retail image, and only the order of its strings is known: "npc_id", "pic_npc%d", "FLD_npclist", "rlt_lnd"
// and "pic_npc_b%d" stand between those of PlaceMarkers and PlaceTypedMarkers. The body follows its siblings.
void CFloorMapMarkerLayout::PlaceNpcMarkers() {
    BdatHeader* fp = CBdat::getFP("MNU_mappoint");
    int count = (int)CBdat::getMaxRow(fp);

    for (u16 i = 1; i <= count; i++) {
        if (BdatGetU8Direct(fp, "map_id", i) != sCurrentMapId) continue;
        if (BdatGetU8Direct(fp, "type", i) != 2) continue;

        u16 npc = BdatGetU16Direct(fp, "npc_id", i);
        char buf[0x20];
        sprintf(buf, "pic_npc%d", npc);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        u16 land = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", npc);
        if (getGameFlag(land + FLAG_LANDMARK) == 0) continue;

        s16 x = BdatGetS16Direct(fp, "posX", i);
        s16 y = BdatGetS16Direct(fp, "posY", i);
        s16 z = BdatGetS16Direct(fp, "posZ", i);
        nw4r::math::_VEC3 pos = { (f32)x, (f32)y, (f32)z };

        s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
        u8 region = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        f32 scale = (f32)region * 0.1f;

        nw4r::math::_VEC3 result;
        result.x = (f32)vx + (pos.x / scale) * 1.5f;
        result.y = (f32)vy - (pos.z / scale) * 1.5f;
        result.z = 0.0f;

        sprintf(buf, "pic_npc_b%d", npc);
        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x3, result.x, result.y, -1, buf);
        pane->FindPaneByName("ico_kizuna", 1)->AppendChild(picture);
    }
}

// Value-pop row position: the posX/posY/posZ s16 columns widened to floats.
static inline void getValPopPos(nw4r::math::VEC3& out, BdatHeader* fp, u16 row) {
    s16 a = BdatGetS16Direct(fp, "posX", row);
    s16 b = BdatGetS16Direct(fp, "posY", row);
    s16 c = BdatGetS16Direct(fp, "posZ", row);
    nw4r::math::VEC3 work;
    work.x = (f32)a;
    work.y = (f32)b;
    work.z = (f32)c;
    out.x = work.x;
    out.y = work.y;
    out.z = work.z;
}

// Places the targets of the current quest. How the position is found depends on the type of the target, 1 to 6.
void CFloorMapMarkerLayout::PlaceTypedMarkers() {
    char buf[0x20];

    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    // Light the map highlight pane while markers are being placed.
    nw4r::lyt::Pane* hl = pane->FindPaneByName("ico_scene", true);
    hl->SetVisible(true);

    // Current world id, read fresh after the pane lookup and kept live across
    // the whole marker walk.
    const u8 world = gCurFldMapRow;
    BdatHeader* fp = CBdat::getInstance()->getFP(markerNameTable[sCurrentMapId - 1]);
    int count = CBdat::getMaxRow(fp);

    for (int i = 0; i < count; i++) {
        u8 j;
        u8 rowCount;
        u8 onFloor;
        if (!isMapMarkShown(fp, i + 1)) continue;
        u8 type = BdatGetU8Direct(fp, "type", i + 1);
        if (!type) continue;
        u16 rowId = BdatGetU16Direct(fp, "marker", i + 1);

        nw4r::math::VEC3 foundPos;
        foundPos.x = 0.0f;
        foundPos.y = 0.0f;
        foundPos.z = 0.0f;
        u8 placed = 0;

        switch (type) {
        case 1: {
            // The person may stand somewhere else now: take the position of its object.
            bool found = false;
            reslist<cf::CfObject*>* glist = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
                cf::CfObject* obj = *it;
                if (rowId != obj->mDataIndex) continue;
                foundPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                placed = 1;
                sprintf(buf, "pic_npc%d", obj->mObjectId);
                found = 1;
                break;
            }
            if (found) break;

            // No live object: fall back to the save-point table. The marker
            // shows only when the save point's own visibility checks pass.
            BdatHeader* fp2 = CBdat::getFP("landmarklist");
            u16 id2 = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", rowId);
            u8 mapId = BdatGetU8Direct(fp2, "mapID", id2);
            if (mapId != world) break;
            if (getGameFlag(id2 + FLAG_LANDMARK) == 0) break;

            if (IsLandmarkInScenario(fp2, id2)) break;

            getLandmarkPos(foundPos, id2);
            placed = 1;
            sprintf(buf, "pic_npc%d", rowId);
            break;
        }
        case 2: {
            // Second gimmick list: only objects flagged 0x4000/0x8000.
            reslist<cf::CfObject*>* glist = getAreaObjList();
            for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
                cf::CfObject* obj = *it;
                if (!((obj->mKindFlags & cf::CfObject::KIND_POINT) || (obj->mKindFlags & cf::CfObject::KIND_ATTR))) continue;
                if (rowId != obj->mDataIndex) continue;
                foundPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                placed = 1;
                sprintf(buf, "pic_point%d", obj->mObjectId);
                break;
            }
            break;
        }
        case 3: {
            cf::CfPopManager* table = cf::CfPopManager::getInstanceForMap();
            s32 cnt = table->mPoints.size();
            CfPopPoint* end = table->mPoints.begin() + cnt;
            for (CfPopPoint* e = table->mPoints.begin(); e != end; e++) {
                if (e->mRow != rowId) continue;
                foundPos.x = e->mPos.x;
                foundPos.y = e->mPos.y;
                foundPos.z = e->mPos.z;
                placed = 1;
                sprintf(buf, "pic_pop%d", e->mRow);
                break;
            }
            break;
        }
        case 4: {
            // Current player position.
            getLandmarkPos(foundPos, rowId);
            sprintf(buf, "pic_land%d", i + 1);
            break;
        }
        case 5: {
            BdatHeader* fp2 = CBdat::getFP("FLD_valpoplist");
            BdatGetU16Direct(fp2, "itm1ID", rowId);
            if (getGameFlag(rowId + FLAG_VAL_POP) != 0) break;
            getValPopPos(foundPos, fp2, rowId);
            placed = 1;
            sprintf(buf, "pic_val%d", i + 1);
            break;
        }
        case 6: {
            if (isGimmickMarkDone(rowId)) continue;
            foundPos = *(const nw4r::math::VEC3*)getGimmickGlobal()->findPosByRow(rowId);
            placed = 1;
            sprintf(buf, "pic_gmk%d", i + 1);
            break;
        }
        } // switch (type)
        if (!placed) continue;

        // Only targets on the floor that is shown.
        f32 foundY = foundPos.y;
        onFloor = 0;
        rowCount = CBdat::getMaxRow(spFloorDataTable);
        for (j = 1; j <= rowCount; j++) {
            s16 h = BdatGetS16Direct(spFloorDataTable, "height", j);
            if ((f32)h > foundY) {
                if (j == mFloorId) onFloor = 1;
                break;
            }
        }
        if (!onFloor) continue;

        // Skip when a marker pane with this name already exists.
        if (mpLayout->GetRootPane()->FindPaneByName(buf, true)) continue;

        // Project onto the map pane coordinate system of the current world.
        s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
        nw4r::math::VEC3 origin(vx, vy, 0.0f);
        f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        rate *= 0.1f;
        nw4r::math::VEC3 mapPos = ProjectToMapPane(foundPos, origin, rate);

        // Pick the picture kind from the selected row's BDAT entry: kind 1
        // directly, otherwise re-check when the "relate_no" column is nonzero.
        u16 sel = BdatGetU16Direct(fp, "quest_no", i + 1);
        u8 tbl = getQuestMapId(sel);
        BdatHeader* entry = gQuestBdatTables[tbl];
        int ok = BdatGetU8Direct(entry, "qst_genre", sel) == 1;
        if (!ok) {
            u16 rel = BdatGetU16Direct(fp, "relate_no", i + 1);
            if (rel != 0) ok = BdatGetU8Direct(entry, "qst_genre", rel) == 1;
        }
        if (!ok) continue;

        nw4r::lyt::Pane* pic = CreateMarkerPicture(0x5, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* rowPane = pane->FindPaneByName("ico_qst1", true);
        rowPane->AppendChild(pic);

        nw4r::lyt::Pane* hl2 = pane->FindPaneByName("ico_scene", true);
        hl2->SetVisible(false);
    }
}

// Places the affinity marks on the points and attribute objects of kind 6.
void CFloorMapMarkerLayout::PlaceLandmarks() {
    bool off = getGameFlag(FLAG_TUTORIAL_MAP) == 0;
    if (off) return;
    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    reslist<cf::CfObject*>* glist = getAreaObjList();

    for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
        u8 j;
        u8 count;
        u8 found;
        cf::CfObject* g = *it;
        if (g->isVisible() == NULL) continue;
        if ((g->mKindFlags & cf::CfObject::KIND_POINT) == 0 && (g->mKindFlags & cf::CfObject::KIND_ATTR) == 0) continue;
        if (static_cast<cf::CfObjectColl*>(g)->getKind() != 6) continue;

        nw4r::math::VEC3 pv = *static_cast<const nw4r::math::VEC3*>(*g->getPosVector());
        f32 py = pv.y;

        found = 0;
        count = (u8)CBdat::getMaxRow(spFloorDataTable);
        for (j = 1; j <= count; j++) {
            s16 h = BdatGetS16Direct(spFloorDataTable, "height", j);
            if ((f32)h > py) {
                if (j == mFloorId) found = 1;
                break;
            }
        }
        if (!found) continue;

        char buf[0x20];
        sprintf(buf, "pic_point%d", g->mObjectId);

        s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);

        // Project onto the map pane coordinate system of the current world.
        nw4r::math::VEC3 origin(vx, vy, 0.0f);
        f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        rate *= 0.1f;
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pv, origin, rate);

        nw4r::lyt::Pane* picture =
            CreateMarkerPicture(0xF, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* pane = this->pane->FindPaneByName("ico_kizuna", 1);
        pane->AppendChild(picture);
    }
}

// Places the target of the story. Its position comes from an enemy list, a landmark, a save point or a camp.
void CFloorMapMarkerLayout::PlaceWorldMarker() {
    u8 worldId = gCurFldMapRow;
    if (worldId != sCurrentMapId) return;

    u32 rnd = getGameFlag(FLAG_SCENARIO);
    if ((s32)rnd <= 0) return;
    u8 map = BdatGetU8ByTableKey("scmarkerlist", "map", rnd);
    if (map != worldId) return;

    u8 id = BdatGetU8ByTableKey("scmarkerlist", "type", rnd);
    u16 type = BdatGetU16ByTableKey("scmarkerlist", "marker", rnd);

    u8 j;
    u8 count;
    u8 found;
    nw4r::math::VEC3 vec;
    char buf[0x20];
    buf[0] = 0;
    vec.x = 0.0f;
    vec.y = 0.0f;
    vec.z = 0.0f;

    if (type == 0) {
        switch (id) {
        case 1: {
            // Player-related landmark: walk the enemy list and use the first
            // entry's position.
            reslist<cf::CfObject*>* glist = findAttrAreas(1);
            for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
                cf::CfObject* g = *it;
                vec = *static_cast<const nw4r::math::VEC3*>(*g->getPosVector());
                sprintf(buf, "pic_attr%d", g->mObjectId);
                break;
            }
            break;
        }
        }
    } else {
        switch (id) {
        case 2: {
            cf::CfPopManager* table = cf::CfPopManager::getInstanceForMap();
            s32 count = table->mPoints.size();
            CfPopPoint* end = table->mPoints.begin() + count;
            for (CfPopPoint* el = table->mPoints.begin(); el != end; el++) {
                if (el->mRow != type) continue;
                vec.x = el->mPos.x;
                vec.y = el->mPos.y;
                vec.z = el->mPos.z;
                sprintf(buf, "pic_pop%d", el->mRow);
                break;
            }
            break;
        }
        case 3: {
            reslist<cf::CfObject*>* glist = getAreaObjList();
            for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
                cf::CfObject* g = *it;
                if ((g->mKindFlags & cf::CfObject::KIND_POINT) != 0 || (g->mKindFlags & cf::CfObject::KIND_ATTR) != 0) {
                    if (type == g->mDataIndex) {
                        vec = *static_cast<const nw4r::math::VEC3*>(*g->getPosVector());
                        sprintf(buf, "pic_point%d", g->mObjectId);
                        break;
                    }
                }
            }
            break;
        }
        case 4: {
            u32 found = 0;
            reslist<cf::CfObject*>* glist = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
                cf::CfObject* g = *it;
                if (type == g->mDataIndex) {
                    vec = *static_cast<const nw4r::math::VEC3*>(*g->getPosVector());
                    sprintf(buf, "pic_npc%d", g->mObjectId);
                    found = 1;
                    break;
                }
            }
            if (!found) {
                // Fallback: resolve the landmark file entry and check whether
                // it is flagged for display on the current world.
                BdatHeader* fp = CBdat::getFP("landmarklist");
                u16 id2 = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", type);
                u8 w = BdatGetU8Direct(fp, "mapID", id2);
                if (w != gCurFldMapRow) break;
                if (getGameFlag(id2 + FLAG_LANDMARK) == 0) break;

                if (IsLandmarkInScenario(fp, id2)) break;

                getLandmarkPos(vec, id2);
                sprintf(buf, "pic_npc%d", type);
            }
            break;
        }
        case 5: {
            u32 found = 0;
            reslist<cf::CfObject*>* glist = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
                cf::CfObject* g = *it;
                if (type == g->mDataIndex) {
                    vec = *static_cast<const nw4r::math::VEC3*>(*g->getPosVector());
                    sprintf(buf, "pic_npc%d", g->mObjectId);
                    found = 1;
                    break;
                }
            }
            if (!found) {
                BdatHeader* fp = CBdat::getFP("landmarklist");
                u16 id2 = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", type);
                u8 w = BdatGetU8Direct(fp, "mapID", id2);
                if (w != gCurFldMapRow) break;
                if (getGameFlag(id2 + FLAG_LANDMARK) == 0) break;

                if (IsLandmarkInScenario(fp, id2)) break;

                getLandmarkPos(vec, id2);
                sprintf(buf, "pic_npc%d", type);
            }
            break;
        }
    }
    }

    // The marker is only placed when its name was formatted and its floor is
    // the current map row (first floor above the marker's height).
    if (buf[0] != 0) {
        f32 y = vec.y;
        found = 0;
        count = (u8)CBdat::getMaxRow(spFloorDataTable);
        for (j = 1; j <= count; j++) {
            s16 h = BdatGetS16Direct(spFloorDataTable, "height", j);
            if ((f32)h > y) {
                if (j == mFloorId) found = 1;
                break;
            }
        }
        if (found) {
            // Map the marker position onto the floor-map pane coordinates.
            s16 vx = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
            s16 vy = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
            nw4r::math::VEC3 origin(vx, vy, 0.0f);
            f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
            rate *= 0.1f;
            nw4r::math::VEC3 mapPos = ProjectToMapPane(vec, origin, rate);

            nw4r::lyt::Pane* pic = CreateMarkerPicture(7, mapPos.x, mapPos.y, -1, "pic_scene");
            nw4r::lyt::Pane* pane = this->pane->FindPaneByName("ico_scene", true);
            pane->AppendChild(pic);
        }
    }
}

// name-guess: CFloorMapMarkerLayout::isOnFloor. Whether a height lies on the floor that is shown. Not in the retail
// image; PlacePlayerMarker and PlacePlayerMarkerScaled hold the same code with the variables of an inline call.
bool CFloorMapMarkerLayout::isOnFloor(f32 y) {
    bool found = false;
    u8 count = CBdat::getMaxRow(spFloorDataTable);
    for (u8 i = 1; i <= count; i++) {
        if (BdatGetS16Direct(spFloorDataTable, "height", i) > y) {
            if (i == mFloorId) found = true;
            break;
        }
    }
    return found;
}

// Places the arrow that shows the direction of the camera, at the player on its floor.
void CFloorMapMarkerLayout::PlacePlayerMarker() {
    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) return;

    const nw4r::math::VEC3* playerPos = *((cf::CfObject*)player)->getPosVector();
    nw4r::math::VEC3 pos = *playerPos;
    if (!isOnFloor(pos.y)) return;

    // Project onto this map's pane coordinates.
    s16 x = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
    s16 y = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
    nw4r::math::VEC3 origin(x, y, 0.0f);
    f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
    rate *= 0.1f;
    nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

    nw4r::lyt::Pane* picPane = CreateMarkerPicture(2, 0.0f, 0.0f, -1, "pic_cam");

    // Stand the camera picture on the holder's origin.
    nw4r::lyt::Size size = picPane->GetSize();
    f32 half = size.height;
    half *= 0.5f;
    picPane->SetTranslate(nw4r::math::VEC3(0.0f, half, 0.0f));

    // Wrapper pane that owns the picture and carries the projected position.
    nw4r::lyt::Pane* holder = FloorMap_CreateNamedPane("ico_rot");

    holder->SetTranslate(mapPos);

    cf::CfCam* mgr = cf::CfGameManager::getInstance()->getCamera();
    if (mgr != NULL) {
        // Turned like the camera, in degrees.
        f32 scale =
            180.0f * mgr->getDir()->y /
            ml::pi;
        holder->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, scale));
    }

    holder->AppendChild(picPane);

    nw4r::lyt::Pane* target = pane->FindPaneByName("ico_cam", true);
    target->AppendChild(holder);
}

// Places the picture of the player on its floor, turned as the player faces.
void CFloorMapMarkerLayout::PlacePlayerMarkerScaled() {
    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == NULL) return;

    const nw4r::math::VEC3* playerPos = *((cf::CfObject*)player)->getPosVector();
    nw4r::math::VEC3 pos = *playerPos;
    if (!isOnFloor(pos.y)) return;

    // Project onto this map's pane coordinates.
    s16 x = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
    s16 y = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
    nw4r::math::VEC3 origin(x, y, 0.0f);
    f32 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
    rate *= 0.1f;
    nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);
    nw4r::lyt::Pane* pic = CreateMarkerPicture(1, mapPos.x, mapPos.y, -1, "pic_pc");
    pane->FindPaneByName("ico_pc", true)->AppendChild(pic);

    // Turn the marker to the player's facing.
    f32 angle = ((cf::CfObject*)player)->getRotY();
    f32 deg = 180.0f + 180.0f * angle / ml::pi;
    pos.x = pos.y = 0.0f;
    pos.z = deg;
    pic->SetRotate(pos);
}

// Position of a pane in the layout. Recursive; the callers have the first levels inline.
nw4r::math::VEC3 CFloorMapMarkerLayout::GetPaneTranslate(nw4r::lyt::Pane* pane) {
    nw4r::math::VEC3 v(0.0f, 0.0f, 0.0f);
    if (mpLayout->GetRootPane() == pane)
        return v;
    if (pane == NULL)
        return v;
    v = pane->GetTranslate();
    v += GetPaneTranslate(pane->GetParent());
    return v;
}

CFloorMapRowLayout::~CFloorMapRowLayout() {}

void CFloorMapRowLayout::SetRowTexPalette(TPLPalette* texPalette, u32 arg3, u32 arg4, u32 arg5) {
    if (texPalette == 0)
        return;
    if (mpLayout == 0)
        return;

    PaneSetTexPaletteByName(mpLayout, "pic_map", texPalette);

    // Tag each row pane: panes within the 8 rows above the current row are
    // shown, the rest are hidden.
    for (u8 i = 1; i <= arg4; i++) {
        char buf[0x20];
        sprintf(buf, "nul_f%02d", i);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(buf, 1);
        if (pane)
            pane->SetVisible(i == arg3);
    }

    // Random visibility for the two special row kinds.
    if (arg5 == 0xC) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("pic_obj00", 1);
        if (pane) {
            pane->SetVisible(getGameFlag(FLAG_SCENARIO) < 0x166);
        }
    } else if (arg5 == 5) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("pic_obj00", 1);
        if (pane) {
            pane->SetVisible(getGameFlag(FLAG_SCENARIO) >= 0x171);
        }
    }
}

CFloorMapBgLayout::~CFloorMapBgLayout() {}

// name-guess: CFloorMapBgLayout::BuildBgLayout. Not in the retail image, since OnFileEvent has it inline; its string
// stands between those of SetRowTexPalette and LoadStageLayout.
void CFloorMapBgLayout::BuildBgLayout() {
    buildLayout(&mpLayout, mpArcResAcc, "mf03_map01_bg.brlyt");
}

CFloorMap::CFloorMap()
    : mArcFile(0), mMapArcFile(0), mMapImageFile(0), mBdatFile(0), mArcResAcc(0), mMapArcResAcc(0),
      mMapImage(0), mLoaded(0), mState(FLOOR_MAP_STATE_NONE), mReady(0), field_43(1),
      mPosX(0.0f), mPosY(0.0f), mScrollStepX(0.0f), mScrollStepY(0.0f), mScrollFrames(0.0f),
      mAskActive(0), mSelectedLandmark(0), mAskCursor(0), mSnapPending(0),
      mScrollBar(0), mAskCur(0), mAskWin(0), mMessageWin(0),
      mCursor(NULL, NULL, 0) {
    mLegendVisible = 0;
    mBufTimer = CFloorMapBufTimer(NULL, 1.0f);

    mScrollBar = CScrollBar(3);
    mAskWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_DOUBLE);
    mMessageWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
}

CFloorMap::~CFloorMap() {}

// Floor-map texture id for a floor row: the "mapimg" column, or "mapimg1" /
// "mapimg2" once the floor's scenario flag and quest flag are reached.
// name-guess: GetFloorMapTplId
static inline u16 GetFloorMapTplId(u8 row) {
    const char* key = NULL;
    u16 sflag = BdatGetU16Direct(spFloorDataTable, "sflag", row);
    u16 qflag = BdatGetU16Direct(spFloorDataTable, "qflag1", row);
    u8 val = BdatGetU8Direct(spFloorDataTable, "val1", row);

    int mode;
    if (sflag != 0 && getGameFlag(FLAG_SCENARIO) >= sflag) {
        if (qflag != 0) {
            if (getGameFlag((u32)qflag + FLAG_QUEST) >= val) {
                mode = 2;
            } else {
                mode = 1;
            }
        } else {
            mode = 1;
        }
    } else {
        if (qflag != 0 && getGameFlag((u32)qflag + FLAG_QUEST) >= val) {
            mode = 1;
        } else {
            mode = 0;
        }
    }

    switch (mode) {
    case 0:
        key = "mapimg";
        break;
    case 1:
        key = "mapimg1";
        break;
    case 2:
        key = "mapimg2";
        break;
    }
    return BdatGetU16Direct(spFloorDataTable, key, row);
}

// name-guess: CFloorMap::LoadStageLayout
void CFloorMap::LoadStageLayout() {
    char path[0x80];
    u8 row;

    row = FindFloorRow();
    mCursor = CFloorMapCursor(&mScrollBar, mArcResAcc, row);
    mCursor.Init();

    // Load the current floor's map texture (row 1 when no floor is found).
    row = FindFloorRow();
    if (row == 0) {
        row = 1;
    }
    sprintf(path, "menu/jp/tpl/%s",
            MakeTplNameSysFile(GetFloorMapTplId(row)));
    mMapImageFile = CDeviceFile::readFile(
        (u32)mtl::MemManager::getHandleMEM2(), path, this, 0, 0);
}

// name-guess: FloorMap_GetFloorLayoutName. Name of the floor layout of a map. Map 1 has none, the two parts of map 16
// share one. Not in the retail image, since OnFileEvent has it inline; its table and strings stand before the archive
// names of LoadMapFiles.
const char* FloorMap_GetFloorLayoutName(u8 mapId) {
    const char* layouts[28] = {
        NULL,
        "mf03_map01_flr0101.brlyt",
        "mf03_map01_flr0201.brlyt",
        "mf03_map01_flr0301.brlyt",
        "mf03_map01_flr0401.brlyt",
        "mf03_map01_flr0402.brlyt",
        "mf03_map01_flr0501.brlyt",
        "mf03_map01_flr0601.brlyt",
        "mf03_map01_flr0701.brlyt",
        "mf03_map01_flr0801.brlyt",
        "mf03_map01_flr0901.brlyt",
        "mf03_map01_flr1001.brlyt",
        "mf03_map01_flr1101.brlyt",
        "mf03_map01_flr1201.brlyt",
        "mf03_map01_flr1202.brlyt",
        "mf03_map01_flr1301.brlyt",
        "mf03_map01_flr1401.brlyt",
        "mf03_map01_flr1501.brlyt",
        "mf03_map01_flr1601.brlyt",
        "mf03_map01_flr1601.brlyt",
        "mf03_map01_flr1701.brlyt",
        "mf03_map01_flr1801.brlyt",
        "mf03_map01_flr1901.brlyt",
        "mf03_map01_flr2001.brlyt",
        "mf03_map01_flr2101.brlyt",
        "mf03_map01_flr2201.brlyt",
        "mf03_map01_flr2301.brlyt",
        "mf03_map01_flr2401.brlyt",
    };
    return layouts[mapId - 1];
}

// name-guess: CFloorMap::LoadMapFiles
void CFloorMap::LoadMapFiles() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mArcFile = CDeviceFile::readFile(handle, "menu/jp/FloorMap.arc", this, 0, 0);
    mBdatFile = CDeviceFile::readCommonArchiveFile(KyoshinHeap::getMenuBdatBuffer(), "/common/jp/bdat_menu_map.bin", this, 0, 0);
    // Per-map floor archive paths, indexed by map id - 1 (map 1 has none;
    // maps 16-1 and 16-2 share floor_ma1601).
    const char* archives[28] = {
        NULL,
        "menu/jp/floor_ma0101.arc",
        "menu/jp/floor_ma0201.arc",
        "menu/jp/floor_ma0301.arc",
        "menu/jp/floor_ma0401.arc",
        "menu/jp/floor_ma0402.arc",
        "menu/jp/floor_ma0501.arc",
        "menu/jp/floor_ma0601.arc",
        "menu/jp/floor_ma0701.arc",
        "menu/jp/floor_ma0801.arc",
        "menu/jp/floor_ma0901.arc",
        "menu/jp/floor_ma1001.arc",
        "menu/jp/floor_ma1101.arc",
        "menu/jp/floor_ma1201.arc",
        "menu/jp/floor_ma1202.arc",
        "menu/jp/floor_ma1301.arc",
        "menu/jp/floor_ma1401.arc",
        "menu/jp/floor_ma1501.arc",
        "menu/jp/floor_ma1601.arc",
        "menu/jp/floor_ma1601.arc",
        "menu/jp/floor_ma1701.arc",
        "menu/jp/floor_ma1801.arc",
        "menu/jp/floor_ma1901.arc",
        "menu/jp/floor_ma2001.arc",
        "menu/jp/floor_ma2101.arc",
        "menu/jp/floor_ma2201.arc",
        "menu/jp/floor_ma2301.arc",
        "menu/jp/floor_ma2401.arc",
    };
    handle = mtl::MemManager::getHandleMEM2();
    u8 idx = sCurrentMapId;
    mMapArcFile = CDeviceFile::readFile(handle, archives[idx - 1], this, 0, 0);
    mScrollBar.loadLayoutArc();
    CSysWin* sysWin = &mAskWin;
    sysWin->loadSystemArc();
    sysWin = &mMessageWin;
    sysWin->loadSystemArc();
}

// name-guess: CFloorMap::UpdateFrame
void CFloorMap::UpdateFrame() {
    CFloorMap* p = this;
    if (!p->mLoaded) return;
    if (!p->mState) return;

    // The picture of the previous floor is freed a frame late.
    TPLPalette* buf = p->mBufTimer.mpBuf;
    if (buf != 0) {
        f32 t = p->mBufTimer.mTimer - 1.0f;
        p->mBufTimer.mTimer = t;
        if (t < 0.0f) {
            if (buf != 0) {
                mtl::MemManager::deallocate(buf);
                p->mBufTimer.mpBuf = 0;
            }
        }
    }

    if ((s32)p->mState == FLOOR_MAP_STATE_SCROLLING) {
        p->mPosX -= p->mScrollStepX;
        p->mPosY -= p->mScrollStepY;
        nw4r::math::VEC3 trans(p->mPosX, p->mPosY, 0.0f);
        p->mBgLayout.SetTranslate(trans);
        p->mRowLayout.SetTranslate(trans);
        p->mMarkerLayout.SetTranslate(trans);
        p->mLayoutBlock.SetTranslate(trans);

        f32 t = p->mScrollFrames - 1.0f;
        p->mScrollFrames = t;
        if (t <= 0.0f) p->mState = FLOOR_MAP_STATE_IDLE;
    }

    p->mScrollBar.UpdateDispatch();
    p->mAskCur.Update();
    p->mAskWin.dispatchPhase();
    p->mMessageWin.dispatchPhase();

    if (p->mBgLayout.mpLayout != 0) (p->mBgLayout.mpLayout)->Animate(0);
    if (p->mRowLayout.mpLayout != 0) (p->mRowLayout.mpLayout)->Animate(0);
    if (p->mMarkerLayout.mpLayout != 0) (p->mMarkerLayout.mpLayout)->Animate(0);

    // Only the area names of the floor shown.
    if (p->mLayoutBlock.slots[0].layout != 0) {
        for (u8 i = 0; i < p->mLayoutBlock.count; i++) {
            bool found = false;
            f32 y = p->mLayoutBlock.slots[i].posY;

            u8 count = (u8)CBdat::getMaxRow(spFloorDataTable);
            for (u8 j = 1; j <= count; j++) {
                s16 hv = BdatGetS16Direct(spFloorDataTable, "height", j);
                if ((f32)(s16)(u32)hv > y) {
                    if (j == p->mLayoutBlock.curFloor) found = true;
                    break;
                }
            }

            p->mLayoutBlock.slots[i].layout->GetRootPane()->SetVisible(found);
            ((nw4r::lyt::Layout*)p->mLayoutBlock.slots[i].layout)->Animate(0);
        }
    }

    if (p->mCursor.mpLayout != 0) {
        p->mCursor.mpLayout->Animate(0);

        if (p->mCursor.mFloorCur.mpLayout != 0 && p->mCursor.mFloorCur.mVisible != 0) {
            switch (p->mCursor.mFloorCur.mActive) {
            case CFloorCur::FLOOR_CUR_ANIM_PRIMARY:
                advanceAnimTransform(p->mCursor.mFloorCur.mAnimLoop, 1.0f);
                break;
            case CFloorCur::FLOOR_CUR_ANIM_TRANSITION:
                if (advanceAnimTransform(p->mCursor.mFloorCur.mAnimOn, 1.0f)) {
                    p->mCursor.mFloorCur.mpLayout->SetAnimationEnable(p->mCursor.mFloorCur.mAnimOn, false);
                    p->mCursor.mFloorCur.mpLayout->SetAnimationEnable(p->mCursor.mFloorCur.mAnimLoop, true);
                    p->mCursor.mFloorCur.mAnimLoop->SetFrame(0.0f);
                    p->mCursor.mFloorCur.mActive = CFloorCur::FLOOR_CUR_ANIM_PRIMARY;
                }
                break;
            }
            p->mCursor.mFloorCur.mpLayout->Animate(0);
        }

        if (p->mCursor.mPlayerFloorId != 0 && p->mCursor.mFloorMarker.mpLayout != 0 && p->mCursor.mFloorMarker.mVisible != 0) {
            switch (p->mCursor.mFloorMarker.mActive) {
            case CFloorCur::FLOOR_CUR_ANIM_PRIMARY:
                advanceAnimTransform(p->mCursor.mFloorMarker.mAnimLoop, 1.0f);
                break;
            case CFloorCur::FLOOR_CUR_ANIM_TRANSITION:
                if (advanceAnimTransform(p->mCursor.mFloorMarker.mAnimOn, 1.0f)) {
                    p->mCursor.mFloorMarker.mpLayout->SetAnimationEnable(p->mCursor.mFloorMarker.mAnimOn, false);
                    p->mCursor.mFloorMarker.mpLayout->SetAnimationEnable(p->mCursor.mFloorMarker.mAnimLoop, true);
                    p->mCursor.mFloorMarker.mAnimLoop->SetFrame(0.0f);
                    p->mCursor.mFloorMarker.mActive = CFloorCur::FLOOR_CUR_ANIM_PRIMARY;
                }
                break;
            }
            p->mCursor.mFloorMarker.mpLayout->Animate(0);
        }

        s8 fi = p->mCursor.mFloorIndex;
        if (p->mCursor.mEntries[fi].mRowCount != 0 && p->mCursor.mLandCur.mpLayout != 0 && p->mCursor.mLandCur.mVisible != 0) {
            switch (p->mCursor.mLandCur.mActive) {
            case CFloorCur::FLOOR_CUR_ANIM_PRIMARY:
                advanceAnimTransform(p->mCursor.mLandCur.mAnimLoop, 1.0f);
                break;
            case CFloorCur::FLOOR_CUR_ANIM_TRANSITION:
                if (advanceAnimTransform(p->mCursor.mLandCur.mAnimOn, 1.0f)) {
                    p->mCursor.mLandCur.mpLayout->SetAnimationEnable(p->mCursor.mLandCur.mAnimOn, false);
                    p->mCursor.mLandCur.mpLayout->SetAnimationEnable(p->mCursor.mLandCur.mAnimLoop, true);
                    p->mCursor.mLandCur.mAnimLoop->SetFrame(0.0f);
                    p->mCursor.mLandCur.mActive = CFloorCur::FLOOR_CUR_ANIM_PRIMARY;
                }
                break;
            }
            p->mCursor.mLandCur.mpLayout->Animate(0);
        }

        if (p->mCursor.mTargetCur.mpLayout != 0 && p->mCursor.mTargetCur.mVisible != 0) {
            switch (p->mCursor.mTargetCur.mActive) {
            case CFloorCur::FLOOR_CUR_ANIM_PRIMARY:
                advanceAnimTransform(p->mCursor.mTargetCur.mAnimLoop, 1.0f);
                break;
            case CFloorCur::FLOOR_CUR_ANIM_TRANSITION:
                if (advanceAnimTransform(p->mCursor.mTargetCur.mAnimOn, 1.0f)) {
                    p->mCursor.mTargetCur.mpLayout->SetAnimationEnable(p->mCursor.mTargetCur.mAnimOn, false);
                    p->mCursor.mTargetCur.mpLayout->SetAnimationEnable(p->mCursor.mTargetCur.mAnimLoop, true);
                    p->mCursor.mTargetCur.mAnimLoop->SetFrame(0.0f);
                    p->mCursor.mTargetCur.mActive = CFloorCur::FLOOR_CUR_ANIM_PRIMARY;
                }
                break;
            }
            p->mCursor.mTargetCur.mpLayout->Animate(0);
        }
    }

    if (p->mLegendVisible != 0 && p->mBaseLayout.mpLayout != 0) {
        (p->mBaseLayout.mpLayout)->Animate(0);
    }
}

// name-guess: CFloorMap::Draw
void CFloorMap::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    CFloorMap* p = this;
    if (!p->mLoaded) return;
    if (!p->mState) return;
    if (p->mBgLayout.mpLayout)
        drawLayout(p->mBgLayout.mpLayout, drawInfo, 0, 1);
    if (p->mRowLayout.mpLayout)
        drawLayout(p->mRowLayout.mpLayout, drawInfo, 0, 1);
    if (p->mMarkerLayout.mpLayout)
        drawLayout(p->mMarkerLayout.mpLayout, drawInfo, 0, 1);
    if (p->mLayoutBlock.slots[0].layout) {
        for (u8 i = 0; i < p->mLayoutBlock.count; i++) {
            drawLayout(p->mLayoutBlock.slots[i].layout, drawInfo, 0, 1);
        }
    }
    if (!p->mCursor.mListVisible) goto draw_331c;
    if (!p->mCursor.mpLayout) goto after_331c;
    {
        drawLayout(p->mCursor.mpLayout, drawInfo, 0, 1);
        if (p->mCursor.mFloorCur.mpLayout && p->mCursor.mFloorCur.mVisible)
            drawLayout(p->mCursor.mFloorCur.mpLayout, drawInfo, 0, 1);
        if (p->mCursor.mPlayerFloorId && p->mCursor.mFloorMarker.mpLayout && p->mCursor.mFloorMarker.mVisible)
            drawLayout(p->mCursor.mFloorMarker.mpLayout, drawInfo, 0, 1);
        if (p->mCursor.mCursorRow >= 0) {
            int cond;
            if (!p->mCursor.mFloorCur.mpLayout) {
                cond = 0;
            } else {
                nw4r::lyt::Pane* result =
                    p->mCursor.mFloorCur.mpLayout->GetRootPane()
                        ->FindPaneByName("nul_arw00", 1);
                cond = result->IsVisible() ? 1 : 0;
            }
            if (!cond) {
                s8 idx = p->mCursor.mFloorIndex;
                if (p->mCursor.mEntries[idx].mRowCount) {
                    if (p->mCursor.mLandCur.mpLayout && p->mCursor.mLandCur.mVisible)
                        drawLayout(p->mCursor.mLandCur.mpLayout, drawInfo, 0, 1);
                }
            }
        }
    }
draw_331c:
    if (p->mCursor.mTargetCur.mpLayout && p->mCursor.mTargetCur.mVisible)
        drawLayout(p->mCursor.mTargetCur.mpLayout, drawInfo, 0, 1);
after_331c:
    if (p->mCursor.mListVisible)
        p->mScrollBar.draw(drawInfo);
    if (p->mLegendVisible && p->mBaseLayout.mpLayout)
        drawLayout(p->mBaseLayout.mpLayout, drawInfo, 0, 1);
    p->mAskWin.drawLayout(drawInfo);
    p->mMessageWin.drawLayout(drawInfo);
    if (p->mAskCursor >= 0)
        p->mAskCur.DrawLayout(drawInfo);
}

// name-guess: CFloorMap::Teardown
void CFloorMap::Teardown() {
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mMapArcFile);
    closeFileHandle(&mMapImageFile);

    if (mLoaded) {
        mLoaded = 0;
        mReady = 0;
        CDeviceVI::waitForDrawDone();

        if (mBufTimer.mpBuf != NULL) {
            DELETE_OBJ(mBufTimer.mpBuf);
        }
        if (mMapImage != 0) {
            mtl::MemManager::deallocate(mMapImage);
            mMapImage = 0;
        }

        releaseArcResourceAccessor(mArcResAcc);
        releaseArcResourceAccessor(mMapArcResAcc);
        mMemRegion.deleteRegion();
        mMapMemRegion.deleteRegion();

        mScrollBar.Teardown();
        mAskCur.cleanup();
        mAskWin.termLayout();
        mMessageWin.termLayout();

        if (mBgLayout.mpLayout != 0) {
            delete mBgLayout.mpLayout;
            mBgLayout.mpLayout = 0;
        }
        if (mRowLayout.mpLayout != 0) {
            delete mRowLayout.mpLayout;
            mRowLayout.mpLayout = 0;
        }

        mMarkerLayout.ReleaseMarkers();

        mLayoutBlock.Release();

        if (mCursor.mpLayout != 0) {
            delete mCursor.mpLayout;
            mCursor.mpLayout = 0;
        }
        if (mCursor.mFloorCur.mpLayout != 0) {
            delete mCursor.mFloorCur.mpLayout;
            mCursor.mFloorCur.mpLayout = 0;
        }
        if (mCursor.mFloorMarker.mpLayout != 0) {
            delete mCursor.mFloorMarker.mpLayout;
            mCursor.mFloorMarker.mpLayout = 0;
        }
        if (mCursor.mLandCur.mpLayout != 0) {
            delete mCursor.mLandCur.mpLayout;
            mCursor.mLandCur.mpLayout = 0;
        }
        if (mCursor.mTargetCur.mpLayout != 0) {
            delete mCursor.mTargetCur.mpLayout;
            mCursor.mTargetCur.mpLayout = 0;
        }
        if (mBaseLayout.mpLayout != 0) {
            delete mBaseLayout.mpLayout;
            mBaseLayout.mpLayout = 0;
        }
    }
}

// name-guess: CFloorMap::IsReady
int CFloorMap::IsReady() {
    if (mScrollBar.isVisible()) {
        return mReady;
    }
    return 0;
}
int CFloorMap::IsLoaded() { return mLoaded; }

// name-guess: CFloorMap::ShowPrevFloor. Past the first floor comes the last.
void CFloorMap::ShowPrevFloor() {
    CFloorMap* p = this;
    if (!p->mCursor.mListVisible) return;
    if (p->mAskActive) return;
    if (p->mAskWin.isOpened()) return;
    if (p->mMessageWin.isOpened()) return;

    // Step the floor index back, wrapping round to the last floor.
    p->mCursor.mFloorIndex--;
    if (p->mCursor.mFloorIndex < 0) {
        p->mCursor.mFloorIndex = p->mCursor.mFloorCount - 1;
    }

    p->mCursor.mCursorRow = -1;
    p->mCursor.mTopRow = 0;

    p->mCursor.UpdateFloorCur();
    p->mCursor.RefreshCursorRows();

    if (p->mCursor.mpScrollBar) {
        nw4r::math::VEC3 vec(-120.0f, -50.0f, 0.0f);
        p->mCursor.mpScrollBar->InitRootPane(&vec);
        p->mCursor.mpScrollBar->UpdateThumb(5, p->mCursor.mEntries[p->mCursor.mFloorIndex].mRowCount);
        p->mCursor.mpScrollBar->PlaceThumb(0);
    }

    p->mCursor.mFloorCur.mpLayout->SetAnimationEnable(p->mCursor.mFloorCur.mAnimLoop, false);
    p->mCursor.mFloorCur.mpLayout->SetAnimationEnable(p->mCursor.mFloorCur.mAnimOn, true);
    p->mCursor.mFloorCur.mActive = CFloorCur::FLOOR_CUR_ANIM_TRANSITION;
    closeFileHandle(&p->mMapImageFile);

    u8 row = p->mCursor.GetCurFloorId();
    if (row == 0) row = 1;

    char fname[0x80];
    sprintf(fname, "menu/jp/tpl/%s", MakeTplNameSysFile(GetFloorMapTplId(row)));
    p->mMapImageFile = CDeviceFile::readFile((u32)mtl::MemManager::getHandleMEM2(), fname, p, 0, 0);
    playUISound(0xA);
}

// name-guess: CFloorMap::ShowNextFloor. Past the last floor comes the first.
void CFloorMap::ShowNextFloor() {
    CFloorMap* p = this;
    if (!p->mCursor.mListVisible) return;
    if (p->mAskActive) return;
    if (p->mAskWin.isOpened()) return;
    if (p->mMessageWin.isOpened()) return;

    // Advance the floor index, wrapping back to the first floor.
    p->mCursor.mFloorIndex++;
    if (p->mCursor.mFloorIndex >= p->mCursor.mFloorCount) {
        p->mCursor.mFloorIndex = 0;
    }

    p->mCursor.mCursorRow = -1;
    p->mCursor.mTopRow = 0;

    p->mCursor.UpdateFloorCur();
    p->mCursor.RefreshCursorRows();

    if (p->mCursor.mpScrollBar) {
        nw4r::math::VEC3 vec(-120.0f, -50.0f, 0.0f);
        p->mCursor.mpScrollBar->InitRootPane(&vec);
        p->mCursor.mpScrollBar->UpdateThumb(5, p->mCursor.mEntries[p->mCursor.mFloorIndex].mRowCount);
        p->mCursor.mpScrollBar->PlaceThumb(0);
    }

    p->mCursor.mFloorCur.mpLayout->SetAnimationEnable(p->mCursor.mFloorCur.mAnimLoop, false);
    p->mCursor.mFloorCur.mpLayout->SetAnimationEnable(p->mCursor.mFloorCur.mAnimOn, true);
    p->mCursor.mFloorCur.mActive = CFloorCur::FLOOR_CUR_ANIM_TRANSITION;
    closeFileHandle(&p->mMapImageFile);

    u8 row = p->mCursor.GetCurFloorId();
    if (row == 0) row = 1;

    char fname[0x80];
    sprintf(fname, "menu/jp/tpl/%s", MakeTplNameSysFile(GetFloorMapTplId(row)));
    p->mMapImageFile = CDeviceFile::readFile((u32)mtl::MemManager::getHandleMEM2(), fname, p, 0, 0);
    playUISound(0xA);
}

// name-guess: MoveAskCursor. Puts the cursor on the answer mAskCursor.
void CFloorMap::MoveAskCursor() {
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mAskWin, mAskCursor);
    mAskCur.setRootPaneTranslate(&pos);
}

// name-guess: GetLandPos. Map position of the "pic_land%d" marker pane for
// a row id: its parent-chain translate, x scaled by the "nul_proportion"
// pane, offset by the layout root's translate.
nw4r::math::VEC3 CFloorMapMarkerLayout::GetLandPos(u16 id) {
    nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);
    char buf[0x20];
    sprintf(buf, "pic_land%d", id);
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    if (pane != NULL) {
        pos = GetPaneTranslate(pane);
        nw4r::lyt::Pane* scalePane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        pos.x *= scalePane->GetScale().x;
        pos += mpLayout->GetRootPane()->GetTranslate();
    }
    return pos;
}

// name-guess: CFloorMap::CursorUp. Moves between the answers, or up in the list and the map to that landmark.
void CFloorMap::CursorUp() {
    if (mMapImageFile) return;
    if (!mCursor.mListVisible) return;
    if (mMessageWin.isOpened()) return;

    if (mAskActive) {
        if (!mAskWin.isIdle()) return;

        mAskCursor--;
        if (mAskCursor < 0) mAskCursor = 1;

        MoveAskCursor();
        playUISound(1);
        return;
    }

    if (!mCursor.mEntries[mCursor.mFloorIndex].mRowCount) return;

    mCursor.CursorUp();

    nw4r::math::VEC3 pos = mMarkerLayout.GetLandPos(mCursor.GetCurRowId());

    StartScroll(pos, 10.0f);
    playUISound(1);
}

// name-guess: CFloorMap::CursorDown. Moves between the answers, or down in the list and the map to that landmark.
void CFloorMap::CursorDown() {
    if (mMapImageFile) return;
    if (!mCursor.mListVisible) return;
    if (mMessageWin.isOpened()) return;

    if (mAskActive) {
        if (!mAskWin.isIdle()) return;

        mAskCursor++;
        if (mAskCursor >= 2) mAskCursor = 0;

        MoveAskCursor();
        playUISound(1);
        return;
    }

    if (!mCursor.mEntries[mCursor.mFloorIndex].mRowCount) return;

    mCursor.CursorDown();

    nw4r::math::VEC3 pos = mMarkerLayout.GetLandPos(mCursor.GetCurRowId());

    StartScroll(pos, 10.0f);
    playUISound(1);
}

// name-guess: CFloorMap::CursorPageUp. Moves the map to the landmark as well.
void CFloorMap::CursorPageUp() {
    if (mMapImageFile) return;
    if (!mCursor.mListVisible) return;
    if (mMessageWin.isOpened()) return;
    if (mAskActive) return;
    if (!mCursor.mEntries[mCursor.mFloorIndex].mRowCount) return;
    mCursor.CursorPageUp();
    nw4r::math::VEC3 pos = mMarkerLayout.GetLandPos(mCursor.GetCurRowId());
    StartScroll(pos, 10.0f);
    playUISound(1);
}

// name-guess: CFloorMap::CursorPageDown. Moves the map to the landmark as well.
void CFloorMap::CursorPageDown() {
    if (mMapImageFile) return;
    if (!mCursor.mListVisible) return;
    if (mMessageWin.isOpened()) return;
    if (mAskActive) return;
    if (!mCursor.mEntries[mCursor.mFloorIndex].mRowCount) return;
    mCursor.CursorPageDown();
    nw4r::math::VEC3 pos = mMarkerLayout.GetLandPos(mCursor.GetCurRowId());
    StartScroll(pos, 10.0f);
    playUISound(1);
}

// name-guess: CFloorMap::ScrollDown. The cursor follows to the landmark in the middle.
void CFloorMap::ScrollDown() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    f32 min = -784.0f;
    f32 y = mPosY - 7.2f;
    mPosY = y;
    if (y <= min) mPosY = min;
    SetLayoutTranslate();
    u32 v = mMarkerLayout.PickMarkerRow();
    mCursor.SetCursorState((u16)v);
    mSnapPending = 1;
}

// name-guess: CFloorMap::ScrollUp
void CFloorMap::ScrollUp() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    f32 max = 784.0f;
    mPosY += 7.2f;
    if (mPosY >= max) mPosY = max;
    SetLayoutTranslate();
    u32 v = mMarkerLayout.PickMarkerRow();
    mCursor.SetCursorState((u16)v);
    mSnapPending = 1;
}

// name-guess: CFloorMap::ScrollRight
void CFloorMap::ScrollRight() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    f32 sx = mBgLayout.GetLayout()->GetRootPane()->FindPaneByName("nul_proportion", 1)->GetScale().x;
    f32 right = 2048.0f * sx - 640.0f;
    f32 limit = 0.5f * right;
    mPosX += 7.2f;
    if (mPosX >= limit) mPosX = limit;

    SetLayoutTranslate();

    u32 v = mMarkerLayout.PickMarkerRow();
    mCursor.SetCursorState((u16)v);
    mSnapPending = 1;
}

// name-guess: CFloorMap::ScrollLeft
void CFloorMap::ScrollLeft() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    f32 sx = mBgLayout.GetLayout()->GetRootPane()->FindPaneByName("nul_proportion", 1)->GetScale().x;
    f32 right = 2048.0f * sx - 640.0f;
    f32 limit = -1.0f * (0.5f * right);
    mPosX -= 7.2f;
    if (mPosX <= limit) mPosX = limit;

    SetLayoutTranslate();

    u32 v = mMarkerLayout.PickMarkerRow();
    mCursor.SetCursorState((u16)v);
    mSnapPending = 1;
}

// name-guess: CFloorMap::OpenRowWindow. Confirm: closes the message, takes the answer, or asks whether to go to the
// landmark under the cursor.
void CFloorMap::OpenRowWindow() {
    if (!mCursor.GetCurFloorRowCount()) return;
    if (!mAskWin.isIdle()) return;

    if (mMessageWin.isOpened()) {
        if (!mMessageWin.isIdle()) return;
        mMessageWin.advancePhase3();
        return;
    }

    if (mAskActive) {
        if (mAskCursor == 0) {
            mSelectedLandmark = mCursor.GetCurRowId();
            playUISound(0x1D);
        } else {
            playUISound(6);
        }
        mAskCur.SetVisible(0);
        mAskWin.advancePhase3();
        mAskActive = 0;
        return;
    }

    u16 rowId = mCursor.GetCurRowId();
    if (!rowId) return;

    if (mCursor.GetCurRowFlag()) {
        // The landmark cannot be reached now: the message depends on the scenario.
        u16 nameIdx = 0x16;
        if (sCurrentMapId == 0xD) {
            u16 scenario = (u16)getGameFlag(FLAG_SCENARIO);
            if (0x171 <= scenario && scenario <= 0x194) nameIdx = 0x15;
        } else if (sCurrentMapId == 0x17) {
            u16 scenario = (u16)getGameFlag(FLAG_SCENARIO);
            if (0x15F <= scenario && scenario <= 0x16A) nameIdx = 0x15;
        } else if (sCurrentMapId == 0x18) {
            u16 scenario = (u16)getGameFlag(FLAG_SCENARIO);
            if (0x15F <= scenario && scenario <= 0x16A) nameIdx = 0x15;
        }
        if (getGimmickGlobal()->mFlags & 0x48000) nameIdx = 0x15;

        char* name = BdatTouchStringCell("MNU_sysmes", "name", nameIdx);
        mMessageWin.setKindContent(name, 0);
        mMessageWin.applyKind(1);
        mMessageWin.openPhase1();
        playUISound(5);
        return;
    }

    if (getGameFlag(0x3212)) {
        char* name = BdatTouchStringCell("MNU_sysmes", "name", 0x15);
        mMessageWin.setKindContent(name, 0);
        mMessageWin.applyKind(1);
        mMessageWin.openPhase1();
        playUISound(5);
        return;
    }

    char* nRow = BdatTouchStringCell("landmarklist", "name", rowId);
    char* nCap1 = BdatTouchStringCell("MNU_map", "name", 7);
    char* nCap2 = BdatTouchStringCell("MNU_map", "name", 8);
    char* nCap3 = BdatTouchStringCell("MNU_map", "name", 9);
    mAskWin.setKindContent(nCap1, nRow);
    mAskWin.setTwoTextValues(nCap2, nCap3);
    mAskWin.applyKind(0);
    mAskWin.openPhase1();
    mAskCursor = 0;
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mAskWin, 0);
    mAskCur.setRootPaneTranslate(&pos);
    mAskCur.SetVisible(1);
    mAskActive = 1;
    mCursor.mListVisible = 1;
    playUISound(3);
}

// Selects the floor table of a map; maps 19 and 20 share one, 0 and 1 have none.
void CFloorMap::SetMapTable(u8 id) {
    (void)this;
    sCurrentMapId = id;
    switch (id) {
    case 2:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0101"); break;
    case 3:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0201"); break;
    case 4:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0301"); break;
    case 5:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0401"); break;
    case 6:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0402"); break;
    case 7:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0501"); break;
    case 8:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0601"); break;
    case 9:  spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0701"); break;
    case 10: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0801"); break;
    case 11: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist0901"); break;
    case 12: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1001"); break;
    case 13: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1101"); break;
    case 14: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1201"); break;
    case 15: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1202"); break;
    case 16: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1301"); break;
    case 17: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1401"); break;
    case 18: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1501"); break;
    // Maps 19 and 20 are separate cases with the same table.
    case 19: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1601"); break;
    case 20: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1601"); break;
    case 21: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1701"); break;
    case 22: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1801"); break;
    case 23: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist1901"); break;
    case 24: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist2001"); break;
    case 25: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist2101"); break;
    case 26: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist2201"); break;
    case 27: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist2301"); break;
    case 28: spFloorDataTable = CBdat::getInstance()->getFP("minimaplist2401"); break;
    default:
        spFloorDataTable = 0;
        break;
    }
}

// name-guess: CFloorMap::IsScrolling
u32 CFloorMap::IsScrolling() {
    return mState == FLOOR_MAP_STATE_SCROLLING;
}

// name-guess: CFloorMap::GetSelectedLandmark
u16 CFloorMap::GetSelectedLandmark() { return mSelectedLandmark; }

int CFloorMap::IsAskActive() { return mAskActive; }

// name-guess: CFloorMap::CancelAsk
void CFloorMap::CancelAsk() {
    if (mAskActive && mAskWin.isIdle()) {
        mAskCur.SetVisible(0);
        mAskWin.advancePhase3();
        mAskActive = 0;
        playUISound(6);
    }
}

// name-guess: CFloorMap::SetFloorArrowVisible
void CFloorMap::SetFloorArrowVisible(bool visible) {
    nw4r::lyt::Layout* ptr = mCursor.mFloorCur.mpLayout;
    if (!ptr) return;
    nw4r::lyt::Pane* result =
        ptr->GetRootPane()->FindPaneByName(
        "nul_arw00", 1);
    result->SetVisible(visible);
}

// name-guess: CFloorMap::GetBdatMaxRow
u8 CFloorMap::GetBdatMaxRow() {
    return (unsigned char)CBdat::getMaxRow(spFloorDataTable);
}

// name-guess: CFloorMap::ToggleList
void CFloorMap::ToggleList() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    mCursor.mListVisible = !mCursor.mListVisible;
}

// name-guess: CFloorMap::IsListActive
int CFloorMap::IsListActive() {
    if (mAskActive) return 0;
    return mCursor.mListVisible;
}

// name-guess: CFloorMap::IsListVisible
int CFloorMap::IsListVisible() { return mCursor.mListVisible; }

// name-guess: CFloorMap::HasCursorRow. Whether a landmark is under the cursor.
u32 CFloorMap::HasCursorRow() {
    return mCursor.GetCurRowId() != 0;
}

// name-guess: CFloorMap::ToggleLegend
void CFloorMap::ToggleLegend() {
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    mLegendVisible = !mLegendVisible;
}

// name-guess: CFloorMap::IsSysWinBusy
u32 CFloorMap::IsSysWinBusy() {
    if (mAskWin.isOpened()) return 1;
    return mMessageWin.isOpened();
}

// name-guess: CFloorMap::MoveToCursorRow. After moving the map by hand, moves it to the landmark under the cursor.
void CFloorMap::MoveToCursorRow() {
    if (!mSnapPending) return;
    mSnapPending = 0;
    if (mMapImageFile) return;
    if (mState != FLOOR_MAP_STATE_IDLE) return;
    if (!mCursor.mListVisible) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mAskActive) return;
    if (!mCursor.mEntries[mCursor.mFloorIndex].mRowCount) return;
    u16 rowId = mCursor.GetCurRowId();
    if (!rowId) return;
    nw4r::math::VEC3 pos = mMarkerLayout.GetLandPos(rowId);
    StartScroll(pos, 2.0f);
}

// Floor of the player, or, on another map, of its first landmark: the first one whose height is above the
// position. 0 when there is none.
u8 CFloorMap::FindFloorRow() {
    u8 curMap = sCurrentMapId;
    u8 result = 0;
    if ((u8)gCurFldMapRow == curMap) {
        if (spFloorDataTable != 0) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != NULL) {
                int count = CBdat::getMaxRow(spFloorDataTable);
                for (u8 i = 1; i <= count; i++) {
                    s16 val = BdatGetS16Direct(spFloorDataTable, "height", i);
                    f32 y = ((cf::CfObject*)player)->getPosVector()->y;
                    if ((f32)val > y) {
                        result = i;
                        break;
                    }
                }
            }
        }
    } else {
        if (spFloorDataTable != 0) {
            u16 rowId = sMapIdToBdatRow[curMap];
            if (rowId != 0) {
                ml::CVec3 pos;
                ml::CVec3 tmp;
                cf::CfBdat::getPosXYZ(tmp, rowId);
                pos = tmp;
                int count = CBdat::getMaxRow(spFloorDataTable);
                for (u8 i = 1; i <= count; i++) {
                    s16 val = BdatGetS16Direct(spFloorDataTable, "height", i);
                    if ((f32)val > pos.y) {
                        result = i;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

// name-guess: CFloorMap::UpdateMapView. Once every file has arrived, centres the map on the player and places the cursor.
inline void CFloorMap::UpdateMapView() {
    if (mArcResAcc != 0 && mMapArcResAcc != 0 && mBdatFile == 0) {
        if (FindFloorRow()) {
            nw4r::math::VEC3 cur = mMarkerLayout.ResolveMapPos();
            mPosX -= cur.x;
            mPosY -= cur.y;
        }
        SetLayoutTranslate();
        u32 v = mMarkerLayout.PickMarkerRow();
        mCursor.SetCursorState((u16)v);
        mReady = 1;
        mLoaded = 1;
        mState = FLOOR_MAP_STATE_IDLE;
    }
}

bool CFloorMap::OnFileEvent(CEventFile* event) {
    CFileHandle* handle = event->mFileHandle;

    if (mArcFile == handle) {
        int mem2 = (int)mtl::MemManager::getHandleMEM2();
        (&mMemRegion)
            ->createRegion(mem2, 0x80000, "CFloorMapLyt", 0);
        CLayoutRegionScope guard(&mMemRegion);

        CFileHandle* file = mArcFile;
        void* data = file->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");

        mBgLayout.mpLayout = 0;
        mBgLayout.mpArcResAcc = mArcResAcc;
        mBgLayout.BuildBgLayout();

        mMarkerLayout.mpLayout = 0;
        mMarkerLayout.mpArcResAcc = mArcResAcc;
        mMarkerLayout.pane = NULL;
        mMarkerLayout.mFloorId = 0;
        mMarkerLayout.BuildMarkerLayout();

        mLayoutBlock = CFloorMapLayoutBlock(mArcResAcc);
        mLayoutBlock.RefreshLayoutBlock();

        mBaseLayout.SetAccessor(mArcResAcc);
        mLegendVisible = 0;
        mBaseLayout.BuildLayoutBaseArc();

        mAskCur = CCur18(CUICfManager::getArcResourceAccessor());
        mAskCur.initLayout();

        UpdateMapView();

        mArcFile = 0;
        mMemRegion.validateHeap();
        return 1;
    }

    if (mMapArcFile == handle) {
        int mem2 = (int)mtl::MemManager::getHandleMEM2();
        (&mMapMemRegion)
            ->createRegion(mem2, 0x14000, "CFloorMapMap", 0);
        // The original guards the wrong region here: it should be mMapMemRegion.
        CLayoutRegionScope guard(&mMemRegion);

        CFileHandle* file = mMapArcFile;
        void* data = file->getData();
        mtl::MemManager::setMemInitFlag(false);

        mMapArcResAcc = CLibLayout::createArcResourceAccessor();
        mMapArcResAcc->Attach(data, "arc");

        mRowLayout.mpLayout = 0;
        mRowLayout.mpArcResAcc = mMapArcResAcc;

        buildLayout(&mRowLayout.mpLayout,
                      mRowLayout.mpArcResAcc,
                      FloorMap_GetFloorLayoutName(sCurrentMapId));

        UpdateMapView();

        mMapArcFile = 0;
        mMapMemRegion.validateHeap();
        return 1;
    }

    // The picture of the floor: the old one is freed a frame later.
    if (mMapImageFile == handle) {
        TPLPalette* oldBuf = mMapImage;
        mBufTimer = CFloorMapBufTimer(oldBuf, 1.0f);
        CFileHandle* file = mMapImageFile;
        mMapImage = static_cast<TPLPalette*>(file->getData());

        mMarkerLayout.ReloadMarkerPanes(mCursor.GetCurFloorId());

        mLayoutBlock.curFloor = mCursor.GetCurFloorId();
        u8 rowCount = mCursor.GetCurFloorRowCount();
        for (u8 i = 0; i < rowCount; i++) {
            mMarkerLayout.PlaceFloorMarker(mCursor.GetRowId(i),
                                                 mCursor.GetCurFloor().mRows[i].type,
                                                 mCursor.GetCurFloor().mRows[i].pos);
        }

        u32 v = mMarkerLayout.PickMarkerRow();
        mCursor.SetCursorState((u16)v);

        mRowLayout.SetRowTexPalette(mMapImage,
                      mCursor.GetCurFloorId(),
                      mCursor.mFloorCount, sCurrentMapId);
        mMapImageFile = 0;
        return 1;
    }

    if (mBdatFile == handle) {
        CFileHandle* file = mBdatFile;
        CBdat::setBdatEntry(2, file->getData());
        mBdatFile = 0;

        UpdateMapView();
        return 1;
    }

    return 0;
}
