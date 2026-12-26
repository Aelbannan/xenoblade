#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
// The arts menu is open, from a point of the story on.
class CHelp_ArtsSet : public CHelp {
public:
    CHelp_ArtsSet(u32 seenFlag, u32 tutorialId, s32 minScenario) : CHelp(seenFlag, tutorialId) {
        mMinScenario = minScenario;
    }

    virtual bool isTriggered();

    s32 mMinScenario; // 0xC name-guess: progress of the story from which the help is shown, 0 for always
};
} // namespace cf

