#pragma once

#include "kyoshin/help/CHelp.hpp"

namespace cf {

// The player left one of two battle statuses, see isTriggered.
class CHelp_ToAttack : public CHelp {
public:
    CHelp_ToAttack(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) { reset(); }

    virtual int isTriggered();
    virtual void reset() {
        mHadStatus7 = 0;
        mHadStatus8000000 = 0;
    }

    u8 mHadStatus7; // 0x0C at the last update
    u8 mHadStatus8000000; // 0x0D
};

} // namespace cf
