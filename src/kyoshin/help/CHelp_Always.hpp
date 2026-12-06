#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {

// Always-armed help: isTriggered never blocks, so the help fires as soon as
// its flag is clear. All virtuals are inline: the vtable and the
// virtuals are emitted (weak) by CHelpManager.o, the TU that constructs it.
class CHelp_Always : public CHelp {
public:
    CHelp_Always(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual UNKWORD isTriggered() { return 1; }
};

// TIPS variant: dispatchHelp refreshes the party menu instead of queueing the tutorial popup.
class CHelp_AlwaysTIPS : public CHelp_Always {
public:
    CHelp_AlwaysTIPS(u32 owner, u32 param) : CHelp_Always(owner, param) {}

    virtual void dispatchHelp() { refreshPartyMenu(); }
};

} // namespace cf
