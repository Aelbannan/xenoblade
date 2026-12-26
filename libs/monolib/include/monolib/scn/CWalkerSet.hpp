#pragma once

#include <monolib/util/MemManager.hpp>

struct ScnWpoiHeader;
struct WalkGraphHeader; // walk-graph header (CWalkGraph.hpp)
struct CWalkerNode; // CWalker.hpp

// The block all walkers are allocated from, with their routes and the work table of the graph search.
// It can reuse the block that createGlobalHeap made. (name-guess)
class CWalkerPool {
public:
    CWalkerPool() : mData(nullptr), mTableSize(0), mFlags(0) {}

    void clearPoolFlags();
    CWalkerNode* allocateWalkers(mtl::ALLOC_HANDLE handle, u32 size, u32 walkerCount);
    void layOutRoutes(const WalkGraphHeader* desc);
    u16* getRoute(u32 index);
    void freePoolAllocation();
    static void createGlobalHeap();
    static void freeGlobalHeap();

    // name-guess
    enum Flag {
        FLAG_ALLOCATED = 0x1, // mData, mWorkTable and mTableSize are set
        FLAG_HAS_ROUTES = 0x2 // mRoutes and mStride too
    };

    CWalkerNode* mData; // 0x00 - the storage; begins with the walkers
    u32 mTableSize;   // 0x04 - bytes behind the walkers (name-guess)
    u16* mWorkTable;  // 0x08 - work table of the graph search, behind the walkers (name-guess)
    u16* mRoutes;     // 0x0C - route of every walker, mStride ids each
    u32 mWalkerCount; // 0x10
    u32 mStride;      // 0x14
    u32 mFlags;       // 0x18 - Flag
    u32 mPad1C;       // 0x1C
};

extern CWalkerPool sWalkerPool;

// The walkers of one map: keeps the walk graph of the map and hands walkers out to the move
// controllers. (name-guess)
class CWalkerSet {
public:
    void attachGraph(ScnWpoiHeader* config);
    void initWalkers(mtl::ALLOC_HANDLE handle, u32 size, u32 walkerCount);
    CWalkerNode* allocWalker();
    void releaseWalker(CWalkerNode* walker);
    void clearPoolData();
    void resetPoolState();
    static void refreshPoolMemory();
    static void releasePoolMemory();
    void attachRoutes();

    WalkGraphHeader* mData;      // 0x00 - bound walk graph (nullptr without one)
    CWalkerNode* mWalkers;       // 0x04 (name-guess)
    s32 mWalkerCount;            // 0x08 (name-guess)
};
