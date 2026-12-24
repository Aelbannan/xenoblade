#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"


namespace cf {
class CHelp_Kizuna : public CHelp {
public:
    CHelp_Kizuna(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual int isTriggered();
};

// TIPS variant: same trigger, but dispatchHelp only shows a notice and does not open the tutorial. All virtuals are inline, so the vtable is emitted (weak) by
// CHelpManager.o, the TU that constructs it.
class CHelp_KizunaTIPS : public CHelp_Kizuna {
public:
    CHelp_KizunaTIPS(u32 seenFlag, u32 tutorialId) : CHelp_Kizuna(seenFlag, tutorialId) {}

    virtual void dispatchHelp() { showTips(); }
};
} // namespace cf
