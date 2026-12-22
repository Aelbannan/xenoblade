#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
bool MenuShopSellIsCreated();

namespace cf {
class CHelp_ShopSel : public CHelp {
public:
    CHelp_ShopSel(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual UNKWORD isTriggered();
};
} // namespace cf
