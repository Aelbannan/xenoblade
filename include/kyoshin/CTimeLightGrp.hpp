#pragma once

#include <types.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"

class CScn;

// Empty base; its name is in the RTTI of CTimeLightGrp.
class CTimeLightObj {
public:
    ~CTimeLightObj() {}
};

// Virtual lights whose colour follows the time of day: a new colour goes to every light that is not locked. Size 0x3C.
// The list code of reslist<CVirtualLightObj*> that everybody uses is made by CTimeLightGrp.cpp.
class CTimeLightGrp : public CTimeLightObj {
public:
    CTimeLightGrp(CScn* parent);
    virtual ~CTimeLightGrp();
    // Defined in cf/CTaskEnvironment.cpp.
    void setColor(const ml::CCol4& color) { mColor = color; }

    void pushBack(CVirtualLightObj* light);
    void applyScaledColor();

    CScn* mParent;                       // +0x04
    reslist<CVirtualLightObj*> mList;    // +0x08
    ml::CCol4 mColor;                    // +0x28 (setColor)
    f32 mScale;                          // +0x38 rgb scale
};

