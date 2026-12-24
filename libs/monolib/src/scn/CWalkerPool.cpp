// The block all walk nodes are allocated from. Taken for a file of its own: CWalkerSet calls
// even the one-line members, which the compiler would inline within one file.

#include <harness_catalog.h>
#include <types.h>
#include <monolib/util/MemManager.hpp>
#include <monolib/scn/UnkClass_8047E110.hpp>
#include <monolib/scn/UnkClass_8047CD0C.hpp>
#include <monolib/scn/UnkClass_8047D2AC.hpp>

CWalkerNode* sWalkNodeStorage; // name-guess: storage kept from createGlobalHeap() to freeGlobalHeap()

void CWalkerPool::clearPoolFlags() {
    mFlags = 0;
}

// Reuses the shared block when there is one, else allocates a new one for `nodeCount` nodes.
CWalkerNode* CWalkerPool::allocateNodeStorage(mtl::ALLOC_HANDLE handle,
                                                          u32 size, u32 nodeCount) {
    if (!sWalkNodeStorage) {
        if (mData) {
            if (mData) {
                mtl::MemManager::deallocate(mData);
                mData = 0;
            }
        }
        mData = static_cast<CWalkerNode*>(
            mtl::MemManager::allocate_head(handle, size, 0x20));
    } else {
        mData = sWalkNodeStorage;
    }
    mNodeCount = nodeCount;
    mTableSize = size - nodeCount * sizeof(CWalkerNode);
    mWorkTable = (u16*)(mData + nodeCount);
    mFlags |= 1;
    return mData;
}

// Splits the block between the nodes: room for the walk table of `desc`, then the routes.
void CWalkerPool::configurePoolLayout(const WalkSpawnDesc* desc) {
    if (!(mFlags & 1)) return;

    u32 cap = desc->nodeCount;
    u32 t = desc->walkTableEntryCount * 2;
    t += t;
    u32 base = t + 0x28;
    u32 grow = (cap + ((cap < 0x1f4) ? cap : (cap >> 1)) * 2) * 2;
    if (grow > base) {
        base = grow;
    }
    base += 0x1f - (base & 0x1f);

    mNodes = (u16*)((u8*)mWorkTable + base);
    mStride = ((mTableSize - base) / mNodeCount) >> 1;
    mFlags = mFlags | 2;
}

// ------------------------------------------------------------------
// getNodeBlock -- resolve node subset pointer for an index.
// ------------------------------------------------------------------

u16* CWalkerPool::getNodeBlock(u32 index) {
    if ((mFlags & 2) && mNodeCount > index) {
        return mNodes + (index * mStride);
    }
    return 0;
}

// freePoolAllocation -- release owned allocation and reset pool fields
void CWalkerPool::freePoolAllocation() {
    if (!sWalkNodeStorage) {
        if (mData) {
            mtl::MemManager::deallocate(mData);
            mData = 0;
        }
    }
    mData = 0;
    mFlags = 0;
}

void CWalkerPool::createGlobalHeap() {
    if (sWalkNodeStorage) {
        if (sWalkNodeStorage) {
            mtl::MemManager::deallocate(sWalkNodeStorage);
            sWalkNodeStorage = 0;
        }
    }
    sWalkNodeStorage = static_cast<CWalkerNode*>(
        mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(), 0xAF000, 0x20));
}

void CWalkerPool::freeGlobalHeap() {
    if (sWalkNodeStorage) {
        if (sWalkNodeStorage) {
            mtl::MemManager::deallocate(sWalkNodeStorage);
        }
    }
    sWalkNodeStorage = 0;
}

CWalkerPool sWalkerPool; // the global walk-node pool
