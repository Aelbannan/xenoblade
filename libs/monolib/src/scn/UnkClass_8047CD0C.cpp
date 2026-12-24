// Walk nodes: the block all nodes are allocated from (CWalkerPool) and its owner
// (CWalkerSet). The walkers in UnkClass_8047D2AC.cpp use them.

#include <harness_catalog.h>
#include <types.h>
#include <monolib/util/MemManager.hpp>
#include <monolib/scn/UnkClass_8047E110.hpp>
#include <monolib/scn/UnkClass_8047CD0C.hpp>
#include <monolib/scn/UnkClass_8047D2AC.hpp>
#include <monolib/scn/ScnIdFile.hpp>


CWalkerNode* sWalkNodeStorage; // name-guess: storage kept from createGlobalHeap() to freeGlobalHeap()

// name-guess: gives every node its route block.
inline void CWalkerSet::attachNodes() {
    for (s32 i = 0; i < mNodeCount; i++) {
        mNodes[i].attachScnNode(i);
    }
}

// ------------------------------------------------------------------
// initFromConfig -- constructor from a scene-config blob.
// Config magic 0x57504F49: adopt node array (config+0x0C), resize the pool,
// attach nodes.
// ------------------------------------------------------------------

void CWalkerSet::initFromConfig(ScnWpoiHeader* config) {
    mData = 0;
    if (config->magic != 'WPOI') {
        return;
    }
    mData = (WalkSpawnDesc*)(config + 1);
    sWalkGraph.init(mData);
    sWalkerPool.configurePoolLayout(mData);
    if (mNodeCount != 0) {
        attachNodes();
    }
}

void CWalkerSet::initNodePool(mtl::ALLOC_HANDLE handle, u32 size,
                                     u32 nodeCount) {
    mNodes = sWalkerPool.allocateNodeStorage(handle, size, nodeCount);
    mNodeCount = nodeCount;
    for (s32 i = 0; i < mNodeCount; i++) {
        mNodes[i].resetScnState();
    }
    if (mData) {
        attachNodes();
    }
}

// ------------------------------------------------------------------
// allocFreeNode -- find the first unowned node element, initialise it via
// initScnDefaults, clear its ownership flag, and return it (or NULL).
// ------------------------------------------------------------------

CWalkerNode* CWalkerSet::allocFreeNode() {
    if (mData) {
        for (s32 i = 0; i < mNodeCount; i++) {
            if (!(mNodes[i].mFlags & 1)) {
                mNodes[i].initScnDefaults();
                mNodes[i].mFlags &= 0xff83;
                return &mNodes[i];
            }
        }
    }
    return 0;
}

// Frees `target`, or every node for NULL.

void CWalkerSet::releaseNode(CWalkerNode* target) {
    if (!mData) return;
    if (target) {
        for (s32 i = 0; i < mNodeCount; i++) {
            if (target == &mNodes[i]) {
                mNodes[i].mFlags &= ~1;
                return;
            }
        }
    } else {
        for (s32 i = 0; i < mNodeCount; i++) {
            mNodes[i].mFlags &= ~1;
        }
    }
}

// ------------------------------------------------------------------
// Pool "clear/reset" helpers
// ------------------------------------------------------------------

// clearPoolData -- clear own data pointer, then clear pool flags
void CWalkerSet::clearPoolData() {
    mData = 0;
    sWalkerPool.clearPoolFlags();
}

// resetPoolState -- hand pool storage over to D1B0/D02C, clear own state
void CWalkerSet::resetPoolState() {
    sWalkerPool.freePoolAllocation();
    mNodes = 0;
    mNodeCount = 0;
    mData = 0;
    sWalkerPool.clearPoolFlags();
}

// refreshPoolMemory -- tail-call to createGlobalHeap (reallocate pool storage)
void CWalkerSet::refreshPoolMemory() {
    CWalkerPool::createGlobalHeap();
}

// releasePoolMemory -- tail-call to freeGlobalHeap (release pool storage)
void CWalkerSet::releasePoolMemory() {
    CWalkerPool::freeGlobalHeap();
}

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
