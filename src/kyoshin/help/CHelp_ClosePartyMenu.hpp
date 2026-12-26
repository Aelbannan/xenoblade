#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_ClosePartyMenu : public CHelpSwitch {
public:
    CHelp_ClosePartyMenu(u32 seenFlag, u32 tutorialId) : CHelpSwitch(seenFlag, tutorialId) {}

    virtual bool isTriggered();
};
} // namespace cf

