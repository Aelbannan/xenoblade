#pragma once

#include <types.h>
#include <cstring>

namespace cf {
    //size: 0x68
    // Arts slot table saved/restored around a chain (ChainMusic_SaveSlots /
    // RestoreSlots). Polymorphic: its vtable (retail 0x80538338) has no key
    // function, so each TU whose inline ctor stores it emits a weak copy and
    // the first in link order (CChainActorList.o) is kept.
    class CChainTemp {
    public:
        u8 unk0[0x60];
        bool unk60; //0x60
        //0x64: vtable

        CChainTemp(){
            std::memset(unk0, 0, sizeof(unk0));
            unk60 = false;
        }
        virtual ~CChainTemp(){}
    };
}
