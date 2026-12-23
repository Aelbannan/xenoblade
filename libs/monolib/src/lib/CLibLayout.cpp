// Auto-scaffolded catalog TU for monolib/src/lib/CLibLayout
// Replace stubs with high-level C++ during decomp.

#include <harness_catalog.h>
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/core/CProcRoot.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/mem/mem_allocator.h>
#include <revolution/mem.h>
#include <nw4r/lyt/lyt_init.h>

// The retail singleton is CLibLayout's static spInstance (the symbol map
// names it spInstance__10CLibLayout).
CLibLayout* CLibLayout::spInstance;

#include <decomp.h>

inline bool CWorkThread::isRunning() const {
    return !isException() && (mState == THREAD_STATE_LOGIN || mState == THREAD_STATE_RUN);
}

CLibLayout::CLibLayout(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0), mAllocHandle(mtl::INVALID_HANDLE), mRangeStart(0),
      mRangeEnd(0), mRegionCount(0) {
    spInstance = this;
    mType = THREAD_CLIBLAYOUT;
}

CLibLayout::~CLibLayout() {
    spInstance = nullptr;
}

// Returns the handle of the nw4r layout allocation region.
mtl::ALLOC_HANDLE CLibLayout::getAllocHandle(void) {
    return CLibLayout::spInstance->mAllocHandle;
}

// Returns the global CLibLayout singleton instance.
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

// No-op override; CLibLayout performs no per-frame work.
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
        void* pBlock;
        UnkClass_8045F564* region = spInstance->mCurrentRegions.back();
        if (region->unk4 != nullptr) {
            pBlock = MEMAllocFromFrmHeapEx(region->unk4, size, 4);
            // The result is unused (a debug check, presumably).
            MEMGetAllocatableSizeForFrmHeapEx(region->unk4, 4);
            return pBlock;
        }
        handle = region->unk0;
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
        if (spInstance->mRegions[i]->unk8 <= (u32)pBlock &&
            spInstance->mRegions[i]->unkC > (u32)pBlock) {
            if (pBlock != nullptr) {
                mtl::MemManager::deallocate(pBlock);
            }
            return;
        }
    }
}

UnkClass_8045F564::UnkClass_8045F564()
    : unk0(mtl::INVALID_HANDLE), unk4(nullptr), unk8(0), unkC(0) {}

inline void CLibLayout::removeRegion(UnkClass_8045F564* pRegion) {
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

UnkClass_8045F564::~UnkClass_8045F564() {
    if (unk0 != mtl::INVALID_HANDLE) {
        if (unk4 != nullptr) {
            MEMDestroyFrmHeap(unk4);
            unk4 = nullptr;
        }
        mtl::MemManager::setMemInitFlag(false);
        mtl::MemManager::erase(unk0);
        mtl::MemManager::setMemInitFlag(true);
        unk0 = mtl::INVALID_HANDLE;
    }

    CLibLayout::removeRegion(this);
}

void UnkClass_8045F564::createRegion(int size1, int size2, const char* name, int flag) {
    mtl::MemManager::setMemInitFlag(false);

    if (unk0 != mtl::INVALID_HANDLE) {
        mtl::MemManager::erase(unk0);
    }

    if (name != nullptr) {
        if (flag != 0) {
            unk0 = mtl::MemManager::create_tail(size1, size2, name);
        } else {
            unk0 = mtl::MemManager::create(size1, size2, name);
        }
    } else {
        if (flag != 0) {
            unk0 = mtl::MemManager::create_tail(size1, size2, "LAYOUT");
        } else {
            unk0 = mtl::MemManager::create(size1, size2, "LAYOUT");
        }
    }

    mtl::MemManager::setMemInitFlag(true);

    u8* allocData = static_cast<u8*>(mtl::MemManager::getMaxAllocData(unk0));
    unk4 = MEMCreateFrmHeapEx(allocData, size2, 0);
}

void UnkClass_8045F564::deleteRegion() {
    if (unk0 == mtl::INVALID_HANDLE) return;

    if (unk4 != nullptr) {
        MEMDestroyFrmHeap(unk4);
        unk4 = nullptr;
    }
    mtl::MemManager::setMemInitFlag(false);
    mtl::MemManager::erase(unk0);
    mtl::MemManager::setMemInitFlag(true);
    unk0 = mtl::INVALID_HANDLE;
}

void UnkClass_8045F564::clearFrmHeap() {
    if (unk0 == mtl::INVALID_HANDLE) return;
    if (unk4 == nullptr) return;
    MEMFreeToFrmHeap(unk4, 3);
}

void UnkClass_8045F564::validateHeap() {
    mtl::MemManager::setRegionUnk6C(unk0, 1);
    if (unk4 != nullptr) {
        MEMGetAllocatableSizeForFrmHeapEx(unk4, 4);
    }
}
