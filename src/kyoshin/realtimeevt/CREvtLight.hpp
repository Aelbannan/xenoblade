#pragma once

#include <types.h>
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include <nw4r/math.h>
#include <revolution/MTX.h>
#include "kyoshin/realtimeevt/CREvtObj.hpp"

class IScnEnvCtl;

namespace cf {

// CREvtLight - realtime event light (RTTI name "cf::CREvtLight").
// Derives from cf::CREvtObj (type 2); vtable at 0x80533D90.
// Total size: 0x24 (allocated from the CREvtMem arena).
class CREvtLight : public CREvtObj {
public:
    CREvtLight(CREvtLightParam* arg);
    virtual ~CREvtLight();
    virtual void vfunc_04();  // empty override of the pure slot
    virtual void vfunc_1C();  // empty override
    void setResource(void* resource, const EvtSeqLightBind* bind);

    /* 0x14 */ u32 field_14;  // initialized to 0
    /* 0x18 */ CREvtLightParam* field_18;  // the light's sequence record (constructor arg)
    /* 0x1C */ const EvtSeqLightBind* field_1C;  // the step's bind entry (setResource)
    /* 0x20 */ IScnEnvCtl* field_20; // env-light controller (nullptr initially)
};

} // namespace cf

using cf::CREvtLight;

