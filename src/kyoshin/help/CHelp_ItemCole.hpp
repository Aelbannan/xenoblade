#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"


namespace cf {
class CHelp_ItemCole : public CHelp {
public:
    CHelp_ItemCole(u32 owner, u32 param) : CHelp(owner, param) {}

    virtual UNKWORD isTriggered();
};
} // namespace cf
