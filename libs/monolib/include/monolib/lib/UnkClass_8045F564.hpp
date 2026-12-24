#pragma once

#include <types.h>
#include <revolution/mem/mem_frameHeap.h>
#include <revolution/mem/mem_heapCommon.h>
#include "monolib/util/MemManager.hpp"

// Layout heap: a MemManager region with an optional frame heap inside it.
class UnkClass_8045F564{
public:
    mtl::ALLOC_HANDLE unk0; // region
    MEMiHeapHead* unk4;     // frame heap in the region, may be null
    u32 unk8;
    u32 unkC;

    UnkClass_8045F564();
    ~UnkClass_8045F564();

    UnkClass_8045F564& operator=(const UnkClass_8045F564& rhs) {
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

    // name-guess: inlined in CLibLayout::layoutAllocCallback, which reads the region
    // from the ring only once and has its registers only with a call here. The size is
    // unused, as in validateHeap (a debug check, presumably).
    void* allocFromFrmHeap(u32 size) {
        void* pBlock = MEMAllocFromFrmHeapEx(unk4, size, 4);
        MEMGetAllocatableSizeForFrmHeapEx(unk4, 4);
        return pBlock;
    }
};

class Class_8045F858{
public:
    UnkClass_8045F564* unk0;

    Class_8045F858(UnkClass_8045F564* unkClass);
    ~Class_8045F858();
};
