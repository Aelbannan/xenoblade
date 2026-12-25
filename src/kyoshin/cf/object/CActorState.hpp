#pragma once

#include <types.h>
#include "kyoshin/cf/object/CObjectState.hpp"

namespace cf {
    class CActorState {
    public:
        // Inline: the kept out-of-line copy is CfObjectEne.cpp's, and the vtable
        // is emitted at the end of CActorParam.cpp's .data.
        // mObjectState is the Move subobject (this+0x3E9C); slot +0x38 = savePrevObjState.
        virtual void setObjStateBit3() { //0x8
            mObjectState->savePrevObjState();
        }

        // state = owning actor's object state (its CfObjectMove subobject).
        CActorState(CObjectState* state){
            mObjectState = state;
        }

        // Open the 0x7c0 item range on the object state and load `id` (CActorParam.cpp).
        void requestItemLoad(u32 id);
        // Item-status dispatch: open the 0x3f / 0x7c0 ranges as needed, then load `id`.
        void dispatchItemLoad(u32 id);

        CObjectState* mObjectState;   // owning actor's CfObjectMove state sub-object
    };
}
