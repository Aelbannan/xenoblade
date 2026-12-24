#pragma once

#include <types.h>
#include "monolib/util/MemManager.hpp"

class CScn;

// The memory region of a scene. The destructor gives it back to the MemManager.
class CScnMem {
public:
    CScnMem();
    virtual ~CScnMem();
    // Creates the region of `size` bytes in the region `parent` (name-guess).
    void create(CScn* scene, mtl::ALLOC_HANDLE parent, u32 size);

    CScn* mScene;               // 0x04
    mtl::ALLOC_HANDLE mAllocId; // 0x08
    u32 mAllocSize;             // 0x0C
};
