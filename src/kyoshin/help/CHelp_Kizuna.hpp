#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"


namespace cf {
class CHelp_Kizuna : public CHelp {
public:
    CHelp_Kizuna(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual UNKWORD isTriggered();
};

// TIPS variant: same trigger, but dispatchHelp refreshes the party menu instead of queueing the
// tutorial popup. All virtuals are inline, so the vtable is emitted (weak) by
// CHelpManager.o, the TU that constructs it.
class CHelp_KizunaTIPS : public CHelp_Kizuna {
public:
    CHelp_KizunaTIPS(u32 owner, u32 param) : CHelp_Kizuna(owner, param) {}

    virtual void dispatchHelp() { refreshPartyMenu(); }
};
} // namespace cf
