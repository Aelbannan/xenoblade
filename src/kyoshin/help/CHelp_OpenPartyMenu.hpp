#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_OpenPartyMenu : public CHelp {
public:
    CHelp_OpenPartyMenu(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    // isForced is declared first: it is the key function (this TU emits
    // the vtable); isTriggered is defined in CHelp_ClosePartyMenu.cpp.
    virtual int isForced();
    virtual int isTriggered();
};
} // namespace cf
