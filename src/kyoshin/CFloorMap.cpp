#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CFloorMap.hpp"
#include "kyoshin/CTagProcessor.hpp"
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
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include <stdlib.h>
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

u8 sCurrentMapId;
BdatHeader* spFloorDataTable;
CColorS10 sFloorRowBlack(0xFFFFFFFF);
CColorS10 sFloorRowWhite(0xFFFFFFFF);
CColorS10 sFoundRowBlack(0xA08C23FF);
CColorS10 sFoundRowWhite(0xD9C043FF);
// Column "type" of MNU_mappoint, after what is placed on the map for it. name-guess
enum MapPointType {
    MAP_POINT_NPC = 2,
    MAP_POINT_MINE = 3,
    MAP_POINT_SHOP = 4,
    MAP_POINT_MAP_JUMP = 5,
    MAP_POINT_ELEVATOR = 6
};

// Per-map "markerlistNNNN" BDAT table names, indexed by map id - 1.
const char* sMarkerListNames[28] = {
    "markerlist0000", "markerlist0101", "markerlist0201", "markerlist0301",
    "markerlist0401", "markerlist0402", "markerlist0501", "markerlist0601",
    "markerlist0701", "markerlist0801", "markerlist0901", "markerlist1001",
    "markerlist1101", "markerlist1201", "markerlist1202", "markerlist1301",
    "markerlist1401", "markerlist1501", "markerlist1601", "markerlist1601",
    "markerlist1701", "markerlist1801", "markerlist1901", "markerlist2001",
    "markerlist2101", "markerlist2201", "markerlist2301", "markerlist2401",
};
const u16 sFirstLandmarkOfMap[0x1E] = { 0, 0, 1, 23, 46, 72, 83, 104, 126, 155, 0, 177, 188, 215, 227, 232, 251, 277, 294, 309, 0, 337, 0, 363, 386, 410, 425, 0, 431, 0 };

CFloorMapLegendLayout::~CFloorMapLegendLayout() {}

// The window that explains the ten icons.
void CFloorMapLegendLayout::BuildLegendLayout() {
    buildLayout(&mpLayout, mpArcResAcc, "mf03_map01_win01.brlyt");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    const char* text = BdatGetStrByTableKey("MNU_map", "name", 0xB);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic00", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0xC);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic01", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0xD);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic02", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0xE);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic03", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0xF);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic04", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0x10);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic05", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0x11);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic06", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0x12);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic07", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0x13);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic08", text, nullptr);
    text = BdatGetStrByTableKey("MNU_map", "name", 0x14);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_ic09", text, nullptr);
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
    LayoutSetTextBoxFmtValue(mpLayout, "txt_flr", name, nullptr);
}

// name-guess: CFloorCur::Animate. The "_on" animation runs once, then "_loop" again.
inline void CFloorCur::Animate() {
    if (mpLayout != nullptr && mVisible != 0) {
        switch (mActive) {
        case FLOOR_CUR_ANIM_LOOP:
            advanceAnimTransform(mAnimLoop, 1.0f);
            break;
        case FLOOR_CUR_ANIM_ON:
            if (advanceAnimTransform(mAnimOn, 1.0f)) {
                mpLayout->SetAnimationEnable(mAnimOn, false);
                mpLayout->SetAnimationEnable(mAnimLoop, true);
                mAnimLoop->SetFrame(0.0f);
                mActive = FLOOR_CUR_ANIM_LOOP;
            }
            break;
        }
        mpLayout->Animate(0);
    }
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
    : mpLayout(nullptr), mArcResAcc(acc), mPlayerFloorId(floor), mFloorIndex(0), mCursorRow(-1), mTopRow(0),
      mListVisible(true), mFloorCount(0), mpScrollBar(scrollBar) {}

CFloorMapCursor::~CFloorMapCursor() {}

// name-guess: CFloorMapCursor::Init. Loads the layouts of the list and its four cursors.
void CFloorMapCursor::Init() {
    buildLayout(&mpLayout, mArcResAcc, "mf03_map01_win.brlyt");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    // The colours of the floors that were visited take their alpha from the layout.
    sFloorRowBlack = PaneGetTevColorByName(mpLayout, "pic_flr01", 0);
    sFloorRowWhite = PaneGetTevColorByName(mpLayout, "pic_flr01", 1);
    sFoundRowBlack.a = sFloorRowBlack.a;
    sFoundRowWhite.a = sFloorRowWhite.a;

    mFloorCur = CFloorCur(mArcResAcc);
    mFloorCur.initLayout();
    mFloorMarker = CFloorMarker(mArcResAcc);
    mFloorMarker.initLayout();
    mLandCur = CLandCur(mArcResAcc);
    mLandCur.initLayout();
    mTargetCur = CTargetCur(mArcResAcc);
    mTargetCur.initLayout();

    LoadFloors();
    LoadLandmarks();
}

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

// name-guess: CFloorMapCursor::UpdateFloorCur. Puts the floor cursor on the current floor and shows the floor name and
// the map title. Not in the retail image, since both callers have it inline; its strings "pic_flr%02d", "nul_proportion"
// and "txt_tit" stand between those of Init and CursorUp.
void CFloorMapCursor::UpdateFloorCur() {
    SetCurToFloorPane(mFloorCur);

    mFloorCur.setFloorName(mEntries[mFloorIndex].mName);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit",
                  BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", sCurrentMapId), nullptr);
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

// Previous row; the list scrolls at the top, and the last row comes before the first.
void CFloorMapCursor::CursorUp() {
    u8 count = mEntries[mFloorIndex].mRowCount;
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
    ShowRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb(mTopRow);
}

// Next row; the list scrolls at the bottom, and the first row comes after the last.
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
    ShowRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb(mTopRow);
}

// name-guess: CFloorMapCursor::CursorPageUp. Five rows up, at most to the first row. Not in the retail image, since
// CFloorMap::CursorPageUp has it inline.
void CFloorMapCursor::CursorPageUp() {
    if (mEntries[mFloorIndex].mRowCount >= 5) {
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
    ShowRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb(mTopRow);
}

// Five rows down, at most to the last row.
void CFloorMapCursor::CursorPageDown() {
    u8 count = mEntries[mFloorIndex].mRowCount;
    if (count >= 5) {
        mTopRow += 5;
        if (mTopRow > (count - 5)) {
            u8 row = mTopRow - (count - 5);
            mCursorRow = row;
            mTopRow = count - 5;
            if ((s8)row >= 5)
                mCursorRow = 4;
        }
    } else {
        mCursorRow = count - 1;
        mTopRow = 0;
        if (mCursorRow < 0)
            mCursorRow = 0;
    }
    ShowRows();
    UpdateLandCur();
    mpScrollBar->PlaceThumb(mTopRow);
}

// Selects the row of a landmark, with a sound when the cursor moves.
void CFloorMapCursor::SelectLandmark(u16 landmark) {
    if (!landmark) {
        mCursorRow = -1;
        mTopRow = 0;
        return;
    }
    u8 count;
    u8 i = 0;
    u8 oldRow = mCursorRow;
    u8 oldTop = mTopRow;
    count = GetCurFloorRowCount();

    while (i < count) {
        if (landmark == mEntries[mFloorIndex].mRows[i].id) {
            if (i >= 5) {
                mCursorRow = 4;
                mTopRow = i - 4;
            } else {
                mCursorRow = i;
                mTopRow = 0;
            }
            ShowRows();
            UpdateLandCur();
            mpScrollBar->PlaceThumb(mTopRow);
            break;
        }
        i++;
    }
    if (oldRow != mCursorRow || oldTop != mTopRow)
        playUISound(1);
}

// Reads the floors of the map, highest first, and shows which ones were visited. Puts the cursors on the current floor.
void CFloorMapCursor::LoadFloors() {
    u8 count = CBdat::getMaxRow(spFloorDataTable);
    mFloorCount = count;

    int index = (s8)(count - 1);
    for (u8 i = 1; i <= count; i++) {
        CFloorMapFloorEntry* floor = &mEntries[(s8)index];
        index--;
        floor->mFloorId = i;
        floor->mHeight = BdatGetS16Direct(spFloorDataTable, "height", i);
        floor->mName = BdatGetStrDirect(spFloorDataTable, "floorname", i);
        floor->mRowCount = 0;
    }

    // A floor with an uncovered part has another colour.
    for (u8 k = count; k >= 1; k--) {
        int found = 0;
        for (u32 idx = 0; idx < 0x240; idx++) {
            if (GetMinimapCellFlag(sCurrentMapId, count - (k - 1), idx + 1)) {
                found = 1;
                break;
            }
        }
        char name[0x20];
        sprintf(name, "pic_flr%02d", k);
        if (found)
            PaneSetTevColorsByName(mpLayout, name, &sFoundRowBlack, &sFoundRowWhite);
        else
            PaneSetTevColorsByName(mpLayout, name, &sFloorRowBlack, &sFloorRowWhite);
    }

    // Shows the rows that are used.
    for (u8 k = 0; k < 10; k++) {
        char paneName[0x20];
        sprintf(paneName, "pic_flr%02d", k + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, 1);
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

    SetCurToFloorPane(mFloorCur);
    mFloorCur.setFloorName(mEntries[mFloorIndex].mName);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit",
                  BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", sCurrentMapId), nullptr);

    // Mark the floor of the player.
    if (mPlayerFloorId != 0) {
        SetCurToFloorPane(mFloorMarker);
    }

    if (sCurrentMapId != gCurFldMapRow)
        mFloorMarker.mVisible = 0;

    // Maps 0x13 to 0x15, 0x17, 0x18 and 0x1B have other pictures.
    bool otherPicture = false;
    switch (sCurrentMapId) {
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x17:
    case 0x18:
    case 0x1B:
        otherPicture = true;
        break;
    }

    nw4r::lyt::Pane* paneA =
        mpLayout->GetRootPane()->FindPaneByName("pic_god00", 1);
    paneA->SetVisible(!otherPicture);
    nw4r::lyt::Pane* paneB =
        mpLayout->GetRootPane()->FindPaneByName("pic_god01", 1);
    paneB->SetVisible(otherPicture);
}

// name-guess: IsLandmarkLocked. Whether the map jump to a landmark is locked: from S_FLG_MIN1 to S_FLG_MAX1 of the story,
// or everywhere. The name is red then.
static inline bool IsLandmarkLocked(BdatHeader* table, u16 row) {
    if (row == 0)
        return true;
    if (getGimmickGlobal()->mFlags & (CGimmickGlobal::FLAG_LOCK_ACTIVE | CGimmickGlobal::FLAG_NO_MAP_JUMP))
        return true;
    u16 first = BdatGetU16Direct(table, "S_FLG_MIN1", row);
    u16 last = BdatGetU16Direct(table, "S_FLG_MAX1", row);
    u16 scenario = getGameFlag(FLAG_SCENARIO);
    return first <= scenario && scenario <= last;
}

// Not in the retail image: only its constants 1.0f and 0.0f are left in the pool, ahead of those of LoadLandmarks.
f32 FloorMap_UnitScale(f32 value) {
    if (value > 1.0f) return 1.0f;
    if (value < 0.0f) return 0.0f;
    return value;
}

// Reads the landmarks of the map and puts each into the list of its floor.
void CFloorMapCursor::LoadLandmarks() {
    BdatHeader* table = CBdat::getInstance()->getFP("landmarklist");
    u16 count = CBdat::getMaxRow(table);

    u16 found = 0;
    CFloorMapMarkerEntry entries[32];
    for (u16 i = 1; i <= count; i++) {
        if (getGameFlag(FLAG_LANDMARK + i) == 0) continue;
        u8 mapId = BdatGetU8Direct(table, "mapID", i);
        if (mapId != sCurrentMapId) continue;
        if (BdatGetU8Direct(table, "category", i) == 2) continue;

        CFloorMapMarkerEntry* e = &entries[found];
        e->id = i;
        found++;
        e->type = BdatGetU8Direct(table, "category", i);
        e->pos.x = (f32)BdatGetS16Direct(table, "posX", i);
        e->pos.y = (f32)BdatGetS16Direct(table, "posY", i);
        e->pos.z = (f32)BdatGetS16Direct(table, "posZ", i);
        e->name = BdatGetStrDirect(table, "name", i);

        e->locked = IsLandmarkLocked(table, i);
    }

    // Each landmark goes to the first floor, from the last one down, whose height is above it.
    for (u8 j = 0; j < found; j++) {
        CFloorMapMarkerEntry* e = &entries[j];
        f32 y = e->pos.y;
        for (s8 k = mFloorCount - 1; k >= 0; k--) {
            CFloorMapFloorEntry* floor = &mEntries[k];
            if (y < (f32)floor->mHeight) {
                CFloorMapMarkerEntry* row = &floor->mRows[floor->mRowCount];
                floor->mRowCount++;
                row->id = e->id;
                row->type = e->type;
                row->pos.x = e->pos.x;
                row->pos.y = e->pos.y;
                row->pos.z = e->pos.z;
                row->name = e->name;
                row->locked = e->locked;
                break;
            }
        }
    }

    ShowRows();

    UpdateLandCur();

    ResetScrollBar();
    mpScrollBar->requestScrollIn();
}

// Shows the five rows of the page. The names of locked landmarks are red.
void CFloorMapCursor::ShowRows() {
    CFloorMapFloorEntry* floor = &mEntries[mFloorIndex];
    u8 count = floor->mRowCount;
    for (u32 i = 0; i < 5; i++) {
        char buf[0x20];
        sprintf(buf, "txt_land%02d", (u8)i);
        s32 row = mTopRow + (u8)i;
        if (row >= count) {
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
        } else {
            CFloorMapMarkerEntry* rec = &floor->mRows[row];
            LayoutSetTextBoxFmtValue(mpLayout, buf, rec->name, nullptr);
            u32 color = -1;
            if (rec->locked != 0 || getGameFlag(0x3212) != 0)
                color = 0xC85050FF;
            PaneSetVtxColorByName(mpLayout, buf, color);
        }
    }
}

CFloorMapAreaNames::~CFloorMapAreaNames() {}

// name-guess: GetLandmarkWorldPos
static inline ml::CVec3 GetLandmarkWorldPos(u16 row) {
    ml::CVec3 pos;
    cf::CfBdat::readLandmarkPos(pos, row);
    return pos;
}

// Landmark row position (x, y, z columns) copied into a map vector.
static inline void getLandmarkPos(nw4r::math::VEC3& out, u16 row) {
    ml::CVec3 landmarkPos;
    cf::CfBdat::readLandmarkPos(landmarkPos, row);
    out.x = landmarkPos.x;
    out.y = landmarkPos.y;
    out.z = landmarkPos.z;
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

// name-guess: getMapOrigin. Where the origin of the world lies on the map picture, and the scale of the picture.
static inline void getMapOrigin(nw4r::math::VEC3& origin, f32& rate) {
    s16 x = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
    s16 y = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
    origin.x = x;
    origin.y = y;
    origin.z = 0.0f;
    rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
    rate *= 0.1f;
}

// Loads the labels of the areas and fills one for every discovered area of the map.
void CFloorMapAreaNames::Load() {
    for (u8 i = 0; i < 20; i++) {
        slots[i].layout = nullptr;
        slots[i].posY = 0;
        buildLayout(&slots[i].layout, accessor, "mf03_map01_area.brlyt");
        nw4r::lyt::Pane* root = slots[i].layout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(root, fontObj->getFont());
    }

    BdatHeader* table = CBdat::getInstance()->getFP("landmarklist");
    u16 count = CBdat::getMaxRow(table);
    this->count = 0;

    // One area label per discovered area landmark of this map.
    for (u16 i = 1; i <= count; i++) {
        if (getGameFlag(i + FLAG_LANDMARK) == 0)
            continue;
        u8 mapId = BdatGetU8Direct(table, "mapID", i);
        if (mapId != sCurrentMapId)
            continue;
        if (BdatGetU8Direct(table, "category", i) != 2)
            continue;

        CFloorMapAreaName* slot = &slots[this->count++];

        nw4r::math::VEC3 pos = *static_cast<const nw4r::math::VEC3*>(GetLandmarkWorldPos(i));
        slot->posY = pos.y;

        char* name = BdatGetStrDirect(table, "name", i);
        LayoutSetTextBoxFmtValue(slot->layout, "txt_area01", name, nullptr);

        // The names of locked areas are red.
        u32 color = 0xFFFFFFFF;
        if (IsLandmarkLocked(table, i) || getGameFlag(0x3212) != 0)
            color = 0xC85050FF;
        PaneSetVtxColorByName(slot->layout, "txt_area01", color);

        nw4r::math::VEC3 origin;
        f32 rate;
        getMapOrigin(origin, rate);
        pos = ProjectToMapPane(pos, origin, rate);

        // The label may stand beside its place.
        pos.x += (s8)BdatGetS8Direct(table, "UI_posX", i);
        pos.y += (s8)BdatGetS8Direct(table, "UI_posY", i);
        slot->layout->GetRootPane()->FindPaneByName("nul_all", true)->SetTranslate(pos);

        char buf[0x20];
        // The width of the name chooses one of three backgrounds.
        sprintf(buf, "%s", name);
        wchar_t text[0x20];
        Utf8ToWcsCopyFix(buf, text, 0x20);
        u8 len = 0;
        while (text[len++] != 0) {
        }
        nw4r::lyt::Size size = TagProcMeasureText(
            static_cast<nw4r::lyt::TextBox*>(slot->layout->GetRootPane()->FindPaneByName("txt_area01", true)),
            text);

        slot->layout->GetRootPane()->FindPaneByName("pic_areabs00", true)->SetVisible(false);
        slot->layout->GetRootPane()->FindPaneByName("pic_areabs01", true)->SetVisible(false);
        slot->layout->GetRootPane()->FindPaneByName("pic_areabs02", true)->SetVisible(false);
        if (size.width >= 130.0f) {
            slot->layout->GetRootPane()->FindPaneByName("pic_areabs00", true)->SetVisible(true);
        } else if (size.width >= 75.0f) {
            slot->layout->GetRootPane()->FindPaneByName("pic_areabs01", true)->SetVisible(true);
        } else {
            slot->layout->GetRootPane()->FindPaneByName("pic_areabs02", true)->SetVisible(true);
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
    nw4r::lyt::Pane* group = nullptr;
    if (name != nullptr) {
        group = pane->FindPaneByName(name, true);
        if (group == nullptr)
            return;
    }
    nw4r::lyt::Pane::PaneList& kids = (group != nullptr) ? group->GetChildList() : pane->GetChildList();
    for (nw4r::lyt::Pane::PaneList::Iterator it = kids.GetBeginIter(); it != kids.GetEndIter();) {
        nw4r::lyt::Pane::PaneList::Iterator next = it;
        ++next;
        nw4r::lyt::Pane* marker = mpLayout->GetRootPane()->FindPaneByName(it->GetName(), 1);
        CLibLayout::destroyPane(marker);
        it = next;
    }
}

// Destroys the marks of every group, the panes above them and the layout.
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
    ReleaseGroup(nullptr);

    nw4r::lyt::Pane* root = mpLayout->GetRootPane()->FindPaneByName("ico_root", 1);
    CLibLayout::destroyPane(root);

    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

// Shows another floor: deletes all markers, uncovers the parts of the map that were visited and places the markers of
// the floor.
void CFloorMapMarkerLayout::ShowFloor(u8 floorId) {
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
            mpLayout->GetRootPane()->FindPaneByName(buf, 1);
        pane->SetVisible(found == 0);
    }

    PlacePlayerMarker();
    PlaceCameraMarker();
    PlaceStoryTarget();
    PlaceKizunaPoints();
    PlaceQuestTargets();
    PlaceElevators();
    PlaceShops();
    PlaceMines();
    PlaceMapJumps();
}

// Places the marker of a landmark when it is discovered and on this floor.
void CFloorMapMarkerLayout::PlaceLandmark(u32 idx, u8 /* type */, const nw4r::math::VEC3& /* rowPos */) {
    ml::CVec3 pos;
    nw4r::math::VEC3 origin;
    ml::CVec3 mapPos;

    BdatHeader* table = CBdat::getInstance()->getFP("landmarklist");
    u8 mapId = BdatGetU8Direct(table, "mapID", idx);
    if (mapId != sCurrentMapId) return;
    if (getGameFlag(idx + FLAG_LANDMARK) == 0) return;

    ml::CVec3 landmarkPos;
    cf::CfBdat::readLandmarkPos(landmarkPos, idx);
    pos = landmarkPos;
    if (!isOnFloor(pos.y)) return;

    f32 rate;
    getMapOrigin(origin, rate);

    mapPos = pos;
    mapPos.x /= rate;
    mapPos.z /= rate;
    mapPos.x *= 1.5f;
    mapPos.z *= 1.5f;
    mapPos.x = origin.x + mapPos.x;
    mapPos.y = origin.y - mapPos.z;
    mapPos.z = 0.0f;

    char buf[0x20];
    sprintf(buf, "pic_land%d", idx);

    nw4r::lyt::Pane* picture = CreateMarkerPicture(0xE, mapPos.x, mapPos.y, -1, buf);
    pane->FindPaneByName("ico_land", true)->AppendChild(picture);
}

// Position of the player on the map picture.
nw4r::math::VEC3 CFloorMapMarkerLayout::GetPlayerMapPos() {
    nw4r::math::VEC3 origin;

    nw4r::math::VEC3 result;
    result.x = 0.0f;
    result.y = 0.0f;
    result.z = 0.0f;

    if (mpLayout == nullptr)
        return result;

    if ((u8)gCurFldMapRow == sCurrentMapId) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player == nullptr)
            return result;
        ml::CVec3* pos = ((cf::CfObject*)player)->getPosVector();
        result.x = pos->x;
        result.y = pos->y;
        result.z = pos->z;
    } else {
        // On another map the first landmark stands in for the player.
        u16 row = sFirstLandmarkOfMap[sCurrentMapId];
        if (row != 0) {
            ml::CVec3 landmarkPos;
            cf::CfBdat::readLandmarkPos(landmarkPos, row);
            result.x = landmarkPos.x;
            result.y = landmarkPos.y;
            result.z = landmarkPos.z;
        }
    }

    f32 rate;
    getMapOrigin(origin, rate);
    result = ProjectToMapPane(result, origin, rate);

    nw4r::lyt::Pane* scalePane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
    result.x *= scalePane->GetScale().x;
    result += mpLayout->GetRootPane()->GetTranslate();
    return result;
}

// Row of the first landmark in the middle of the screen. It is the number at the end of the pane's name.
u32 CFloorMapMarkerLayout::PickLandmark() {
    nw4r::lyt::Pane* pane = this->pane->FindPaneByName("ico_land", 1);

    // The circles around the middle and around the marker overlap.
    f32 centerRadius = 12.0f;
    f32 markerRadius = 12.0f;
    f32 distance = centerRadius + markerRadius;
    f32 threshold = distance * distance;

    for (nw4r::lyt::Pane::PaneList::Iterator it = pane->GetChildList().GetBeginIter();
         it != pane->GetChildList().GetEndIter(); ++it) {
        nw4r::lyt::Pane* marker = this->pane->FindPaneByName(it->GetName(), 1);

        // Place of the mark in the layout, with the zoom of the map.
        nw4r::math::VEC3 out = GetPaneTranslate(marker);
        nw4r::lyt::Pane* scalePane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        out.x *= scalePane->GetScale().x;
        out += mpLayout->GetRootPane()->GetTranslate();

        f32 dx = -out.x;
        f32 dy = -out.y;
        if (dx * dx + dy * dy <= threshold) {
            char name[0x20];
            sprintf(name, "%s", it->GetName());

            // Keep only the digits of the name, at most four.
            char digits[4] = {0};
            u8 outIdx = 0;
            for (u8 in = 0; name[in] != 0; in++) {
                if (name[in] >= '0' && name[in] <= '9') {
                    digits[outIdx++] = name[in];
                    if (outIdx >= 4) break;
                }
            }
            return (u16)atoi(digits);
        }
    }
    return 0;
}

nw4r::lyt::Pane* CFloorMapMarkerLayout::CreateMarkerPicture(u32 iconId, f32 x, f32 y, u32 color, const char* paneName) {
    if (!iconId) return nullptr;
    if (!paneName) return nullptr;

    char* result = BdatGetStrByTableKey("SYS_iconlist", "filename_1", iconId);

    char buf[0x20];
    sprintf(buf, "%s.tpl", result);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* picture = static_cast<TPLPalette*>(accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf, nullptr));

    if (!picture) return nullptr;

    nw4r::lyt::Pane* pic = CLibLayout::createPicture(picture);
    pic->SetName(paneName);

    pic->SetTranslate(nw4r::math::VEC3(x, y, 0.0f));
    PaneSetVtxColorAll(pic, color);
    pic->SetVisible(true);
    pic->SetScale(nw4r::math::VEC2(0.8f, 0.8f));

    return pic;
}

// name-guess: getMapPointPos. Position of a row of MNU_mappoint.
static inline nw4r::math::VEC3 getMapPointPos(BdatHeader* fp, u16 row) {
    s16 x = BdatGetS16Direct(fp, "posX", row);
    s16 y = BdatGetS16Direct(fp, "posY", row);
    s16 z = BdatGetS16Direct(fp, "posZ", row);
    return nw4r::math::VEC3(x, y, z);
}

// Places the markers of the passages to other maps.
void CFloorMapMarkerLayout::PlaceMapJumps() {
    BdatHeader* table = CBdat::getFP("MNU_mappoint");
    int count = CBdat::getMaxRow(table);

    for (u16 i = 1; i <= count; i++) {
        u8 mapId = BdatGetU8Direct(table, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 scenario = getGameFlag(FLAG_SCENARIO);
        u16 firstScenario = BdatGetU16Direct(table, "sflg1", i);
        u16 lastScenario = BdatGetU16Direct(table, "eflg1", i);
        if (scenario < firstScenario || lastScenario < scenario) continue;

        u8 pointFlag1 = BdatGetU8Direct(table, "COL6_FLG1_NO1", i);
        u8 needed1 = BdatGetU8Direct(table, "COL6_FLG1", i);
        if (getGameFlag(pointFlag1 + FLAG_COL6_POINTS) < needed1) continue;

        u8 pointFlag2 = BdatGetU8Direct(table, "COL6_FLG1_NO2", i);
        u8 needed2 = BdatGetU8Direct(table, "COL6_FLG2", i);
        if (getGameFlag(pointFlag2 + FLAG_COL6_POINTS) < needed2) continue;

        u8 col6Flag = BdatGetU8Direct(table, "COL6_FLG1_NO3", i);
        if (col6Flag != 0 && getGameFlag(col6Flag + FLAG_COL6_K) == 0) continue;

        u32 questId = BdatGetU16Direct(table, "quest_FLG", i);
        if (questId != 0 && getGameFlag((u16)questId + FLAG_QUEST) != QUEST_STATE_FINISHED_A) continue;

        nw4r::math::VEC3 pos = getMapPointPos(table, i);

        // Only the marks on the floor that is shown.
        if (!isOnFloor(pos.y)) continue;

        if (BdatGetU8Direct(table, "type", i) != MAP_POINT_MAP_JUMP) continue;

        char buf[0x20];
        sprintf(buf, "pic_mapjump%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        nw4r::math::VEC3 origin;
        f32 rate;
        getMapOrigin(origin, rate);
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x3, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* group = pane->FindPaneByName("ico_mapjump", 1);
        group->AppendChild(picture);
    }
}

// Places the markers of the mines.
void CFloorMapMarkerLayout::PlaceMines() {
    BdatHeader* table = CBdat::getFP("MNU_mappoint");
    int count = CBdat::getMaxRow(table);

    for (u16 i = 1; i <= count; i++) {
        u8 mapId = BdatGetU8Direct(table, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 scenario = getGameFlag(FLAG_SCENARIO);
        u16 firstScenario = BdatGetU16Direct(table, "sflg1", i);
        u16 lastScenario = BdatGetU16Direct(table, "eflg1", i);
        if (scenario < firstScenario || lastScenario < scenario) continue;

        u8 pointFlag1 = BdatGetU8Direct(table, "COL6_FLG1_NO1", i);
        u8 needed1 = BdatGetU8Direct(table, "COL6_FLG1", i);
        if (getGameFlag(pointFlag1 + FLAG_COL6_POINTS) < needed1) continue;

        u8 pointFlag2 = BdatGetU8Direct(table, "COL6_FLG1_NO2", i);
        u8 needed2 = BdatGetU8Direct(table, "COL6_FLG2", i);
        if (getGameFlag(pointFlag2 + FLAG_COL6_POINTS) < needed2) continue;

        u8 col6Flag = BdatGetU8Direct(table, "COL6_FLG1_NO3", i);
        if (col6Flag != 0 && getGameFlag(col6Flag + FLAG_COL6_K) == 0) continue;

        u32 questId = BdatGetU16Direct(table, "quest_FLG", i);
        if (questId != 0 && getGameFlag((u16)questId + FLAG_QUEST) != QUEST_STATE_FINISHED_A) continue;

        nw4r::math::VEC3 pos = getMapPointPos(table, i);

        // Only the marks on the floor that is shown.
        if (!isOnFloor(pos.y)) continue;

        if (BdatGetU8Direct(table, "type", i) != MAP_POINT_MINE) continue;

        char buf[0x20];
        sprintf(buf, "pic_mine%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        nw4r::math::VEC3 origin;
        f32 rate;
        getMapOrigin(origin, rate);
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x10, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* group = pane->FindPaneByName("ico_mine", 1);
        group->AppendChild(picture);
    }
}

// Places the markers of the shops.
void CFloorMapMarkerLayout::PlaceShops() {
    BdatHeader* table = CBdat::getFP("MNU_mappoint");
    int count = CBdat::getMaxRow(table);

    for (u16 i = 1; i <= count; i++) {
        u8 mapId = BdatGetU8Direct(table, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 scenario = getGameFlag(FLAG_SCENARIO);
        u16 firstScenario = BdatGetU16Direct(table, "sflg1", i);
        u16 lastScenario = BdatGetU16Direct(table, "eflg1", i);
        if (scenario < firstScenario || lastScenario < scenario) continue;

        u8 pointFlag1 = BdatGetU8Direct(table, "COL6_FLG1_NO1", i);
        u8 needed1 = BdatGetU8Direct(table, "COL6_FLG1", i);
        if (getGameFlag(pointFlag1 + FLAG_COL6_POINTS) < needed1) continue;

        u8 pointFlag2 = BdatGetU8Direct(table, "COL6_FLG1_NO2", i);
        u8 needed2 = BdatGetU8Direct(table, "COL6_FLG2", i);
        if (getGameFlag(pointFlag2 + FLAG_COL6_POINTS) < needed2) continue;

        u8 col6Flag = BdatGetU8Direct(table, "COL6_FLG1_NO3", i);
        if (col6Flag != 0 && getGameFlag(col6Flag + FLAG_COL6_K) == 0) continue;

        u32 questId = BdatGetU16Direct(table, "quest_FLG", i);
        if (questId != 0 && getGameFlag((u16)questId + FLAG_QUEST) != QUEST_STATE_FINISHED_A) continue;

        nw4r::math::VEC3 pos = getMapPointPos(table, i);

        // Only the marks on the floor that is shown.
        if (!isOnFloor(pos.y)) continue;

        if (BdatGetU8Direct(table, "type", i) != MAP_POINT_SHOP) continue;

        char buf[0x20];
        sprintf(buf, "pic_shop%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        nw4r::math::VEC3 origin;
        f32 rate;
        getMapOrigin(origin, rate);
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0xC, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* group = pane->FindPaneByName("ico_shop", 1);
        group->AppendChild(picture);
    }
}

// Places the markers of the elevators.
void CFloorMapMarkerLayout::PlaceElevators() {
    BdatHeader* table = CBdat::getFP("MNU_mappoint");
    int count = CBdat::getMaxRow(table);

    for (u16 i = 1; i <= count; i++) {
        u8 mapId = BdatGetU8Direct(table, "map_id", i);
        if (mapId != sCurrentMapId) continue;

        u16 scenario = getGameFlag(FLAG_SCENARIO);
        u16 firstScenario = BdatGetU16Direct(table, "sflg1", i);
        u16 lastScenario = BdatGetU16Direct(table, "eflg1", i);
        if (scenario < firstScenario || lastScenario < scenario) continue;

        u8 pointFlag1 = BdatGetU8Direct(table, "COL6_FLG1_NO1", i);
        u8 needed1 = BdatGetU8Direct(table, "COL6_FLG1", i);
        if (getGameFlag(pointFlag1 + FLAG_COL6_POINTS) < needed1) continue;

        u8 pointFlag2 = BdatGetU8Direct(table, "COL6_FLG1_NO2", i);
        u8 needed2 = BdatGetU8Direct(table, "COL6_FLG2", i);
        if (getGameFlag(pointFlag2 + FLAG_COL6_POINTS) < needed2) continue;

        u8 col6Flag = BdatGetU8Direct(table, "COL6_FLG1_NO3", i);
        if (col6Flag != 0 && getGameFlag(col6Flag + FLAG_COL6_K) == 0) continue;

        u32 questId = BdatGetU16Direct(table, "quest_FLG", i);
        if (questId != 0 && getGameFlag((u16)questId + FLAG_QUEST) != QUEST_STATE_FINISHED_A) continue;

        nw4r::math::VEC3 pos = getMapPointPos(table, i);

        // Only the marks on the floor that is shown.
        if (!isOnFloor(pos.y)) continue;

        if (BdatGetU8Direct(table, "type", i) != MAP_POINT_ELEVATOR) continue;

        char buf[0x20];
        sprintf(buf, "pic_elevator%d", i);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        nw4r::math::VEC3 origin;
        f32 rate;
        getMapOrigin(origin, rate);
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x18, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* group = pane->FindPaneByName("ico_elevator", 1);
        group->AppendChild(picture);
    }
}

// name-guess: CFloorMapMarkerLayout::PlaceNpcMarkers. Places the markers of the persons whose landmark is discovered.
// Not in the retail image, and only the order of its strings is known: "npc_id", "pic_npc%d", "FLD_npclist", "rlt_lnd"
// and "pic_npc_b%d" stand between those of PlaceElevators and PlaceQuestTargets. The body follows its siblings.
void CFloorMapMarkerLayout::PlaceNpcMarkers() {
    BdatHeader* fp = CBdat::getFP("MNU_mappoint");
    int count = CBdat::getMaxRow(fp);

    for (u16 i = 1; i <= count; i++) {
        if (BdatGetU8Direct(fp, "map_id", i) != sCurrentMapId) continue;
        if (BdatGetU8Direct(fp, "type", i) != MAP_POINT_NPC) continue;

        u16 npc = BdatGetU16Direct(fp, "npc_id", i);
        char buf[0x20];
        sprintf(buf, "pic_npc%d", npc);
        if (mpLayout->GetRootPane()->FindPaneByName(buf, 1)) continue;

        u16 landmark = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", npc);
        if (getGameFlag(landmark + FLAG_LANDMARK) == 0) continue;

        s16 x = BdatGetS16Direct(fp, "posX", i);
        s16 y = BdatGetS16Direct(fp, "posY", i);
        s16 z = BdatGetS16Direct(fp, "posZ", i);
        nw4r::math::_VEC3 pos = { (f32)x, (f32)y, (f32)z };

        s16 originX = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painx", sCurrentMapId);
        s16 originY = BdatGetS16Direct(::cf::CfBdat::spFldMapListFileData, "minimap_painy", sCurrentMapId);
        u8 rate = BdatGetU8Direct(::cf::CfBdat::spFldMapListFileData, "minimap_rate", sCurrentMapId);
        f32 scale = (f32)rate * 0.1f;

        nw4r::math::_VEC3 result;
        result.x = (f32)originX + (pos.x / scale) * 1.5f;
        result.y = (f32)originY - (pos.z / scale) * 1.5f;
        result.z = 0.0f;

        sprintf(buf, "pic_npc_b%d", npc);
        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x3, result.x, result.y, -1, buf);
        pane->FindPaneByName("ico_kizuna", 1)->AppendChild(picture);
    }
}

// Position of a row of FLD_valpoplist.
static inline void getValPopPos(nw4r::math::VEC3& out, BdatHeader* fp, u16 row) {
    s16 x = BdatGetS16Direct(fp, "posX", row);
    s16 y = BdatGetS16Direct(fp, "posY", row);
    s16 z = BdatGetS16Direct(fp, "posZ", row);
    nw4r::math::VEC3 work;
    work.x = (f32)x;
    work.y = (f32)y;
    work.z = (f32)z;
    out.x = work.x;
    out.y = work.y;
    out.z = work.z;
}

// Places the targets of the current quest. How the position is found depends on the type of the target, 1 to 6.
void CFloorMapMarkerLayout::PlaceQuestTargets() {
    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    nw4r::lyt::Pane* storyGroup = pane->FindPaneByName("ico_scene", true);
    storyGroup->SetVisible(true);

    const u8 mapRow = gCurFldMapRow;
    BdatHeader* fp = CBdat::getInstance()->getFP(sMarkerListNames[sCurrentMapId - 1]);
    int count = CBdat::getMaxRow(fp);

    for (int i = 0; i < count; i++) {
        if (!isMapMarkShown(fp, i + 1)) continue;
        u8 type = BdatGetU8Direct(fp, "type", i + 1);
        if (!type) continue;
        u16 rowId = BdatGetU16Direct(fp, "marker", i + 1);

        nw4r::math::VEC3 targetPos;
        targetPos.x = 0.0f;
        targetPos.y = 0.0f;
        targetPos.z = 0.0f;
        u8 placed = 0;

        char buf[0x20];
        switch (type) {
        case QUEST_MARK_NPC: {
            // The person may stand somewhere else now: take the position of its object.
            bool found = false;
            reslist<cf::CfObject*>* objects = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = objects->begin(); it != objects->end(); ++it) {
                cf::CfObject* obj = *it;
                if (rowId != obj->mDataIndex) continue;
                targetPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                placed = 1;
                sprintf(buf, "pic_npc%d", obj->mObjectId);
                found = true;
                break;
            }
            if (found) break;

            // The person is not loaded: the landmark next to it stands in, once it is discovered and not locked.
            BdatHeader* landmarkList = CBdat::getFP("landmarklist");
            u16 landmarkId = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", rowId);
            u8 mapId = BdatGetU8Direct(landmarkList, "mapID", landmarkId);
            if (mapId != mapRow) break;
            if (getGameFlag(landmarkId + FLAG_LANDMARK) == 0) break;

            if (IsLandmarkLocked(landmarkList, landmarkId)) break;

            getLandmarkPos(targetPos, landmarkId);
            placed = 1;
            sprintf(buf, "pic_npc%d", rowId);
            break;
        }
        case QUEST_MARK_POINT: {
            reslist<cf::CfObject*>* objects = getAreaObjList();
            for (reslist<cf::CfObject*>::iterator it = objects->begin(); it != objects->end(); ++it) {
                cf::CfObject* obj = *it;
                if (!((obj->mKindFlags & cf::CfObject::KIND_POINT) || (obj->mKindFlags & cf::CfObject::KIND_ATTR))) continue;
                if (rowId != obj->mDataIndex) continue;
                targetPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                placed = 1;
                sprintf(buf, "pic_point%d", obj->mObjectId);
                break;
            }
            break;
        }
        case QUEST_MARK_ENEMY: {
            cf::CfPopManager* popManager = cf::CfPopManager::getInstanceForMap();
            s32 cnt = popManager->mPoints.size();
            CfPopPoint* end = popManager->mPoints.begin() + cnt;
            for (CfPopPoint* e = popManager->mPoints.begin(); e != end; e++) {
                if (e->mRow != rowId) continue;
                targetPos.x = e->mPos.x;
                targetPos.y = e->mPos.y;
                targetPos.z = e->mPos.z;
                placed = 1;
                sprintf(buf, "pic_pop%d", e->mRow);
                break;
            }
            break;
        }
        case QUEST_MARK_LANDMARK: {
            // The original does not set `placed` here, so this target is never shown.
            getLandmarkPos(targetPos, rowId);
            sprintf(buf, "pic_land%d", i + 1);
            break;
        }
        case QUEST_MARK_VALUABLE: {
            BdatHeader* valPopList = CBdat::getFP("FLD_valpoplist");
            BdatGetU16Direct(valPopList, "itm1ID", rowId);
            if (getGameFlag(rowId + FLAG_VAL_POP) != 0) break;
            getValPopPos(targetPos, valPopList, rowId);
            placed = 1;
            sprintf(buf, "pic_val%d", i + 1);
            break;
        }
        case QUEST_MARK_GIMMICK: {
            if (isGimmickMarkDone(rowId)) continue;
            targetPos = *static_cast<const nw4r::math::VEC3*>(getGimmickGlobal()->findPosByRow(rowId));
            placed = 1;
            sprintf(buf, "pic_gmk%d", i + 1);
            break;
        }
        } // switch (type)
        if (!placed) continue;

        // Only targets on the floor that is shown.
        if (!isOnFloor(targetPos.y)) continue;

        // Several targets may be the same.
        if (mpLayout->GetRootPane()->FindPaneByName(buf, true)) continue;

        nw4r::math::VEC3 origin;
        f32 rate;
        getMapOrigin(origin, rate);
        nw4r::math::VEC3 mapPos = ProjectToMapPane(targetPos, origin, rate);

        u16 questId = BdatGetU16Direct(fp, "quest_no", i + 1);
        u8 tbl = getQuestMapId(questId);
        BdatHeader* quests = gQuestBdatTables[tbl];
        int isShown = BdatGetU8Direct(quests, "qst_genre", questId) == QUEST_GENRE_STORY;
        if (!isShown) {
            u16 relatedId = BdatGetU16Direct(fp, "relate_no", i + 1);
            if (relatedId != 0) isShown = BdatGetU8Direct(quests, "qst_genre", relatedId) == QUEST_GENRE_STORY;
        }
        if (!isShown) continue;

        nw4r::lyt::Pane* picture = CreateMarkerPicture(0x5, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* group = pane->FindPaneByName("ico_qst1", true);
        group->AppendChild(picture);

        nw4r::lyt::Pane* sceneIcon = pane->FindPaneByName("ico_scene", true);
        sceneIcon->SetVisible(false);
    }
}

// Places the affinity marks on the points and attribute objects of kind 6.
void CFloorMapMarkerLayout::PlaceKizunaPoints() {
    bool off = getGameFlag(FLAG_TUTORIAL_MAP) == 0;
    if (off) return;
    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    reslist<cf::CfObject*>* objects = getAreaObjList();

    for (reslist<cf::CfObject*>::iterator it = objects->begin(); it != objects->end(); ++it) {
        cf::CfObject* obj = *it;
        if (!obj->isVisible()) continue;
        if ((obj->mKindFlags & cf::CfObject::KIND_POINT) == 0 && (obj->mKindFlags & cf::CfObject::KIND_ATTR) == 0) continue;
        if (static_cast<cf::CfObjectColl*>(obj)->getKind() != 6) continue;

        nw4r::math::VEC3 pos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
        if (!isOnFloor(pos.y)) continue;

        char buf[0x20];
        sprintf(buf, "pic_point%d", obj->mObjectId);

        nw4r::math::VEC3 origin;
        f32 rate;
        getMapOrigin(origin, rate);
        nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

        nw4r::lyt::Pane* picture =
            CreateMarkerPicture(0xF, mapPos.x, mapPos.y, -1, buf);

        nw4r::lyt::Pane* group = this->pane->FindPaneByName("ico_kizuna", 1);
        group->AppendChild(picture);
    }
}

// Places the target of the story: an area, an enemy, a point or a person.
void CFloorMapMarkerLayout::PlaceStoryTarget() {
    u8 worldId = gCurFldMapRow;
    if (worldId != sCurrentMapId) return;

    u32 scenario = getGameFlag(FLAG_SCENARIO);
    if ((s32)scenario <= 0) return;
    u8 map = BdatGetU8ByTableKey("scmarkerlist", "map", scenario);
    if (map != worldId) return;

    u8 type = BdatGetU8ByTableKey("scmarkerlist", "type", scenario);
    u16 marker = BdatGetU16ByTableKey("scmarkerlist", "marker", scenario);

    char buf[0x20];
    buf[0] = 0;
    nw4r::math::VEC3 targetPos;
    targetPos.x = 0.0f;
    targetPos.y = 0.0f;
    targetPos.z = 0.0f;

    if (marker == 0) {
        switch (type) {
        case STORY_MARK_AREA: {
            reslist<cf::CfObject*>* objects = findAttrAreas(1);
            for (reslist<cf::CfObject*>::iterator it = objects->begin(); it != objects->end(); ++it) {
                cf::CfObject* obj = *it;
                targetPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                sprintf(buf, "pic_attr%d", obj->mObjectId);
                break;
            }
            break;
        }
        }
    } else {
        switch (type) {
        case STORY_MARK_ENEMY: {
            cf::CfPopManager* popManager = cf::CfPopManager::getInstanceForMap();
            s32 count = popManager->mPoints.size();
            CfPopPoint* end = popManager->mPoints.begin() + count;
            for (CfPopPoint* point = popManager->mPoints.begin(); point != end; point++) {
                if (point->mRow != marker) continue;
                targetPos.x = point->mPos.x;
                targetPos.y = point->mPos.y;
                targetPos.z = point->mPos.z;
                sprintf(buf, "pic_pop%d", point->mRow);
                break;
            }
            break;
        }
        case STORY_MARK_POINT: {
            reslist<cf::CfObject*>* objects = getAreaObjList();
            for (reslist<cf::CfObject*>::iterator it = objects->begin(); it != objects->end(); ++it) {
                cf::CfObject* obj = *it;
                if ((obj->mKindFlags & cf::CfObject::KIND_POINT) != 0 || (obj->mKindFlags & cf::CfObject::KIND_ATTR) != 0) {
                    if (marker == obj->mDataIndex) {
                        targetPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                        sprintf(buf, "pic_point%d", obj->mObjectId);
                        break;
                    }
                }
            }
            break;
        }
        case STORY_MARK_NPC: {
            u32 found = 0;
            reslist<cf::CfObject*>* objects = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = objects->begin(); it != objects->end(); ++it) {
                cf::CfObject* obj = *it;
                if (marker == obj->mDataIndex) {
                    targetPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                    sprintf(buf, "pic_npc%d", obj->mObjectId);
                    found = 1;
                    break;
                }
            }
            if (!found) {
                // The person is not loaded: the landmark next to it stands in.
                BdatHeader* fp = CBdat::getFP("landmarklist");
                u16 landmarkId = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", marker);
                u8 landmarkMap = BdatGetU8Direct(fp, "mapID", landmarkId);
                if (landmarkMap != gCurFldMapRow) break;
                if (getGameFlag(landmarkId + FLAG_LANDMARK) == 0) break;

                if (IsLandmarkLocked(fp, landmarkId)) break;

                getLandmarkPos(targetPos, landmarkId);
                sprintf(buf, "pic_npc%d", marker);
            }
            break;
        }
        case STORY_MARK_PC_NPC: {
            u32 found = 0;
            reslist<cf::CfObject*>* objects = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = objects->begin(); it != objects->end(); ++it) {
                cf::CfObject* obj = *it;
                if (marker == obj->mDataIndex) {
                    targetPos = *static_cast<const nw4r::math::VEC3*>(*obj->getPosVector());
                    sprintf(buf, "pic_npc%d", obj->mObjectId);
                    found = 1;
                    break;
                }
            }
            if (!found) {
                BdatHeader* fp = CBdat::getFP("landmarklist");
                u16 landmarkId = BdatGetU16ByTableKey("FLD_npclist", "rlt_lnd", marker);
                u8 landmarkMap = BdatGetU8Direct(fp, "mapID", landmarkId);
                if (landmarkMap != gCurFldMapRow) break;
                if (getGameFlag(landmarkId + FLAG_LANDMARK) == 0) break;

                if (IsLandmarkLocked(fp, landmarkId)) break;

                getLandmarkPos(targetPos, landmarkId);
                sprintf(buf, "pic_npc%d", marker);
            }
            break;
        }
    }
    }

    // The name is set when the target was found.
    if (buf[0] != 0) {
        if (isOnFloor(targetPos.y)) {
            nw4r::math::VEC3 origin;
            f32 rate;
            getMapOrigin(origin, rate);
            nw4r::math::VEC3 mapPos = ProjectToMapPane(targetPos, origin, rate);

            nw4r::lyt::Pane* picture = CreateMarkerPicture(7, mapPos.x, mapPos.y, -1, "pic_scene");
            nw4r::lyt::Pane* group = this->pane->FindPaneByName("ico_scene", true);
            group->AppendChild(picture);
        }
    }
}

// name-guess: CFloorMapMarkerLayout::isOnFloor. Whether a height lies on the floor that is shown. Not in the retail
// image, which has it inline in the ten functions that place markers.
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
void CFloorMapMarkerLayout::PlaceCameraMarker() {
    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return;

    const nw4r::math::VEC3* playerPos = *((cf::CfObject*)player)->getPosVector();
    nw4r::math::VEC3 pos = *playerPos;
    if (!isOnFloor(pos.y)) return;

    nw4r::math::VEC3 origin;
    f32 rate;
    getMapOrigin(origin, rate);
    nw4r::math::VEC3 mapPos = ProjectToMapPane(pos, origin, rate);

    nw4r::lyt::Pane* picture = CreateMarkerPicture(2, 0.0f, 0.0f, -1, "pic_cam");

    // The arrow stands above the point around which it turns.
    nw4r::lyt::Size size = picture->GetSize();
    f32 half = size.height;
    half *= 0.5f;
    picture->SetTranslate(nw4r::math::VEC3(0.0f, half, 0.0f));

    nw4r::lyt::Pane* holder = FloorMap_CreateNamedPane("ico_rot");

    holder->SetTranslate(mapPos);

    cf::CfCam* camera = cf::CfGameManager::getInstance()->getCamera();
    if (camera != nullptr) {
        // Turned like the camera, in degrees.
        f32 angle = 180.0f * camera->getDir()->y / ml::pi;
        holder->SetRotate(nw4r::math::VEC3(0.0f, 0.0f, angle));
    }

    holder->AppendChild(picture);

    nw4r::lyt::Pane* group = pane->FindPaneByName("ico_cam", true);
    group->AppendChild(holder);
}

// Places the picture of the player on its floor, turned as the player faces.
void CFloorMapMarkerLayout::PlacePlayerMarker() {
    if ((u8)gCurFldMapRow != sCurrentMapId) return;

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return;

    const nw4r::math::VEC3* playerPos = *((cf::CfObject*)player)->getPosVector();
    nw4r::math::VEC3 pos = *playerPos;
    if (!isOnFloor(pos.y)) return;

    nw4r::math::VEC3 origin;
    f32 rate;
    getMapOrigin(origin, rate);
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
    nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);
    if (mpLayout->GetRootPane() == pane)
        return pos;
    if (pane == nullptr)
        return pos;
    pos = pane->GetTranslate();
    pos += GetPaneTranslate(pane->GetParent());
    return pos;
}

CFloorMapPictureLayout::~CFloorMapPictureLayout() {}

void CFloorMapPictureLayout::ShowFloor(TPLPalette* picture, u32 floor, u32 count, u32 mapId) {
    if (picture == nullptr)
        return;
    if (mpLayout == nullptr)
        return;

    PaneSetTexPaletteByName(mpLayout, "pic_map", picture);

    // Only the pane of the floor is shown.
    for (u8 i = 1; i <= count; i++) {
        char buf[0x20];
        sprintf(buf, "nul_f%02d", i);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(buf, 1);
        if (pane)
            pane->SetVisible(i == floor);
    }

    // On two maps an object comes or goes with the story.
    if (mapId == 0xC) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("pic_obj00", 1);
        if (pane) {
            pane->SetVisible(getGameFlag(FLAG_SCENARIO) < 0x166);
        }
    } else if (mapId == 5) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("pic_obj00", 1);
        if (pane) {
            pane->SetVisible(getGameFlag(FLAG_SCENARIO) >= 0x171);
        }
    }
}

CFloorMapBgLayout::~CFloorMapBgLayout() {}

// name-guess: CFloorMapBgLayout::BuildBgLayout. Not in the retail image, since OnFileEvent has it inline; its string
// stands between those of ShowFloor and LoadStageLayout.
void CFloorMapBgLayout::BuildBgLayout() {
    buildLayout(&mpLayout, mpArcResAcc, "mf03_map01_bg.brlyt");
}

CFloorMap::CFloorMap()
    : mArcFile(nullptr), mMapArcFile(nullptr), mMapImageFile(nullptr), mBdatFile(nullptr), mArcResAcc(nullptr), mMapArcResAcc(nullptr),
      mMapImage(nullptr), mLoaded(false), mState(FLOOR_MAP_STATE_NONE), mReady(false), field_43(1),
      mPosX(0.0f), mPosY(0.0f), mScrollStepX(0.0f), mScrollStepY(0.0f), mScrollFrames(0.0f),
      mAskActive(false), mSelectedLandmark(0), mAskCursor(0), mSnapPending(0),
      mScrollBar(0), mAskCur(nullptr), mAskWin(0), mMessageWin(0),
      mCursor(nullptr, nullptr, 0) {
    mLegendVisible = false;
    mBufTimer = CFloorMapBufTimer(nullptr, 1.0f);

    mScrollBar = CScrollBar(3);
    mAskWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_DOUBLE);
    mMessageWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
}

CFloorMap::~CFloorMap() {}

// Picture of a floor: "mapimg", "mapimg1" once the story or the quest of the floor has gone far enough, "mapimg2" once
// both have.
// name-guess: GetFloorMapTplId
static inline u16 GetFloorMapTplId(u8 floorId) {
    const char* key = nullptr;
    u16 neededScenario = BdatGetU16Direct(spFloorDataTable, "sflag", floorId);
    u16 questId = BdatGetU16Direct(spFloorDataTable, "qflag1", floorId);
    u8 questState = BdatGetU8Direct(spFloorDataTable, "val1", floorId);

    int mode;
    if (neededScenario != 0 && getGameFlag(FLAG_SCENARIO) >= neededScenario) {
        if (questId != 0) {
            if (getGameFlag(questId + FLAG_QUEST) >= questState) {
                mode = 2;
            } else {
                mode = 1;
            }
        } else {
            mode = 1;
        }
    } else {
        if (questId != 0 && getGameFlag(questId + FLAG_QUEST) >= questState) {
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
    return BdatGetU16Direct(spFloorDataTable, key, floorId);
}

// name-guess: CFloorMap::LoadStageLayout
void CFloorMap::LoadStageLayout() {
    u8 floorId = FindPlayerFloor();
    mCursor = CFloorMapCursor(&mScrollBar, mArcResAcc, floorId);
    mCursor.Init();

    // The picture of floor 1 when the floor is not known.
    floorId = FindPlayerFloor();
    if (floorId == 0) {
        floorId = 1;
    }
    char path[0x80];
    sprintf(path, "menu/jp/tpl/%s",
            MakeTplNameSysFile(GetFloorMapTplId(floorId)));
    mMapImageFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), path, this, 0, 0);
}

// name-guess: FloorMap_GetFloorLayoutName. Name of the floor layout of a map. Map 1 has none, the two parts of map 16
// share one. Not in the retail image, since OnFileEvent has it inline; its table and strings stand before the archive
// names of LoadMapFiles.
const char* FloorMap_GetFloorLayoutName(u8 mapId) {
    const char* layouts[28] = {
        nullptr,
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
    mBdatFile = CDeviceFile::readFileToBuffer(KyoshinHeap::getMenuBdatBuffer(), "/common/jp/bdat_menu_map.bin", this, 0, 0);
    // Per-map floor archive paths, indexed by map id - 1 (map 1 has none;
    // maps 16-1 and 16-2 share floor_ma1601).
    const char* archives[28] = {
        nullptr,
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
    mMapArcFile = CDeviceFile::readFile(handle, archives[sCurrentMapId - 1], this, 0, 0);
    mScrollBar.loadLayoutArc();
    CSysWin* sysWin = &mAskWin;
    sysWin->loadSystemArc();
    sysWin = &mMessageWin;
    sysWin->loadSystemArc();
}

// name-guess: CFloorMap::UpdateFrame
void CFloorMap::UpdateFrame() {
    if (!mLoaded) return;
    if (!mState) return;

    // The picture of the previous floor is freed a frame late.
    TPLPalette* picture = mBufTimer.mpBuf;
    if (picture != nullptr) {
        mBufTimer.mTimer -= 1.0f;
        if (mBufTimer.mTimer < 0.0f) {
            if (picture != nullptr) {
                mtl::MemManager::deallocate(picture);
                mBufTimer.mpBuf = nullptr;
            }
        }
    }

    if ((s32)mState == FLOOR_MAP_STATE_SCROLLING) {
        mPosX -= mScrollStepX;
        mPosY -= mScrollStepY;
        nw4r::math::VEC3 trans(mPosX, mPosY, 0.0f);
        mBgLayout.SetTranslate(trans);
        mPictureLayout.SetTranslate(trans);
        mMarkerLayout.SetTranslate(trans);
        mAreaNames.SetTranslate(trans);

        mScrollFrames -= 1.0f;
        if (mScrollFrames <= 0.0f) mState = FLOOR_MAP_STATE_IDLE;
    }

    mScrollBar.UpdateDispatch();
    mAskCur.Update();
    mAskWin.dispatchPhase();
    mMessageWin.dispatchPhase();

    if (mBgLayout.mpLayout != nullptr) mBgLayout.mpLayout->Animate(0);
    if (mPictureLayout.mpLayout != nullptr) mPictureLayout.mpLayout->Animate(0);
    if (mMarkerLayout.mpLayout != nullptr) mMarkerLayout.mpLayout->Animate(0);

    // Only the area names of the floor shown.
    if (mAreaNames.slots[0].layout != nullptr) {
        for (u8 i = 0; i < mAreaNames.count; i++) {
            bool isShown = false;
            f32 y = mAreaNames.slots[i].posY;

            u8 count = CBdat::getMaxRow(spFloorDataTable);
            for (u8 j = 1; j <= count; j++) {
                s16 height = BdatGetS16Direct(spFloorDataTable, "height", j);
                if (height > y) {
                    if (j == mAreaNames.curFloor) isShown = true;
                    break;
                }
            }

            mAreaNames.slots[i].layout->GetRootPane()->SetVisible(isShown);
            mAreaNames.slots[i].layout->Animate(0);
        }
    }

    if (mCursor.mpLayout != nullptr) {
        mCursor.mpLayout->Animate(0);

        mCursor.mFloorCur.Animate();

        if (mCursor.mPlayerFloorId != 0) {
            mCursor.mFloorMarker.Animate();
        }

        if (mCursor.mEntries[mCursor.mFloorIndex].mRowCount != 0) {
            mCursor.mLandCur.Animate();
        }

        mCursor.mTargetCur.Animate();
    }

    if (mLegendVisible && mLegendLayout.mpLayout != nullptr) {
        mLegendLayout.mpLayout->Animate(0);
    }
}

// name-guess: draws the list of floors with its cursors, and the cursor of the target also without the list.
// Free function of this file, not a member in the header: retail keeps "nul_arw00" among the strings of this unit.
static inline void drawFloorCursor(CFloorMapCursor& cursor, nw4r::lyt::DrawInfo* drawInfo) {
    if (cursor.mListVisible) {
        if (!cursor.mpLayout) return;
        drawLayout(cursor.mpLayout, drawInfo, 0, 1);
        if (cursor.mFloorCur.mpLayout && cursor.mFloorCur.mVisible)
            drawLayout(cursor.mFloorCur.mpLayout, drawInfo, 0, 1);
        if (cursor.mPlayerFloorId && cursor.mFloorMarker.mpLayout && cursor.mFloorMarker.mVisible)
            drawLayout(cursor.mFloorMarker.mpLayout, drawInfo, 0, 1);
        if (cursor.mCursorRow >= 0) {
            int arrowShown;
            if (!cursor.mFloorCur.mpLayout) {
                arrowShown = 0;
            } else {
                nw4r::lyt::Pane* arrow =
                    cursor.mFloorCur.mpLayout->GetRootPane()
                        ->FindPaneByName("nul_arw00", 1);
                arrowShown = arrow->IsVisible() ? 1 : 0;
            }
            if (!arrowShown) {
                if (cursor.mEntries[cursor.mFloorIndex].mRowCount) {
                    if (cursor.mLandCur.mpLayout && cursor.mLandCur.mVisible)
                        drawLayout(cursor.mLandCur.mpLayout, drawInfo, 0, 1);
                }
            }
        }
    }
    if (cursor.mTargetCur.mpLayout && cursor.mTargetCur.mVisible)
        drawLayout(cursor.mTargetCur.mpLayout, drawInfo, 0, 1);
}

// name-guess: CFloorMap::Draw
void CFloorMap::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mLoaded) return;
    if (!mState) return;
    if (mBgLayout.mpLayout)
        drawLayout(mBgLayout.mpLayout, drawInfo, 0, 1);
    if (mPictureLayout.mpLayout)
        drawLayout(mPictureLayout.mpLayout, drawInfo, 0, 1);
    if (mMarkerLayout.mpLayout)
        drawLayout(mMarkerLayout.mpLayout, drawInfo, 0, 1);
    if (mAreaNames.slots[0].layout) {
        for (u8 i = 0; i < mAreaNames.count; i++) {
            drawLayout(mAreaNames.slots[i].layout, drawInfo, 0, 1);
        }
    }
    drawFloorCursor(mCursor, drawInfo);
    if (mCursor.mListVisible)
        mScrollBar.draw(drawInfo);
    if (mLegendVisible && mLegendLayout.mpLayout)
        drawLayout(mLegendLayout.mpLayout, drawInfo, 0, 1);
    mAskWin.drawLayout(drawInfo);
    mMessageWin.drawLayout(drawInfo);
    if (mAskCursor >= 0)
        mAskCur.DrawLayout(drawInfo);
}

// name-guess: CFloorMap::Teardown
void CFloorMap::Teardown() {
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mMapArcFile);
    closeFileHandle(&mMapImageFile);

    if (mLoaded) {
        mLoaded = false;
        mReady = false;
        CDeviceVI::waitForDrawDone();

        if (mBufTimer.mpBuf != nullptr) {
            DELETE_OBJ(mBufTimer.mpBuf);
        }
        if (mMapImage != nullptr) {
            mtl::MemManager::deallocate(mMapImage);
            mMapImage = nullptr;
        }

        releaseArcResourceAccessor(mArcResAcc);
        releaseArcResourceAccessor(mMapArcResAcc);
        mMemRegion.deleteRegion();
        mMapMemRegion.deleteRegion();

        mScrollBar.Teardown();
        mAskCur.cleanup();
        mAskWin.termLayout();
        mMessageWin.termLayout();

        if (mBgLayout.mpLayout != nullptr) {
            delete mBgLayout.mpLayout;
            mBgLayout.mpLayout = nullptr;
        }
        if (mPictureLayout.mpLayout != nullptr) {
            delete mPictureLayout.mpLayout;
            mPictureLayout.mpLayout = nullptr;
        }

        mMarkerLayout.ReleaseMarkers();

        mAreaNames.Release();

        if (mCursor.mpLayout != nullptr) {
            delete mCursor.mpLayout;
            mCursor.mpLayout = nullptr;
        }
        if (mCursor.mFloorCur.mpLayout != nullptr) {
            delete mCursor.mFloorCur.mpLayout;
            mCursor.mFloorCur.mpLayout = nullptr;
        }
        if (mCursor.mFloorMarker.mpLayout != nullptr) {
            delete mCursor.mFloorMarker.mpLayout;
            mCursor.mFloorMarker.mpLayout = nullptr;
        }
        if (mCursor.mLandCur.mpLayout != nullptr) {
            delete mCursor.mLandCur.mpLayout;
            mCursor.mLandCur.mpLayout = nullptr;
        }
        if (mCursor.mTargetCur.mpLayout != nullptr) {
            delete mCursor.mTargetCur.mpLayout;
            mCursor.mTargetCur.mpLayout = nullptr;
        }
        if (mLegendLayout.mpLayout != nullptr) {
            delete mLegendLayout.mpLayout;
            mLegendLayout.mpLayout = nullptr;
        }
    }
}

// name-guess: CFloorMap::IsReady
bool CFloorMap::IsReady() {
    if (mScrollBar.isReady()) {
        return mReady;
    }
    return false;
}
bool CFloorMap::IsLoaded() { return mLoaded; }

// name-guess: CFloorMap::ShowPrevFloor. Past the first floor comes the last.
void CFloorMap::ShowPrevFloor() {
    if (!mCursor.mListVisible) return;
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    mCursor.mFloorIndex--;
    if (mCursor.mFloorIndex < 0) {
        mCursor.mFloorIndex = mCursor.mFloorCount - 1;
    }

    mCursor.mCursorRow = -1;
    mCursor.mTopRow = 0;

    mCursor.UpdateFloorCur();
    mCursor.ShowRows();

    if (mCursor.mpScrollBar) {
        nw4r::math::VEC3 vec(-120.0f, -50.0f, 0.0f);
        mCursor.mpScrollBar->setRootPaneTranslate(&vec);
        mCursor.mpScrollBar->UpdateThumb(5, mCursor.mEntries[mCursor.mFloorIndex].mRowCount);
        mCursor.mpScrollBar->PlaceThumb(0);
    }

    mCursor.mFloorCur.StartTransition();
    closeFileHandle(&mMapImageFile);

    u8 floorId = mCursor.GetCurFloorId();
    if (floorId == 0) floorId = 1;

    char fname[0x80];
    sprintf(fname, "menu/jp/tpl/%s", MakeTplNameSysFile(GetFloorMapTplId(floorId)));
    mMapImageFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), fname, this, 0, 0);
    playUISound(0xA);
}

// name-guess: CFloorMap::ShowNextFloor. Past the last floor comes the first.
void CFloorMap::ShowNextFloor() {
    if (!mCursor.mListVisible) return;
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    mCursor.mFloorIndex++;
    if (mCursor.mFloorIndex >= mCursor.mFloorCount) {
        mCursor.mFloorIndex = 0;
    }

    mCursor.mCursorRow = -1;
    mCursor.mTopRow = 0;

    mCursor.UpdateFloorCur();
    mCursor.ShowRows();

    if (mCursor.mpScrollBar) {
        nw4r::math::VEC3 vec(-120.0f, -50.0f, 0.0f);
        mCursor.mpScrollBar->setRootPaneTranslate(&vec);
        mCursor.mpScrollBar->UpdateThumb(5, mCursor.mEntries[mCursor.mFloorIndex].mRowCount);
        mCursor.mpScrollBar->PlaceThumb(0);
    }

    mCursor.mFloorCur.StartTransition();
    closeFileHandle(&mMapImageFile);

    u8 floorId = mCursor.GetCurFloorId();
    if (floorId == 0) floorId = 1;

    char fname[0x80];
    sprintf(fname, "menu/jp/tpl/%s", MakeTplNameSysFile(GetFloorMapTplId(floorId)));
    mMapImageFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), fname, this, 0, 0);
    playUISound(0xA);
}

// name-guess: MoveAskCursor. Puts the cursor on the answer mAskCursor.
void CFloorMap::MoveAskCursor() {
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mAskWin, mAskCursor);
    mAskCur.setRootPaneTranslate(&pos);
}

// name-guess: GetLandPos. Place of a landmark in the layout, with the zoom of the map.
nw4r::math::VEC3 CFloorMapMarkerLayout::GetLandPos(u16 id) {
    nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);
    char buf[0x20];
    sprintf(buf, "pic_land%d", id);
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    if (pane != nullptr) {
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

// name-guess: CFloorMap::MoveViewUp. The cursor follows to the landmark in the middle.
void CFloorMap::MoveViewUp() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    f32 min = -784.0f;
    mPosY -= 7.2f;
    if (mPosY <= min) mPosY = min;
    SetLayoutTranslate();
    u32 landmark = mMarkerLayout.PickLandmark();
    mCursor.SelectLandmark(landmark);
    mSnapPending = 1;
}

// name-guess: CFloorMap::MoveViewDown
void CFloorMap::MoveViewDown() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    f32 max = 784.0f;
    mPosY += 7.2f;
    if (mPosY >= max) mPosY = max;
    SetLayoutTranslate();
    u32 landmark = mMarkerLayout.PickLandmark();
    mCursor.SelectLandmark(landmark);
    mSnapPending = 1;
}

// name-guess: CFloorMap::MoveViewLeft
void CFloorMap::MoveViewLeft() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    f32 sx = mBgLayout.GetLayout()->GetRootPane()->FindPaneByName("nul_proportion", 1)->GetScale().x;
    f32 range = 2048.0f * sx - 640.0f;
    f32 limit = 0.5f * range;
    mPosX += 7.2f;
    if (mPosX >= limit) mPosX = limit;

    SetLayoutTranslate();

    u32 landmark = mMarkerLayout.PickLandmark();
    mCursor.SelectLandmark(landmark);
    mSnapPending = 1;
}

// name-guess: CFloorMap::MoveViewRight
void CFloorMap::MoveViewRight() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;

    f32 sx = mBgLayout.GetLayout()->GetRootPane()->FindPaneByName("nul_proportion", 1)->GetScale().x;
    f32 range = 2048.0f * sx - 640.0f;
    f32 limit = -1.0f * (0.5f * range);
    mPosX -= 7.2f;
    if (mPosX <= limit) mPosX = limit;

    SetLayoutTranslate();

    u32 landmark = mMarkerLayout.PickLandmark();
    mCursor.SelectLandmark(landmark);
    mSnapPending = 1;
}

// name-guess: CFloorMap::Confirm. Confirm: closes the message, takes the answer, or asks whether to go to the
// landmark under the cursor.
void CFloorMap::Confirm() {
    if (!mCursor.GetCurFloorRowCount()) return;
    if (!mAskWin.isIdle()) return;

    if (mMessageWin.isOpened()) {
        if (!mMessageWin.isIdle()) return;
        mMessageWin.close();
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
        mAskWin.close();
        mAskActive = false;
        return;
    }

    u16 landmark = mCursor.GetCurRowId();
    if (!landmark) return;

    if (mCursor.IsCurRowLocked()) {
        // The landmark is locked: the message depends on the scenario.
        u16 message = 0x16;
        if (sCurrentMapId == 0xD) {
            u16 scenario = getGameFlag(FLAG_SCENARIO);
            if (0x171 <= scenario && scenario <= 0x194) message = 0x15;
        } else if (sCurrentMapId == 0x17) {
            u16 scenario = getGameFlag(FLAG_SCENARIO);
            if (0x15F <= scenario && scenario <= 0x16A) message = 0x15;
        } else if (sCurrentMapId == 0x18) {
            u16 scenario = getGameFlag(FLAG_SCENARIO);
            if (0x15F <= scenario && scenario <= 0x16A) message = 0x15;
        }
        if (getGimmickGlobal()->mFlags & (CGimmickGlobal::FLAG_LOCK_ACTIVE | CGimmickGlobal::FLAG_NO_MAP_JUMP)) message = 0x15;

        char* name = BdatGetStrByTableKey("MNU_sysmes", "name", message);
        mMessageWin.setTexts(name, nullptr);
        mMessageWin.setButtonHelp(1);
        mMessageWin.open();
        playUISound(5);
        return;
    }

    if (getGameFlag(0x3212)) {
        char* name = BdatGetStrByTableKey("MNU_sysmes", "name", 0x15);
        mMessageWin.setTexts(name, nullptr);
        mMessageWin.setButtonHelp(1);
        mMessageWin.open();
        playUISound(5);
        return;
    }

    char* landmarkName = BdatGetStrByTableKey("landmarklist", "name", landmark);
    char* question = BdatGetStrByTableKey("MNU_map", "name", 7);
    char* yes = BdatGetStrByTableKey("MNU_map", "name", 8);
    char* no = BdatGetStrByTableKey("MNU_map", "name", 9);
    mAskWin.setTexts(question, landmarkName);
    mAskWin.setAnswers(yes, no);
    mAskWin.setButtonHelp(0);
    mAskWin.open();
    mAskCursor = 0;
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mAskWin, 0);
    mAskCur.setRootPaneTranslate(&pos);
    mAskCur.SetVisible(1);
    mAskActive = true;
    mCursor.mListVisible = true;
    playUISound(3);
}

// Selects the floor table of a map; maps 19 and 20 share one, 0 and 1 have none.
void CFloorMap::SetMapTable(u8 id) {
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
        spFloorDataTable = nullptr;
        break;
    }
}

// name-guess: CFloorMap::IsScrolling
bool CFloorMap::IsScrolling() {
    return mState == FLOOR_MAP_STATE_SCROLLING;
}

// name-guess: CFloorMap::GetSelectedLandmark
u16 CFloorMap::GetSelectedLandmark() { return mSelectedLandmark; }

bool CFloorMap::IsAskActive() { return mAskActive; }

// name-guess: CFloorMap::CancelAsk
void CFloorMap::CancelAsk() {
    if (mAskActive && mAskWin.isIdle()) {
        mAskCur.SetVisible(0);
        mAskWin.close();
        mAskActive = false;
        playUISound(6);
    }
}

// name-guess: CFloorMap::SetFloorArrowVisible
void CFloorMap::SetFloorArrowVisible(bool visible) {
    nw4r::lyt::Layout* layout = mCursor.mFloorCur.mpLayout;
    if (!layout) return;
    nw4r::lyt::Pane* arrow =
        layout->GetRootPane()->FindPaneByName(
        "nul_arw00", 1);
    arrow->SetVisible(visible);
}

// name-guess: CFloorMap::GetFloorCount
u8 CFloorMap::GetFloorCount() {
    return CBdat::getMaxRow(spFloorDataTable);
}

// name-guess: CFloorMap::ToggleList
void CFloorMap::ToggleList() {
    if (mAskActive) return;
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    mCursor.mListVisible = !mCursor.mListVisible;
}

// name-guess: CFloorMap::IsListActive
bool CFloorMap::IsListActive() {
    if (mAskActive) return false;
    return mCursor.mListVisible;
}

// name-guess: CFloorMap::IsListVisible
bool CFloorMap::IsListVisible() { return mCursor.mListVisible; }

// name-guess: CFloorMap::HasCursorRow. Whether a landmark is under the cursor.
bool CFloorMap::HasCursorRow() {
    return mCursor.GetCurRowId() != 0;
}

// name-guess: CFloorMap::ToggleLegend
void CFloorMap::ToggleLegend() {
    if (mAskWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    mLegendVisible = !mLegendVisible;
}

// name-guess: CFloorMap::IsSysWinBusy
bool CFloorMap::IsSysWinBusy() {
    if (mAskWin.isOpened()) return true;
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
u8 CFloorMap::FindPlayerFloor() {
    u8 floor = 0;
    if ((u8)gCurFldMapRow == sCurrentMapId) {
        if (spFloorDataTable != nullptr) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != nullptr) {
                int count = CBdat::getMaxRow(spFloorDataTable);
                for (u8 i = 1; i <= count; i++) {
                    s16 height = BdatGetS16Direct(spFloorDataTable, "height", i);
                    f32 y = ((cf::CfObject*)player)->getPosVector()->y;
                    if ((f32)height > y) {
                        floor = i;
                        break;
                    }
                }
            }
        }
    } else {
        if (spFloorDataTable != nullptr) {
            u16 rowId = sFirstLandmarkOfMap[sCurrentMapId];
            if (rowId != 0) {
                ml::CVec3 pos;
                ml::CVec3 rowPos;
                cf::CfBdat::readLandmarkPos(rowPos, rowId);
                pos = rowPos;
                int count = CBdat::getMaxRow(spFloorDataTable);
                for (u8 i = 1; i <= count; i++) {
                    s16 height = BdatGetS16Direct(spFloorDataTable, "height", i);
                    if ((f32)height > pos.y) {
                        floor = i;
                        break;
                    }
                }
            }
        }
    }
    return floor;
}

// name-guess: CFloorMap::UpdateMapView. Once every file has arrived, centres the map on the player and places the cursor.
inline void CFloorMap::UpdateMapView() {
    if (mArcResAcc != nullptr && mMapArcResAcc != nullptr && mBdatFile == nullptr) {
        if (FindPlayerFloor()) {
            nw4r::math::VEC3 playerPos = mMarkerLayout.GetPlayerMapPos();
            mPosX -= playerPos.x;
            mPosY -= playerPos.y;
        }
        SetLayoutTranslate();
        u32 landmark = mMarkerLayout.PickLandmark();
        mCursor.SelectLandmark(landmark);
        mReady = true;
        mLoaded = true;
        mState = FLOOR_MAP_STATE_IDLE;
    }
}

bool CFloorMap::OnFileEvent(CEventFile* event) {
    CFileHandle* handle = event->mFileHandle;

    if (mArcFile == handle) {
        int mem2 = mtl::MemManager::getHandleMEM2();
        (&mMemRegion)
            ->createRegion(mem2, 0x80000, "CFloorMapLyt", 0);
        CLayoutRegionScope guard(&mMemRegion);

        u8* data = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");

        mBgLayout.mpLayout = nullptr;
        mBgLayout.mpArcResAcc = mArcResAcc;
        mBgLayout.BuildBgLayout();

        mMarkerLayout.mpLayout = nullptr;
        mMarkerLayout.mpArcResAcc = mArcResAcc;
        mMarkerLayout.pane = nullptr;
        mMarkerLayout.mFloorId = 0;
        mMarkerLayout.BuildMarkerLayout();

        mAreaNames = CFloorMapAreaNames(mArcResAcc);
        mAreaNames.Load();

        mLegendLayout.SetAccessor(mArcResAcc);
        mLegendVisible = false;
        mLegendLayout.BuildLegendLayout();

        mAskCur = CCur18(CUICfManager::getArcResourceAccessor());
        mAskCur.initLayout();

        UpdateMapView();

        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mMapArcFile == handle) {
        int mem2 = mtl::MemManager::getHandleMEM2();
        (&mMapMemRegion)
            ->createRegion(mem2, 0x14000, "CFloorMapMap", 0);
        // The original guards the wrong region here: it should be mMapMemRegion.
        CLayoutRegionScope guard(&mMemRegion);

        u8* data = mMapArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mMapArcResAcc = CLibLayout::createArcResourceAccessor();
        mMapArcResAcc->Attach(data, "arc");

        mPictureLayout.mpLayout = nullptr;
        mPictureLayout.mpArcResAcc = mMapArcResAcc;

        buildLayout(&mPictureLayout.mpLayout,
                      mPictureLayout.mpArcResAcc,
                      FloorMap_GetFloorLayoutName(sCurrentMapId));

        UpdateMapView();

        mMapArcFile = nullptr;
        mMapMemRegion.validateHeap();
        return true;
    }

    // The picture of the floor: the old one is freed a frame later.
    if (mMapImageFile == handle) {
        mBufTimer = CFloorMapBufTimer(mMapImage, 1.0f);
        mMapImage = reinterpret_cast<TPLPalette*>(mMapImageFile->getData());

        mMarkerLayout.ShowFloor(mCursor.GetCurFloorId());

        mAreaNames.curFloor = mCursor.GetCurFloorId();
        u8 rowCount = mCursor.GetCurFloorRowCount();
        for (u8 i = 0; i < rowCount; i++) {
            mMarkerLayout.PlaceLandmark(mCursor.GetRowId(i),
                                                 mCursor.GetCurFloor().mRows[i].type,
                                                 mCursor.GetCurFloor().mRows[i].pos);
        }

        u32 landmark = mMarkerLayout.PickLandmark();
        mCursor.SelectLandmark(landmark);

        mPictureLayout.ShowFloor(mMapImage,
                      mCursor.GetCurFloorId(),
                      mCursor.mFloorCount, sCurrentMapId);
        mMapImageFile = nullptr;
        return true;
    }

    if (mBdatFile == handle) {
        CBdat::setBdatEntry(2, mBdatFile->getData());
        mBdatFile = nullptr;

        UpdateMapView();
        return true;
    }

    return false;
}
