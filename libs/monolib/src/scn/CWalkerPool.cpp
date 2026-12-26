// The block all walkers are allocated from. Taken for a file of its own: CWalkerSet calls
// even the one-line members.

#include <types.h>
#include <monolib/util/MemManager.hpp>
#include <monolib/scn/CWalkGraph.hpp>
#include <monolib/scn/CWalkerSet.hpp>
#include <monolib/scn/CWalker.hpp>

CWalkerNode* sWalkerStorage; // name-guess: storage kept from createGlobalHeap() to freeGlobalHeap()

void CWalkerPool::clearPoolFlags() {
    mFlags = 0;
}

// Reuses the shared block when there is one, else allocates a new one for `walkerCount` walkers.
CWalkerNode* CWalkerPool::allocateWalkers(mtl::ALLOC_HANDLE handle,
                                                          u32 size, u32 walkerCount) {
    if (!sWalkerStorage) {
        if (mData) {
            if (mData) {
                mtl::MemManager::deallocate(mData);
                mData = nullptr;
            }
        }
        mData = static_cast<CWalkerNode*>(
            mtl::MemManager::allocate_head(handle, size, 0x20));
    } else {
        mData = sWalkerStorage;
    }
    mWalkerCount = walkerCount;
    mTableSize = size - walkerCount * sizeof(CWalkerNode);
    mWorkTable = (u16*)(mData + walkerCount);
    mFlags |= FLAG_ALLOCATED;
    return mData;
}

// Splits what is left behind the walkers: work table for the graph `desc`, then the routes.
void CWalkerPool::layOutRoutes(const WalkGraphHeader* desc) {
    if (!(mFlags & FLAG_ALLOCATED)) return;

    u32 cap = desc->nodeCount;
    u32 t = desc->linkCount * 2;
    t += t;
    u32 base = t + 0x28;
    u32 grow = (cap + ((cap < 500) ? cap : (cap >> 1)) * 2) * 2;
    if (grow > base) {
        base = grow;
    }
    base += 0x1f - (base & 0x1f);

    mRoutes = (u16*)((u8*)mWorkTable + base);
    mStride = ((mTableSize - base) / mWalkerCount) >> 1;
    mFlags = mFlags | FLAG_HAS_ROUTES;
}

// The route of walker `index`.
u16* CWalkerPool::getRoute(u32 index) {
    if ((mFlags & FLAG_HAS_ROUTES) && mWalkerCount > index) {
        return mRoutes + (index * mStride);
    }
    return nullptr;
}

// Frees the block, unless it is the kept one.
void CWalkerPool::freePoolAllocation() {
    if (!sWalkerStorage) {
        if (mData) {
            mtl::MemManager::deallocate(mData);
            mData = nullptr;
        }
    }
    mData = nullptr;
    mFlags = 0;
}

void CWalkerPool::createGlobalHeap() {
    if (sWalkerStorage) {
        if (sWalkerStorage) {
            mtl::MemManager::deallocate(sWalkerStorage);
            sWalkerStorage = nullptr;
        }
    }
    sWalkerStorage = static_cast<CWalkerNode*>(
        mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(), 0xAF000, 0x20));
}

void CWalkerPool::freeGlobalHeap() {
    if (sWalkerStorage) {
        if (sWalkerStorage) {
            mtl::MemManager::deallocate(sWalkerStorage);
        }
    }
    sWalkerStorage = nullptr;
}

CWalkerPool sWalkerPool; // the pool of all walkers
