#pragma once

#include <monolib/util/MemManager.hpp>

struct ScnWpoiHeader;
struct WalkSpawnDesc; // walk-graph header (UnkClass_8047E110.hpp)
struct CWalkerNode; // 0x28-byte walk node (code_8047D2AC.cpp)

// The block all walkers are allocated from, with their routes and the work table of the graph search.
// It can reuse the block that createGlobalHeap made. (name-guess)
class CWalkerPool {
public:
    CWalkerPool() : mData(0), mTableSize(0), mFlags(0) {}

    void clearPoolFlags();
    CWalkerNode* allocateNodeStorage(mtl::ALLOC_HANDLE handle, u32 size, u32 nodeCount);
    void configurePoolLayout(const WalkSpawnDesc* desc);
    u16* getNodeBlock(u32 index);
    void freePoolAllocation();
    static void createGlobalHeap();
    static void freeGlobalHeap();

    CWalkerNode* mData; // 0x00 - the storage; begins with the walk nodes
    u32 mTableSize;   // 0x04 - bytes behind the walk nodes (name-guess)
    u16* mWorkTable;  // 0x08 - work table of the graph search, behind the walk nodes (name-guess)
    u16* mNodes;      // 0x0C - route of every walk node, mStride ids each
    u32 mNodeCount;   // 0x10
    u32 mStride;      // 0x14
    u32 mFlags;       // 0x18
    u32 mPad1C;       // 0x1C
};

extern CWalkerPool sWalkerPool;

// The walkers of one map: keeps the walk graph of the map and hands walkers out to the move
// controllers. (name-guess)
class CWalkerSet {
public:
    void initFromConfig(ScnWpoiHeader* config);
    void initNodePool(mtl::ALLOC_HANDLE handle, u32 size, u32 nodeCount);
    CWalkerNode* allocFreeNode();
    void releaseNode(CWalkerNode* target);
    void clearPoolData();
    void resetPoolState();
    static void refreshPoolMemory();
    static void releasePoolMemory();
    void attachNodes();

    WalkSpawnDesc* mData;      // 0x00 - bound walk graph (NULL when unbound)
    CWalkerNode* mNodes; // 0x04 - the walk nodes (name-guess)
    s32 mNodeCount;            // 0x08 (name-guess)
};
