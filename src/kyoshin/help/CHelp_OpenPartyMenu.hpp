#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_OpenPartyMenu : public CHelp {
public:
    CHelp_OpenPartyMenu(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    // isTriggered is defined in CHelp_ClosePartyMenu.cpp.
    virtual bool isForced();
    virtual bool isTriggered();
};
} // namespace cf
