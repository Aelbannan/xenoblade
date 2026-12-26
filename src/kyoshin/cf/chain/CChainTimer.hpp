#pragma once

#include <types.h>

namespace cf {
    //size: 0x8
    class CChainTimer {
    public:
        s16 mFrames;      // 0x0 frames left
        u8 pad_02[2];
        CChainTimer() {
            mFrames = 0;
        }
        virtual ~CChainTimer(){}
    };
}
