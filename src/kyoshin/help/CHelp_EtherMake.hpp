#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_EtherMake : public CHelp {
public:
    CHelp_EtherMake(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual int isTriggered();
    virtual CScn* getScene();
};

// TIPS variant: same trigger, but dispatchHelp only shows a notice and does not open the tutorial. All virtuals are inline, so the vtable is emitted (weak) by
// CHelpManager.o, the TU that constructs it.
class CHelp_EtherMakeTIPS : public CHelp_EtherMake {
public:
    CHelp_EtherMakeTIPS(u32 seenFlag, u32 tutorialId) : CHelp_EtherMake(seenFlag, tutorialId) {}

    virtual void dispatchHelp() { showTips(); }
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
