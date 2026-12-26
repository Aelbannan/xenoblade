#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"


namespace cf {
class CHelp_Kizuna : public CHelp {
public:
    CHelp_Kizuna(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual bool isTriggered();
};

// The same condition, but only a notice is shown and not the tutorial.
class CHelp_KizunaTIPS : public CHelp_Kizuna {
public:
    CHelp_KizunaTIPS(u32 seenFlag, u32 tutorialId) : CHelp_Kizuna(seenFlag, tutorialId) {}

    virtual void dispatchHelp() { showTips(); }
};
} // namespace cf
