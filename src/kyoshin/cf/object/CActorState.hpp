#pragma once

#include <types.h>
#include "kyoshin/cf/object/CObjectState.hpp"

namespace cf {
    class CActorState {
    public:
        virtual void saveActorStatus() { //0x8
            mObjectState->savePrevObjState();
        }

        // state = owning actor's object state (its CfObjectMove subobject).
        CActorState(CObjectState* state){
            mObjectState = state;
        }

        // Set the middle field (0x7c0) of the state to `id` (CActorParam.cpp).
        void setActorSubStatus(u32 id);
        // Set the state `id`; clears the 0x3f / 0x7c0 fields as needed.
        void setActorStatus(u32 id);

        CObjectState* mObjectState;   // owning actor's CfObjectMove state sub-object
    };
}
