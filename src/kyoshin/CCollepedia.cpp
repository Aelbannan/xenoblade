// Auto-scaffolded catalog TU for kyoshin/CCollepedia
// Replace stubs with high-level C/C++ during decomp.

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
#include <nw4r/ut/ut_PackedFont.h>

// name-guess: 30-entry BDAT category row lookup table owned by this TU.
static const u16 sClpPageCategoryTable[30] = {
    0x0000, 0x0000, 0x0001, 0x0008, 0x000F, 0x0016, 0x001A, 0x0020, 0x0027, 0x002E, 0x0000, 0x0032, 0x0036, 0x003C, 0x0000, 0x0040, 0x0047, 0x004E, 0x0054, 0x0058, 0x0000, 0x005F, 0x0000, 0x0066, 0x006D, 0x0074, 0x0078, 0x0000, 0x0000, 0x0000
};

// C-linkage imports (functions + data from other TUs) live in CCollepedia.hpp
// (see the "C-linkage imports" section at the end of that header).

// These functions are declared in code_80135FDC.hpp

int sprintf(char*, const char*, ...);

// Forward declarations for stubs defined at end of file
// Forward declarations for functions defined before target callers
void collepediaCreateItemMulti(CCollepedia*);


// C-linkage declarations for functions from code_80135FDC.cpp to avoid reloc name drift
// (provided by code_80135FDC.hpp in the current tree)

CCLPCur::CCLPCur(nw4r::lyt::ArcResourceAccessor* pAccessor) {
    mArcResAcc = pAccessor;
    mpLayout = nullptr;
    mpAnimTrans0 = nullptr;
    mpAnimTrans1 = nullptr;
    mActive = 0;
    mVisible = 0;
}

CCLPCur::~CCLPCur() {}

// us-80255440
// Load the page-arrow cursor layout, bind its loop animation, position panes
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

// us-80257984
// Check if animation at field_3C is done, then disable/enable animations and set state
void CCollepedia::waitIntro() {
    if (advanceAnimTransform(field_3C, 1.0f) != 0) {
        field_38->SetAnimationEnable(field_44, false);
        field_38->SetAnimationEnable(field_3C, false);
        field_38->SetAnimationEnable(field_40, true);
        field_49 = 2;
    }
}

// Render layout if active and non-null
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

// us-80255630
// Unbind animation, bind new animation, enable animation, set frame to 0, animate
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

// Target us-8025572c
// Finish second-page (detail view) setup after initPgInfo: load the detail
// layout, bind its animation, install the device font, fill the fixed text
// panes, then resolve the sample texture and size its pane.
// Shape mirrors the FULL_MATCHed CExchangeWin layout-init function.
// -O4,s: retail uses the _savegpr_29/_restgpr_29 frame.
void CLPPageInfo::setupDetPg() {
    buildLayout(&mpLayout, mpAccessor, "mf70_cf60_syswin12.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans, mpAccessor, "mf70_cf60_syswin12_in.brlan");

    // Bind the device font: root pane first (retail loads it before the
    // CDeviceFont call), then fetch the font handle from vtable slot 9.
    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, mpLayout));
    u32 fontHandle = (u32)fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)fontHandle);

    nw4r::ut::PackedFont* font9C = CUICfManager_getPackedFont9C();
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

    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager_getArcResourceAccessor();
    TPLPalette* resource = (TPLPalette*)resAcc->GetResource(0x74696D67, texName, NULL);

    if (resource != NULL) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn00", resource);

        // TPL dims captured before the pane lookup (retail keeps them in
        // callee-saved regs across FindPaneByName).
        TPLHeader* header = resource->descriptorArray->textureHeader;
        u16 w = header->width;
        u16 h = header->height;

        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
        if (pane != NULL) {
            CLPSize size;
            size.width = (f32)(u32)w;
            size.height = (f32)(u32)h;
            pane->SetSize(*reinterpret_cast<nw4r::lyt::Size*>(&size));
        }
    }
}

// Delete the detail layout if present, then clear the pointer
void CLPPageInfo::delPageLyt() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

// If layout is loaded, handle state machine and animate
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

// Return whether the row's cells have all been collected.
u32 CLPCatalog::getRowDone(u32 index) {
    if (index >= 6) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[index].mDone;
}

// Return the BDAT sub-category recorded for a row.
u8 CLPCatalog::getRowSubc(u32 index) {
    if (index >= 6) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[index].mSubCategory;
}

// If the page is open (2), start closing (3) and play SE 0xE
void CLPPageInfo::closeDetPg() {
    if (mState != CLPPageInfo::CLP_PAGE_STATE_OPEN) return;
    mState = CLPPageInfo::CLP_PAGE_STATE_CLOSING;
    mAnimDone = 0;
    playUISound(0xE);
}

// Set the two page-number text boxes on the detail layout
void CLPPageInfo::setPageNum(unsigned char arg) {
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes03_00", (unsigned char)1);
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes04_00", arg);
}

// name-guess: the retail pool contains an orphan "txt_sysmes01" between
// pic_btn00 and pic_btnbs01; its original caller was link-stripped.
void CLPPageInfo::setSysMessage01Pane() {
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes01", 0);
}

void CLPPageInfo::setPageTex(char* arg2, char* arg3) {
    if (arg2 != NULL) {
        PaneSetTexPaletteByName(mpLayout, "pic_btnbs01", (TPLPalette*)arg2);
    }
    if (arg3 != NULL) {
        PaneSetTexPaletteByName(mpLayout, "pic_icon01", (TPLPalette*)arg3);
    }
}

// us-80255bac
// Format a pane name, find two panes by name, and call ScalePaneWorldPos to copy text
// Retail saves r28-r31 with stmw and uses a 0x40-byte stack frame
// Retail reloads rootPane from *(layout+0x10) each time (no caching)
nw4r::math::VEC3 CLPPageInfo::calcCurPos(int arg3) {
    char buf[0x28];
    sprintf(buf, "txt_slct%02d", arg3 + 1);
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    return ScalePaneWorldPos(pane1, pane2, mpLayout->GetRootPane());
}

// Check if the open animation is finished; if so, set state to 2
void CLPPageInfo::pgOpenDone() {
    if (advanceAnimTransform(mpAnimTrans, 1.0f) != 0) {
        mState = CLPPageInfo::CLP_PAGE_STATE_OPEN;
        mAnimDone = 1;
    }
}


// Once the open animation has rewound, reset the state flags
void CLPPageInfo::pgCloseEnd() {
    if (AnimRewindFrame(mpAnimTrans, 1.0f) != 0) {
        mState = CLPPageInfo::CLP_PAGE_STATE_CLOSED;
        mAnimDone = 1;
        mDetailShown = 0;
    }
}

// Init the catalog header (count=0, index=-1) and zero the page table.
CLPCatalog* CLPCatalog::initEStore() {
    mCount = 0;
    mCurrentPage = -1;
    memset(&mPageTable, 0, sizeof(mPageTable));
    return this;
}

CLPCatalog::~CLPCatalog() {}

// us-80255d78
// Build the collepedia page list:
//  1. collect the ids of every "collectible" item (kind 0xa), capped at 0x12c,
//  2. append one page (stride 0x140) per BDAT category (2..0x19) that has at
//     least one unlocked, uncompleted entry,
//  3. bubble-sort pages by their category sort key,
//  4. select the default category page and append a sentinel page (0x1a),
//  5. distribute every collected item into the pages' 6x5 grids, starting a
//     new row whenever the item sub-category changes.


void CLPCatalog::buildPages() {

    u16 n = 0;
    u16 numIds = (u16)Bdat_GetMaxRow_B1EC((void*)::cf::CfBdat::spItmItemListFileData);
    u16 ids[0x12c];
    for (u16 id = 1; id <= numIds; id++) {
        if ((u8)BdatGetItemType(id) == 0xa) {
            ids[n] = id;
            n++;
            if (n >= 0x12c) break;
        }
    }

    // One page per category with at least one active, uncompleted entry.
    void* tblA = ::cf::CfBdat::spLandmarkListFileData;
    void* tblB = ::cf::CfBdat::spFldMapListFileData;
    u32 numA = Bdat_GetMaxRow_B1EC(tblA);
    for (u8 cat = 2; cat <= 0x19; cat++) {
        switch (cat) {
        case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
        case 0xa: case 0xb: case 0xc: case 0xd: case 0xe: case 0xf: case 0x10:
        case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16:
        case 0x17: case 0x18: case 0x19:
            break;
        }
        for (u16 j = 1; j <= (u16)numA; j++) {
            if (BdatGetU8Direct((const void*)tblA, "mapID", j) == cat &&
                BdatGetU8Direct((const void*)tblA, "category", j) == 0 &&
                CtrlRemote_TouchBitByArg(j + 0x20c8) != 0) {
                u8 cnt = mCount;
                mPageTable.mPages[cnt].mCategory = cat;
                mCount = cnt + 1;
                break;
            }
        }
    }

    // Bubble-sort pages by their BDAT sort key (adjacent-page swap).
    u8 pageCount = mCount;
    for (u8 i = 0; i < pageCount; i++) {
        u8 swapped = 0;
        for (u8 j = 0; j < pageCount - 1 - i; j++) {
            CLPPage& pg = mPageTable.mPages[j];
            u8 keyCur = pg.mCategory;
            u8 keyNext = mPageTable.mPages[j + 1].mCategory;
            if (BdatGetU8Direct((const void*)tblB, "index", keyCur) >
                BdatGetU8Direct((const void*)tblB, "index", keyNext)) {
                pg.mCategory = keyNext;
                mPageTable.mPages[j + 1].mCategory = keyCur;
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }

    // Select the page matching the default category.
    u32 defCat = gCurFldMapRow;
    for (u8 k = 0; k < mCount; k++) {
        if ((u32)mPageTable.mPages[k].mCategory == defCat) {
            mCurrentPage = k;
            break;
        }
    }

    // Append the sentinel page (category 0x1a); if no default page was found,
    // select the last real page instead.
    u8 cnt = mCount;
    u8 newCnt = cnt + 1;
    mPageTable.mPages[cnt].mCategory = 0x1a;
    u8 sel = mCurrentPage;
    mCount = newCnt;
    if ((s8)sel == -1) {
        mCurrentPage = newCnt - 1;
    }

    // Distribute every collected item across the pages' grids. A row break is
    // inserted when the item's sub-category (+0x180 column) differs from the
    // previous row's; same-sub-category items stack in the current row.
    for (u8 g = 0; g < mCount; g++) {
        CLPPage& grp = mPageTable.mPages[g];
        u8 cat = grp.mCategory;
        u8 row = 0;
        u8 col = 0;
        for (u16 c = 0; c < n; c++) {
            u16 itemId = ids[c];
            u16 kind = BdatGetItemId(itemId);
            if (BdatGetU8Direct((const void*)::cf::CfBdat::spItmCollectListFileData, "mapID", kind) != cat) {
                continue;
            }
            u8 sub = BdatGetU8Direct((const void*)::cf::CfBdat::spItmCollectListFileData, "type", kind);
            if (row == 0) {
                grp.mRows[0].mSubCategory = sub;
                fillEntry(g, row, 0, itemId);
                row = 1;
                col = 1;
            } else if (sub != grp.mRows[row - 1].mSubCategory) {
                grp.mRows[row].mSubCategory = sub;
                fillEntry(g, row, 0, itemId);
                row++;
                col = 1;
            } else {
                fillEntry(g, row - 1, col++, itemId);
            }
        }
        grp.mRowCount = row;
    }

    updateProg();
}

bool CLPCatalog::isClaimable(u32 arg1, u32 arg2) {
    if (arg1 >= 6) return false;
    if (arg2 >= 5) return false;
    return mPageTable.mPages[mCurrentPage].mRows[arg1].mCells[arg2].mState == 2;
}

// us-80256178
// Handle item selection in the collepedia grid. Every access goes through
// the typed page-table / row / cell indexing (retail rematerializes the page
// index per access rather than caching a cell pointer).
// Grant path falls through first (if remaining<=0), consume call branched to.
// The cached-cell spelling was not faithful; it also wrote mSortKey instead
// of the cell's unlock-state byte, so the typed form is used here.
void CLPCatalog::selectItem(u32 row, u32 col) {
    if (row >= 6) return;
    if (col >= 5) return;

    CtrlObjectParam_SetStateBitFlag(
        mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mKind, 1);

    mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mState = 3;

    u8 count = getCellCnt(row, col);
    s32 remaining = count - 1;

    u16 itemId =
        mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mItemId;
    CItemData* res = CItem_findRecByFamily(itemId);

    // Grant path falls through first in retail; consume call is branched to
    if (remaining <= 0) {
        // Grant the item via its impl instance (virtual slot 0x10 = vf10)
        CItemImpl* itemInst = CItem_initItemImplInstances(res);
        itemInst->clear(res);
    } else {
        (res)->initFromFamily(itemId, remaining);
    }

    updateProg();
}

// Increment selected page, wrap to 0 at the catalog count.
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

// Return a formatted string for the row's sub-category if it is set.
char* CLPCatalog::getRowName(u32 index) {
    if (index >= 6) return 0;
    u8 val = mPageTable.mPages[mCurrentPage].mRows[index].mSubCategory;
    if (val != 0) {
        return BdatTouchStringCell("MNU_collect", "name", val);
    }
    return 0;
}

// name-guess: current page's row count (callers wrap/clamp the row cursor by it)
u32 CLPCatalog::getPageRowCnt() {
    return mPageTable.mPages[mCurrentPage].mRowCount;
}

// Return the cell's unlock-state byte.
u8 CLPCatalog::getCelStat(u32 arg2, u32 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mState;
}

// name-guess: cell sort key at (row, col) on the current page
u16 CLPCatalog::getCelSortKey(u32 arg2, u32 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mSortKey;
}

u16 CLPCatalog::getCelIcon(u32 arg2, u32 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mItemId;
    if (val == 0) return 0;
    return BdatGetU16Direct((const void*)::cf::CfBdat::spItmItemListFileData, "icon_base", val);
}

// Load the collected-progress float of the current page.
float CLPCatalog::getPagePrg() {
    return mPageTable.mPages[mCurrentPage].mProgress;
}

// us-8025650c
// Look up an entry in the sub-array, check +0x10 u16 and +0x16 byte.
// If byte != 1, resolve string via BdatGetPtrDirect.
char* CLPCatalog::getEntryStr(u32 arg1, u32 arg2) {
    if (arg1 >= 6) return nullptr;
    if (arg2 >= 5) return nullptr;
    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg1].mCells[arg2].mKind;
    if (val == 0) return nullptr;
    u8 b = mPageTable.mPages[mCurrentPage].mRows[arg1].mCells[arg2].mState;
    if (b == 1) return nullptr;
    return BdatGetPtrDirect(::cf::CfBdat::spItmCollectListFileData, "name", val);
}

// us-8025658c
// Look up an entry in the sub-array, check if item is unlocked (via CtrlObjectParam_GetStateBitFlag), format its name
// Returns nullptr if the entry is invalid or locked
char* CLPCatalog::getItemName(u32 arg2, u32 arg3) {
    if (gpClpItemMsgTable == NULL) return NULL;
    if (arg2 >= 6) return NULL;
    if (arg3 >= 5) return NULL;

    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mNameId;
    if (val == 0) return NULL;

    u16 check = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mKind;
    if (CtrlObjectParam_GetStateBitFlag(check) != 0) {
        return BdatGetPtrDirect(gpClpItemMsgTable, "comment", val);
    }
    return NULL;
}

// Read u16 at offset 0xE within the indexed sub-array entry
// If non-zero, resolve via CItem_sumFamilyByte6 and return as u8
// The sub-array is indexed by: (s8)catalog->mCurrentPage * 0x140 + arg2 * 0x34 + arg3 * 0xA + 0xE
u8 CLPCatalog::getCellCnt(u32 arg2, u32 arg3) {
    if (arg2 >= 6) return 0;
    if (arg3 >= 5) return 0;
    u16 val = mPageTable.mPages[mCurrentPage].mRows[arg2].mCells[arg3].mItemId;
    if (val != 0) {
        return (u8)CItem_sumFamilyByte6(val);
    }
    return 0;
}

// Whether the current page has been fully collected.
bool CLPCatalog::isPageDone() {
    CLPPage* page = &mPageTable.mPages[mCurrentPage];
    return *(bool*)&page->mDone;
}

// us-802566d8
// Fill one grid entry through its CLPCell fields:
// item id, category lookups, and an unlock-state byte.
void CLPCatalog::fillEntry(int a, int b, int c, u16 itemId) {
    CLPCell* cell = &mPageTable.mPages[a].mRows[b].mCells[c];

    cell->mItemId = itemId;

    u16 kind = BdatGetItemId(itemId);

    cell->mKind = kind;

    cell->mSortKey =
        BdatGetU16Direct((const void*)::cf::CfBdat::spItmItemListFileData, "icon", (int)itemId);
    cell->mNameId =
        BdatGetU16Direct((const void*)::cf::CfBdat::spItmItemListFileData, "comment", (int)itemId);

    // Unlock state: 0=kindless, 3=owned, 2=new/claimable, 1=locked
    if (kind == 0) {
        cell->mState = 0;
    } else if (CtrlObjectParam_GetStateBitFlag(kind) != 0) {
        cell->mState = 3;
    } else if (CItem_findRecByFamily(itemId) != 0) {
        cell->mState = 2;
    } else {
        cell->mState = 1;
    }
}

// us-80256ae4
// Destructor for CCollepedia.
// Calls sub-object destructors and frees memory if dealloc_flag > 0.

// us-802567fc
// Recompute collection progress for every category page.
// A row counts as "complete" when the leading non-empty slots of its 5
// columns all have unlock-state 3 (collected); a page is complete when all
// its rows are complete. The per-page progress float at +8 is either 1.0
// (complete page) or collected-count / seen-count.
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

CCollepedia::~CCollepedia() {}

// us-8025695c - CCollepedia constructor.
// Stores vtable, constructs both memory regions, cursors and the embedded
// CSysWin at +0x9C, initializes the entry storage, then re-initializes the
// window from a stack temporary (copying everything after the vtable ptr).
CCollepedia::CCollepedia()
    : field_24(nullptr), field_28(nullptr), field_2C(nullptr), field_30(nullptr),
      field_34(nullptr), field_38(nullptr), field_3C(nullptr), field_40(nullptr),
      field_44(nullptr), field_48(0), field_49(0), field_4C(0), field_50(0),
      field_51(1), mCur07(nullptr), mClpCur(nullptr), mCur18(nullptr), mSysWin(0),
      field_D8(0), field_D9(0), field_DA(0) {
    mCatalog.initEStore();
    mPageInfo.initPgInfo(nullptr);

    // Re-initialise the embedded window from a stack temporary.
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);

    gpClpItemMsgTable = nullptr;
    gpClpCollectMsgTable = nullptr;
}

// us-80256b68
// Initialize CCollepedia: load 3 files, init CSysWin, init sub-array storage.
// The entry storage is built in a stack temp and copied member-wise to match
// retail codegen (byte stores for the header, bulk struct copy for the data).
void CCollepedia::startLoads() {
    field_24 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/Collepedia.arc", this, 0, 0);

    field_28 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/ItemIcon.arc", this, 0, 0);

    field_2C = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap_GetField44(), "common/jp/bdat_menu_item.bin", this, 0, 0);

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

// us-80256c5c
// Per-frame state machine dispatch on field_49, then update all sub-objects.
// Routing mirrors retail jumptable_eu_80537378 (17 entries): slots 0/7/10/14
// are empty and route to the shared tail.
void CCollepedia::doFrameUpd() {
    if (field_48 == 0) return;
    if (field_49 == 0) return;

    switch (field_49) {
    case 1:
        waitIntro();
        break;
    case 2:
        enterBrows();
        break;
    case 3:
        // Keep polling the intro anim transform until it finishes
        advanceAnimTransform(field_44, 1.0f);
        break;
    case 4:
        waitOutro();
        break;
    case 5:
        enterIdle();
        break;
    case 6:
        enabDetCur();
        break;
    case 7:
        break;
    case 8:
        enterDetail();
        break;
    case 9:
        if (mSysWin.isActive()) {
            field_49 = 0xA;
        }
        break;
    case 10:
        break;
    case 11:
        collepediaCreateItemMulti(this);
        break;
    case 12:
        openComplete();
        break;
    case 13:
        if (mSysWin.isActive()) {
            field_49 = 0xE;
        }
        break;
    case 14:
        break;
    case 15:
        playTblSe();
        break;
    case 16:
        if (!GetItemMulti_IsActiveFlag()) {
            field_49 = 3;
        }
        break;
    }

    field_38->Animate(0);
    mCur07.Update();
    mClpCur.animate(); // +0x6c
    mSysWin.dispatchPhase();
    // Retail calls the second page's state machine with the +0x28EC sub-object
    mPageInfo.updPgState();
    mCur18.Update(); // +0x84
}

// us-80256da0
// Render the CCollepedia display: draw layout, sub-cursors, and syswin if active
// Retail reads field_48/field_49 and field_38 from r3 (original this) before any reg copy
void CCollepedia::drawWindow(nw4r::lyt::DrawInfo* drawInfo) {
    if (field_48 == 0) return;
    if (field_49 == 0) return;
    
    drawLayout(field_38, drawInfo, 0, 1);
    mClpCur.drawLyt(drawInfo);
    
    if (mPageInfo.mpLayout != NULL) {
        drawLayout(mPageInfo.mpLayout, drawInfo, 0, 1);
    }
    
    mCur07.DrawLayout(drawInfo);
    mSysWin.drawLayout(drawInfo);
    mCur18.DrawLayout(drawInfo);
}

// us-80256e40
// Cleanup CCollepedia: free files, layouts, sub-objects
void CCollepedia::freeAllRes() {
    CBdat::getEntry(2);
    closeFileHandle((CFileHandle**)&field_24);
    closeFileHandle((CFileHandle**)&field_28);
    closeFileHandle((CFileHandle**)&field_2C);

    field_48 = 0;
    mPageInfo.delPageLyt();

    // Free layout at +0x38 via its virtual deleting dtor
    // (single if: `delete` itself emits the second null-check seen in retail)
    if (field_38 != nullptr) {
        delete field_38;
        field_38 = nullptr;
    }

    // Release arc resource accessors
    releaseArcResourceAccessor(field_30);
    releaseArcResourceAccessor(field_34);

    // Free heap object at +0x4C via its virtual deleting dtor
    if (field_4C != 0) {
        delete field_4C;
        field_4C = 0;
    }

    // Tear down memory regions backing the layouts
    mRegion0.deleteRegion();
    mRegion1.deleteRegion();

    // Sub-objects at +0x54 and +0x84: cursor cleanup at vtable +0x0C.
    mCur07.cleanup();

    mClpCur.cleanup();
    mSysWin.termLayout();

    mCur18.cleanup();
}

int CCollepedia::winIsReady() {
    if (mSysWin.isReady()) {
        return field_50;
    }
    return 0;
}

int CCollepedia::getInputOk() {
    return mPageInfo.mAnimDone ? field_51 : 0;
}

void CCollepedia::beginOpenS() {
    if (field_49 != 0) return;
    field_49 = 1;
    field_51 = 0;
}

// us-80256fc8
// Close the collepedia detail view: set state, reset sub-object, disable animations, enable outro, play sound
void CCollepedia::reqCloseVw() {
    if (mPageInfo.mAnimDone == 0) return;
    if (!mSysWin.isActive()) return;
    if (mSysWin.isOpened()) return;
    if (field_49 != 3) return;

    field_49 = 4;
    field_51 = 0;
    mCur07.SetVisible(0);

    field_38->SetAnimationEnable(field_44, false);
    field_38->SetAnimationEnable(field_3C, false);
    field_38->SetAnimationEnable(field_40, true);

    playUISound(6);
}

// us-802570a0
// Decrement timer counters (field_DA or field_D9) with wrapping, update display, schedule event
void CCollepedia::cursorLeft() {
    if (mSysWin.isOpened()) return;

    if (mPageInfo.mDetailShown != 0) {
        if (mPageInfo.mAnimDone == 0) return;

        u8 val = field_DA - 1;
        field_DA = val;
        if ((s8)val < 0) {
            field_DA = 1;
        }
        refreshCur();
    } else {
        if (field_49 != 3) return;

        u8 val = field_D9 - 1;
        field_D9 = val;
        if ((s8)val < 0) {
            field_D9 = (u8)(mCatalog.getPageRowCnt() - 1);
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

// us-80257168
// Increment timer-based navigation: increment field_DA with wrap, or advance field_D9 and update display
void CCollepedia::cursorRight() {
    if (mSysWin.isOpened()) return;

    if (mPageInfo.mDetailShown != 0) {
        if (mPageInfo.mAnimDone == 0) return;

        field_DA = field_DA + 1;
        if ((s8)field_DA >= 2) {
            field_DA = 0;
        }
        refreshCur();
    } else {
        if (field_49 != 3) return;

        field_D9 = field_D9 + 1;
        if ((s8)field_D9 >= (s32)(mCatalog.getPageRowCnt() & 0xFF)) {
            field_D9 = 0;
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

// Timer-based countdown that calls prevCatPg when field_D8 reaches 0
void CCollepedia::cursorUp() {
    if (field_49 != 3) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    u8 d8 = field_D8;
    if ((s8)d8 == 0) {
        prevCatPg();
        field_D8 = 4;
        refreshCur();
        setSelTxt();
    } else {
        u8 val = d8 - 1;
        field_D8 = val;
        if ((s8)val < 0) {
            field_D8 = 4;
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

// us-802572f0
// Increment field_D8 with wrap at 5; when field_D8 == 4 call nextCatPg, then update display
void CCollepedia::cursorDown() {
    if (field_49 != 3) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    if ((s8)field_D8 == 4) {
        nextCatPg();
        field_D8 = 0;
        refreshCur();
        setSelTxt();
    } else {
        u8 val = field_D8 + 1;
        field_D8 = val;
        if ((s8)val >= 5) {
            field_D8 = 0;
        }
        refreshCur();
        setSelTxt();
    }

    playUISound(1);
}

// us-802573a8
// Decrement field_D9 with wrapping, update display, and schedule next event
void CCollepedia::nextCatPg() {
    if (field_49 != 3) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    mCatalog.nextPageIx();
    u32 count = mCatalog.getPageRowCnt() & 0xFF;

    // Force field_D9 sign-extend before comparing with masked count
    if ((s8)field_D9 >= (s32)count) {
        field_D9 = (u8)(mCatalog.getPageRowCnt() - 1);
        refreshCur();
    }

    refreshPage();
    setSelTxt();
    playUISound(10);
}

// us-8025744c
// Decrement field_D9 with wrapping (calls prevPageIx instead of nextPageIx)
void CCollepedia::prevCatPg() {
    if (field_49 != 3) return;
    if (mPageInfo.mDetailShown != 0) return;
    if (mSysWin.isOpened()) return;

    mCatalog.prevPageIx();
    int count = (int)mCatalog.getPageRowCnt() & 0xFF;
    if ((s8)field_D9 >= count) {
        field_D9 = (u8)(mCatalog.getPageRowCnt() - 1);
        refreshCur();
    }

    refreshPage();
    setSelTxt();
    playUISound(10);
}

// us-802574f0
// Handle CCollepedia navigation: check state and dispatch actions.
// Early-return states are tested as an unsigned compare chain (cmplwi).
void CCollepedia::onCancel() {
    u32 state = field_49;
    if (state == 9) return;
    if (state == 0xB) return;
    if (state == 0xC) return;
    if (state == 0xD) return;
    if (state == 0xF) return;
    if (state == 0x10) return;

    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isActive() == 0) return;
        s32 cur = field_49;
        switch (cur) {
        case 0xA:
            field_49 = 0xB;
            break;
        case 0xE:
            field_49 = 0xF;
            break;
        }
        mSysWin.advancePhase3();
        return;
    }

    // CSysWin is not active, check sub-array conditions
    if (mPageInfo.mDetailShown == 0) return;
    if (mPageInfo.mAnimDone == 0) return;

    mPageInfo.closeDetPg();
    mCur18.SetVisible(0);
    field_49 = 8;
    field_51 = 0;
    playUISound(6);
}

// us-802575e8
// Per-frame advance for the collepedia selection flow.
// Early-return states are tested as a signed compare chain (cmpwi/beq).
void CCollepedia::onConfirm() {
    u32 state = field_49;
    if (state == 9) return;
    if (state == 0xB) return;
    if (state == 0xC) return;
    if (state == 0xD) return;
    if (state == 0xF) return;
    if (state == 0x10) return;

    if (mSysWin.isOpened()) {
        if (mSysWin.isActive() == 0) return;
        // Two-case switch: MWCC branches forward to the grouped case bodies
        switch (field_49) {
        case 0xA:
            field_49 = 0xB;
            break;
        case 0xE:
            field_49 = 0xF;
            break;
        }
        mSysWin.advancePhase3();
        return;
    }

    if (mPageInfo.mDetailShown != 0) {
        if (mPageInfo.mAnimDone == 0) return;

        if ((s8)field_DA == 0) {
            // Grid page: grant the selected item, refresh both display pages,
            // then play a category-keyed fanfare.
            mCatalog.selectItem(field_D9, field_D8);
            refreshPage();
            setSelTxt();

            u32 cat = mCatalog.getRowSubc(field_D9);
            // Switch range-check covers 0..8; case 8 is empty (fanfare only)
            switch (cat) {
            case 0: playUISound(0x4B); break;
            case 1: playUISound(0x4C); break;
            case 2: playUISound(0x4D); break;
            case 3: playUISound(0x4E); break;
            case 4: playUISound(0x4F); break;
            case 5: playUISound(0x50); break;
            case 6: playUISound(0x51); break;
            case 7:
            case 8: playUISound(0x52); break;
            }
            incrementEventCounter(0x84);
        } else {
            // Detail page confirm: schedule sound 6 instead.
            playUISound(6);
        }

        mPageInfo.closeDetPg();
        mCur18.SetVisible(0);
        field_49 = 8;
        field_51 = 0;
        return;
    }

    // List page: open the detail view for the selected entry.
    if (mCatalog.isClaimable(field_D9, field_D8) == 0) return;

    char* desc = mCatalog.getEntryStr(field_D9, field_D8);
    LayoutSetTextBoxFmtValue(mPageInfo.mpLayout, "txt_sysmes01", desc, 0);

    mPageInfo.setPageNum(mCatalog.getCellCnt(field_D9, field_D8));

    char* name1 = MakeTplNameSysFile(mCatalog.getCelIcon(field_D9, field_D8));
    void* tex1 = field_30->GetResource(0x74696D67, name1, NULL);

    char* name2 = MakeTplNameSysFile(mCatalog.getCelSortKey(field_D9, field_D8));
    void* tex2 = field_34->GetResource(0x74696D67, name2, NULL);

    mPageInfo.setPageTex((char*)tex1, (char*)tex2);
    mPageInfo.openDetail();

    field_DA = 0;
    mCur07.SetVisible(0);
    field_49 = 6;
    field_51 = 0;
    playUISound(3);
}

int CCollepedia::canClaim() {
    return mCatalog.isClaimable(field_D9, field_D8);
}

int CCollepedia::isOverlay() {
    if (mSysWin.isOpened()) {
        return 1;
    }
    return mPageInfo.mDetailShown;
}

// Returns 1 if any block condition is active, otherwise calls GetItemMulti_IsActiveFlag
u32 CCollepedia::isBusy() {
    if (field_49 != 3) {
        return 1;
    }
    if (mSysWin.isOpened()) {
        return 1;
    }
    if (mPageInfo.mDetailShown != 0) {
        return 1;
    }
    return GetItemMulti_IsActiveFlag();
}

// us-80257a1c
// Check if animation at field_40 is done; if so, set state, init sub-object, switch animations
void CCollepedia::enterBrows() {
    if (advanceAnimTransform(field_40, 1.0f) != 0) {
        field_49 = 3;
        field_51 = 1;
        mCur07.SetVisible(1);

        field_38->SetAnimationEnable(field_3C, false);
        field_38->SetAnimationEnable(field_40, false);
        field_38->SetAnimationEnable(field_44, true);

        refreshCur();
    }
}

// us-80257ad0
// Check if animation at field_40 is still playing; if so, disable field_40 and field_44, enable field_3C, set state to 5
void CCollepedia::waitOutro() {
    if (AnimRewindFrame(field_40, 1.0f) != 0) {
        field_38->SetAnimationEnable(field_40, false);
        field_38->SetAnimationEnable(field_44, false);
        field_38->SetAnimationEnable(field_3C, true);
        field_49 = 5;
    }
}

// Check if animation at field_3C is done, then set state and init sub-object
void CCollepedia::enterIdle() {
    if (AnimRewindFrame(field_3C, 1.0f) != 0) {
        field_51 = 1;
        field_49 = 0;
        mCur07.SetVisible(0);
    }
}

void CCollepedia::enabDetCur() {
    if (mPageInfo.mAnimDone == 0) return;
    field_49 = 7;
    field_51 = 1;
    mCur18.SetVisible(1);
    refreshCur();
}

// us-80257c18
// Open the collepedia detail view: set state, enable sub-object, update display, load file
void CCollepedia::enterDetail() {
    if (mPageInfo.mAnimDone == 0) return;

    field_49 = 3;
    field_51 = 1;
    mCur07.SetVisible(1);

    refreshCur();

    if (mCatalog.getRowDone(field_D9) == 0) return;

    field_49 = 9;

    char* str = BdatTouchStringCell("MNU_collect", "name", 0x12);
    mSysWin.setKindContent(str, 0);
    mSysWin.applyKind(1);
    mSysWin.openPhase1();

    CTaskGame_openStream(0, "snd/adx/j01.adx", MenuSnd_GetMasterVol_95EC(),
                         mtl::MemManager::getHandleMEM2(), 2, 1, 0);
}

// us-80257cf0
// If CSysWin is active, set state, look up table entry, format string, call UIWin_CreateItemMulti
void collepediaCreateItemMulti(CCollepedia* this_) {
    if (!this_->mSysWin.isActive()) return;

    this_->field_49 = 12;
    u8 cat = (&this_->mCatalog)->getPageCat();
    s8 row = this_->field_D9;
    u16 base = sClpPageCategoryTable[cat] + 1;
    u16 itemId = BdatGetU16Direct(gpClpCollectMsgTable, "itemID", base + row);
    UIWin_CreateItemMulti(itemId, 0, 0, 0, 0, 0, 0, 0, 0);
}

// us-80257d9c
// Initialize collepedia display: check condition, set up CSysWin with text, play sounds, load file
void CCollepedia::openComplete() {
    if (GetItemMulti_IsActiveFlag()) return;

    field_49 = 3;

    if (mCatalog.isPageDone() == 0) return;

    field_49 = 0xD;

    char* str = BdatTouchStringCell("MNU_collect", "name", 0x13);
    mSysWin.setKindContent(str, 0);
    mSysWin.applyKind(1);
    mSysWin.openPhase1();

    incrementEventCounter(0x85);
    incrementEventCounter(0x86);

    CTaskGame_openStream(0, "snd/adx/j02.adx", MenuSnd_GetMasterVol_95EC(),
                         mtl::MemManager::getHandleMEM2(), 2, 1, 0);
}

// us-80257e64
// If CSysWin is active, do a table lookup and format a sound/effect call
void CCollepedia::playTblSe() {
    if (!mSysWin.isActive()) return;

    field_49 = 0x10;

    // Table lookup folded into the call so the index comes straight from getPageCat
    u32 result = BdatGetU16Direct(gpClpCollectMsgTable, "itemID",
        sClpPageCategoryTable[mCatalog.getPageCat() & 0xFF]);
    UIWin_CreateItemMulti((u16)result, 0, 0, 0, 0, 0, 0, 0, 0);
}

// us-80257efc
// Check layout/resource pointers and the two SDA string-pool pointers, then update display
void CCollepedia::tryShow() {
    if (field_38 == nullptr || field_34 == nullptr ||
        gpClpItemMsgTable == nullptr || gpClpCollectMsgTable == nullptr) {
        return;
    }
    setPageVis();
    refreshPage();
    setSelTxt();
    field_50 = 1;
    field_48 = 1;
}

// us-80257f78
// Load the texture resource for the detail pane selected by `mode` and show it.
// -O4,s gives the retail stmw/lmw block-save frame.
void CCollepedia::setSlotTex(const char* name, int mode) {
    TPLPalette* res = NULL;
    // Mode 3 intentionally shares mode 2's resource and falls through without break.
    switch (mode) {
    case 0:
        res = static_cast<TPLPalette*>(field_30->GetResource(0x74696D67, "mf55_sys01_icbsno00.tpl", NULL));
        break;
    case 1:
        res = static_cast<TPLPalette*>(field_30->GetResource(0x74696D67, "mf55_sys01_icbsof00.tpl", NULL));
        break;
    case 2:
        res = static_cast<TPLPalette*>(field_30->GetResource(0x74696D67, "mf55_sys01_icbs00.tpl", NULL));
        break;
    case 3:
        res = static_cast<TPLPalette*>(field_30->GetResource(0x74696D67, "mf55_sys01_icbs00.tpl", NULL));
    }

    if (res != NULL) {
        char buf[0x28];
        sprintf(buf, "pic_btnbs%02d", name + 1);
        PaneSetTexPaletteByName(field_38, (const char*)buf, res);
    }
}

// us-802580cc
// Like setSlotTex but mode 3 resolves the resource name from an item id.
// -O4,s gives the retail stmw/lmw block-save frame (three call sites total).
void CCollepedia::setSlotIcn(const char* name, u32 mode, int id) {
    TPLPalette* tex;
    if (mode == 3) {
        if (id != 0)
            // Detail view: resolve the texture name from the item id via the second accessor.
            tex = static_cast<TPLPalette*>(field_34->GetResource(0x74696D67, MakeTplNameSysFile(id), NULL));
        else
            tex = static_cast<TPLPalette*>(field_30->GetResource(0x74696D67, "mf00_com00_dmy.tpl", NULL));
    } else {
        tex = static_cast<TPLPalette*>(field_30->GetResource(0x74696D67, "mf00_com00_dmy.tpl", NULL));
    }

    if (tex != NULL) {
        char buf[0x28];
        sprintf(buf, "pic_icon%02d", name + 1);
        PaneSetTexPaletteByName(field_38, (const char*)buf, tex);
    }
}

// Manual signed-int -> double conversion (docs/MWCC_PATTERNS.md 7i idiom,
// see CArtsInfo ConvS32ToF64): build the 0x4330000080000000 bit pattern and
// subtract the shared sdata2 magic so the lfd references lbl_eu_80668818
// instead of a TU-local pool label.
static double clpConvS32ToF64(s32 x) {
    union {
        double d;
        u32 w[2];
    } u;
    // xoris word first, then 0x43300000, or MWCC hoists the lis out of order.
    u.w[1] = (u32)x ^ 0x80000000;
    u.w[0] = 0x43300000;
    return (double)x;
}

// us-802581d4
// Refresh the detail page: show/hide panes, move the cursor, description
// text, collected-count label, per-entry rows and texture slots.
// Retail frame is 0x70 with _savegpr_25: only r25-r31 stay live across calls.
void CCollepedia::refreshPage() {
    char buf[0x18];
    u8 idx = (u8)(mCatalog.mCurrentPage + 1); // retail reads the index byte unsigned
    setLayoutTextBoxNumber(field_38, "txt_pg00", idx);

    // Move the cursor pane right by one slot width from the saved position.
    // The int->double step references the shared 2^52 pool entry explicitly.
    nw4r::lyt::Pane* cursorPane =
        field_38->GetRootPane()->FindPaneByName("pic_pghole_on", true);
    nw4r::math::VEC3 pos = field_DC;
    pos.x = 16.0f * clpConvS32ToF64((s32)idx - 1) + pos.x;
    cursorPane->SetTranslate(pos);

    LayoutSetTextBoxFmtValue(field_38, "txt_map",
        mCatalog.getPageNam(), 0);

    // "collected / total" label: scale the completion ratio to slot count.
    // Call first, constant load second - matches retail schedule.
    float ratio = mCatalog.getPagePrg();
    u8 slot = (u8)(100.0f * ratio); // fctiwz truncation
    char* label = BdatTouchStringCell("MNU_collect", "name", 0xB);
    sprintf(buf, "%d%s", slot, label);
    LayoutSetTextBoxText(field_38, "txt_cmp", buf, 0);

    u32 count = mCatalog.getPageRowCnt();
    // Exactly six rows exist per page; visibility still follows the count.
    for (u8 i = 0; i < 6; i++) {
        // Retail computes i+1 once per iteration into a callee-saved reg.
        u8 num = (u8)(i + 1);
        sprintf(buf, "txt_ct%02d", num);
        LayoutSetTextBoxFmtValue(field_38, buf, mCatalog.getRowName(i), 0);

        sprintf(buf, "nul_icon%02d", num);
        nw4r::lyt::Pane* namePane =
            field_38->GetRootPane()->FindPaneByName(buf, true);
        setPaneVisible(namePane, i < (u8)count);

        sprintf(buf, "pic_cmpbs%02d", num);
        nw4r::lyt::Pane* numPane =
            field_38->GetRootPane()->FindPaneByName(buf, true);
        setPaneVisible(numPane, mCatalog.getRowDone(i));
    }

    // Fill the 6x5 grid: texture slots and item icons per visible entry.
    for (u8 row = 0; row < (u32)(u8)count; row++) {
        u32 base = row * 5;
        for (u8 col = 0; col < 5; col++) {
            u32 mode = col + base;
            setSlotTex((const char*)mCatalog.getCelStat(row, col), (u8)mode);
            u16 id = mCatalog.getCelSortKey(row, col);
            setSlotIcn((const char*)mCatalog.getCelStat(row, col), (u8)mode, id);
        }
    }

    // Final pane visibility follows the page's completion flag.
    bool done = mCatalog.isPageDone();
    nw4r::lyt::Pane* markPane = field_38->GetRootPane()->FindPaneByName(
        "nul_compall", true);
    setPaneVisible(markPane, done);
}
// Set two pane names on the layout using the current sub-array entry
void CCollepedia::setSelTxt() {
    char* str1 = mCatalog.getEntryStr(field_D9, field_D8);
    LayoutSetTextBoxFmtValue(field_38, "txt_name", str1, 0);
    char* str2 = mCatalog.getItemName(field_D9, field_D8);
    LayoutSetTextBoxFmtValue(field_38, "txt_comment", str2, field_4C);
}
// us-80258550 Refresh the collepedia display: detail view routes through the shared
// formatter, list view formats the current entry name and moves the cursor.
void CCollepedia::refreshCur() {
    if (mPageInfo.mDetailShown != 0) {
        mCur18.setRootPaneTranslate(&mPageInfo.calcCurPos(field_DA));
    } else {
        char name[0x20];
        sprintf(name, "pic_btnbs%02d", (s8)field_D9 * 5 + (s8)field_D8 + 1);

        nw4r::lyt::Pane* pane1 = field_38->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* pane2 = field_38->GetRootPane()->FindPaneByName("nul_proportion", true);

        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, field_38->GetRootPane());
        mCur07.setRootPaneTranslate(&pos);
    }
}

// us-80258658
// Iterate sub-array entries, set pane visibility for each, copy position for current entry, update display
void CCollepedia::setPageVis() {
    char buf[0x20];
    u8 count = mCatalog.mCount;
    for (u8 i = 1; i <= 0x16; i++) {
        sprintf(buf, "pic_pghole%02d", i);

        setPaneVisible(field_38->GetRootPane()->FindPaneByName(buf, true), i <= count);

        if (i == count) {
            field_DC = field_38->GetRootPane()->FindPaneByName(buf, true)->GetTranslate();
        }
    }

    setLayoutTextBoxNumber(field_38, "txt_pg01", count);
    setLayoutTextBoxNumber(field_38, "txt_pg00", 1);
}

// us-80258748
// File-load completion callback for the three collepedia archives:
//  - field_24: main menu arc -> builds the full layout, fonts, animations,
//    cursors (+0x54/+0x6C/+0x84) and the second-page info record (+0x28EC).
//  - field_28: detail-page arc -> resource accessor only.
//  - field_2C: common BDAT archive -> releases the tables into the two
//    global message-file pointers.
bool CCollepedia::OnFileEvent(CEventFile* pEventFile) {
    if (field_24 == pEventFile->mFileHandle) {
        UnkClass_8045F564* memRegion = &mRegion0;
        int mem2 = (int)mtl::MemManager::getHandleMEM2();
        memRegion->createRegion(mem2, 0x8000,
                                "CCollepedia", 0);

        Class_8045F858 regionGuard(memRegion);

        // Detach the arc payload from the handle and attach it to the layout
        // resource accessor.
        void* fileData = reinterpret_cast<CFileHandle*>(field_24)->getData();
        mtl::MemManager::setMemInitFlag(false);

        CTagProcessor* tagMem = new (CLibLayout::getAllocHandle()) CTagProcessor();
        field_4C = tagMem;

        field_30 = CLibLayout::createArcResourceAccessor();
        field_30->Attach(fileData, "arc");

        buildLayout(&field_38, field_30, "mf55_sys01_cl00.brlyt");
        bindLayoutAnimTransform(field_38, &field_3C, field_30, "mf55_sys01_cl00_in.brlan");
        bindLayoutAnimTransform(field_38, &field_40, field_30, "mf55_sys01_cl00_in_info.brlan");
        bindLayoutAnimTransform(field_38, &field_44, field_30, "mf55_sys01_cl00_compall.brlan");

        // Bind the device font into every text pane via the root pane.
        void* fontObj = CDeviceFont::getFontInfo(1, field_38);
        u32 fontHandle = (u32)((IDeviceFontInfo*)fontObj)->getFont();
        ApplyFontToTxtPanes(field_38->GetRootPane(), (const nw4r::ut::Font*)fontHandle);

        nw4r::ut::PackedFont* font = getPackedFont();
        setLayoutTextBoxFont(field_38, "txt_pg00", font);
        setLayoutTextBoxFont(field_38, "txt_pg01", font);
        setLayoutTextBoxFont(field_38, "txt_cmp", font);

        field_38->SetAnimationEnable(field_40, false);
        field_38->SetAnimationEnable(field_44, false);
        field_38->SetAnimationEnable(field_3C, true);
        field_38->Animate(0);

        char* titleText =
            BdatTouchStringCell("MNU_collect", "name", 0xa);
        LayoutSetTextBoxFmtValue(field_38, "txt_cmptit", titleText, 0);

        // Install our tag processor on the detail text-box pane.
        nw4r::lyt::Pane* textBox =
            field_38->GetRootPane()->FindPaneByName("txt_comment", true);
        if (textBox != NULL) {
            static_cast<nw4r::lyt::TextBox*>(textBox)->SetTagProcessor(tagMem);
        }

        // Stack-build the +0x6C cursor, copy its body (everything after the
        // vtable pointer), refresh its position, then mark it active.
        mClpCur = CCLPCur(field_30);
        mClpCur.initLayout();
        mClpCur.mActive = 1;

        // Second-page info record built from a stack temporary.
        CLPPageInfo pageInfo;
        pageInfo.initPgInfo(field_30);
        mPageInfo = pageInfo;

        mPageInfo.setupDetPg();

        // +0x84 cursor (CCur18): stack-build, copy, refresh.
        mCur18 = CCur18(CUICfManager_getArcResourceAccessor());
        mCur18.initLayout();

        // +0x54 cursor (CCur07): same pattern.
        mCur07 = CCur07(field_30);
        mCur07.initLayout();

        tryShow();
        field_24 = nullptr;
        memRegion->validateHeap();
        return true;
    }

    if (field_28 == pEventFile->mFileHandle) {
        UnkClass_8045F564* memRegion = &mRegion1;
        int mem2 = (int)mtl::MemManager::getHandleMEM2();
        memRegion->createRegion(mem2, 0x100,
                                "CCollepediaTex", 0);

        Class_8045F858 regionGuard(memRegion);

        void* fileData = reinterpret_cast<CFileHandle*>(field_28)->getData();
        mtl::MemManager::setMemInitFlag(false);

        field_34 = CLibLayout::createArcResourceAccessor();
        field_34->Attach(fileData, "arc");

        tryShow();
        field_28 = nullptr;
        memRegion->validateHeap();
        return true;
    }

    if (field_2C == pEventFile->mFileHandle) {
        void* data = reinterpret_cast<CFileHandle*>(field_2C)->getData();
        CBdat::setBdatEntry(2, data);

        // Resolve the two message files used by the item/quest name lookups.
        Bdat_GetTable_AA34();
        gpClpItemMsgTable = getFP("MNU_item_mes_b");
        Bdat_GetTable_AA34();
        gpClpCollectMsgTable = (char*)getFP("MNU_col");

        tryShow();
        field_2C = nullptr;
        return true;
    }

    return false;
}

void* gpClpItemMsgTable;
char* gpClpCollectMsgTable;
