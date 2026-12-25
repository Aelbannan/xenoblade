#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainTimer.hpp"

namespace cf {
    //size: 0x18
    // The roll that decides whether a chain goes on. The class's own vptr is at
    // +0x10 (MWCC places it at the first virtual declaration).
    // Retail: __vt__Q22cf12CChainChance = {RTTI, 0, dtor}; the inline dtor's
    // weak copy is in CBattleManager.o, the vtable/RTTI in CChain.o.
    class CfObjectActor;

    // Total damage of a chain, shown at its end.
    class CChainCounter {
    public:
        s32 mValue; //0x0

        void showTotal(); // name-guess
    };

    class CChainChance {
    public:
        // name-guess: named by use.
        CChainTimer mWait;    //0x0 frames until the sound of the roll
        s16 mRollCount;       //0x8 rolls that succeeded, 15 at most
        s16 mSoundStep;       //0xA the sounds get higher, up to step 3
        u8 mIsPerfect;        //0xC perfect button press: 20 points for the next roll
        u8 mPadding0D[3];     //0xD
        //0x10: vtable

        virtual ~CChainChance() {}

        void reset();
        void tickCount();
        int rollActivation(CfObjectActor* target, CfObjectActor* source);
        int checkChanceRoll(CfObjectActor* objA, CfObjectActor* objB);
        int readButton(u8* out);

        CChainCounter mTotalDamage; //0x14
    };
}
