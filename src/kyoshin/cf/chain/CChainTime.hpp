#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainEffect.hpp"

namespace cf {
    //size: 0x18
    class CChainTime {
    public:
        // name-guess: named by use.
        f32 mTimeScale;      // 0x00 1 is normal speed, 0 stands still
        u8 mShowEffect;      // 0x04 the screen effect of the chain
        u8 mIsChanged;       // 0x05 to be applied by the next tick
        u8 mIsPcChain;       // 0x06 picks the effect: party 0xB4, enemies 0xBB
        u8 _pad07;           // 0x07
        CChainEffect mChainEffect; //0x08 (size 0xC)

        CChainTime();
        virtual ~CChainTime() { reset(); }
        
        void reset();
        // name-guess: time scale for the coming ticks; CChainTime::tick applies it.
        void setTime(f32 timeScale, u8 showEffect) {
            mTimeScale = timeScale;
            mShowEffect = showEffect;
            mIsChanged = 1;
        }

        void start(u8 isPcChain);
        void tick();
        inline void linkScreenEffect(int on);
    };
}

#include "kyoshin/cf/chain/CChainEffect.hpp"


namespace cf { class CBattleManager; }
