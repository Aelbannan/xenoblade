#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

namespace cf {
class CHelp_ShopSel : public CHelp {
public:
    CHelp_ShopSel(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual int isTriggered();
};
} // namespace cf
