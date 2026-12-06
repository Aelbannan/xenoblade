#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0x10
class CHelp_Target : public CHelp {
public:
    CHelp_Target(u32 owner, u32 param, s32 type) : CHelp(owner, param) {
        unkC = type;
    }

    virtual UNKWORD isTriggered();

    s32 unkC; // 0xC
};
} // namespace cf
