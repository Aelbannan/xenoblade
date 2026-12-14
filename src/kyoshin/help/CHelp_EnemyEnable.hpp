#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0xC (no extra members beyond CHelp).
class CHelp_EnemyEnable : public CHelp {
public:
    CHelp_EnemyEnable(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual UNKWORD isTriggered();
};

}

