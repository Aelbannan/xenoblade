#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/CQuestWindowApi.hpp"

namespace cf {
class CHelp_CloseQuestMenu : public CHelpSwitch {
public:
    CHelp_CloseQuestMenu(u32 seenFlag, u32 tutorialId) : CHelpSwitch(seenFlag, tutorialId) {}

    virtual bool isTriggered();
};
} // namespace cf
