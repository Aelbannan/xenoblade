#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CCollepedia.hpp"
#include "kyoshin/cf/CItem.hpp"
#include <revolution/tpl/TPL.h>
#include "nw4r/lyt.h"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// The first row of each map in MNU_col: the reward of its page, then those of its rows. name-guess
static const u16 sClpMapRewardRows[30] = {
    0x0000, 0x0000, 0x0001, 0x0008, 0x000F, 0x0016, 0x001A, 0x0020, 0x0027, 0x002E, 0x0000, 0x0032, 0x0036, 0x003C, 0x0000, 0x0040, 0x0047, 0x004E, 0x0054, 0x0058, 0x0000, 0x005F, 0x0000, 0x0066, 0x006D, 0x0074, 0x0078, 0x0000, 0x0000, 0x0000
};

CCLPCur::CCLPCur(nw4r::lyt::ArcResourceAccessor* pAccessor) {
    mArcResAcc = pAccessor;
    mpLayout = nullptr;
    mpAnimLoop = nullptr;
    mpAnimOn = nullptr;
    mActive = 0;
    mVisible = 0;
}

CCLPCur::~CCLPCur() {}

void CCLPCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs09.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc,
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

    startLoop();
}

void CCLPCur::animate() {
    if (mpLayout == nullptr) return;
    if (mVisible == 0) {
        advanceAnimTransform(mpAnimLoop, 1.0f);
    }
    mpLayout->Animate(0);
}

void CCLPCur::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == nullptr) return;
    if (mActive == 0) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
}

void CCLPCur::cleanup() {
    mActive = 0;
    mpAnimLoop = nullptr;
    mpAnimOn = nullptr;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CCLPCur::startLoop() {
    mpLayout->UnbindAnimation(mpAnimOn);
    mpLayout->BindAnimation(mpAnimLoop);
    mpLayout->SetAnimationEnable(mpAnimLoop, true);
    mpAnimLoop->SetFrame(0.0f);
    mpLayout->Animate(0);
}

void CLPPageInfo::init(nw4r::lyt::ArcResourceAccessor* pAccessor) {
    mpAccessor = pAccessor;
    mpLayout = nullptr;
    mpAnimIn = nullptr;
    mState = CLP_PAGE_STATE_CLOSED;
    mAnimDone = 1;
    mShown = false;
}

CLPPageInfo::~CLPPageInfo() {}

void CLPPageInfo::initLayout() {
    buildLayout(&mpLayout, mpAccessor, "mf70_cf60_syswin12.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimIn, mpAccessor, "mf70_cf60_syswin12_in.brlan");

    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
    nw4r::ut::Font* font = fontObj->getFont();
    ApplyFontToTxtPanes(rootPane, font);

    nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
    setLayoutTextBoxFont(mpLayout, "txt_sysmes03_00", battleFont02);
    setLayoutTextBoxFont(mpLayout, "txt_sysmes04_00", battleFont02);

    mpLayout->SetAnimationEnable(mpAnimIn, true);
    mpLayout->Animate(0);

    // The question, the names of the two counts, the two answers and the help for the button.
    const char* question = BdatGetStrByTableKey("MNU_collect", "name", 12);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes02", question, nullptr);
    const char* putInText = BdatGetStrByTableKey("MNU_collect", "name", 15);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes03", putInText, nullptr);
    const char* heldText = BdatGetStrByTableKey("MNU_collect", "name", 16);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes04", heldText, nullptr);
    const char* yesText = BdatGetStrByTableKey("MNU_collect", "name", 13);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_slct01", yesText, nullptr);
    const char* noText = BdatGetStrByTableKey("MNU_collect", "name", 14);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_slct02", noText, nullptr);
    const char* keyHelp = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", keyHelp, nullptr);

    // The picture of the button for the current controller.
    const char* iconColumn = cf::CfGameManager::isClassicController(-1)
        ? "fileID_2" : "fileID_1";

    u16 id = BdatGetU16ByTableKey("MNU_kyeassign", iconColumn, 0x2b);
    char* texName = MakeTplNameSysFile(id);

    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager::getArcResourceAccessor();
    TPLPalette* resource = (TPLPalette*)resAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);

    if (resource != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_btn00", resource);

        TPLHeader* header = resource->descriptorArray->textureHeader;
        u16 w = header->width;
        u16 h = header->height;

        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(w, h));
        }
    }
}

void CLPPageInfo::cleanup() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CLPPageInfo::update() {
    if (mpLayout == nullptr) {
        return;
    }
    switch (mState) {
    case CLP_PAGE_STATE_OPENING:
        stepOpening();
        break;
    case CLP_PAGE_STATE_CLOSING:
        stepClosing();
        break;
    }
    mpLayout->Animate(0);
}

void CLPPageInfo::open() {
    if (mState != CLP_PAGE_STATE_CLOSED) return;
    mState = CLP_PAGE_STATE_OPENING;
    mAnimDone = 0;
    mShown = true;
    playUISound(0xD);
}

void CLPPageInfo::close() {
    if (mState != CLP_PAGE_STATE_OPEN) return;
    mState = CLP_PAGE_STATE_CLOSING;
    mAnimDone = 0;
    playUISound(0xE);
}

// One of `count` held items is put in.
void CLPPageInfo::setItemCount(unsigned char count) {
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes03_00", (unsigned char)1);
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes04_00", count);
}

// name-guess: nothing calls it. Only its string "txt_sysmes01" is left, between pic_btn00 and pic_btnbs01.
void CLPPageInfo::setSysMessage01Pane() {
    setLayoutTextBoxNumber(mpLayout, "txt_sysmes01", 0);
}

void CLPPageInfo::setItemPicture(TPLPalette* plate, TPLPalette* icon) {
    if (plate != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_btnbs01", plate);
    }
    if (icon != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_icon01", icon);
    }
}

// Position of an answer.
nw4r::math::VEC3 CLPPageInfo::getAnswerPos(u8 index) {
    char buf[0x28];
    sprintf(buf, "txt_slct%02d", index + 1);
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    return ScalePaneWorldPos(pane1, pane2, mpLayout->GetRootPane());
}

void CLPPageInfo::stepOpening() {
    if (advanceAnimTransform(mpAnimIn, 1.0f) != 0) {
        mState = CLP_PAGE_STATE_OPEN;
        mAnimDone = 1;
    }
}

void CLPPageInfo::stepClosing() {
    if (AnimRewindFrame(mpAnimIn, 1.0f) != 0) {
        mState = CLP_PAGE_STATE_CLOSED;
        mAnimDone = 1;
        mShown = false;
    }
}

CLPCatalog* CLPCatalog::init() {
    mCount = 0;
    mCurrentPage = -1;
    memset(&mPageTable, 0, sizeof(mPageTable));
    return this;
}

CLPCatalog::~CLPCatalog() {}

// One page per visited map, sorted by the map list, with the items of the collection in rows of one
// type each.
void CLPCatalog::buildPages() {
    // Every collectable item of the item table.
    u16 numItems = 0;
    u16 numIds = CBdat::getMaxRow(::cf::CfBdat::spItmItemListFileData);
    u16 ids[300];
    for (u16 id = 1; id <= numIds; id++) {
        if ((u8)BdatGetItemType(id) == ITEM_KIND_COLLECT) {
            ids[numItems++] = id;
            if (numItems >= 300) break;
        }
    }

    // One page per map (four maps have none) whose landmark list has a discovered area entry.
    BdatHeader* maps = ::cf::CfBdat::spFldMapListFileData;
    BdatHeader* landmarks = ::cf::CfBdat::spLandmarkListFileData;
    int numLandmarks = CBdat::getMaxRow(landmarks);
    for (u8 mapId = 2; mapId <= 0x19; mapId++) {
        if (mapId == 10 || mapId == 14 || mapId == 20 || mapId == 22) continue;
        for (int i = 1; i <= numLandmarks; i++) {
            u8 map = BdatGetU8Direct(landmarks, "mapID", i);
            if (map == mapId &&
                BdatGetU8Direct(landmarks, "category", i) == 0 &&
                getGameFlag(i + FLAG_LANDMARK) != 0) {
                mPageTable.mPages[mCount++].mMapId = mapId;
                break;
            }
        }
    }

    // Bubble-sort the pages by their map's sort key.
    for (u8 i = 0; i < mCount; i++) {
        BOOL swapped = FALSE;
        for (u8 j = 0; j < mCount - 1 - i; j++) {
            u8 map = mPageTable.mPages[j].mMapId;
            u8 nextMap = mPageTable.mPages[j + 1].mMapId;
            u8 order = BdatGetU8Direct(maps, "index", map);
            u8 nextOrder = BdatGetU8Direct(maps, "index", nextMap);
            if (order > nextOrder) {
                mPageTable.mPages[j].mMapId ^= mPageTable.mPages[j + 1].mMapId;
                mPageTable.mPages[j + 1].mMapId ^= mPageTable.mPages[j].mMapId;
                mPageTable.mPages[j].mMapId ^= mPageTable.mPages[j + 1].mMapId;
                swapped = TRUE;
            }
        }
        if (!swapped) break;
    }

    // Select the page of the current map.
    for (u8 i = 0; i < mCount; i++) {
        u8 map = mPageTable.mPages[i].mMapId;
        if (map == gCurFldMapRow) {
            mCurrentPage = i;
            break;
        }
    }

    // The last page, category 0x1A; it is the selected one when the current map has no page.
    mPageTable.mPages[mCount++].mMapId = 0x1a;
    if (mCurrentPage == -1) {
        mCurrentPage = mCount - 1;
    }

    // Distribute the items across the pages' grids. An item whose type
    // differs from the previous row's starts a new row.
    u8 row;
    u8 col = 0;
    for (u8 page = 0; page < mCount; page++) {
        u8 mapId = mPageTable.mPages[page].mMapId;
        row = 0;
        for (u16 i = 0; i < numItems; i++) {
            u16 itemId = ids[i];
            u16 collectId = BdatGetItemId(itemId);
            u8 map = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "mapID", collectId);
            if (map == mapId) {
                u8 type = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", collectId);
                if (row == 0) {
                    mPageTable.mPages[page].mRows[row].mType = type;
                    col = 0;
                    setCell(page, row, col++, itemId);
                    row++;
                } else if (type != mPageTable.mPages[page].mRows[row - 1].mType) {
                    mPageTable.mPages[page].mRows[row].mType = type;
                    col = 0;
                    setCell(page, row, col++, itemId);
                    row++;
                } else {
                    setCell(page, row - 1, col++, itemId);
                }
            }
        }
        mPageTable.mPages[page].mRowCount = row;
    }

    updateProgress();
}

bool CLPCatalog::isHeld(u8 row, u8 col) {
    if (row >= 6) return false;
    if (col >= 5) return false;
    return mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mState == CLPCell::CLP_CELL_STATE_HELD;
}

// Puts an item into the collection and takes one of it away.
void CLPCatalog::collectItem(u8 row, u8 col) {
    if (row >= 6) return;
    if (col >= 5) return;

    cf::CtrlObjectParamWork::setCollepediaFlag(
        mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mCollectId, 1);

    mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_COLLECTED;

    u8 count = getItemCount(row, col);
    s32 remaining = count - 1;

    u16 itemId =
        mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mItemId;
    CItemData* res = CItemBlock::findItem(itemId);

    if (remaining <= 0) {
        CItemImpl* itemInst = res->getImpl();
        itemInst->clear(res);
    } else {
        (res)->initItem(itemId, remaining);
    }

    updateProgress();
}

void CLPCatalog::nextPage() {
    mCurrentPage++;
    if (mCurrentPage >= mCount) {
        mCurrentPage = 0;
    }
}

void CLPCatalog::prevPage() {
    mCurrentPage = mCurrentPage - 1;
    if ((signed char)mCurrentPage < 0) {
        mCurrentPage = mCount - 1;
    }
}

char* CLPCatalog::getPageName() {
    u8 mapId = mPageTable.mPages[mCurrentPage].mMapId;
    if (mapId == 0x1a) {
        return BdatGetStrByTableKey("MNU_collect", "name", 0x14);
    } else {
        return BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", mapId);
    }
}

u8 CLPCatalog::getPageMap() {
    return mPageTable.mPages[mCurrentPage].mMapId;
}

char* CLPCatalog::getRowName(u8 index) {
    if (index >= 6) return nullptr;
    u8 type = mPageTable.mPages[mCurrentPage].mRows[index].mType;
    if (type != 0) {
        return BdatGetStrByTableKey("MNU_collect", "name", type);
    }
    return nullptr;
}

u8 CLPCatalog::getRowCount() {
    return mPageTable.mPages[mCurrentPage].mRowCount;
}

bool CLPCatalog::getRowDone(u8 index) {
    if (index >= 6) return false;
    return mPageTable.mPages[mCurrentPage].mRows[index].mDone;
}

u8 CLPCatalog::getRowType(u8 index) {
    if (index >= 6) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[index].mType;
}

u8 CLPCatalog::getCellState(u8 row, u8 col) {
    if (row >= 6) return 0;
    if (col >= 5) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mState;
}

u16 CLPCatalog::getCellIcon(u8 row, u8 col) {
    if (row >= 6) return 0;
    if (col >= 5) return 0;
    return mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mIcon;
}

// Icon of the plate behind the item.
u16 CLPCatalog::getCellBaseIcon(u8 row, u8 col) {
    if (row >= 6) return 0;
    if (col >= 5) return 0;
    u16 itemId = mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mItemId;
    if (itemId == 0) return 0;
    return BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", itemId);
}

float CLPCatalog::getPageProgress() {
    return mPageTable.mPages[mCurrentPage].mProgress;
}

// Name of the item, unless it is still missing.
char* CLPCatalog::getItemName(u8 row, u8 col) {
    if (row >= 6) return nullptr;
    if (col >= 5) return nullptr;
    u16 collectId = mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mCollectId;
    if (collectId == 0) return nullptr;
    u8 state = mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mState;
    if (state == CLPCell::CLP_CELL_STATE_MISSING) return nullptr;
    return BdatGetStrDirect(::cf::CfBdat::spItmCollectListFileData, "name", collectId);
}

// Description of the item once it is collected.
char* CLPCatalog::getItemComment(u8 row, u8 col) {
    if (gpClpItemMesTable == nullptr) return nullptr;
    if (row >= 6) return nullptr;
    if (col >= 5) return nullptr;

    u16 commentId = mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mCommentId;
    if (commentId == 0) return nullptr;

    u16 collectId = mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mCollectId;
    if (cf::CtrlObjectParamWork::getCollepediaFlag(collectId) != 0) {
        return BdatGetStrDirect(gpClpItemMesTable, "comment", commentId);
    }
    return nullptr;
}

// How many of the item are held.
u8 CLPCatalog::getItemCount(u8 row, u8 col) {
    if (row >= 6) return 0;
    if (col >= 5) return 0;
    u16 itemId = mPageTable.mPages[mCurrentPage].mRows[row].mCells[col].mItemId;
    if (itemId != 0) {
        return CItemBlock::countItem(itemId);
    }
    return 0;
}

bool CLPCatalog::isPageDone() {
    CLPPage* page = &mPageTable.mPages[mCurrentPage];
    return page->mDone;
}

void CLPCatalog::setCell(u8 page, u8 row, u8 col, u16 itemId) {
    mPageTable.mPages[page].mRows[row].mCells[col].mItemId = itemId;
    u16 collectId = BdatGetItemId(itemId);
    mPageTable.mPages[page].mRows[row].mCells[col].mCollectId = collectId;
    mPageTable.mPages[page].mRows[row].mCells[col].mIcon =
        BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", itemId);
    mPageTable.mPages[page].mRows[row].mCells[col].mCommentId =
        BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemId);

    if (collectId == 0) {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_NONE;
    } else if (cf::CtrlObjectParamWork::getCollepediaFlag(collectId) != 0) {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_COLLECTED;
    } else if (CItemBlock::findItem(itemId) != nullptr) {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_HELD;
    } else {
        mPageTable.mPages[page].mRows[row].mCells[col].mState = CLPCell::CLP_CELL_STATE_MISSING;
    }
}

// Works out which rows and pages are done and the share of each page that is collected.
void CLPCatalog::updateProgress() {
    for (u8 i = 0; i < mCount; i++) {
        bool pageDone = true;
        u8 rowCount = mPageTable.mPages[i].mRowCount;
        for (u8 r = 0; r < rowCount; r++) {
            bool rowDone = true;
            for (u8 c = 0; c < 5; c++) {
                u8 state = mPageTable.mPages[i].mRows[r].mCells[c].mState;
                if (state == CLPCell::CLP_CELL_STATE_NONE) break;
                if (state != CLPCell::CLP_CELL_STATE_COLLECTED) {
                    rowDone = false;
                    break;
                }
            }
            mPageTable.mPages[i].mRows[r].mDone = rowDone;
            if (!rowDone) pageDone = false;
        }
        mPageTable.mPages[i].mDone = pageDone;
    }

    for (u8 i = 0; i < mCount; i++) {
        if (mPageTable.mPages[i].mDone) {
            mPageTable.mPages[i].mProgress = 1.0f;
        } else {
            f32 total = 0.0f;
            f32 collected = 0.0f;
            u8 rowCount = mPageTable.mPages[i].mRowCount;
            for (u8 r = 0; r < rowCount; r++) {
                for (u8 c = 0; c < 5; c++) {
                    u8 state = mPageTable.mPages[i].mRows[r].mCells[c].mState;
                    if (state == CLPCell::CLP_CELL_STATE_NONE) break;
                    if (state == CLPCell::CLP_CELL_STATE_COLLECTED) collected += 1.0f;
                    total += 1.0f;
                }
            }
            mPageTable.mPages[i].mProgress = collected / total;
        }
    }
}

CCollepedia::CCollepedia()
    : mArcFile(nullptr), mIconArcFile(nullptr), mBdatFile(nullptr), mArcResAcc(nullptr),
      mIconArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mAnimCompAll(nullptr), mLoaded(0), mState(COLLEPEDIA_STATE_CLOSED), mTagProcessor(nullptr), mReady(0),
      mIdle(1), mCur07(nullptr), mClpCur(nullptr), mCur18(nullptr), mSysWin(0),
      mCursorCol(0), mCursorRow(0), mAnswer(0) {
    mCatalog.init();
    mPageInfo.init(nullptr);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);

    gpClpItemMesTable = nullptr;
    gpClpRewardTable = nullptr;
}

CCollepedia::~CCollepedia() {}

void CCollepedia::load() {
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/Collepedia.arc", this, 0, 0);

    mIconArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/ItemIcon.arc", this, 0, 0);

    mBdatFile = CDeviceFile::readFileToBuffer(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_item.bin", this, 0, 0);

    mSysWin.loadSystemArc();

    CLPInitTemp initial;
    initial.mCount = 0;
    initial.mCurrentPage = -1;
    memset(&initial.data, 0, sizeof(initial.data));
    mCatalog.mCount = initial.mCount;
    mCatalog.mCurrentPage = initial.mCurrentPage;
    mCatalog.mPageTable = initial.data;

    mCatalog.buildPages();
}

void CCollepedia::update() {
    if (mLoaded == 0) return;
    if (mState == COLLEPEDIA_STATE_CLOSED) return;

    switch (mState) {
    case COLLEPEDIA_STATE_IN:
        waitIn();
        break;
    case COLLEPEDIA_STATE_INFO_IN:
        waitInfoIn();
        break;
    case COLLEPEDIA_STATE_BROWSE:
        advanceAnimTransform(mAnimCompAll, 1.0f);
        break;
    case COLLEPEDIA_STATE_INFO_OUT:
        waitInfoOut();
        break;
    case COLLEPEDIA_STATE_OUT:
        waitOut();
        break;
    case COLLEPEDIA_STATE_DETAIL_OPENING:
        waitDetailOpen();
        break;
    case COLLEPEDIA_STATE_DETAIL:
        break;
    case COLLEPEDIA_STATE_DETAIL_CLOSING:
        waitDetailClosed();
        break;
    case COLLEPEDIA_STATE_ROW_DONE_OPENING:
        if (mSysWin.isIdle()) {
            mState = COLLEPEDIA_STATE_ROW_DONE;
        }
        break;
    case COLLEPEDIA_STATE_ROW_DONE:
        break;
    case COLLEPEDIA_STATE_ROW_DONE_CLOSING:
        giveRowReward();
        break;
    case COLLEPEDIA_STATE_WAIT_ROW_REWARD:
        waitRowReward();
        break;
    case COLLEPEDIA_STATE_PAGE_DONE_OPENING:
        if (mSysWin.isIdle()) {
            mState = COLLEPEDIA_STATE_PAGE_DONE;
        }
        break;
    case COLLEPEDIA_STATE_PAGE_DONE:
        break;
    case COLLEPEDIA_STATE_PAGE_DONE_CLOSING:
        givePageReward();
        break;
    case COLLEPEDIA_STATE_WAIT_PAGE_REWARD:
        if (!CMenuGetItemMulti::isActive()) {
            mState = COLLEPEDIA_STATE_BROWSE;
        }
        break;
    }

    mpLayout->Animate(0);
    mCur07.Update();
    mClpCur.animate();
    mSysWin.dispatchPhase();
    mPageInfo.update();
    mCur18.Update();
}

void CCollepedia::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded == 0) return;
    if (mState == COLLEPEDIA_STATE_CLOSED) return;
    
    drawLayout(mpLayout, drawInfo, 0, 1);
    mClpCur.draw(drawInfo);
    
    if (mPageInfo.mpLayout != nullptr) {
        drawLayout(mPageInfo.mpLayout, drawInfo, 0, 1);
    }
    
    mCur07.DrawLayout(drawInfo);
    mSysWin.drawLayout(drawInfo);
    mCur18.DrawLayout(drawInfo);
}

void CCollepedia::cleanup() {
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconArcFile);
    closeFileHandle(&mBdatFile);

    mLoaded = 0;
    mPageInfo.cleanup();

    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }

    // Release arc resource accessors
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mIconArcResAcc);

    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }

    // Tear down memory regions backing the layouts
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();

    mCur07.cleanup();

    mClpCur.cleanup();
    mSysWin.termLayout();

    mCur18.cleanup();
}

int CCollepedia::isReady() {
    if (mSysWin.isReady()) {
        return mReady;
    }
    return 0;
}

int CCollepedia::isIdle() {
    return mPageInfo.mAnimDone ? mIdle : 0;
}

void CCollepedia::open() {
    if (mState != COLLEPEDIA_STATE_CLOSED) return;
    mState = COLLEPEDIA_STATE_IN;
    mIdle = 0;
}

void CCollepedia::close() {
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

void CCollepedia::cursorUp() {
    if (mSysWin.isOpened()) return;

    if (mPageInfo.mShown) {
        if (mPageInfo.mAnimDone == 0) return;

        mAnswer--;
        if (mAnswer < 0) {
            mAnswer = 1;
        }
        refreshCur();
    } else {
        if (mState != COLLEPEDIA_STATE_BROWSE) return;

        mCursorRow--;
        if (mCursorRow < 0) {
            mCursorRow = mCatalog.getRowCount() - 1;
        }
        refreshCur();
        refreshItemText();
    }

    playUISound(1);
}

void CCollepedia::cursorDown() {
    if (mSysWin.isOpened()) return;

    if (mPageInfo.mShown) {
        if (mPageInfo.mAnimDone == 0) return;

        mAnswer++;
        if (mAnswer >= 2) {
            mAnswer = 0;
        }
        refreshCur();
    } else {
        if (mState != COLLEPEDIA_STATE_BROWSE) return;

        mCursorRow++;
        if (mCursorRow >= mCatalog.getRowCount()) {
            mCursorRow = 0;
        }
        refreshCur();
        refreshItemText();
    }

    playUISound(1);
}

// Past the first cell comes the last cell of the page before.
void CCollepedia::cursorLeft() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mShown) return;
    if (mSysWin.isOpened()) return;

    if (mCursorCol == 0) {
        prevPage();
        mCursorCol = 4;
        refreshCur();
        refreshItemText();
    } else {
        mCursorCol--;
        if (mCursorCol < 0) {
            mCursorCol = 4;
        }
        refreshCur();
        refreshItemText();
    }

    playUISound(1);
}

// Past the last cell comes the first cell of the next page.
void CCollepedia::cursorRight() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mShown) return;
    if (mSysWin.isOpened()) return;

    if (mCursorCol == 4) {
        nextPage();
        mCursorCol = 0;
        refreshCur();
        refreshItemText();
    } else {
        mCursorCol++;
        if (mCursorCol >= 5) {
            mCursorCol = 0;
        }
        refreshCur();
        refreshItemText();
    }

    playUISound(1);
}

void CCollepedia::nextPage() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mShown) return;
    if (mSysWin.isOpened()) return;

    mCatalog.nextPage();
    if (mCursorRow >= mCatalog.getRowCount()) {
        mCursorRow = mCatalog.getRowCount() - 1;
        refreshCur();
    }

    refreshPage();
    refreshItemText();
    playUISound(10);
}

void CCollepedia::prevPage() {
    if (mState != COLLEPEDIA_STATE_BROWSE) return;
    if (mPageInfo.mShown) return;
    if (mSysWin.isOpened()) return;

    mCatalog.prevPage();
    if (mCursorRow >= mCatalog.getRowCount()) {
        mCursorRow = mCatalog.getRowCount() - 1;
        refreshCur();
    }

    refreshPage();
    refreshItemText();
    playUISound(10);
}

void CCollepedia::onCancel() {
    if (mState == COLLEPEDIA_STATE_ROW_DONE_OPENING) return;
    if (mState == COLLEPEDIA_STATE_ROW_DONE_CLOSING) return;
    if (mState == COLLEPEDIA_STATE_WAIT_ROW_REWARD) return;
    if (mState == COLLEPEDIA_STATE_PAGE_DONE_OPENING) return;
    if (mState == COLLEPEDIA_STATE_PAGE_DONE_CLOSING) return;
    if (mState == COLLEPEDIA_STATE_WAIT_PAGE_REWARD) return;

    if (mSysWin.isOpened()) {
        if (!mSysWin.isIdle()) return;
        switch (mState) {
        case COLLEPEDIA_STATE_ROW_DONE:
            mState = COLLEPEDIA_STATE_ROW_DONE_CLOSING;
            break;
        case COLLEPEDIA_STATE_PAGE_DONE:
            mState = COLLEPEDIA_STATE_PAGE_DONE_CLOSING;
            break;
        }
        mSysWin.close();
        return;
    }

    if (!mPageInfo.mShown) return;
    if (mPageInfo.mAnimDone == 0) return;

    mPageInfo.close();
    mCur18.SetVisible(0);
    mState = COLLEPEDIA_STATE_DETAIL_CLOSING;
    mIdle = 0;
    playUISound(6);
}

void CCollepedia::onConfirm() {
    if (mState == COLLEPEDIA_STATE_ROW_DONE_OPENING) return;
    if (mState == COLLEPEDIA_STATE_ROW_DONE_CLOSING) return;
    if (mState == COLLEPEDIA_STATE_WAIT_ROW_REWARD) return;
    if (mState == COLLEPEDIA_STATE_PAGE_DONE_OPENING) return;
    if (mState == COLLEPEDIA_STATE_PAGE_DONE_CLOSING) return;
    if (mState == COLLEPEDIA_STATE_WAIT_PAGE_REWARD) return;

    if (mSysWin.isOpened()) {
        if (!mSysWin.isIdle()) return;
        switch (mState) {
        case COLLEPEDIA_STATE_ROW_DONE:
            mState = COLLEPEDIA_STATE_ROW_DONE_CLOSING;
            break;
        case COLLEPEDIA_STATE_PAGE_DONE:
            mState = COLLEPEDIA_STATE_PAGE_DONE_CLOSING;
            break;
        }
        mSysWin.close();
        return;
    }

    if (mPageInfo.mShown) {
        if (mPageInfo.mAnimDone == 0) return;

        if (mAnswer == 0) {
            // Yes: puts the item in.
            mCatalog.collectItem(mCursorRow, mCursorCol);
            refreshPage();
            refreshItemText();

            u32 type = mCatalog.getRowType(mCursorRow);
            // Each of the eight types has a sound of its own.
            switch (type) {
            case 1: playUISound(0x4B); break;
            case 2: playUISound(0x4C); break;
            case 3: playUISound(0x4D); break;
            case 4: playUISound(0x4E); break;
            case 5: playUISound(0x4F); break;
            case 6: playUISound(0x50); break;
            case 7: playUISound(0x51); break;
            case 8: playUISound(0x52); break;
            }
            countPlayAward(AWARD_COLLECT_ITEM);
        } else {
            playUISound(6);
        }

        mPageInfo.close();
        mCur18.SetVisible(0);
        mState = COLLEPEDIA_STATE_DETAIL_CLOSING;
        mIdle = 0;
        return;
    }

    if (!mCatalog.isHeld(mCursorRow, mCursorCol)) return;

    char* itemName = mCatalog.getItemName(mCursorRow, mCursorCol);
    LayoutSetTextBoxFmtValue(mPageInfo.mpLayout, "txt_sysmes01", itemName, nullptr);

    mPageInfo.setItemCount(mCatalog.getItemCount(mCursorRow, mCursorCol));

    char* plateName = MakeTplNameSysFile(mCatalog.getCellBaseIcon(mCursorRow, mCursorCol));
    TPLPalette* plate = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, plateName, nullptr));

    char* iconName = MakeTplNameSysFile(mCatalog.getCellIcon(mCursorRow, mCursorCol));
    TPLPalette* icon = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, iconName, nullptr));

    mPageInfo.setItemPicture(plate, icon);
    mPageInfo.open();

    mAnswer = 0;
    mCur07.SetVisible(0);
    mState = COLLEPEDIA_STATE_DETAIL_OPENING;
    mIdle = 0;
    playUISound(3);
}

bool CCollepedia::canCollect() {
    return mCatalog.isHeld(mCursorRow, mCursorCol);
}

bool CCollepedia::isWindowOpen() {
    if (mSysWin.isOpened()) {
        return true;
    }
    return mPageInfo.mShown;
}

bool CCollepedia::isBusy() {
    if (mState != COLLEPEDIA_STATE_BROWSE) {
        return true;
    }
    if (mSysWin.isOpened()) {
        return true;
    }
    if (mPageInfo.mShown) {
        return true;
    }
    return CMenuGetItemMulti::isActive();
}

void CCollepedia::waitIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimCompAll, false);
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = COLLEPEDIA_STATE_INFO_IN;
    }
}

void CCollepedia::waitInfoIn() {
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

void CCollepedia::waitInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimCompAll, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = COLLEPEDIA_STATE_OUT;
    }
}

void CCollepedia::waitOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = COLLEPEDIA_STATE_CLOSED;
        mCur07.SetVisible(0);
    }
}

void CCollepedia::waitDetailOpen() {
    if (mPageInfo.mAnimDone == 0) return;
    mState = COLLEPEDIA_STATE_DETAIL;
    mIdle = 1;
    mCur18.SetVisible(1);
    refreshCur();
}

// The detail page has closed: tells when the row is done.
void CCollepedia::waitDetailClosed() {
    if (mPageInfo.mAnimDone == 0) return;

    mState = COLLEPEDIA_STATE_BROWSE;
    mIdle = 1;
    mCur07.SetVisible(1);

    refreshCur();

    if (!mCatalog.getRowDone(mCursorRow)) return;

    mState = COLLEPEDIA_STATE_ROW_DONE_OPENING;

    char* str = BdatGetStrByTableKey("MNU_collect", "name", 0x12);
    mSysWin.setTexts(str, nullptr);
    mSysWin.setButtonHelp(1);
    mSysWin.open();

    CTaskGame::openStream(0, "snd/adx/j01.adx", MenuSndManager::getBgmOptionVolume(),
                         mtl::MemManager::getHandleMEM2(), 2, 1, 0);
}

// Gives the reward of the row.
void CCollepedia::giveRowReward() {
    if (!mSysWin.isIdle()) return;

    mState = COLLEPEDIA_STATE_WAIT_ROW_REWARD;
    // The reward of the page (see givePageReward) is followed by one reward per row.
    u16 pageReward = sClpMapRewardRows[mCatalog.getPageMap()];
    u16 firstRow = pageReward + 1;
    u16 itemId = BdatGetU16Direct(gpClpRewardTable, "itemID", firstRow + mCursorRow);
    CUIWindowManager::createGetItemMulti(itemId, 0, 0, 0, 0, 0, 0, 0, 0);
}

// The reward of the row is taken: tells when the page is done too.
void CCollepedia::waitRowReward() {
    if (CMenuGetItemMulti::isActive()) return;

    mState = COLLEPEDIA_STATE_BROWSE;

    if (!mCatalog.isPageDone()) return;

    mState = COLLEPEDIA_STATE_PAGE_DONE_OPENING;

    char* str = BdatGetStrByTableKey("MNU_collect", "name", 0x13);
    mSysWin.setTexts(str, nullptr);
    mSysWin.setButtonHelp(1);
    mSysWin.open();

    countPlayAward(AWARD_COLLECT_PAGE_1);
    countPlayAward(AWARD_COLLECT_PAGES_21);

    CTaskGame::openStream(0, "snd/adx/j02.adx", MenuSndManager::getBgmOptionVolume(),
                         mtl::MemManager::getHandleMEM2(), 2, 1, 0);
}

// Gives the reward of the page.
void CCollepedia::givePageReward() {
    if (!mSysWin.isIdle()) return;

    mState = COLLEPEDIA_STATE_WAIT_PAGE_REWARD;

    u32 itemId = BdatGetU16Direct(gpClpRewardTable, "itemID",
        sClpMapRewardRows[mCatalog.getPageMap() & 0xFF]);
    CUIWindowManager::createGetItemMulti(itemId, 0, 0, 0, 0, 0, 0, 0, 0);
}

// Fills the page once every file has arrived.
void CCollepedia::onFileLoaded() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr ||
        gpClpItemMesTable == nullptr || gpClpRewardTable == nullptr) {
        return;
    }
    initPageMarks();
    refreshPage();
    refreshItemText();
    mReady = 1;
    mLoaded = 1;
}

// The plate of a cell.
void CCollepedia::setCellFrame(u8 slot, u8 state) {
    TPLPalette* res = nullptr;
    switch (state) {
    case CLPCell::CLP_CELL_STATE_NONE:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbsno00.tpl", nullptr));
        break;
    case CLPCell::CLP_CELL_STATE_MISSING:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbsof00.tpl", nullptr));
        break;
    case CLPCell::CLP_CELL_STATE_HELD:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbs00.tpl", nullptr));
        break;
    case CLPCell::CLP_CELL_STATE_COLLECTED:
        res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf55_sys01_icbs00.tpl", nullptr));
    }

    if (res != nullptr) {
        char buf[0x28];
        sprintf(buf, "pic_btnbs%02d", slot + 1);
        PaneSetTexPaletteByName(mpLayout, buf, res);
    }
}

// The icon of a cell.
void CCollepedia::setCellIcon(u8 slot, u8 state, u16 icon) {
    TPLPalette* tex;
    if (state == CLPCell::CLP_CELL_STATE_COLLECTED) {
        if (icon != 0)
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(icon), nullptr));
        else
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
    }

    if (tex != nullptr) {
        char buf[0x28];
        sprintf(buf, "pic_icon%02d", slot + 1);
        PaneSetTexPaletteByName(mpLayout, buf, tex);
    }
}

void CCollepedia::refreshPage() {
    u8 page = mCatalog.getPageNo();
    setLayoutTextBoxNumber(mpLayout, "txt_pg00", page);

    nw4r::lyt::Pane* marker = mpLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
    nw4r::math::VEC3 pos = mPageHolePos;
    pos.x += 16.0f * (page - 1);
    marker->SetTranslate(pos);

    LayoutSetTextBoxFmtValue(mpLayout, "txt_map", mCatalog.getPageName(), nullptr);

    // Completion of the page in percent.
    u8 percent = 100.0f * mCatalog.getPageProgress();
    char buf[0x20];
    sprintf(buf, "%d%s", percent, BdatGetStrByTableKey("MNU_collect", "name", 0xB));
    LayoutSetTextBoxText(mpLayout, "txt_cmp", buf, nullptr);

    // Six row headers exist; only the page's own rows are shown.
    u8 count = mCatalog.getRowCount();
    for (u8 i = 0; i < 6; i++) {
        sprintf(buf, "txt_ct%02d", i + 1);
        LayoutSetTextBoxFmtValue(mpLayout, buf, mCatalog.getRowName(i), nullptr);
        sprintf(buf, "nul_icon%02d", i + 1);
        mpLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(i < count);
        sprintf(buf, "pic_cmpbs%02d", i + 1);
        nw4r::lyt::Pane* donePane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        donePane->SetVisible(mCatalog.getRowDone(i));
    }

    for (u8 row = 0; row < count; row++) {
        for (u8 col = 0; col < 5; col++) {
            setCellFrame(col + row * 5, mCatalog.getCellState(row, col));
            setCellIcon(col + row * 5, mCatalog.getCellState(row, col), mCatalog.getCellIcon(row, col));
        }
    }

    mpLayout->GetRootPane()->FindPaneByName("nul_compall", true)->SetVisible(mCatalog.isPageDone());
}

void CCollepedia::refreshItemText() {
    char* name = mCatalog.getItemName(mCursorRow, mCursorCol);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_name", name, nullptr);
    char* comment = mCatalog.getItemComment(mCursorRow, mCursorCol);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", comment, mTagProcessor);
}

void CCollepedia::refreshCur() {
    if (mPageInfo.mShown) {
        mCur18.setRootPaneTranslate(&mPageInfo.getAnswerPos(mAnswer));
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
void CCollepedia::initPageMarks() {
    u8 count = mCatalog.mCount;
    for (u8 i = 1; i <= 0x16; i++) {
        char buf[0x20];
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

        u8* fileData = mArcFile->getData();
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

        LayoutSetTextBoxFmtValue(mpLayout, "txt_cmptit", BdatGetStrByTableKey("MNU_collect", "name", 0xa), nullptr);

        nw4r::lyt::Pane* textBox =
            mpLayout->GetRootPane()->FindPaneByName("txt_comment", true);
        if (textBox != nullptr) {
            static_cast<nw4r::lyt::TextBox*>(textBox)->SetTagProcessor(mTagProcessor);
        }

        mClpCur = CCLPCur(mArcResAcc);
        mClpCur.initLayout();
        mClpCur.mActive = 1;

        CLPPageInfo pageInfo;
        pageInfo.init(mArcResAcc);
        mPageInfo = pageInfo;

        mPageInfo.initLayout();

        mCur18 = CCur18(CUICfManager::getArcResourceAccessor());
        mCur18.initLayout();

        mCur07 = CCur07(mArcResAcc);
        mCur07.initLayout();

        onFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mIconArcFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100, "CCollepediaTex", 0);
        CLayoutRegionScope regionGuard(&mIconMemRegion);

        u8* fileData = mIconArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(fileData, "arc");

        onFileLoaded();
        mIconArcFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }

    if (mBdatFile == pEventFile->mFileHandle) {
        CBdat::setBdatEntry(2, mBdatFile->getData());

        gpClpItemMesTable = CBdat::getInstance()->getFP("MNU_item_mes_b");
        gpClpRewardTable = CBdat::getInstance()->getFP("MNU_col");

        onFileLoaded();
        mBdatFile = nullptr;
        return true;
    }

    return false;
}

BdatHeader* gpClpItemMesTable;
BdatHeader* gpClpRewardTable;
