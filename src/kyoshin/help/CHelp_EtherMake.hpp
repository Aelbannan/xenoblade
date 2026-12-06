#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_EtherMake : public CHelp {
public:
    CHelp_EtherMake(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual UNKWORD isTriggered();
    virtual UNKWORD getMenuArg();
};

// TIPS variant: same trigger, but dispatchHelp refreshes the party menu instead of queueing the
// tutorial popup. All virtuals are inline, so the vtable is emitted (weak) by
// CHelpManager.o, the TU that constructs it.
class CHelp_EtherMakeTIPS : public CHelp_EtherMake {
public:
    CHelp_EtherMakeTIPS(u32 owner, u32 param) : CHelp_EtherMake(owner, param) {}

    virtual void dispatchHelp() { refreshPartyMenu(); }
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
