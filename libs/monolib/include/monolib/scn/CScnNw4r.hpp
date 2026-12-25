#pragma once

#include "monolib/scn/CScn.hpp"
#include "monolib/math/CCol4.hpp"
#include <nw4r/g3d/g3d_scnroot.h>
#include <revolution/MEM.h>

class CScnRootNw4r;

class CScnNw4r : public CScn{
public:
    CScnNw4r();
    virtual ~CScnNw4r();
    static CScnNw4r* create(CProcess* parent, const char* name, u32 size, u32 handle, const ScnInitParam* param);

private:
    //0x000-0x3EC CScn
}; // size = 0x3EC

// The idx-th child of the scene root if it is a group, else null.
nw4r::g3d::ScnGroup* getScnGroupChild(CScn* scn, u32 idx);
// The scene root as its real type.
CScnRootNw4r* getScnRootPtr(CScn* scn);
// The nw4r scene root (CScnRootNw4r::mScnRoot).
nw4r::g3d::ScnRoot* getScnG3dRoot(CScn* scn);

// The nw4r allocators of the scene root, by the names of its regions: "NW4R Mem", (P), (S), (A).
// The last two are the first one when there is no such region.
MEMAllocator* getScnAlloc(CScn* scn);
MEMAllocator* getScnAllocP(CScn* scn);
MEMAllocator* getScnAllocS(CScn* scn);
MEMAllocator* getScnAllocA(CScn* scn);
MEMAllocator* getScnAllocMEM2(CScn* scn);
