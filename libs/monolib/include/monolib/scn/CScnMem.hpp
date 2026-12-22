#pragma once

#include <types.h>
#include "monolib/util/MemManager.hpp"
#include <nw4r/g3d/g3d_scnroot.h>
#include <revolution/MEM.h>

// String/data labels this TU references (declared here so they resolve as
// properly-typed imports; no local extern "C" needed at global scope).
// Panic file path / format string for getScnGroupChild's bounds check.
extern char sCScnRootNw4rFilePath[];
extern char sNw4rAssertGroupChildIdxMsg[];

// CScnNw4r (canonical class in monolib/scn/CScnNw4r.hpp) derives the real
// CScn (CTTask<CScn> + IWorkEvent at +0x54). This TU defines its ctor/dtor,
// so MWCC emits __vt__8CScnNw4r here together with the weak +0x54 thunks
// (@84@WorkEvent4__4CScnFv, @84@WorkEvent3__4CScnFPv, @84@__dt__8CScnNw4rFv)
// that retail keeps from this object.
#include "monolib/scn/CScnNw4r.hpp"

// A memory block allocated through the monolib MemManager. Holds an allocator
// handle (mAllocId) that the destructor erases via MemManager::erase.
// Retail __vt__7CScnMem is 0x10: [rtti, 0, dtor, 0] -- the trailing zero
// word is MWCC's encoding of a pure-virtual slot, so CScnMem is abstract.
class CScnMem {
public:
    CScnMem();
    virtual ~CScnMem();
    virtual void vf0C() = 0;   // +0x0C pure (zero slot in retail vtable)

    u32 mRegionHandle;   // +0x04 - init 0; region handle stored by allocScnMem (name-guess)
    u32 mAllocId;    // +0x08 - MemManager alloc handle (init -1)
    u32 mAllocSize;   // +0x0c - init 0; size stored by allocScnMem, also passed to MemManager::create (name-guess)
};


// Free functions in this TU (retail kept plain unmangled names).
void allocScnMem(CScnMem* mem, u32 a, u32 b, u32 c);
nw4r::g3d::ScnGroup* getScnGroupChild(CScn* scn, u32 idx);
class CScnRootNw4r;
// The scene root (CScn::mRoot) as its real CScnRootNw4r type (CScnNw4r.cpp).
CScnRootNw4r* getScnRootPtr(CScn* scn);
// The scene's nw4r::g3d::ScnRoot (CScnRootNw4r::mScnRoot; CScnNw4r.cpp).
nw4r::g3d::ScnRoot* getScnG3dRoot(CScn* scn);

// Scene-root allocator getters (CScnNw4r.cpp): each resolves one of the
// CScnRootNw4r MEMAllocator slots for the scene.
MEMAllocator* getScnRoot44C(CScn* scn);
MEMAllocator* getScnRoot45C(CScn* scn);
MEMAllocator* getScnRootSel46C(CScn* scn);
MEMAllocator* getScnRootSel47C(CScn* scn);
MEMAllocator* getScnRoot49C(CScn* scn);
