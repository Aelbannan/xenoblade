#pragma once

#include <types.h>
#include "kyoshin/cf/object/CObjectState.hpp"

namespace cf {
    class CActorState {
    public:
        // Inline: the kept out-of-line copy is CfObjectEne.cpp's, and the vtable
        // is emitted at the end of CActorParam.cpp's .data.
        // unk4 is the Move subobject (this+0x3E9C); slot +0x38 = setStateBitMask3.
        virtual void CActorState_setObjStateBit3() { //0x8
            unk4->setStateBitMask3();
        }
        void CActorState_UnkVirtualFunc1() { CActorState_setObjStateBit3(); } // legacy Unk spelling

        // r4 = owning actor's CfObjectMove subobject (typically this+0x3E9C).
        CActorState(UNKTYPE* r4){
            unk4 = static_cast<CObjectState*>(r4);
        }

        CObjectState* unk4;   // owning actor's CfObjectMove state sub-object
    };
}
