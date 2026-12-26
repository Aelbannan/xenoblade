#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"


namespace cf {
class CHelp_ItemCole : public CHelp {
public:
    CHelp_ItemCole(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual bool isTriggered();
};
} // namespace cf
