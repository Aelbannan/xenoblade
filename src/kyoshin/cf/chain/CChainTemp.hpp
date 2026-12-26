#pragma once

#include <types.h>
#include <cstring>

namespace cf {
    class CfObjectActor;

    // Recast times of the owner's arts, put aside while a chain makes every art ready.
    class CChainTemp {
    public:
        f32 mRecasts[3][8]; //0x0
        bool mIsSaved;        //0x60 holds saved times

        CChainTemp(){
            std::memset(mRecasts, 0, sizeof(mRecasts));
            mIsSaved = false;
        }
        virtual ~CChainTemp(){}

        // Both name-guess.
        void saveRecasts(CfObjectActor* owner);
        void restoreRecasts(CfObjectActor* owner);
    };
}
