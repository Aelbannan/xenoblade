#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainEffect.hpp"

namespace cf {
    //size: 0x18
    class CChainTime {
    public:
        // 0x00: mTimer (float)
        // 0x04: mEnabled (u8)
        // 0x05: mPaused (u8)
        // 0x06: mLoop (u8)
        // 0x07: padding
        f32 mTimer;          // 0x00
        u8 mEnabled;         // 0x04
        u8 mPaused;          // 0x05
        u8 mLoop;            // 0x06
        u8 _pad07;           // 0x07
        CChainEffect mChainEffect; //0x08 (size 0xC)
        //0x14: vtable

        CChainTime();
        virtual ~CChainTime() { resetChainTime(); }
        
        void resetChainTime();
        // name-guess: time scale for the coming ticks; tickChainTimer applies it.
        void setTime(f32 timer, u8 enabled) {
            mTimer = timer;
            mEnabled = enabled;
            mPaused = 1;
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
