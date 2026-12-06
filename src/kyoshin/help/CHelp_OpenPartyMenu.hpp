#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_OpenPartyMenu : public CHelp {
public:
    CHelp_OpenPartyMenu(u32 owner, u32 param) : CHelp(owner, param) {}

    // getMenuFlag is declared first: it is the key function (this TU emits
    // the vtable); isTriggered is defined in CHelp_ClosePartyMenu.cpp.
    virtual UNKWORD getMenuFlag();
    virtual UNKWORD isTriggered();
};
} // namespace cf
