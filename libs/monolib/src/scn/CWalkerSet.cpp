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
        mNodes[i].attachRoute(i);
    }
}

// Constructor from a scene-config blob.
// Config magic 0x57504F49: adopt node array (config+0x0C), resize the pool,
// attach nodes.

void CWalkerSet::attachGraph(ScnWpoiHeader* config) {
    mData = nullptr;
    if (config->magic != 'WPOI') {
        return;
    }
    mData = (WalkGraphHeader*)(config + 1);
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
        mNodes[i].reset();
    }
    if (mData) {
        attachNodes();
    }
}

// Find the first unowned node element, initialise it via
// setDefaults, clear its ownership flag, and return it (or NULL).

CWalkerNode* CWalkerSet::allocFreeNode() {
    if (mData) {
        for (s32 i = 0; i < mNodeCount; i++) {
            if (!(mNodes[i].mFlags & 1)) {
                mNodes[i].setDefaults();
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

// Pool "clear/reset" helpers

// Clear own data pointer, then clear pool flags
void CWalkerSet::clearPoolData() {
    mData = nullptr;
    sWalkerPool.clearPoolFlags();
}

// Give the storage back and let go of the graph
void CWalkerSet::resetPoolState() {
    sWalkerPool.freePoolAllocation();
    mNodes = nullptr;
    mNodeCount = 0;
    mData = nullptr;
    sWalkerPool.clearPoolFlags();
}

// Tail-call to createGlobalHeap (reallocate pool storage)
void CWalkerSet::refreshPoolMemory() {
    CWalkerPool::createGlobalHeap();
}

// Tail-call to freeGlobalHeap (release pool storage)
void CWalkerSet::releasePoolMemory() {
    CWalkerPool::freeGlobalHeap();
}
