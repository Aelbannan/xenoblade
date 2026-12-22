#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
bool ShopBuy_HasInstance();

namespace cf {
class CHelp_ShopBuy : public CHelp {
public:
    CHelp_ShopBuy(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual UNKWORD isTriggered();
};
} // namespace cf
