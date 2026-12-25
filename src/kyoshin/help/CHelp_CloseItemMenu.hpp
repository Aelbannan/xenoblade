#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_CloseItemMenu : public CHelpSwitch {
public:
    CHelp_CloseItemMenu(u32 seenFlag, u32 tutorialId) : CHelpSwitch(seenFlag, tutorialId) {}

    virtual int isTriggered();
};
} // namespace cf

u32 GetItemMulti_IsActiveFlag();
