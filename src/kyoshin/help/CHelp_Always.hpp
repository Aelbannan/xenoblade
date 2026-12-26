#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {

// A help without a condition: it is shown as soon as its flag is clear.
class CHelp_Always : public CHelp {
public:
    CHelp_Always(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual bool isTriggered() { return true; }
};

// TIPS variant: dispatchHelp only shows a notice and does not open the tutorial.
class CHelp_AlwaysTIPS : public CHelp_Always {
public:
    CHelp_AlwaysTIPS(u32 seenFlag, u32 tutorialId) : CHelp_Always(seenFlag, tutorialId) {}

    virtual void dispatchHelp() { showTips(); }
};

} // namespace cf
