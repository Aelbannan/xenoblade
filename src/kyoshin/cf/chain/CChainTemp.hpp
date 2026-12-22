#pragma once

#include <types.h>
#include <cstring>

namespace cf {
    class CfObjectActor;

    //size: 0x68
    // Arts slot table saved/restored around a chain (saveSlots / restoreSlots):
    // a 3x8 copy of the owner's arts-param tuning values plus an enable flag.
    // Polymorphic: its vtable (retail 0x80538338) has no key function, so each
    // TU whose inline ctor stores it emits a weak copy and the first in link
    // order (CChainActorList.o) is kept.
    class CChainTemp {
    public:
        f32 mSlots[3][8]; //0x0
        bool mEnabled;    //0x60
        //0x64: vtable

        CChainTemp(){
            std::memset(mSlots, 0, sizeof(mSlots));
            mEnabled = false;
        }
        virtual ~CChainTemp(){}

        void saveSlots(CfObjectActor* owner);
        void restoreSlots(CfObjectActor* owner);
    };
}
