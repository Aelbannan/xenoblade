#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/chain/CChainActorEne.hpp"

namespace cf {
    class CChainBattleObj;

    // Fixed pool of chain participants: 3 party slots and 56 enemy slots, each
    // handed out round-robin from its own cursor.
    //size: 0x1d88
    class UnkClass_8027AD70 {
    public:
        CChainActorPc mPlayerActors[3]; //0x0
        CChainActorEne mEnemyActors[56]; //0x180
        int mPlayerIndex;                //0x1D80
        int mEnemyIndex;                 //0x1D84

        UnkClass_8027AD70(){}
        ~UnkClass_8027AD70(){}

        void resetIndices();
        CChainActor* allocActor(CChainBattleObj* obj);
    };
}
