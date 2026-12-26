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

    s32 mType; // 0xC target kind checked by isTriggered(): 1=enemy, 2=named enemy, 3=object of kind CF_OBJECT_POINT_KIND_TARGET
};
} // namespace cf
