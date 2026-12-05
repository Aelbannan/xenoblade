#pragma once

#include <types.h>

namespace cf {
    class CChainList;
}
void ChainList_Clear(cf::CChainList* self);

namespace cf {
    //size: 0xEC
    // The chain-member list body (a CChainList, 0xE8) with the vptr at +0xE8.
    // Retail: __vt__Q22cf12CChainMember = {RTTI, 0, dtor}; the inline dtor's
    // weak copy is in CBattleManager.o, the vtable/RTTI in CChain.o (the TU
    // whose CChain ctor constructs the member).
    class CChainMember {
    public:
        u8 unk0[0xE8];
        //0xE8: vtable

        CChainMember() {
            ChainList_Clear((CChainList*)this);
        }
        virtual ~CChainMember() {}
    };
}
