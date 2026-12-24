#pragma once

#include <types.h>
#include <revolution/mem/mem_frameHeap.h>
#include <revolution/mem/mem_heapCommon.h>
#include "monolib/util/MemManager.hpp"

// Heap for the nw4r layouts of one window: a MemManager region with an optional frame heap inside it.
// (name-guess)
class CLayoutRegion{
public:
    mtl::ALLOC_HANDLE unk0; // region
    MEMiHeapHead* unk4;     // frame heap in the region, may be null
    u32 unk8;               // address range of the blocks
    u32 unkC;

    CLayoutRegion();
    ~CLayoutRegion();

    CLayoutRegion& operator=(const CLayoutRegion& rhs) {
        unk0 = rhs.unk0;
        unk4 = rhs.unk4;
        unk8 = rhs.unk8;
        unkC = rhs.unkC;
        return *this;
    }

    void createRegion(int, int, const char*, int);
    void deleteRegion();
    void clearFrmHeap();
    void validateHeap();

    // name-guess. The free size is asked for but not used, as in validateHeap (a debug check, presumably).
    void* allocFromFrmHeap(u32 size) {
        void* pBlock = MEMAllocFromFrmHeapEx(unk4, size, 4);
        MEMGetAllocatableSizeForFrmHeapEx(unk4, 4);
        return pBlock;
    }
};

// While one exists, layout memory comes from its region. (name-guess)
class CLayoutRegionScope{
public:
    CLayoutRegion* unk0;

    CLayoutRegionScope(CLayoutRegion* unkClass);
    ~CLayoutRegionScope();
};
