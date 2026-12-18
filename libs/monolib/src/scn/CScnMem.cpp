// Translation unit: monolib/src/scn/CScnMem
// CScnMem (a MemManager-backed alloc block).

#include "libs/monolib/src/scn/CScnMem.hpp"

CScnMem::CScnMem() {
    mRegionHandle = 0;
    mAllocId = -1;
    mAllocSize = 0;
}

CScnMem::~CScnMem() {
    // Release the MemManager-backed allocation handle.
    mtl::MemManager::erase(mAllocId);
}

// Allocate a MemManager-backed block through this CScnMem. The region handle
// (a) tags mRegionHandle, the size (c) is shared by mAllocSize and the allocation.
void allocScnMem(CScnMem* mem, u32 a, u32 b, u32 c) {
    mem->mRegionHandle = a;
    mem->mAllocSize = c;
    mem->mAllocId = mtl::MemManager::create(b, c, "CScnMem");
}

