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
        //0x14: vtable

        CChainTime();
        virtual ~CChainTime() { resetChainTime(); }
        
        void resetChainTime();
        // name-guess: time scale for the coming ticks; tickChainTimer applies it.
        void setTime(f32 timer, u8 enabled) {
            mTimeScale = timer;
            mShowEffect = enabled;
            mIsChanged = 1;
        }
    };
}

#include "kyoshin/cf/chain/CChainEffect.hpp"

// TU-private imports for kyoshin/cf/chain/CChainTime.cpp (moved out of the public
// CChainTime.hpp, which keeps the classes).

void startChainTimer(cf::CChainTime*, u8);
void tickChainTimer(cf::CChainTime*);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
namespace cf { class CBattleManager; }
