#pragma once

#include <types.h>
#include <cstring>

namespace cf {
    class CfObjectActor;

    //size: 0x68
    // Recast times of the owner's arts, put aside while a chain makes every art ready.
    // Polymorphic: its vtable has no key function, so each
    // TU whose inline ctor stores it emits a weak copy and the first in link
    // order (CChainActorList.o) is kept.
    class CChainTemp {
    public:
        f32 mRecasts[3][8]; //0x0
        bool mEnabled;        //0x60 holds saved times
        //0x64: vtable

        CChainTemp(){
            std::memset(mRecasts, 0, sizeof(mRecasts));
            mEnabled = false;
        }
        virtual ~CChainTemp(){}

        // Both name-guess.
        void saveRecasts(CfObjectActor* owner);
        void restoreRecasts(CfObjectActor* owner);
    };
}
