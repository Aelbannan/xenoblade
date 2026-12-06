#pragma once

#include "kyoshin/help/CHelp.hpp"

namespace cf {

// "To attack" help: fires once a cached A / Z button hold is released.
// isTriggered is the key function (CTitle.o emits the vtable); reset is the
// inline the manager's static ctor calls (CHelpManager.o emits it).
class CHelp_ToAttack : public CHelp {
public:
    CHelp_ToAttack(u32 owner, u32 param) : CHelp(owner, param) { reset(); }

    virtual UNKWORD isTriggered();
    virtual void reset() {
        field_0xC = 0;
        field_0xD = 0;
    }

    u8 field_0xC; // 0x0C - cached A-button state
    u8 field_0xD; // 0x0D - cached Z-button state
};

} // namespace cf
