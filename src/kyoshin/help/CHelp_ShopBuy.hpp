#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_ShopBuy : public CHelp {
public:
    CHelp_ShopBuy(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual bool isTriggered();
};
} // namespace cf
