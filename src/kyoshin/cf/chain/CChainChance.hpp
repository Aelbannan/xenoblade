#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainTimer.hpp"

namespace cf {
    //size: 0x18
    // An embedded CChainTimer (chain count + its own vptr at +0x4), the
    // partial-reset fields, then the class's own vptr at +0x10 (MWCC places
    // it at the first virtual declaration) and the gauge accumulator.
    // Retail: __vt__Q22cf12CChainChance = {RTTI, 0, dtor}; the inline dtor's
    // weak copy is in CBattleManager.o, the vtable/RTTI in CChain.o.
    class CChainChance {
    public:
        CChainTimer mTimer;   //0x0 - unk0 is the chain count (successful links)
        u16 mField08;         //0x8 - Partially initialized by ChainChance_Reset
        u16 mField0A;         //0xA - Partially initialized by ChainChance_Reset
        u8 mField0C;          //0xC - Partially initialized by ChainChance_Reset
        u8 mPadding0D[3];     //0xD
        //0x10: vtable

        virtual ~CChainChance() {}

        void ChainChance_Reset() {
            mTimer.unk0 = 0;
            mField08 = 0;
            mField0A = 0;
            mField0C = 0;
        }

        s32 field_14;         //0x14 chain gauge accumulator (signed)
    };
}
