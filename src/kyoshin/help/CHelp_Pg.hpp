#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_Pg : public CHelp {
public:
    CHelp_Pg(u32 seenFlag, u32 tutorialId, f32 threshold) : CHelp(seenFlag, tutorialId) {
        mThreshold = threshold;
    }

    virtual bool isTriggered();

    f32 mThreshold; // 0xC
};
} // namespace cf
