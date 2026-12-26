#include "kyoshin/CBgTex.hpp"

#include "kyoshin/CPresentWin.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_State.hpp"

CBgTex::CBgTex(u8 ptmMode) : mMemRegion() {
    mFileHandle = nullptr;
    mLayout = nullptr;
    mLayoutReady = false;
    mLoaded = false;
    mPtmMode = ptmMode;
}

CBgTex::~CBgTex() {}

void CBgTex::createLayout() {
    u32 handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(handle, 0x2000, "CBgTexLyt", 1);
    CLayoutRegionScope unusedVar(&mMemRegion);
    mtl::MemManager::setMemInitFlag(false);

    u8 regionId = static_cast<u8>(gCurFldMapRow);
    if (regionId == 0x19) {
        buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg06.brlyt");
    } else if (regionId == 0x1A) {
        buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg07.brlyt");
    } else {
        switch (getMapTown(regionId)) {
        case 1:
            buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg01.brlyt");
            break;
        case 2:
            buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg02.brlyt");
            break;
        case 3:
            buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg03.brlyt");
            break;
        case 4:
            buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg04.brlyt");
            break;
        case 5:
            buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg05.brlyt");
            break;
        case 0:
            buildLayout(&mLayout, sCbgTexArcAccessor, "mf00_reg_bg01.brlyt");
            break;
        default:
            break;
        }
    }

    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName("pic_ptm00", true);
    pane->SetVisible(!mPtmMode);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ptm01", true);
    pane->SetVisible(!mPtmMode);
    markLoaded();
    mMemRegion.validateHeap();
}

bool CBgTex::load() {
    sBgTexRefCount = sBgTexRefCount + 1;
    if (sCbgTexArcAccessor != nullptr) {
        return true;
    }

    const char* file = nullptr;
    u8 regionId = static_cast<u8>(gCurFldMapRow);
    if (regionId == 0x19) {
        file = "menu/jp/BgTex06.arc";
    } else if (regionId == 0x1A) {
        file = "menu/jp/BgTex07.arc";
    } else {
        switch (getMapTown(regionId)) {
        case 1:
            file = "menu/jp/BgTex01.arc";
            break;
        case 2:
            file = "menu/jp/BgTex02.arc";
            break;
        case 3:
            file = "menu/jp/BgTex03.arc";
            break;
        case 4:
            file = "menu/jp/BgTex04.arc";
            break;
        case 5:
            file = "menu/jp/BgTex05.arc";
            break;
        case 0:
            file = "menu/jp/BgTex01.arc";
            break;
        }
    }

    u32 allocHandle = mtl::MemManager::getHandleMEM2();
    CFileHandle* handle = CDeviceFile::readFile(
        allocHandle, file, this, 0, 0);
    mFileHandle = handle;
    CDeviceFile::setHandleTailAlloc(handle);
    return false;
}

void CBgTex::update() {
    if (mLayoutReady == false)
        return;
    mLayout->Animate(0);
}

void CBgTex::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLayoutReady == false)
        return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CBgTex::release() {
    sBgTexRefCount -= 1;
    closeFileHandle(&mFileHandle);
    mLayoutReady = false;
    CDeviceVI::waitForDrawDone();
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (sBgTexRefCount <= 0) {
        releaseArcResourceAccessor(sCbgTexArcAccessor);
        sCbgTexArcAccessor = nullptr;
    }
    mMemRegion.deleteRegion();
}

bool CBgTex::isLoaded() {
    return mLoaded;
}

void CBgTex::markLoaded() {
    if (mLayout == nullptr)
        return;
    mLoaded = true;
    mLayoutReady = true;
}

bool CBgTex::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        u8* pArchive = mFileHandle->getData();
        nw4r::lyt::ArcResourceAccessor* accessor =
            CLibLayout::createArcResourceAccessor();
        sCbgTexArcAccessor = accessor;
        accessor->Attach(pArchive, "arc");
        mFileHandle = nullptr;
        createLayout();
        return true;
    }
    return false;
}

s32 sBgTexRefCount = 0;
nw4r::lyt::ArcResourceAccessor* sCbgTexArcAccessor = nullptr;
