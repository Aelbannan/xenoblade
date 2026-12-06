#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_Pg : public CHelp {
public:
    CHelp_Pg(u32 owner, u32 param, f32 threshold) : CHelp(owner, param) {
        mThreshold = threshold;
    }

    virtual UNKWORD isTriggered();

    f32 mThreshold; // 0xC
};
} // namespace cf
