#include "kyoshin/CMapSel.hpp"
#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/CUICfManager.hpp"

// Collects the maps that can be shown.
CMapSel::CMapSel()
    : mFileHandle(nullptr), mFileHandle2(nullptr), mArcAccessor(nullptr),
      mAllocatedMem(nullptr), mLayout(nullptr), mAnimTransform1(nullptr),
      mAnimTransform2(nullptr), mActive(0), mState(MAP_SEL_STATE_UNINITIALIZED), mVisible(0),
      mInitFlag(1), mScrollBar(0), mCursor(nullptr) {
    float timer = 0.0f;
    mSelY = 0;
    mSelX = 0;
    mCount = 0;
    mImagePending = 0;
    mTimer = timer;
    {
        CScrollBar bar(1);
        mScrollBar = bar;
    }

    // Build the map grid from the visited maps, leaving out the ids that are not
    // selectable.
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
                    mGrid[mCount++] = mapId;
                    break;
                }
            }
        }
    }

    // In the order of the map list.
    for (u8 pass = 0; pass < mCount; pass++) {
        int swapped = 0;
        for (u8 k = 0; k < mCount - 1 - pass; k++) {
            u8 b = mGrid[k + 1];
            u8 keyA = BdatGetU8Direct(orderTable, "index", mGrid[k]);
            u8 keyB = BdatGetU8Direct(orderTable, "index", b);
            if (keyA > keyB) {
                mGrid[k] ^= mGrid[k + 1];
                mGrid[k + 1] ^= mGrid[k];
                mGrid[k] ^= mGrid[k + 1];
                swapped = 1;
            }
        }
        if (!swapped) break;
    }

    // Place the selection on the current map.
    for (u8 i = 0; i < mCount; i++) {
        if (mGrid[i] == curMap) {
            mSelY = i + 1;
            if (mSelY >= 10) {
                mSelX = mSelY - 10;
                mSelY = 9;
            } else {
                mSelY = mSelY - 1;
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
    loadSelectedMapResource();
    mScrollBar.loadLayoutArc();
}

void CMapSel::update() {
    if (mActive != 0 && mState != MAP_SEL_STATE_UNINITIALIZED) {
        switch (mState) {
        case MAP_SEL_STATE_LOADING:
            tickOpen();
            break;
        case MAP_SEL_STATE_VISIBLE:
            tickOpenIn();
            break;
        case MAP_SEL_STATE_TRANSITION_OUT:
            loadSelectedMapResource();
            refreshImage();
            break;
        case MAP_SEL_STATE_CLOSING:
            tickClose();
            break;
        case MAP_SEL_STATE_POST_CLOSE:
            tickCloseEnd();
            break;
        }
        mLayout->Animate(0);
        mScrollBar.UpdateDispatch();
        mCursor.Update();
    }
}

void CMapSel::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mActive != 0 && mState != MAP_SEL_STATE_UNINITIALIZED) {
        drawLayout(mLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        mCursor.DrawLayout(drawInfo);
    }
}

void CMapSel::term() {
    closeFileHandle(&mFileHandle);
    closeFileHandle(&mFileHandle2);
    mActive = 0;
    CDeviceVI::waitForDrawDone();
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (mAllocatedMem != nullptr) {
        mtl::MemManager::deallocate(mAllocatedMem);
        mAllocatedMem = nullptr;
    }
    releaseArcResourceAccessor(mArcAccessor);
    mMemRegion.deleteRegion();
    mScrollBar.Teardown();
    mCursor.cleanup();
}

int CMapSel::getVisibleFlag() {
    if (mScrollBar.isVisible() != 0) {
        return mVisible;
    }
    return 0;
}

int CMapSel::getInitFlag() {
    return mInitFlag;
}

void CMapSel::init() {
    if (mState == MAP_SEL_STATE_UNINITIALIZED) {
        mState = MAP_SEL_STATE_LOADING;
        mInitFlag = 0;
        refreshGridText();
        updateCursor();
    }
}

void CMapSel::beginClose() {
    if (mState == MAP_SEL_STATE_TRANSITION_OUT) {
        mState = MAP_SEL_STATE_CLOSING;
        mInitFlag = 0;
        mCursor.SetVisible(0);
        playUISound(6);
    }
}

// One row up; before the first map comes the last one.
void CMapSel::moveUp() {
    u8 y = mSelY - 1;
    mSelY = y;
    if ((s8)y < 0) {
        mSelY = 0;
        int x = (u8)mSelX - 1;
        mSelX = x;
        if ((s8)(u8)x < 0) {
            if (mCount >= 10) {
                mSelY = 9;
                mSelX = mCount - 10;
            } else {
                u8 cy = mCount - 1;
                mSelY = cy;
                mSelX = 0;
                if ((s8)cy < 0) mSelY = 0;
            }
        }
    }
    refreshGridText();
    updateCursor();
    mScrollBar.PlaceThumb((u16)mSelX);
    requestImage();
    playUISound(1);
}

// One row down; after the last map comes the first one.
void CMapSel::moveDown() {
    if (mCount >= 10) {
        s8 y = (s8)((u8)(mSelY + 1));
        mSelY = y;
        if (y >= 10) {
            mSelY = 9;
            s8 x = (s8)((u8)(mSelX + 1));
            mSelX = x;
            if (x > (mCount - 10)) {
                mSelY = 0;
                mSelX = 0;
            }
        }
    } else {
        s8 y = (s8)((u8)(mSelY + 1));
        mSelY = y;
        if (y >= mCount) {
            mSelY = 0;
            mSelX = 0;
        }
    }
    refreshGridText();
    updateCursor();
    mScrollBar.PlaceThumb(mSelX);
    requestImage();
    playUISound(1);
}

// Ten maps back.
void CMapSel::movePageUp() {
    if (mCount >= 10) {
        mSelX -= 10;
        if (mSelX < 0) {
            mSelY = mSelX + 9;
            mSelX = 0;
            if (mSelY < 0) mSelY = 0;
        }
    } else {
        mSelY = 0;
        mSelX = 0;
    }
    refreshGridText();
    updateCursor();
    mScrollBar.PlaceThumb(mSelX);
    requestImage();
    playUISound(1);
}

// Ten maps on.
void CMapSel::movePageDown() {
    if (mCount >= 10) {
        u8 nx = mSelX + 10;
        mSelX = nx;
        if ((s8)nx > mCount - 10) {
            mSelY = nx - (mCount - 10);
            mSelX = mCount - 10;
            if ((s8)(u8)(nx - (mCount - 10)) >= 10) mSelY = 9;
        }
    } else {
        // Store the raw (unclipped) difference; recompute the u8-truncated
        // form only for the sign test.
        mSelY = mCount - 1;
        mSelX = 0;
        if ((s8)(u8)(mCount - 1) < 0) mSelY = 0;
    }
    refreshGridText();
    updateCursor();
    mScrollBar.PlaceThumb(mSelX);
    requestImage();
    playUISound(1);
}

u8 CMapSel::getMapGridCell() {
    return mGrid[mSelX + mSelY];
}

// The window has come in: now the list.
void CMapSel::tickOpen() {
    if (advanceAnimTransform(mAnimTransform1, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimTransform1, false);
        mLayout->SetAnimationEnable(mAnimTransform2, true);
        mState = MAP_SEL_STATE_VISIBLE;
        nw4r::math::VEC3 pos(-56.0f, 123.0f, 0.0f);
        mScrollBar.InitRootPane(&pos);
        mScrollBar.UpdateThumb(10, mCount);
        mScrollBar.PlaceThumb((u16)mSelX);
        mScrollBar.requestScrollIn();
    }
}

// The list is there: input starts.
void CMapSel::tickOpenIn() {
    if (advanceAnimTransform(mAnimTransform2, 1.0f) != 0) {
        mState = MAP_SEL_STATE_TRANSITION_OUT;
        mInitFlag = 1;
        mCursor.SetVisible(1);
        updateCursor();
    }
}

void CMapSel::tickClose() {
    if (AnimRewindFrame(mAnimTransform2, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimTransform2, false);
        mLayout->SetAnimationEnable(mAnimTransform1, true);
        mState = MAP_SEL_STATE_POST_CLOSE;
        mScrollBar.requestScrollOut();
    }
}

void CMapSel::tickCloseEnd() {
    if (AnimRewindFrame(mAnimTransform1, 1.0f) != 0) {
        mInitFlag = 1;
        mState = MAP_SEL_STATE_UNINITIALIZED;
    }
}

void CMapSel::activate() {
    if (mLayout != nullptr) {
        refreshGridText();
        mVisible = 1;
        mActive = 1;
    }
}

void CMapSel::refreshGridText() {
    for (u32 i = 0; i < 10; i++) {
        char buf[32];
        sprintf(buf, "txt_map%02d", (u8)i + 1);
        if (mSelX + (u8)i < mCount) {
            u8 g = mGrid[mSelX + (u8)i];
            char* res = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", g);
            LayoutSetTextBoxFmtValue(mLayout, buf, res, 0);
            if (mSelY == (u8)i) {
                LayoutSetTextBoxFmtValue(mLayout, "txt_map00", res, 0);
                char* res2 = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "map_caption", g);
                LayoutSetTextBoxFmtValue(mLayout, "txt_comment", res2, 0);
            }
        } else {
            LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        }
    }
}

// Shows the picture of the selected map once it is loaded, until then an empty one.
void CMapSel::refreshImage() {
    if (mFileHandle2 != 0 || mAllocatedMem == 0 ||
        mImagePending != 0) {
        TPLPalette* res = static_cast<TPLPalette*>(mArcAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_map", res);
        }
        return;
    }
    PaneSetTexPaletteByName(mLayout, "pic_map", mAllocatedMem);
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName("pic_map", true);
    pane->SetVisible(true);
}

// Loads the picture of the selected map after a short delay.
void CMapSel::loadSelectedMapResource() {
    CDeviceVI::waitForDrawDone();
    if (mTimer > 0.0f) {
        mTimer -= 1.0f;
        return;
    }
    if (mImagePending == 0) return;
    mImagePending = 0;
    closeFileHandle(&mFileHandle2);
    if (mAllocatedMem != 0) {
        mtl::MemManager::deallocate(mAllocatedMem);
        mAllocatedMem = 0;
    }
    u8 idx = mGrid[mSelX + mSelY];
    u16 res = BdatGetU16Direct(::cf::CfBdat::spFldMapListFileData, "map_fileID", idx);
    char* name = MakeTplNameSysFile(res);
    char buf[64];
    sprintf(buf, "menu/jp/tpl/%s", name);
    mFileHandle2 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), buf,
        this, 0, 0);
}

void CMapSel::requestImage() {
    mImagePending = 1;
    mTimer = 1.0f;
    mLayout->GetRootPane()->FindPaneByName("pic_map", true)->SetVisible(false);
}

void CMapSel::updateCursor() {
    char buf[32];
    sprintf(buf, "txt_map%02d", mSelY + 1);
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
        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcAccessor, "mf03_map00_mpslct.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform1, mArcAccessor, "mf03_map00_mpslct_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTransform2, mArcAccessor, "mf03_map00_mpslct_in_info.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
                            CDeviceFont::getFontInfo(1)->getFont());

        mLayout->SetAnimationEnable(mAnimTransform2, false);
        mLayout->SetAnimationEnable(mAnimTransform1, true);
        mLayout->Animate(0);

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();
        activate();
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }

    if (mFileHandle2 == event->mFileHandle) {
        TPLPalette* data = (TPLPalette*)mFileHandle2->mData;
        mFileHandle2->mData = 0;
        mAllocatedMem = data;
        mFileHandle2 = 0;
        return true;
    }
    return false;
}
