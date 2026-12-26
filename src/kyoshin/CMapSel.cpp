#include "kyoshin/CMapSel.hpp"
#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/CUICfManager.hpp"

// Collects the maps that can be shown.
CMapSel::CMapSel()
    : mFileHandle(nullptr), mImageFile(nullptr), mArcAccessor(nullptr),
      mImage(nullptr), mLayout(nullptr), mAnimIn(nullptr),
      mAnimInfoIn(nullptr), mActive(0), mState(MAP_SEL_STATE_CLOSED), mLoaded(0),
      mIdle(1), mScrollBar(0), mCursor(nullptr) {
    float timer = 0.0f;
    mCursorRow = 0;
    mTop = 0;
    mCount = 0;
    mImagePending = 0;
    mImageDelay = timer;
    {
        CScrollBar bar(1);
        mScrollBar = bar;
    }

    // All maps with a landmark that the player knows. A few ids are left out.
    BdatHeader* mapTable = ::cf::CfBdat::spLandmarkListFileData;
    BdatHeader* orderTable = ::cf::CfBdat::spFldMapListFileData;
    int mapCount = CBdat::getMaxRow(mapTable);
    u8 curMap = gCurFldMapRow;

    for (u8 mapId = 2; mapId <= 0x1c; mapId++) {
        if (mapId == 10 || mapId == 20 || mapId == 22 || mapId == 26 || mapId == 28) {
            continue;
        }
        for (int j = 1; j <= mapCount; j++) {
            u8 id = BdatGetU8Direct(mapTable, "mapID", j);
            if (id == mapId) {
                if (getGameFlag(j + FLAG_LANDMARK) != 0) {
                    mMapIds[mCount++] = mapId;
                    break;
                }
            }
        }
    }

    // In the order of the map list.
    for (u8 pass = 0; pass < mCount; pass++) {
        int swapped = 0;
        for (u8 k = 0; k < mCount - 1 - pass; k++) {
            u8 b = mMapIds[k + 1];
            u8 keyA = BdatGetU8Direct(orderTable, "index", mMapIds[k]);
            u8 keyB = BdatGetU8Direct(orderTable, "index", b);
            if (keyA > keyB) {
                mMapIds[k] ^= mMapIds[k + 1];
                mMapIds[k + 1] ^= mMapIds[k];
                mMapIds[k] ^= mMapIds[k + 1];
                swapped = 1;
            }
        }
        if (!swapped) break;
    }

    // Place the selection on the current map.
    for (u8 i = 0; i < mCount; i++) {
        if (mMapIds[i] == curMap) {
            mCursorRow = i + 1;
            if (mCursorRow >= 10) {
                mTop = mCursorRow - 10;
                mCursorRow = 9;
            } else {
                mCursorRow = mCursorRow - 1;
            }
            break;
        }
    }
}

CMapSel::~CMapSel() {}

void CMapSel::startLoad() {
    mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/MapSel.arc",
        this, 0, 0);
    mImagePending = 1;
    loadImage();
    mScrollBar.loadLayoutArc();
}

void CMapSel::update() {
    if (mActive != 0 && mState != MAP_SEL_STATE_CLOSED) {
        switch (mState) {
        case MAP_SEL_STATE_OPENING:
            tickOpen();
            break;
        case MAP_SEL_STATE_OPENING_LIST:
            tickOpenList();
            break;
        case MAP_SEL_STATE_OPEN:
            loadImage();
            refreshImage();
            break;
        case MAP_SEL_STATE_CLOSING_LIST:
            tickCloseList();
            break;
        case MAP_SEL_STATE_CLOSING:
            tickClose();
            break;
        }
        mLayout->Animate(0);
        mScrollBar.UpdateDispatch();
        mCursor.Update();
    }
}

void CMapSel::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mActive != 0 && mState != MAP_SEL_STATE_CLOSED) {
        drawLayout(mLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        mCursor.DrawLayout(drawInfo);
    }
}

void CMapSel::term() {
    closeFileHandle(&mFileHandle);
    closeFileHandle(&mImageFile);
    mActive = 0;
    CDeviceVI::waitForDrawDone();
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (mImage != nullptr) {
        mtl::MemManager::deallocate(mImage);
        mImage = nullptr;
    }
    releaseArcResourceAccessor(mArcAccessor);
    mMemRegion.deleteRegion();
    mScrollBar.Teardown();
    mCursor.cleanup();
}

int CMapSel::isLoaded() {
    if (mScrollBar.isReady()) {
        return mLoaded;
    }
    return 0;
}

int CMapSel::isIdle() {
    return mIdle;
}

void CMapSel::init() {
    if (mState == MAP_SEL_STATE_CLOSED) {
        mState = MAP_SEL_STATE_OPENING;
        mIdle = 0;
        refreshList();
        updateCursor();
    }
}

void CMapSel::beginClose() {
    if (mState == MAP_SEL_STATE_OPEN) {
        mState = MAP_SEL_STATE_CLOSING_LIST;
        mIdle = 0;
        mCursor.SetVisible(0);
        playUISound(6);
    }
}

// One row up; before the first map comes the last one.
void CMapSel::moveUp() {
    mCursorRow--;
    if (mCursorRow < 0) {
        mCursorRow = 0;
        mTop--;
        if (mTop < 0) {
            if (mCount >= 10) {
                mCursorRow = 9;
                mTop = mCount - 10;
            } else {
                mCursorRow = mCount - 1;
                mTop = 0;
                if (mCursorRow < 0) mCursorRow = 0;
            }
        }
    }
    refreshList();
    updateCursor();
    mScrollBar.PlaceThumb(mTop);
    requestImage();
    playUISound(1);
}

// One row down; after the last map comes the first one.
void CMapSel::moveDown() {
    if (mCount >= 10) {
        mCursorRow++;
        if (mCursorRow >= 10) {
            mCursorRow = 9;
            mTop++;
            if (mTop > (mCount - 10)) {
                mCursorRow = 0;
                mTop = 0;
            }
        }
    } else {
        mCursorRow++;
        if (mCursorRow >= mCount) {
            mCursorRow = 0;
            mTop = 0;
        }
    }
    refreshList();
    updateCursor();
    mScrollBar.PlaceThumb(mTop);
    requestImage();
    playUISound(1);
}

// Ten maps back.
void CMapSel::movePageUp() {
    if (mCount >= 10) {
        mTop -= 10;
        if (mTop < 0) {
            mCursorRow = mTop + 9;
            mTop = 0;
            if (mCursorRow < 0) mCursorRow = 0;
        }
    } else {
        mCursorRow = 0;
        mTop = 0;
    }
    refreshList();
    updateCursor();
    mScrollBar.PlaceThumb(mTop);
    requestImage();
    playUISound(1);
}

// Ten maps on.
void CMapSel::movePageDown() {
    if (mCount >= 10) {
        mTop += 10;
        if (mTop > mCount - 10) {
            mCursorRow = mTop - (mCount - 10);
            mTop = mCount - 10;
            if (mCursorRow >= 10) mCursorRow = 9;
        }
    } else {
        mCursorRow = mCount - 1;
        mTop = 0;
        if (mCursorRow < 0) mCursorRow = 0;
    }
    refreshList();
    updateCursor();
    mScrollBar.PlaceThumb(mTop);
    requestImage();
    playUISound(1);
}

u8 CMapSel::getSelectedMap() {
    return mMapIds[mTop + mCursorRow];
}

// The window has come in: now the list.
void CMapSel::tickOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = MAP_SEL_STATE_OPENING_LIST;
        nw4r::math::VEC3 pos(-56.0f, 123.0f, 0.0f);
        mScrollBar.setRootPaneTranslate(&pos);
        mScrollBar.UpdateThumb(10, mCount);
        mScrollBar.PlaceThumb(mTop);
        mScrollBar.requestScrollIn();
    }
}

// The list is there: input starts.
void CMapSel::tickOpenList() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = MAP_SEL_STATE_OPEN;
        mIdle = 1;
        mCursor.SetVisible(1);
        updateCursor();
    }
}

void CMapSel::tickCloseList() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mState = MAP_SEL_STATE_CLOSING;
        mScrollBar.requestScrollOut();
    }
}

void CMapSel::tickClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = MAP_SEL_STATE_CLOSED;
    }
}

void CMapSel::activate() {
    if (mLayout != nullptr) {
        refreshList();
        mLoaded = 1;
        mActive = 1;
    }
}

void CMapSel::refreshList() {
    for (u32 i = 0; i < 10; i++) {
        char buf[32];
        sprintf(buf, "txt_map%02d", (u8)i + 1);
        if (mTop + (u8)i < mCount) {
            u8 g = mMapIds[mTop + (u8)i];
            char* res = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", g);
            LayoutSetTextBoxFmtValue(mLayout, buf, res, nullptr);
            if (mCursorRow == (u8)i) {
                LayoutSetTextBoxFmtValue(mLayout, "txt_map00", res, nullptr);
                char* res2 = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "map_caption", g);
                LayoutSetTextBoxFmtValue(mLayout, "txt_comment", res2, nullptr);
            }
        } else {
            LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        }
    }
}

// Shows the picture of the selected map once it is loaded, until then an empty one.
void CMapSel::refreshImage() {
    if (mImageFile != nullptr || mImage == nullptr ||
        mImagePending != 0) {
        TPLPalette* res = static_cast<TPLPalette*>(mArcAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_map", res);
        }
        return;
    }
    PaneSetTexPaletteByName(mLayout, "pic_map", mImage);
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName("pic_map", true);
    pane->SetVisible(true);
}

// Loads the picture of the selected map after a short delay.
void CMapSel::loadImage() {
    CDeviceVI::waitForDrawDone();
    if (mImageDelay > 0.0f) {
        mImageDelay -= 1.0f;
        return;
    }
    if (mImagePending == 0) return;
    mImagePending = 0;
    closeFileHandle(&mImageFile);
    if (mImage != nullptr) {
        mtl::MemManager::deallocate(mImage);
        mImage = nullptr;
    }
    u8 idx = mMapIds[mTop + mCursorRow];
    u16 res = BdatGetU16Direct(::cf::CfBdat::spFldMapListFileData, "map_fileID", idx);
    char* name = MakeTplNameSysFile(res);
    char buf[64];
    sprintf(buf, "menu/jp/tpl/%s", name);
    mImageFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), buf,
        this, 0, 0);
}

void CMapSel::requestImage() {
    mImagePending = 1;
    mImageDelay = 1.0f;
    mLayout->GetRootPane()->FindPaneByName("pic_map", true)->SetVisible(false);
}

void CMapSel::updateCursor() {
    char buf[32];
    sprintf(buf, "txt_map%02d", mCursorRow + 1);
    nw4r::lyt::Pane* pane1 =
        mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName(
        "nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, mLayout->GetRootPane());
    mCursor.setRootPaneTranslate(&pos);
}

// The first file builds the window, the second is the picture of a map.
bool CMapSel::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(mem2, 0x14000, "CMapSel", 0);
        CLayoutRegionScope memHost(&mMemRegion);
        u8* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcAccessor, "mf03_map00_mpslct.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcAccessor, "mf03_map00_mpslct_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcAccessor, "mf03_map00_mpslct_in_info.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
                            CDeviceFont::getFontInfo(1)->getFont());

        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate(0);

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();
        activate();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mImageFile == event->mFileHandle) {
        TPLPalette* data = reinterpret_cast<TPLPalette*>(mImageFile->getData());
        mImage = data;
        mImageFile = nullptr;
        return true;
    }
    return false;
}
