#pragma once

#include "kyoshin/help/CHelp.hpp"

namespace cf {

// "To attack" help: fires once a cached A / Z button hold is released.
// isTriggered is the key function (CTitle.o emits the vtable); reset is the
// inline the manager's static ctor calls (CHelpManager.o emits it).
class CHelp_ToAttack : public CHelp {
public:
    CHelp_ToAttack(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) { reset(); }

    virtual int isTriggered();
    virtual void reset() {
        mCachedAButtonState = 0;
        mCachedZButtonState = 0;
    }

    u8 mCachedAButtonState; // 0x0C - cached A-button state
    u8 mCachedZButtonState; // 0x0D - cached Z-button state
};

} // namespace cf
