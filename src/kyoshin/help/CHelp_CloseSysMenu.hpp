#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_CloseSysMenu : public CHelpSwitch {
public:
    CHelp_CloseSysMenu(u32 seenFlag, u32 tutorialId) : CHelpSwitch(seenFlag, tutorialId) {}

    virtual int isTriggered();
};
} // namespace cf

