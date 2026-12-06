#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_GameOver : public CHelp {
public:
    CHelp_GameOver(u32 owner, u32 param, s32 id, u8 flag) : CHelp(owner, param) {
        unkC = id;
        mFlag10 = flag;
    }

    virtual UNKWORD isTriggered();

    s32 unkC; // 0xC
    u8 mFlag10; // 0x10
};
} // namespace cf
