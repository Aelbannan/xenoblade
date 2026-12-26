#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// The player has chosen a target.
class CHelp_Target : public CHelp {
public:
    CHelp_Target(u32 seenFlag, u32 tutorialId, s32 type) : CHelp(seenFlag, tutorialId) {
        mType = type;
    }

    virtual bool isTriggered();

    s32 mType; // 0xC a TargetType

    // name-guess
    enum TargetType {
        TARGET_ENEMY = 1,
        TARGET_NAMED_ENEMY = 2,
        TARGET_OBJECT = 3 // a CfObjectPoint of the kind TARGET
    };
};
} // namespace cf
