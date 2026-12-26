#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_EtherMake : public CHelp {
public:
    CHelp_EtherMake(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual bool isTriggered();
    virtual CScn* getScene();
};

// The same condition, but only a notice is shown and not the tutorial.
class CHelp_EtherMakeTIPS : public CHelp_EtherMake {
public:
    CHelp_EtherMakeTIPS(u32 seenFlag, u32 tutorialId) : CHelp_EtherMake(seenFlag, tutorialId) {}

    virtual void dispatchHelp() { showTips(); }
};
} // namespace cf

