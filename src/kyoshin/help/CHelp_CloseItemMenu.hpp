#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_CloseItemMenu : public CHelpSwitch {
public:
    CHelp_CloseItemMenu(u32 seenFlag, u32 tutorialId) : CHelpSwitch(seenFlag, tutorialId) {}

    virtual int isTriggered();
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// GetItemMulti_IsActiveFlag is a retail global helper ("any block condition active"),
// defined in kyoshin/menu/CMenuGetItemMulti.cpp. Its retail symbol is
// unmangled, so a C-linkage declaration is real ABI here, not scaffolding:
// removing the extern "C" would mangle the call and fail to link.
u32 GetItemMulti_IsActiveFlag();
