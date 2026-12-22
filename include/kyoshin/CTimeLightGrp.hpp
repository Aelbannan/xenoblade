#pragma once

#include <types.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"

class CScn;

// Element type of the reslist managed by CTimeLightGrp.
// Retail instantiated the list over `unsigned long` (mangled <Ul>), which
// drives the mangled name of the implicitly referenced base-class vtable.
typedef unsigned long CVirtualLightObjPtr;

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

extern "C" u8 lbl_eu_80526418[];
extern "C" u8 lbl_eu_80526430[];
extern "C" u8 lbl_eu_80526448[];

extern "C" mtl::ALLOC_HANDLE func_80496004(void* ptr);

// Empty non-polymorphic base of CTimeLightGrp at +0x0 (retail RTTI
// hierarchy of CTimeLightGrp = {__RTTI__13CTimeLightObj, +0x0}; the
// CTimeLightGrp ctor extab DESTROYBASE +0x0 names its empty dtor, us-8005a6a4).
class CTimeLightObj {
public:
    ~CTimeLightObj();
};

// Time-light group: owns a reslist of virtual light object pointers and the
// time-of-day colour that is scaled and written into every unlocked light.
// Layout: own vptr @0x00, parent @0x04, embedded reslist subobject @0x08
// (its vptr @0x08, sentinel ptr @0x0C, node array ptr @0x1C), colour @0x28,
// colour scale @0x38 (size 0x3C, Env_BuildLights allocation).
class CTimeLightGrp {
public:
    ~CTimeLightGrp();
    // Out of line in kyoshin/cf/CTaskEnvironment.cpp (retail text order).
    void setColor(const ml::CCol4& color);

    void* mVtable;                       // +0x00
    CScn* mParent;                       // +0x04
    reslist<CVirtualLightObjPtr> mList;  // +0x08
    ml::CCol4 mColor;                    // +0x28 (setColor)
    f32 mScale;                          // +0x38 rgb scale
};

// Retail C-linkage entry points of the group (TU CTimeLightGrp.cpp).
extern "C" CTimeLightGrp* __ct__CTimeLightGrp(CTimeLightGrp* self, CScn* parent);
extern "C" void TimeLightPushBack(CTimeLightGrp* grp, CVirtualLightObj* light);
extern "C" void TimeLightApplyScaledColor(CTimeLightGrp* grp);
