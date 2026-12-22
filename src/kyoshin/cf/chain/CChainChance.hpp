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
    class CfObjectActor;

    // The chain-gauge accumulator at CChainChance+0x14. Drain is called with
    // the accumulator's own address (retail addi r3,+0x14 at every caller).
    class CChainCounter {
    public:
        s32 mValue; //0x0

        void drain();
    };

    class CChainChance {
    public:
        CChainTimer mTimer;   //0x0 - unk0 is the chain count (successful links)
        s16 mField08;         //0x8 - step counter (retail lha/sth)
        s16 mField0A;         //0xA - chain-sound index, wraps at 4 (retail lha/sth)
        u8 mField0C;          //0xC - one-shot step flag
        u8 mPadding0D[3];     //0xD
        //0x10: vtable

        virtual ~CChainChance() {}

        void reset();
        void tickCount();
        int rollActivation(CfObjectActor* target, CfObjectActor* source);
        int checkChanceRoll(CfObjectActor* objA, CfObjectActor* objB);
        int readPadAction(u8* out);

        CChainCounter mGauge; //0x14 chain gauge accumulator (signed)
    };
}
