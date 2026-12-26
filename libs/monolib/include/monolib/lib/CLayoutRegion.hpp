#pragma once

#include <types.h>
#include <revolution/mem/mem_frameHeap.h>
#include <revolution/mem/mem_heapCommon.h>
#include "monolib/util/MemManager.hpp"

// Heap for the nw4r layouts of one window: a MemManager region with an optional frame heap inside it.
// (name-guess)
class CLayoutRegion{
public:
    mtl::ALLOC_HANDLE mHandle; // region
    MEMiHeapHead* mFrmHeap;    // frame heap in the region, may be null
    u8* mRangeStart;           // addresses of the blocks that layoutFreeCallback gives back (name-guess: never set)
    u8* mRangeEnd;

    CLayoutRegion();
    ~CLayoutRegion();

    // `parent` is the handle of the region that the new one is made in.
    void createRegion(int parent, int size, const char* name, int fromTail);
    void deleteRegion();
    void clearFrmHeap();
    void validateHeap();

    // name-guess. The free size is asked for but not used, as in validateHeap (a debug check, presumably).
    void* allocFromFrmHeap(u32 size) {
        void* pBlock = MEMAllocFromFrmHeapEx(mFrmHeap, size, 4);
        MEMGetAllocatableSizeForFrmHeapEx(mFrmHeap, 4);
        return pBlock;
    }
};

// While one exists, layout memory comes from its region. (name-guess)
class CLayoutRegionScope{
public:
    CLayoutRegion* mRegion;

    CLayoutRegionScope(CLayoutRegion* region);
    ~CLayoutRegionScope();
};
