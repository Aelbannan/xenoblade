#include "monolib/scn/CScnMem.hpp"

CScnMem::CScnMem() {
    mScene = nullptr;
    mAllocId = mtl::INVALID_HANDLE;
    mAllocSize = 0;
}

CScnMem::~CScnMem() {
    mtl::MemManager::erase(mAllocId);
}

void CScnMem::create(CScn* scene, mtl::ALLOC_HANDLE parent, u32 size) {
    mScene = scene;
    mAllocSize = size;
    mAllocId = mtl::MemManager::create(parent, size, "CScnMem");
}
