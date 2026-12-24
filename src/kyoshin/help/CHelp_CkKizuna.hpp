#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_CkKizuna : public CHelpSwitch {
public:
    CHelp_CkKizuna(u32 seenFlag, u32 tutorialId) : CHelpSwitch(seenFlag, tutorialId) {}

    virtual int isTriggered();
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
