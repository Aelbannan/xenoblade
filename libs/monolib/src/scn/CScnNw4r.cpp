// Translation unit: monolib/src/scn/CScnNw4r
// CScnNw4r (a CScn subclass that installs its Nw4r function table) and scene
// root / group accessors.

#include <harness_catalog.h>
#include <nw4r/db/db_assert.h>
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/scn/CScnRootNw4r.hpp"

CScnNw4r::CScnNw4r() {}

CScnNw4r::~CScnNw4r() {}

// getScnGroupChild: the idx-th child of the scene root if it derives from
// ScnGroup, else NULL.
nw4r::g3d::ScnGroup* getScnGroupChild(CScn* scn, u32 idx) {
    return nw4r::g3d::G3dObj::DynamicCast<nw4r::g3d::ScnGroup>(
        (*static_cast<CScnRootNw4r*>(scn->mRoot)->getScnRoot())[idx]);
}

CScnRootNw4r* getScnRootPtr(CScn* scn) { return static_cast<CScnRootNw4r*>(scn->mRoot); }

nw4r::g3d::ScnRoot* getScnG3dRoot(CScn* scn) { return static_cast<CScnRootNw4r*>(scn->mRoot)->getScnRoot(); }

MEMAllocator* getScnRoot44C(CScn* scn) { return static_cast<CScnRootNw4r*>(scn->mRoot)->getAlloc0(); }

MEMAllocator* getScnRoot45C(CScn* scn) { return static_cast<CScnRootNw4r*>(scn->mRoot)->getAlloc1(); }

MEMAllocator* getScnRootSel46C(CScn* scn) { return static_cast<CScnRootNw4r*>(scn->mRoot)->selectAlloc2(); }

MEMAllocator* getScnRootSel47C(CScn* scn) { return static_cast<CScnRootNw4r*>(scn->mRoot)->selectAlloc3(); }

MEMAllocator* getScnRoot49C(CScn* scn) { return static_cast<CScnRootNw4r*>(scn->mRoot)->getAlloc5(); }
