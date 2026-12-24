#pragma once

#include <monolib/util/MemManager.hpp>

struct ScnWpoiHeader;
struct WalkSpawnDesc; // walk-graph header (UnkClass_8047E110.hpp)
struct UnkClass_8047E064; // 0x28-byte walk node (code_8047D2AC.cpp)

// Global walk-node pool (sWalkTableLocator, 0x20 bytes). Owns the node
// storage block (reusing the global sWalkNodeStorage slot when present) and
// the walk-table geometry derived from the scene config.
class UnkClass_8047D02C {
public:
    // Inline: the TU's static initializer (retail .ctors) zeroes these three.
    UnkClass_8047D02C() : mData(0), mTableSize(0), mFlags(0) {}

    void clearPoolFlags();
    UnkClass_8047E064* allocateNodeStorage(mtl::ALLOC_HANDLE handle, u32 size, u32 nodeCount);
    void configurePoolLayout(const WalkSpawnDesc* desc);
    u16* getNodeBlock(u32 index);
    void freePoolAllocation();
    static void createGlobalHeap();
    static void freeGlobalHeap();

    UnkClass_8047E064* mData; // 0x00 - the storage; begins with the walk nodes
    u32 mTableSize;   // 0x04 - bytes behind the walk nodes (name-guess)
    u16* mWorkTable;  // 0x08 - work table of the graph search, behind the walk nodes (name-guess)
    u16* mNodes;      // 0x0C - route of every walk node, mStride ids each
    u32 mNodeCount;   // 0x10
    u32 mStride;      // 0x14
    u32 mFlags;       // 0x18
    u32 mPad1C;       // 0x1C (retail pool symbol spans 0x20; tail unused)
};

extern UnkClass_8047D02C sWalkTableLocator;

// Per-map node-pool owner (0xC bytes; embedded in the field map object at
// +0x2F2C). Binds the scene config, owns the node array carved out of the
// global pool and hands nodes out to the move controllers.
class UnkClass_8047CD0C {
public:
    void initFromConfig(ScnWpoiHeader* config);
    void initNodePool(mtl::ALLOC_HANDLE handle, u32 size, u32 nodeCount);
    UnkClass_8047E064* allocFreeNode();
    void releaseNode(UnkClass_8047E064* target);
    void clearPoolData();
    void resetPoolState();
    static void refreshPoolMemory();
    static void releasePoolMemory();
    void attachNodes();

    WalkSpawnDesc* mData;      // 0x00 - bound walk graph (NULL when unbound)
    UnkClass_8047E064* mNodes; // 0x04 - the walk nodes (name-guess)
    s32 mNodeCount;            // 0x08 (name-guess)
};
