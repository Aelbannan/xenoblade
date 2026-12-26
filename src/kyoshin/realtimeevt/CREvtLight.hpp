#pragma once

#include <types.h>
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include <nw4r/math.h>
#include <revolution/MTX.h>
#include "kyoshin/realtimeevt/CREvtObj.hpp"

class IScnEnvCtl;

namespace cf {

// Realtime event light (RTTI name "cf::CREvtLight").
// Derives from cf::CREvtObj (type 2).
// Total size: 0x24 (allocated from the CREvtMem arena).
class CREvtLight : public CREvtObj {
public:
    CREvtLight(CREvtLightParam* param);
    virtual ~CREvtLight();
    virtual void start();  // empty override of the pure slot
    virtual void updateFrame();  // empty override
    void setEventData(void* resource, const EvtSeqLightBind* bind);

    /* 0x14 */ u32 field_14;  // initialized to 0
    /* 0x18 */ CREvtLightParam* mParam;  // the light's sequence record (constructor arg)
    /* 0x1C */ const EvtSeqLightBind* mBind;  // the step's bind entry (setEventData)
    /* 0x20 */ IScnEnvCtl* mLightCtrl; // env-light controller (nullptr initially)
};

} // namespace cf

using cf::CREvtLight;

