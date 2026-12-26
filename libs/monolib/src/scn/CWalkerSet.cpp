// The walkers of a map (CWalkerSet). Their memory comes from CWalkerPool.

#include <types.h>
#include <monolib/util/MemManager.hpp>
#include <monolib/scn/CWalkGraph.hpp>
#include <monolib/scn/CWalkerSet.hpp>
#include <monolib/scn/CWalker.hpp>
#include <monolib/scn/ScnIdFile.hpp>


// name-guess: gives every walker its route.
inline void CWalkerSet::attachRoutes() {
    for (s32 i = 0; i < mWalkerCount; i++) {
        mWalkers[i].attachRoute(i);
    }
}

// Takes over the walk graph of a WPOI file and lays out the routes for it.
void CWalkerSet::attachGraph(ScnWpoiHeader* config) {
    mData = nullptr;
    if (config->magic != 'WPOI') {
        return;
    }
    mData = (WalkGraphHeader*)(config + 1);
    sWalkGraph.init(mData);
    sWalkerPool.layOutRoutes(mData);
    if (mWalkerCount != 0) {
        attachRoutes();
    }
}

void CWalkerSet::initWalkers(mtl::ALLOC_HANDLE handle, u32 size,
                                     u32 walkerCount) {
    mWalkers = sWalkerPool.allocateWalkers(handle, size, walkerCount);
    mWalkerCount = walkerCount;
    for (s32 i = 0; i < mWalkerCount; i++) {
        mWalkers[i].reset();
    }
    if (mData) {
        attachRoutes();
    }
}

// Hands out a free walker, nullptr when there is none or no graph.
CWalkerNode* CWalkerSet::allocWalker() {
    if (mData) {
        for (s32 i = 0; i < mWalkerCount; i++) {
            if (!(mWalkers[i].mFlags & CWalker::FLAG_IN_USE)) {
                mWalkers[i].setDefaults();
                mWalkers[i].mFlags &= ~CWalker::FLAG_ROUTE_STATE;
                return &mWalkers[i];
            }
        }
    }
    return nullptr;
}

// Takes `walker` back, or every walker for nullptr.
void CWalkerSet::releaseWalker(CWalkerNode* walker) {
    if (!mData) return;
    if (walker) {
        for (s32 i = 0; i < mWalkerCount; i++) {
            if (walker == &mWalkers[i]) {
                mWalkers[i].mFlags &= ~CWalker::FLAG_IN_USE;
                return;
            }
        }
    } else {
        for (s32 i = 0; i < mWalkerCount; i++) {
            mWalkers[i].mFlags &= ~CWalker::FLAG_IN_USE;
        }
    }
}

// Lets go of the graph and the routes; the walkers stay.
void CWalkerSet::clearPoolData() {
    mData = nullptr;
    sWalkerPool.clearPoolFlags();
}

// Give the storage back and let go of the graph
void CWalkerSet::resetPoolState() {
    sWalkerPool.freePoolAllocation();
    mWalkers = nullptr;
    mWalkerCount = 0;
    mData = nullptr;
    sWalkerPool.clearPoolFlags();
}

// Allocates the block that is kept from map to map.
void CWalkerSet::refreshPoolMemory() {
    CWalkerPool::createGlobalHeap();
}

// Frees it.
void CWalkerSet::releasePoolMemory() {
    CWalkerPool::freeGlobalHeap();
}
