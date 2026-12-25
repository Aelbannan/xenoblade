// The walkers of a map (CWalkerSet). Their memory comes from CWalkerPool.

#include <harness_catalog.h>
#include <types.h>
#include <monolib/util/MemManager.hpp>
#include <monolib/scn/CWalkGraph.hpp>
#include <monolib/scn/CWalkerSet.hpp>
#include <monolib/scn/CWalker.hpp>
#include <monolib/scn/ScnIdFile.hpp>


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
    mData = nullptr;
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
    return nullptr;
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
    mData = nullptr;
    sWalkerPool.clearPoolFlags();
}

// resetPoolState -- hand pool storage over to D1B0/D02C, clear own state
void CWalkerSet::resetPoolState() {
    sWalkerPool.freePoolAllocation();
    mNodes = nullptr;
    mNodeCount = 0;
    mData = nullptr;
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
