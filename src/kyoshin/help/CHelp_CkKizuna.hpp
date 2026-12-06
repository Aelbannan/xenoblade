#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_CkKizuna : public CHelpSwitch {
public:
    CHelp_CkKizuna(u32 owner, u32 param) : CHelpSwitch(owner, param) {}

    virtual UNKWORD isTriggered();
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
UNKWORD isKizunaTalkActive();
