#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CCollepedia.hpp"
#include "kyoshin/cf/CItem.hpp"
#include <revolution/tpl/TPL.h>
#include "nw4r/lyt.h"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// name-guess: 30-entry BDAT category row lookup table owned by this TU.
static const u16 sClpPageCategoryTable[30] = {
    0x0000, 0x0000, 0x0001, 0x0008, 0x000F, 0x0016, 0x001A, 0x0020, 0x0027, 0x002E, 0x0000, 0x0032, 0x0036, 0x003C, 0x0000, 0x0040, 0x0047, 0x004E, 0x0054, 0x0058, 0x0000, 0x005F, 0x0000, 0x0066, 0x006D, 0x0074, 0x0078, 0x0000, 0x0000, 0x0000
};

int sprintf(char*, const char*, ...);


CCLPCur::CCLPCur(nw4r::lyt::ArcResourceAccessor* pAccessor) {
    mArcResAcc = pAccessor;
    mpLayout = nullptr;
    mpAnimTrans0 = nullptr;
    mpAnimTrans1 = nullptr;
    mActive = 0;
    mVisible = 0;
}

CCLPCur::~CCLPCur() {}

void CCLPCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs09.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc,
        "mf00_reg00_curs09_roop.brlan");

    // Set up position for first pane
    nw4r::math::VEC3 vec1(334.0f, 4.0f, 0.0f);

    // Find first pane and copy position
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(
        "pic_pgarw_r", true);
    pane1->SetTranslate(vec1);

    // Set up position for second pane
    nw4r::math::VEC3 vec2(-324.0f, 4.0f, 0.0f);

    // Find second pane and copy position
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(
        "pic_pgarw_l", true);
    pane2->SetTranslate(vec2);

    // Call UnbindAllAnimation, then bind specific ones
    mpLayout->UnbindAllAnimation();

    rebindAnim();
}

void CCLPCur::animate() {
    if (mpLayout == nullptr) return;
    if (mVisible == 0) {
        advanceAnimTransform(mpAnimTrans0, 1.0f);
    }
    mpLayout->Animate(0);
}

void CCLPCur::drawLyt(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == nullptr) return;
    if (mActive == 0) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
}

void CCLPCur::cleanup() {
    mActive = 0;
    mpAnimTrans0 = nullptr;
    mpAnimTrans1 = nullptr;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CCLPCur::rebindAnim() {
    mpLayout->UnbindAnimation(mpAnimTrans1);
    mpLayout->BindAnimation(mpAnimTrans0);
    mpLayout->SetAnimationEnable(mpAnimTrans0, true);
    mpAnimTrans0->SetFrame(0.0f);
    mpLayout->Animate(0);
}

void CLPPageInfo::initPgInfo(nw4r::lyt::ArcResourceAccessor* pAccessor) {
    mpAccessor = pAccessor;
    mpLayout = 0;
    mpAnimTrans = 0;
    mState = CLPPageInfo::CLP_PAGE_STATE_CLOSED;
    mAnimDone = 1;
    mDetailShown = 0;
}

CLPPageInfo::~CLPPageInfo() {}

void CLPPageInfo::setupDetPg() {
    buildLayout(&mpLayout, mpAccessor, "mf70_cf60_syswin12.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans, mpAccessor, "mf70_cf60_syswin12_in.brlan");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* fontHandle = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, fontHandle);

    nw4r::ut::PackedFont* font9C = CUICfManager::getBattleFont02();
    setLayoutTextBoxFont(mpLayout, "txt_sysmes03_00", font9C);
    setLayoutTextBoxFont(mpLayout, "txt_sysmes04_00", font9C);

    mpLayout->SetAnimationEnable(mpAnimTrans, true);
    mpLayout->Animate(0);

    // Fixed description/label panes: five category labels plus the header.
    const char* cat12 = BdatTouchStringCell("MNU_collect", "name", 12);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes02", cat12, 0);
    const char* cat15 = BdatTouchStringCell("MNU_collect", "name", 15);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes03", cat15, 0);
    const char* cat16 = BdatTouchStringCell("MNU_collect", "name", 16);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes04", cat16, 0);
    const char* cat13 = BdatTouchStringCell("MNU_collect", "name", 13);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_slct01", cat13, 0);
    const char* cat14 = BdatTouchStringCell("MNU_collect", "name", 14);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_slct02", cat14, 0);
    const char* keyHelp = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", keyHelp, 0);

    // Sample-texture msg id: lookup table picked by controller type; result is
    // arg2 of the id lookup (retail keeps it in r4 across the branch merge).
    const char* texTable = cf::CfGameManager::isClassicController(-1) != 0
        ? "fileID_2" : "fileID_1";

    u16 id = BdatGetU16ByTableKey("MNU_kyeassign", texTable, 0x2b);
    char* texName = MakeTplNameSysFile(id);

    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager::getArcResourceAccessor();
    TPLPalette* resource = (TPLPalette*)resAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, NULL);

    if (resource != NULL) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn00", resource);

        // TPL dims captured before the pane lookup (retail keeps them in
        // callee-saved regs across FindPaneByName).
        TPLHeader* header = resource->descriptorArray->textureHeader;
        u16 w = header->width;
        u16 h = header->height;

        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
        if (pane != NULL) {
            pane->SetSize(nw4r::lyt::Size((f32)(u32)w, (f32)(u32)h));
        }
    }
}

void CLPPageInfo::delPageLyt() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CLPPageInfo::updPgState() {
    if (mpLayout == nullptr) {
        return;
    }
    switch ((int)mState) {
    case CLPPageInfo::CLP_PAGE_STATE_OPENING:
        pgOpenDone();
        break;
    case CLPPageInfo::CLP_PAGE_STATE_CLOSING:
        pgCloseEnd();
        break;
    }
    mpLayout->Animate(0);
}

void CLPPageInfo::openDetail() {
    if (mState != CLPPageInfo::CLP_PAGE_STATE_CLOSED) return;
    mState = CLPPageInfo::CLP_PAGE_STATE_OPENING;
    mAnimDone = 0;
    mDetailShown = 1;
    playUISound(0xD);
}

void CLPPageInfo::closeDetPg() {
    if (mState != CLPPageInfo::CLP_PAGE_STATE_OPEN) return;
    mState = CLPPageInfo::CLP_PAGE_STATE_CLOSING;
    mAnimDone = 0;
    playUISound(0xE);
}

// One of `arg` held items is put in.
void CLPPageInfo::setPageNum(unsigned char arg) {
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes03_00", (unsigned char)1);
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes04_00", arg);
}

// name-guess: the retail pool contains an orphan "txt_sysmes01" between
// pic_btn00 and pic_btnbs01; its original caller was link-stripped.
void CLPPageInfo::setSysMessage01Pane() {
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes01", 0);
}

void CLPPageInfo::setPageTex(TPLPalette* buttonTex, TPLPalette* iconTex) {
    if (buttonTex != NULL) {
        PaneSetTexPaletteByName(mpLayout, "pic_btnbs01", buttonTex);
    }
    if (iconTex != NULL) {
        PaneSetTexPaletteByName(mpLayout, "pic_icon01", iconTex);
    }
}

// Position of an answer.
nw4r::math::VEC3 CLPPageInfo::calcCurPos(u8 arg3) {
    char buf[0x28];
    sprintf(buf, "txt_slct%02d", arg3 + 1);
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    return ScalePaneWorldPos(pane1, pane2, mpLayout->GetRootPane());
}

void CLPPageInfo::pgOpenDone() {
    if (advanceAnimTransform(mpAnimTrans, 1.0f) != 0) {
        mState = CLPPageInfo::CLP_PAGE_STATE_OPEN;
        mAnimDone = 1;
    }
}

void CLPPageInfo::pgCloseEnd() {
    if (AnimRewindFrame(mpAnimTrans, 1.0f) != 0) {
        mState = CLPPageInfo::CLP_PAGE_STATE_CLOSED;
        mAnimDone = 1;
        mDetailShown = 0;
    }
}

CLPCatalog* CLPCatalog::initEStore() {
    mCount = 0;
    mCurrentPage = -1;
    memset(&mPageTable, 0, sizeof(mPageTable));
    return this;
}

CLPCatalog::~CLPCatalog() {}

// One page per visited map, sorted by the map list, with the items of the collection in rows of one
// sub-category each.
void CLPCatalog::buildPages() {
    // Every collectable item of the item table.
    u16 n = 0;
    u16 ids[300];
    u16 numIds = CBdat::getMaxRow(::cf::CfBdat::spItmItemListFileData);
    for (u16 id = 1; id <= numIds; id++) {
        if ((u8)BdatGetItemType(id) == 0xa) {
            ids[n++] = id;
            if (n >= 300) break;
        }
    }

    // One page per map (four maps have none) whose landmark list has a discovered area entry.
    BdatHeader* maps = ::cf::CfBdat::spFldMapListFileData;
    BdatHeader* landmarks = ::cf::CfBdat::spLandmarkListFileData;
    int numLandmarks = CBdat::getMaxRow(landmarks);
    for (u8 cat = 2; cat <= 0x19; cat++) {
        if (cat == 10 || cat == 14 || cat == 20 || cat == 22) continue;
        for (int i = 1; i <= numLandmarks; i++) {
            u8 map = BdatGetU8Direct(landmarks, "mapID", i);
            if (map == cat &&
                BdatGetU8Direct(landmarks, "category", i) == 0 &&
                getGameFlag(i + FLAG_LANDMARK) != 0) {
                mPageTable.mPages[mCount++].mCategory = cat;
                break;
            }
        }
    }

    // Bubble-sort the pages by their map's sort key.
    for (u8 i = 0; i < mCount; i++) {
        BOOL swapped = FALSE;
        for (u8 j = 0; j < mCount - 1 - i; j++) {
            u8 map = mPageTable.mPages[j].mCategory;
            u8 nextMap = mPageTable.mPages[j + 1].mCategory;
            u8 order = BdatGetU8Direct(maps, "index", map);
            u8 nextOrder = BdatGetU8Direct(maps, "index", nextMap);
            if (order > nextOrder) {
                mPageTable.mPages[j].mCategory ^= mPageTable.mPages[j + 1].mCategory;
                mPageTable.mPages[j + 1].mCategory ^= mPageTable.mPages[j].mCategory;
                mPageTable.mPages[j].mCategory ^= mPageTable.mPages[j + 1].mCategory;
                swapped = TRUE;
            }
        }
        if (!swapped) break;
    }

    // Select the page of the current map.
    for (u8 i = 0; i < mCount; i++) {
        u8 map = mPageTable.mPages[i].mCategory;
        if (map == gCurFldMapRow) {
            mCurrentPage = i;
            break;
        }
    }

    // Append the sentinel page (category 0x1a); without a page for the current
    // map it is the selected one.
    mPageTable.mPages[mCount++].mCategory = 0x1a;
    if (mCurrentPage == -1) {
        mCurrentPage = mCount - 1;
    }

    // Distribute the items across the pages' grids. An item whose sub-category
    // differs from the previous row's starts a new row.
    u8 row;
    u8 col = 0;
    for (u8 page = 0; page < mCount; page++) {
        u8 cat = mPageTable.mPages[page].mCategory;
        row = 0;
        for (u16 i = 0; i < n; i++) {
            u16 itemId = ids[i];
            u16 kind = BdatGetItemId(itemId);
            u8 map = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "mapID", kind);
            if (map == cat) {
                u8 sub = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", kind);
                if (row == 0) {
                    mPageTable.mPages[page].mRows[row].mSubCategory = sub;
                    col = 0;
                    fillEntry(page, row, col++, itemId);
                    row++;
                } else if (sub != mPageTable.mPages[page].mRows[row - 1].mSubCategory) {
                    mPageTable.mPages[page].mRows[row].mSubCategory = sub;
                    col = 0;
                    fillEntry(page, row, col++, itemId);
                    row++;
                } else {
                    fillEntry(page, row - 1, col++, itemId);
                }
            }
        }
        mPageTable.mPages[page].mRowCount = row;
    }

    updateProg();
}

bool CLPCatalog::isClaimable(u8 arg1, u8 arg2) {
    if (arg1 >= 6) return false;
    if (arg2 >= 5) return false;
    return mPageTable.mPages[mCurrentPage].mRows[arg1].mCells[arg2].mState == CLPCell::CLP_CELL_STATE_HELD;
}

// Puts an item into the collection and takes one of it away.
void CLPCatalog::selectItem(u8 row, u8 col) {
    if (row >= 6) return;
    if (col >= 5) return;

    cf::CtrlObjectParamWork::setCollepediaFlag(
        mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mKind, 1);

    mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_COLLECTED;

    u8 count = getCellCnt(row, col);
    s32 remaining = count - 1;

    u16 itemId =
        mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mItemId;
    CItemData* res = CItemBlock::findItemByFamily(itemId);

    if (remaining <= 0) {
        CItemImpl* itemInst = res->getImpl();
        itemInst->clear(res);
    } else {
        (res)->initFromFamily(itemId, remaining);
    }

    updateProg();
}

void CLPCatalog::nextPageIx() {
    mCurrentPage++;
    if (mCurrentPage >= (s32)mCount) {
        mCurrentPage = 0;
    }
}

void CLPCatalog::prevPageIx() {
    mCurrentPage = mCurrentPage - 1;
    if ((signed char)mCurrentPage < 0) {
        mCurrentPage = mCount - 1;
    }
}

char* CLPCatalog::getPageNam() {
    u8 val = mPageTable.mPages[mCurrentPage].mCategory;
    if (val == 0x1a) {
        return BdatTouchStringCell("MNU_collect", "name", 0x14);
    } else {
        return BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", val);
    }
}

u8 CLPCatalog::getPageCat() {
    return mPageTable.mPages[mCurrentPage].mCategory;
}

char* CLPCatalog::getRowName(u8 index) {
    if (index >= 6) return 0;
    u8 val = mPageTable.mPages[mCurrentPage].mRows[index].mSubCategory;
    if (val != 0) {
        return BdatTouchStringCell("MNU_collect", "name", val);
    }
    return 0;
}

// name-guess: current page's row count (callers wrap/clamp the row cursor by it)
u8 CLPCatalog::getPageRowCnt() {
    return mPageTable.mPages[mCurrentPage].mRowCount;
}

bool CLPCatalog::getRowDone(u8 index) {
    if (index >= 6) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[index].mDone;
}

u8 CLPCatalog::getRowSubc(u8 index) {
    if (index >= 6) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[index].mSubCategory;
}

u8 CLPCatalog::getCelStat(u8 arg2, u8 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mState;
}

// name-guess: cell sort key at (row, col) on the current page
u16 CLPCatalog::getCelSortKey(u8 arg2, u8 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mSortKey;
}

u16 CLPCatalog::getCelIcon(u8 arg2, u8 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mItemId;
    if (val == 0) return 0;
    return BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", val);
}

float CLPCatalog::getPagePrg() {
    return mPageTable.mPages[mCurrentPage].mProgress;
}

// Name of the item, unless it is missing.
char* CLPCatalog::getEntryStr(u8 arg1, u8 arg2) {
    if (arg1 >= 6) return nullptr;
    if (arg2 >= 5) return nullptr;
    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg1].mCells[arg2].mKind;
    if (val == 0) return nullptr;
    u8 b = mPageTable.mPages[mCurrentPage].mRows[arg1].mCells[arg2].mState;
    if (b == CLPCell::CLP_CELL_STATE_MISSING) return nullptr;
    return BdatGetPtrDirect(::cf::CfBdat::spItmCollectListFileData, "name", val);
}

// Description of the item once it is collected.
char* CLPCatalog::getItemName(u8 arg2, u8 arg3) {
    if (gpClpItemMsgTable == NULL) return NULL;
    if (arg2 >= 6) return NULL;
    if (arg3 >= 5) return NULL;

    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mNameId;
    if (val == 0) return NULL;

    u16 check = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mKind;
    if (cf::CtrlObjectParamWork::getCollepediaFlag(check) != 0) {
        return BdatGetPtrDirect(gpClpItemMsgTable, "comment", val);
    }
    return NULL;
}

// How many of the item are held.
u8 CLPCatalog::getCellCnt(u8 arg2, u8 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mItemId;
    if (val != 0) {
        return (u8)CItemBlock::getFamilyCount(val);
    }
    return 0;
}

bool CLPCatalog::isPageDone() {
    CLPPage* page = &mPageTable.mPages[mCurrentPage];
    return page->mDone;
}

void CLPCatalog::fillEntry(u8 page, u8 row, u8 col, u16 itemId) {
    mPageTable.mPages[page].mRows[row].mCells[col].mItemId = itemId;
    u16 kind = BdatGetItemId(itemId);
    mPageTable.mPages[page].mRows[row].mCells[col].mKind = kind;
    mPageTable.mPages[page].mRows[row].mCells[col].mSortKey =
        BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", itemId);
    mPageTable.mPages[page].mRows[row].mCells[col].mNameId =
        BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemId);

    if (kind == 0) {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_NONE;
    } else if (cf::CtrlObjectParamWork::getCollepediaFlag(kind) != 0) {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_COLLECTED;
    } else if (CItemBlock::findItemByFamily(itemId) != 0) {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_HELD;
    } else {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_MISSING;
    }
}

// Works out which rows and pages are done and the share of each page that is collected.
void CLPCatalog::updateProg() {
    u8* self = (u8*)this;
    u8* group;
    u8* row;
    u8 i;
    u8 groupDone;
    u8 rowCount;
    u8 r;
    u8 rowDone;
    u8 c;

    for (i = 0; i < self[0]; i++) {
        group = self + i * 0x140;
        rowCount = group[5];
        groupDone = 1;
        for (r = 0; r < rowCount; r++) {
            row = group + r * 0x34;
            rowDone = 1;
            for (c = 0; c < 5; c++) {
                u8 state = row[c * 0xA + 0x16];
                if (state == 0) break;
                if (state == 3) continue;
                rowDone = 0;
                break;
            }
            row[0xD] = rowDone;
            if (rowDone == 0) groupDone = 0;
        }
        group[6] = groupDone;
    }

    // Ratio of collected (state 3) columns over columns reached before hitting
    // an empty slot, seeded with the constant below.
    float one = 1.0f;
    {
        u8* row2;
        u8* grp;
        u8 ii;
        for (ii = 0; ii < self[0]; ii++) {
            grp = self + ii * 0x140;
            if (grp[6] != 0) {
                *(float*)(grp + 8) = one;
            } else {
            float denom = 0.0f;
            float num = denom;
            u8 cnt = grp[5];
            u8 rr;
            u8 cc;
            for (rr = 0; rr < cnt; rr++) {
                row2 = grp + rr * 0x34;
                for (cc = 0; cc < 5; cc++) {
                    u8 state = row2[cc * 0xA + 0x16];
                    if (state == 0) break;
                    if (state == 3) num += one;
                    denom += one;
                }
            }
            *(float*)(grp + 8) = num / denom;
            }
        }
    }
}

CCollepedia::CCollepedia()
    : mArcFile(nullptr), mIconArcFile(nullptr), mBdatFile(nullptr), mArcResAcc(nullptr),
      mIconArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mAnimCompAll(nullptr), mLoaded(0), mState(COLLEPEDIA_STATE_CLOSED), mTagProcessor(0), mReady(0),
      mIdle(1), mCur07(nullptr), mClpCur(nullptr), mCur18(nullptr), mSysWin(0),
      mCursorCol(0), mCursorRow(0), mAskCursor(0) {
    mCatalog.initEStore();
    mPageInfo.initPgInfo(nullptr);

    // Re-initialise the embedded window from a stack temporary.
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);

    gpClpItemMsgTable = nullptr;
    gpClpCollectMsgTable = nullptr;
}

CCollepedia::~CCollepedia() {}

void CCollepedia::startLoads() {
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/Collepedia.arc", this, 0, 0);

    mIconArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/ItemIcon.arc", this, 0, 0);

    mBdatFile = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_item.bin", this, 0, 0);

    // Virtual call on CSysWin at this+0x9C: loadSystemArc at vtable +0x88.
    mSysWin.loadSystemArc();

    CLPInitTemp tmp;
    tmp._00 = 0;
    tmp._01 = -1;
    memset(&tmp.data, 0, sizeof(tmp.data));
    mCatalog.mCount = tmp._00;
    mCatalog.mCurrentPage = tmp._01;
    mCatalog.mPageTable = tmp.data;

    mCatalog.buildPages();
}

void CCollepedia::doFrameUpd() {
    if (mLoaded == 0) return;
    if (mState == COLLEPEDIA_STATE_CLOSED) return;

    switch (mState) {
    case COLLEPEDIA_STATE_IN:
        waitIntro();
        break;
    case COLLEPEDIA_STATE_INFO_IN:
        enterBrows();
        break;
    case COLLEPEDIA_STATE_BROWSE:
        advanceAnimTransform(mAnimCompAll, 1.0f);
        break;
    case COLLEPEDIA_STATE_INFO_OUT:
        waitOutro();
        break;
    case COLLEPEDIA_STATE_OUT:
        enterIdle();
        break;
    case COLLEPEDIA_STATE_DETAIL_OPENING:
        enabDetCur();
        break;
    case COLLEPEDIA_STATE_DETAIL:
        break;
    case COLLEPEDIA_STATE_DETAIL_CLOSING:
        enterDetail();
        break;
    case COLLEPEDIA_STATE_ROW_DONE_OPENING:
        if (mSysWin.isIdle()) {
            mState = COLLEPEDIA_STATE_ROW_DONE;
        }
        break;
    case COLLEPEDIA_STATE_ROW_DONE:
        break;
    case COLLEPEDIA_STATE_ROW_DONE_CLOSING:
        createItemMulti();
        break;
    case COLLEPEDIA_STATE_WAIT_ROW_REWARD:
        openComplete();
        break;
    case COLLEPEDIA_STATE_PAGE_DONE_OPENING:
        if (mSysWin.isIdle()) {
            mState = COLLEPEDIA_STATE_PAGE_DONE;
        }
        break;
    case COLLEPEDIA_STATE_PAGE_DONE:
        break;
    case COLLEPEDIA_STATE_PAGE_DONE_CLOSING:
        playTblSe();
        break;
    case COLLEPEDIA_STATE_WAIT_PAGE_REWARD:
        if (!CMenuGetItemMulti::isActive()) {
            mState = COLLEPEDIA_STATE_BROWSE;
        }
        break;
    }

    mpLayout->Animate(0);
    mCur07.Update();
    mClpCur.animate(); // +0x6c
    mSysWin.dispatchPhase();
    // Retail calls the second page's state machine with the +0x28EC sub-object
    mPageInfo.updPgState();
    mCur18.Update(); // +0x84
}

void CCollepedia::drawWindow(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded == 0) return;
    if (mState == COLLEPEDIA_STATE_CLOSED) return;
    
    drawLayout(mpLayout, drawInfo, 0, 1);
    mClpCur.drawLyt(drawInfo);
    
    if (mPageInfo.mpLayout != NULL) {
        drawLayout(mPageInfo.mpLayout, drawInfo, 0, 1);
    }
    
    mCur07.DrawLayout(drawInfo);
    mSysWin.drawLayout(drawInfo);
    mCur18.DrawLayout(drawInfo);
}

void CCollepedia::freeAllRes() {
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconArcFile);
    closeFileHandle(&mBdatFile);

    mLoaded = 0;
    mPageInfo.delPageLyt();

    // Free layout at +0x38 via its virtual deleting dtor
    // (single if: `delete` itself emits the second null-check seen in retail)
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }

    // Release arc resource accessors
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mIconArcResAcc);

    // Free heap object at +0x4C via its virtual deleting dtor
    if (mTagProcessor != 0) {
        delete mTagProcessor;
        mTagProcessor = 0;
    }

    // Tear down memory regions backing the layouts
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();

    // Sub-objects at +0x54 and +0x84: cursor cleanup at vtable +0x0C.
    mCur07.cleanup();

    mClpCur.cleanup();
    mSysWin.termLayout();

    mCur18.cleanup();
}

int CCollepedia::winIsReady() {
    if (mSysWin.isReady()) {
        return mReady;
    }
    return 0;
}

int CCollepedia::getInputOk() {
    return mPageInfo.mAnimDone ? mIdle : 0;
}

void CCollepedia::beginOpenS() {
    if (mState != COLLEPEDIA_STATE_CLOSED) return;
    mState = COLLEPEDIA_STATE_IN;
    mIdle = 0;
}

void CCollepedia::reqCloseVw() {
    if (mPageInfo.mAnimDone == 0) return;
    if (!mSysWin.isIdle()) return;
    if (mSysWin.isOpened()) return;
    if (mState != COLLEPEDIA_STATE_BROWSE) return;

    mState = COLLEPEDIA_STATE_INFO_OUT;
    mIdle = 0;
    mCur07.SetVisible(0);

    mpLayout->SetAnimationEnable(mAnimCompAll, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimInfoIn, true);

    playUISound(6);
}

void CCollepedia::cursorLeft() {
    if (mSysWin.isOpened()) return;

    if (mPageInfo.mDetailShown != 0) {
        if (mPageInfo.mAnimDone == 0) return;

        mAskCursor--;
        if (mAskCursor < 0) {
            mAskCursor = 1;
        }
        refreshCur();
    } else {
        if (mState != COLLEPEDIA_STATE_BROWSE) return;

        mCursorRow--;
        if (mCursorRow < 0) {
            mCursorRow = mCatalog.getPageRowCnt() - 1;
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

void CCollepedia::cursorRight() {
    if (mSysWin.isOpened()) return;

    if (mPageInfo.mDetailShown != 0) {
        if (mPageInfo.mAnimDone == 0) return;

        mAskCursor++;
        if (mAskCursor >= 2) {
            mAskCursor = 0;
        }
        refreshCur();
    } else {
        if (mState != COLLEPEDIA_STATE_BROWSE) return;

        mCursorRow++;
        if (mCursorRow >= mCatalog.getPageRowCnt()) {
            mCursorRow = 0;
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

// Past the first cell comes the last cell of the page before.
void CCollepedia::cursorUp() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    if (mCursorCol == 0) {
        prevCatPg();
        mCursorCol = 4;
        refreshCur();
        setSelTxt();
    } else {
        mCursorCol--;
        if (mCursorCol < 0) {
            mCursorCol = 4;
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

// Past the last cell comes the first cell of the next page.
void CCollepedia::cursorDown() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    if (mCursorCol == 4) {
        nextCatPg();
        mCursorCol = 0;
        refreshCur();
        setSelTxt();
    } else {
        mCursorCol++;
        if (mCursorCol >= 5) {
            mCursorCol = 0;
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

void CCollepedia::nextCatPg() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    mCatalog.nextPageIx();
    if (mCursorRow >= mCatalog.getPageRowCnt()) {
        mCursorRow = mCatalog.getPageRowCnt() - 1;
        refreshCur();
    }

    refreshPage();
    setSelTxt();
    playUISound(10);
}

void CCollepedia::prevCatPg() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    mCatalog.prevPageIx();
    if (mCursorRow >= mCatalog.getPageRowCnt()) {
        mCursorRow = mCatalog.getPageRowCnt() - 1;
        refreshCur();
    }

    refreshPage();
    setSelTxt();
    playUISound(10);
}

void CCollepedia::onCancel() {
    u32 state = mState;
    if (state == COLLEPEDIA_STATE_ROW_DONE_OPENING) return;
    if (state == COLLEPEDIA_STATE_ROW_DONE_CLOSING) return;
    if (state == COLLEPEDIA_STATE_WAIT_ROW_REWARD) return;
    if (state == COLLEPEDIA_STATE_PAGE_DONE_OPENING) return;
    if (state == COLLEPEDIA_STATE_PAGE_DONE_CLOSING) return;
    if (state == COLLEPEDIA_STATE_WAIT_PAGE_REWARD) return;

    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isIdle() == 0) return;
        s32 cur = mState;
        switch (cur) {
        case COLLEPEDIA_STATE_ROW_DONE:
            mState = COLLEPEDIA_STATE_ROW_DONE_CLOSING;
            break;
        case COLLEPEDIA_STATE_PAGE_DONE:
            mState = COLLEPEDIA_STATE_PAGE_DONE_CLOSING;
            break;
        }
        mSysWin.advancePhase3();
        return;
    }

    if (mPageInfo.mDetailShown == 0) return;
    if (mPageInfo.mAnimDone == 0) return;

    mPageInfo.closeDetPg();
    mCur18.SetVisible(0);
    mState = COLLEPEDIA_STATE_DETAIL_CLOSING;
    mIdle = 0;
    playUISound(6);
}

void CCollepedia::onConfirm() {
    u32 state = mState;
    if (state == COLLEPEDIA_STATE_ROW_DONE_OPENING) return;
    if (state == COLLEPEDIA_STATE_ROW_DONE_CLOSING) return;
    if (state == COLLEPEDIA_STATE_WAIT_ROW_REWARD) return;
    if (state == COLLEPEDIA_STATE_PAGE_DONE_OPENING) return;
    if (state == COLLEPEDIA_STATE_PAGE_DONE_CLOSING) return;
    if (state == COLLEPEDIA_STATE_WAIT_PAGE_REWARD) return;

    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle() == 0) return;
        switch (mState) {
        case COLLEPEDIA_STATE_ROW_DONE:
            mState = COLLEPEDIA_STATE_ROW_DONE_CLOSING;
            break;
        case COLLEPEDIA_STATE_PAGE_DONE:
            mState = COLLEPEDIA_STATE_PAGE_DONE_CLOSING;
            break;
        }
        mSysWin.advancePhase3();
        return;
    }

    if (mPageInfo.mDetailShown != 0) {
        if (mPageInfo.mAnimDone == 0) return;

        if (mAskCursor == 0) {
            // Yes: puts the item in.
            mCatalog.selectItem(mCursorRow, mCursorCol);
            refreshPage();
            setSelTxt();

            u32 cat = mCatalog.getRowSubc(mCursorRow);
            // Categories 1-8 each have their own fanfare; 0 has none.
            switch (cat) {
            case 1: playUISound(0x4B); break;
            case 2: playUISound(0x4C); break;
            case 3: playUISound(0x4D); break;
            case 4: playUISound(0x4E); break;
            case 5: playUISound(0x4F); break;
            case 6: playUISound(0x50); break;
            case 7: playUISound(0x51); break;
            case 8: playUISound(0x52); break;
            }
            countPlayAward(0x84);
        } else {
            playUISound(6);
        }

        mPageInfo.closeDetPg();
        mCur18.SetVisible(0);
        mState = COLLEPEDIA_STATE_DETAIL_CLOSING;
        mIdle = 0;
        return;
    }

    if (mCatalog.isClaimable(mCursorRow, mCursorCol) == 0) return;

    char* desc = mCatalog.getEntryStr(mCursorRow, mCursorCol);
    LayoutSetTextBoxFmtValue(mPageInfo.mpLayout, "txt_sysmes01", desc, 0);

    mPageInfo.setPageNum(mCatalog.getCellCnt(mCursorRow, mCursorCol));

    char* name1 = MakeTplNameSysFile(mCatalog.getCelIcon(mCursorRow, mCursorCol));
    TPLPalette* tex1 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name1, NULL));

    char* name2 = MakeTplNameSysFile(mCatalog.getCelSortKey(mCursorRow, mCursorCol));
    TPLPalette* tex2 = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name2, NULL));

    mPageInfo.setPageTex(tex1, tex2);
    mPageInfo.openDetail();

    mAskCursor = 0;
    mCur07.SetVisible(0);
    mState = COLLEPEDIA_STATE_DETAIL_OPENING;
    mIdle = 0;
    playUISound(3);
}

int CCollepedia::canClaim() {
    return mCatalog.isClaimable(mCursorRow, mCursorCol);
}

int CCollepedia::isOverlay() {
    if (mSysWin.isOpened()) {
        return 1;
    }
    return mPageInfo.mDetailShown;
}

u32 CCollepedia::isBusy() {
    if (mState != COLLEPEDIA_STATE_BROWSE) {
        return 1;
    }
    if (mSysWin.isOpened()) {
        return 1;
    }
    if (mPageInfo.mDetailShown != 0) {
        return 1;
    }
    return CMenuGetItemMulti::isActive();
}

void CCollepedia::waitIntro() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimCompAll, false);
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = COLLEPEDIA_STATE_INFO_IN;
    }
}

void CCollepedia::enterBrows() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = COLLEPEDIA_STATE_BROWSE;
        mIdle = 1;
        mCur07.SetVisible(1);

        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimCompAll, true);

        refreshCur();
    }
}

void CCollepedia::waitOutro() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimCompAll, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = COLLEPEDIA_STATE_OUT;
    }
}

void CCollepedia::enterIdle() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = COLLEPEDIA_STATE_CLOSED;
        mCur07.SetVisible(0);
    }
}

void CCollepedia::enabDetCur() {
    if (mPageInfo.mAnimDone == 0) return;
    mState = COLLEPEDIA_STATE_DETAIL;
    mIdle = 1;
    mCur18.SetVisible(1);
    refreshCur();
}

// The detail page has closed: tells when the row is done.
void CCollepedia::enterDetail() {
    if (mPageInfo.mAnimDone == 0) return;

    mState = COLLEPEDIA_STATE_BROWSE;
    mIdle = 1;
    mCur07.SetVisible(1);

    refreshCur();

    if (mCatalog.getRowDone(mCursorRow) == 0) return;

    mState = COLLEPEDIA_STATE_ROW_DONE_OPENING;

    char* str = BdatTouchStringCell("MNU_collect", "name", 0x12);
    mSysWin.setKindContent(str, 0);
    mSysWin.applyKind(1);
    mSysWin.openPhase1();

    CTaskGame::openStream(0, "snd/adx/j01.adx", MenuSndManager::getBgmOptionVolume(),
                         mtl::MemManager::getHandleMEM2(), 2, 1, 0);
}

// Gives the reward of the row.
void CCollepedia::createItemMulti() {
    if (!mSysWin.isIdle()) return;

    mState = COLLEPEDIA_STATE_WAIT_ROW_REWARD;
    // A page's entry (see playTblSe) is followed by one entry per row.
    u16 pageEntry = sClpPageCategoryTable[mCatalog.getPageCat()];
    u16 firstRow = pageEntry + 1;
    u16 itemId = BdatGetU16Direct(gpClpCollectMsgTable, "itemID", firstRow + mCursorRow);
    CUIWindowManager::createGetItemMulti(itemId, 0, 0, 0, 0, 0, 0, 0, 0);
}

// The reward of the row is taken: tells when the page is done too.
void CCollepedia::openComplete() {
    if (CMenuGetItemMulti::isActive()) return;

    mState = COLLEPEDIA_STATE_BROWSE;

    if (mCatalog.isPageDone() == 0) return;

    mState = COLLEPEDIA_STATE_PAGE_DONE_OPENING;

    char* str = BdatTouchStringCell("MNU_collect", "name", 0x13);
    mSysWin.setKindContent(str, 0);
    mSysWin.applyKind(1);
    mSysWin.openPhase1();

    countPlayAward(0x85);
    countPlayAward(0x86);

    CTaskGame::openStream(0, "snd/adx/j02.adx", MenuSndManager::getBgmOptionVolume(),
                         mtl::MemManager::getHandleMEM2(), 2, 1, 0);
}

// Gives the reward of the page.
void CCollepedia::playTblSe() {
    if (!mSysWin.isIdle()) return;

    mState = COLLEPEDIA_STATE_WAIT_PAGE_REWARD;

    u32 result = BdatGetU16Direct(gpClpCollectMsgTable, "itemID",
        sClpPageCategoryTable[mCatalog.getPageCat() & 0xFF]);
    CUIWindowManager::createGetItemMulti((u16)result, 0, 0, 0, 0, 0, 0, 0, 0);
}

// Fills the page once every file has arrived.
void CCollepedia::tryShow() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr ||
        gpClpItemMsgTable == nullptr || gpClpCollectMsgTable == nullptr) {
        return;
    }
    setPageVis();
    refreshPage();
    setSelTxt();
    mReady = 1;
    mLoaded = 1;
}

// The frame of a cell.
void CCollepedia::setSlotTex(u8 slot, u8 state) {
    TPLPalette* res = NULL;
    switch (state) {
    case CLPCell::CLP_CELL_STATE_NONE:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbsno00.tpl", NULL));
        break;
    case CLPCell::CLP_CELL_STATE_MISSING:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbsof00.tpl", NULL));
        break;
    case CLPCell::CLP_CELL_STATE_HELD:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbs00.tpl", NULL));
        break;
    case CLPCell::CLP_CELL_STATE_COLLECTED:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbs00.tpl", NULL));
    }

    if (res != NULL) {
        char buf[0x28];
        sprintf(buf, "pic_btnbs%02d", slot + 1);
        PaneSetTexPaletteByName(mpLayout, buf, res);
    }
}

// The icon of a cell.
void CCollepedia::setSlotIcn(u8 slot, u8 state, u16 icon) {
    TPLPalette* tex;
    if (state == CLPCell::CLP_CELL_STATE_COLLECTED) {
        if (icon != 0)
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(icon), NULL));
        else
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
    }

    if (tex != NULL) {
        char buf[0x28];
        sprintf(buf, "pic_icon%02d", slot + 1);
        PaneSetTexPaletteByName(mpLayout, buf, tex);
    }
}

void CCollepedia::refreshPage() {
    char buf[0x20];
    u8 page = mCatalog.getPageNo();
    setLayoutTextBoxNumber(mpLayout, "txt_pg00", page);

    // Move the page marker right by one slot width per page.
    nw4r::lyt::Pane* marker = mpLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
    nw4r::math::VEC3 pos = mPageHolePos;
    pos.x += 16.0f * (page - 1);
    marker->SetTranslate(pos);

    LayoutSetTextBoxFmtValue(mpLayout, "txt_map", mCatalog.getPageNam(), 0);

    // Completion of the page in percent.
    u8 percent = 100.0f * mCatalog.getPagePrg();
    sprintf(buf, "%d%s", percent, BdatTouchStringCell("MNU_collect", "name", 0xB));
    LayoutSetTextBoxText(mpLayout, "txt_cmp", buf, 0);

    // Six row headers exist; only the page's own rows are shown.
    u8 count = mCatalog.getPageRowCnt();
    for (u8 i = 0; i < 6; i++) {
        sprintf(buf, "txt_ct%02d", i + 1);
        LayoutSetTextBoxFmtValue(mpLayout, buf, mCatalog.getRowName(i), 0);
        sprintf(buf, "nul_icon%02d", i + 1);
        mpLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(i < count);
        sprintf(buf, "pic_cmpbs%02d", i + 1);
        nw4r::lyt::Pane* donePane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        donePane->SetVisible(mCatalog.getRowDone(i));
    }

    // Fill the grid: slot frame and item icon per cell.
    for (u8 row = 0; row < count; row++) {
        for (u8 col = 0; col < 5; col++) {
            setSlotTex(col + row * 5, mCatalog.getCelStat(row, col));
            setSlotIcn(col + row * 5, mCatalog.getCelStat(row, col), mCatalog.getCelSortKey(row, col));
        }
    }

    mpLayout->GetRootPane()->FindPaneByName("nul_compall", true)->SetVisible(mCatalog.isPageDone());
}

void CCollepedia::setSelTxt() {
    char* str1 = mCatalog.getEntryStr(mCursorRow, mCursorCol);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_name", str1, 0);
    char* str2 = mCatalog.getItemName(mCursorRow, mCursorCol);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", str2, mTagProcessor);
}

void CCollepedia::refreshCur() {
    if (mPageInfo.mDetailShown != 0) {
        mCur18.setRootPaneTranslate(&mPageInfo.calcCurPos(mAskCursor));
    } else {
        char name[0x20];
        sprintf(name, "pic_btnbs%02d", mCursorRow * 5 + mCursorCol + 1);

        nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);

        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, mpLayout->GetRootPane());
        mCur07.setRootPaneTranslate(&pos);
    }
}

// One mark per page.
void CCollepedia::setPageVis() {
    char buf[0x20];
    u8 count = mCatalog.mCount;
    for (u8 i = 1; i <= 0x16; i++) {
        sprintf(buf, "pic_pghole%02d", i);

        mpLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(i <= count);

        if (i == count) {
            mPageHolePos = mpLayout->GetRootPane()->FindPaneByName(buf, true)->GetTranslate();
        }
    }

    setLayoutTextBoxNumber(mpLayout, "txt_pg01", count);
    setLayoutTextBoxNumber(mpLayout, "txt_pg00", 1);
}

bool CCollepedia::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x18000, "CCollepedia", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);

        void* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");

        buildLayout(&mpLayout, mArcResAcc, "mf55_sys01_cl00.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf55_sys01_cl00_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf55_sys01_cl00_in_info.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimCompAll, mArcResAcc, "mf55_sys01_cl00_compall.brlan");

        ApplyFontToTxtPanes(mpLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());

        nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
        setLayoutTextBoxFont(mpLayout, "txt_pg00", font);
        setLayoutTextBoxFont(mpLayout, "txt_pg01", font);
        setLayoutTextBoxFont(mpLayout, "txt_cmp", font);

        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimCompAll, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);

        LayoutSetTextBoxFmtValue(mpLayout, "txt_cmptit", BdatTouchStringCell("MNU_collect", "name", 0xa), 0);

        nw4r::lyt::Pane* textBox =
            mpLayout->GetRootPane()->FindPaneByName("txt_comment", true);
        if (textBox != NULL) {
            static_cast<nw4r::lyt::TextBox*>(textBox)->SetTagProcessor(mTagProcessor);
        }

        mClpCur = CCLPCur(mArcResAcc);
        mClpCur.initLayout();
        mClpCur.mActive = 1;

        CLPPageInfo pageInfo;
        pageInfo.initPgInfo(mArcResAcc);
        mPageInfo = pageInfo;

        mPageInfo.setupDetPg();

        mCur18 = CCur18(CUICfManager::getArcResourceAccessor());
        mCur18.initLayout();

        mCur07 = CCur07(mArcResAcc);
        mCur07.initLayout();

        tryShow();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mIconArcFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100, "CCollepediaTex", 0);
        CLayoutRegionScope regionGuard(&mIconMemRegion);

        void* fileData = mIconArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(fileData, "arc");

        tryShow();
        mIconArcFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }

    if (mBdatFile == pEventFile->mFileHandle) {
        CBdat::setBdatEntry(2, mBdatFile->getData());

        gpClpItemMsgTable = CBdat::getInstance()->getFP("MNU_item_mes_b");
        gpClpCollectMsgTable = CBdat::getInstance()->getFP("MNU_col");

        tryShow();
        mBdatFile = nullptr;
        return true;
    }

    return false;
}

BdatHeader* gpClpItemMsgTable;
BdatHeader* gpClpCollectMsgTable;
