#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_Sp : public CHelp {
public:
    CHelp_Sp(u32 seenFlag, u32 tutorialId, f32 threshold) : CHelp(seenFlag, tutorialId) {
        mThreshold = threshold;
    }

    virtual bool isTriggered();

    f32 mThreshold; // 0xC
};
} // namespace cf
