#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// size: 0x10
class CHelp_Target : public CHelp {
public:
    CHelp_Target(u32 seenFlag, u32 tutorialId, s32 type) : CHelp(seenFlag, tutorialId) {
        mType = type;
    }

    virtual bool isTriggered();

    s32 mType; // 0xC target kind checked by isTriggered(): 1=object exists, 2=enemy-type actor, 3=point object of kind 0xC
};
} // namespace cf
