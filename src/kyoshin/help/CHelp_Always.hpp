#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {

// Always-armed help: isTriggered never blocks, so the help fires as soon as
// its flag is clear. All virtuals are inline: the vtable and the
// virtuals are emitted (weak) by CHelpManager.o, the TU that constructs it.
class CHelp_Always : public CHelp {
public:
    CHelp_Always(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual int isTriggered() { return 1; }
};

// TIPS variant: dispatchHelp only shows a notice and does not open the tutorial.
class CHelp_AlwaysTIPS : public CHelp_Always {
public:
    CHelp_AlwaysTIPS(u32 seenFlag, u32 tutorialId) : CHelp_Always(seenFlag, tutorialId) {}

    virtual void dispatchHelp() { showTips(); }
};

} // namespace cf
