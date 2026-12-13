#pragma once

#include <monolib/scn/MaruShadowData.hpp>
#include <monolib/util/MemManager.hpp>

struct UnkClass_8047E064; // 0x28-byte walk node (code_8047D2AC.cpp)

// Global walk-node pool (sWalkTableLocator, 0x20 bytes). Owns the node
// storage block (reusing the global sWalkNodeStorage slot when present) and
// the walk-table geometry derived from the scene config.
class UnkClass_8047D02C {
public:
    // Inline: the TU's static initializer (retail .ctors) zeroes these three.
    UnkClass_8047D02C() : mData(0), mField04(0), mFlags(0) {}

    void clearPoolFlags();
    u8* allocateNodeStorage(mtl::ALLOC_HANDLE handle, u32 size, u32 nodeCount);
    void configurePoolLayout(UnkClass_8047D02C* src);
    u16* getNodeBlock(u32 index);
    void freePoolAllocation();
    static void createGlobalHeap();
    static void freeGlobalHeap();

    u8* mData;        // 0x00 - owned allocation (freed/deallocated)
    u32 mField04;     // 0x04 - remaining byte size after the node array
    u32 mField08;     // 0x08 - walk-table base (just past the node array)
    u16* mNodes;      // 0x0C - base of node index array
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
    void initFromConfig(u8* config);
    void initNodePool(mtl::ALLOC_HANDLE handle, u32 size, u32 nodeCount);
    UnkClass_8047E064* allocFreeNode();
    void releaseNode(UnkClass_8047E064* target);
    void clearPoolData();
    void resetPoolState();
    static void refreshPoolMemory();
    static void releasePoolMemory();

    u8* mData;      // 0x00 - bound config node block (NULL when unbound)
    u32 mField04;   // 0x04 - node array base (0x28-byte UnkClass_8047E064)
    u32 mField08;   // 0x08 - node count
};
