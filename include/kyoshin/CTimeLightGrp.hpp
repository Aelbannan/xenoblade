#pragma once

#include <types.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"

class CScn;

// Empty non-polymorphic base of CTimeLightGrp at +0x0 (retail RTTI
// hierarchy of CTimeLightGrp = {__RTTI__13CTimeLightObj, +0x0}; the
// CTimeLightGrp ctor extab DESTROYBASE +0x0 names its empty dtor, us-8005a6a4).
class CTimeLightObj {
public:
    ~CTimeLightObj() {}
};

// Time-light group: owns a reslist of virtual light object pointers and the
// time-of-day colour that is scaled and written into every unlocked light.
// Layout: vptr @0x00, parent @0x04, reslist @0x08 (its vptr @0x08, sentinel
// ptr @0x0C, node array ptr @0x1C), colour @0x28, colour scale @0x38 (size
// 0x3C, CTaskEnvironment::BuildLights allocation). This TU owns the weak
// reslist<CVirtualLightObj *> / _reslist_base<CVirtualLightObj *> vtables,
// RTTI and destructors that every user of the instantiation links against
// (retail typestrings in this TU's .rodata).
class CTimeLightGrp : public CTimeLightObj {
public:
    CTimeLightGrp(CScn* parent);
    virtual ~CTimeLightGrp();
    // Out of line in kyoshin/cf/CTaskEnvironment.cpp (retail text order).
    void setColor(const ml::CCol4& color) { mColor = color; }

    CScn* mParent;                       // +0x04
    reslist<CVirtualLightObj*> mList;    // +0x08
    ml::CCol4 mColor;                    // +0x28 (setColor)
    f32 mScale;                          // +0x38 rgb scale
};

// Retail C-linkage entry points of the group (TU CTimeLightGrp.cpp).
extern "C" void TimeLightPushBack(CTimeLightGrp* grp, CVirtualLightObj* light);
extern "C" void TimeLightApplyScaledColor(CTimeLightGrp* grp);
