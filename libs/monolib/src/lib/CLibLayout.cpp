#include <harness_catalog.h>
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/core/CProcRoot.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/mem/mem_allocator.h>
#include <revolution/mem.h>
#include <nw4r/lyt/lyt_init.h>

CLibLayout* CLibLayout::spInstance;

#include <decomp.h>

CLibLayout::CLibLayout(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0), mAllocHandle(mtl::INVALID_HANDLE), mRangeStart(0),
      mRangeEnd(0), mRegionCount(0) {
    spInstance = this;
    mType = THREAD_CLIBLAYOUT;
}

CLibLayout::~CLibLayout() {
    spInstance = nullptr;
}

mtl::ALLOC_HANDLE CLibLayout::getAllocHandle(void) {
    return CLibLayout::spInstance->mAllocHandle;
}

CLibLayout* CLibLayout::getInstance() {
    return CLibLayout::spInstance;
}

bool CLibLayout::isInitialized() {
    return spInstance->isRunning();
}

nw4r::lyt::Layout* CLibLayout::createLayout() {
    return new (CLibLayout::spInstance->mAllocHandle) nw4r::lyt::Layout();
}

nw4r::lyt::ArcResourceAccessor* CLibLayout::createArcResourceAccessor() {
    return new (CLibLayout::spInstance->mAllocHandle) nw4r::lyt::ArcResourceAccessor();
}

nw4r::lyt::Picture* CLibLayout::createPicture(TPLPalette* pTplRes) {
    nw4r::lyt::Picture* mem = static_cast<nw4r::lyt::Picture*>(
        MEMAllocFromAllocator(&CLibLayout::spInstance->mAllocator,
                              sizeof(nw4r::lyt::Picture)));
    return new (mem) nw4r::lyt::Picture(
        nw4r::lyt::TexMap(pTplRes, 0));
}

nw4r::lyt::TextBox* CLibLayout::createTextbox() {
    nw4r::lyt::TextBox* mem = static_cast<nw4r::lyt::TextBox*>(
        MEMAllocFromAllocator(&CLibLayout::spInstance->mAllocator,
                              sizeof(nw4r::lyt::TextBox)));
    return new (mem) nw4r::lyt::TextBox(0);
}

void CLibLayout::deleteTextboxOrPicture(nw4r::lyt::Pane* pPane) {
    MEMFreeToAllocator(&CLibLayout::spInstance->mAllocator, pPane);
}

void CLibLayout::wkUpdate() {}

bool CLibLayout::wkStandbyLogin() {
    if (CDeviceGX::isInitialized()) {
        // Set up the layout allocation region + its custom nw4r allocator.
        nw4r::lyt::LytInit();
        mtl::ALLOC_HANDLE h = mtl::MemManager::create(
            mtl::MemManager::getHandleMEM2(), 0x3FFE0, "Layout Mem");
        mAllocHandle = h;
        mAllocFuncs.allocFunc = &layoutAllocCallback;
        mAllocFuncs.freeFunc = &layoutFreeCallback;
        mAllocator.funcs = &mAllocFuncs;
        mAllocator.heap = NULL;
        mAllocator.heapParam1 = 0x20;
        mAllocator.heapParam2 = h;

        u8* pData = static_cast<u8*>(mtl::MemManager::getMaxAllocData(h));
        mRangeStart = reinterpret_cast<u32>(pData);
        mRangeEnd = mRangeStart + 0x3FFE0;
        nw4r::lyt::Layout::SetAllocator(&mAllocator);
        return CWorkThread::wkStandbyLogin();
    }
    return false;
}

bool CLibLayout::wkStandbyLogout() {
    if (mChildren.empty() && CProcRoot::getInstance() == nullptr) {
        mtl::MemManager::erase(mAllocHandle);
        mAllocHandle = mtl::INVALID_HANDLE;
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}

// Allocates from the current region: from its frame heap if it has one, else
// from the region itself. Without a current region use the layout heap.
void* CLibLayout::layoutAllocCallback(MEMAllocator* pAllocator, u32 size) {
    mtl::ALLOC_HANDLE handle = spInstance->mAllocHandle;
    if (!spInstance->mCurrentRegions.empty()) {
        if (spInstance->mCurrentRegions.back()->mFrmHeap != nullptr) {
            return spInstance->mCurrentRegions.back()->allocFromFrmHeap(size);
        }
        handle = spInstance->mCurrentRegions.back()->mHandle;
    }
    return mtl::MemManager::allocate_head(handle, size, pAllocator->heapParam1);
}

// Frees blocks of the layout heap and of the tracked regions; any other block is
// left alone.
void CLibLayout::layoutFreeCallback(MEMAllocator* pAllocator, void* pBlock) {
    if (spInstance->mRangeStart <= (u32)pBlock && spInstance->mRangeEnd > (u32)pBlock) {
        if (pBlock != nullptr) {
            mtl::MemManager::deallocate(pBlock);
        }
        return;
    }

    for (u32 i = 0; i < spInstance->mRegionCount; i++) {
        if (spInstance->mRegions[i]->mRangeStart <= (u32)pBlock &&
            spInstance->mRegions[i]->mRangeEnd > (u32)pBlock) {
            if (pBlock != nullptr) {
                mtl::MemManager::deallocate(pBlock);
            }
            return;
        }
    }
}

CLayoutRegion::CLayoutRegion()
    : mHandle(mtl::INVALID_HANDLE), mFrmHeap(nullptr), mRangeStart(0), mRangeEnd(0) {}

inline void CLibLayout::removeRegion(CLayoutRegion* pRegion) {
    for (u32 i = 0; i < spInstance->mRegionCount; i++) {
        if (spInstance->mRegions[i] == pRegion) {
            while (i < spInstance->mRegionCount - 1) {
                spInstance->mRegions[i] = spInstance->mRegions[i + 1];
                i++;
            }
            spInstance->mRegionCount--;
            return;
        }
    }
}

CLayoutRegion::~CLayoutRegion() {
    if (mHandle != mtl::INVALID_HANDLE) {
        if (mFrmHeap != nullptr) {
            MEMDestroyFrmHeap(mFrmHeap);
            mFrmHeap = nullptr;
        }
        mtl::MemManager::setMemInitFlag(false);
        mtl::MemManager::erase(mHandle);
        mtl::MemManager::setMemInitFlag(true);
        mHandle = mtl::INVALID_HANDLE;
    }

    CLibLayout::removeRegion(this);
}

void CLayoutRegion::createRegion(int size, int frmHeapSize, const char* name, int fromTail) {
    mtl::MemManager::setMemInitFlag(false);

    if (mHandle != mtl::INVALID_HANDLE) {
        mtl::MemManager::erase(mHandle);
    }

    if (name != nullptr) {
        if (fromTail != 0) {
            mHandle = mtl::MemManager::create_tail(size, frmHeapSize, name);
        } else {
            mHandle = mtl::MemManager::create(size, frmHeapSize, name);
        }
    } else {
        if (fromTail != 0) {
            mHandle = mtl::MemManager::create_tail(size, frmHeapSize, "LAYOUT");
        } else {
            mHandle = mtl::MemManager::create(size, frmHeapSize, "LAYOUT");
        }
    }

    mtl::MemManager::setMemInitFlag(true);

    u8* allocData = static_cast<u8*>(mtl::MemManager::getMaxAllocData(mHandle));
    mFrmHeap = MEMCreateFrmHeapEx(allocData, frmHeapSize, 0);
}

void CLayoutRegion::deleteRegion() {
    if (mHandle == mtl::INVALID_HANDLE) return;

    if (mFrmHeap != nullptr) {
        MEMDestroyFrmHeap(mFrmHeap);
        mFrmHeap = nullptr;
    }
    mtl::MemManager::setMemInitFlag(false);
    mtl::MemManager::erase(mHandle);
    mtl::MemManager::setMemInitFlag(true);
    mHandle = mtl::INVALID_HANDLE;
}

void CLayoutRegion::clearFrmHeap() {
    if (mHandle == mtl::INVALID_HANDLE) return;
    if (mFrmHeap == nullptr) return;
    MEMFreeToFrmHeap(mFrmHeap, 3);
}

void CLayoutRegion::validateHeap() {
    mtl::MemManager::setRegionUnk6C(mHandle, 1);
    if (mFrmHeap != nullptr) {
        MEMGetAllocatableSizeForFrmHeapEx(mFrmHeap, 4);
    }
}
