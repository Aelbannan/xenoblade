#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/ObjListAccess.hpp"

namespace cf {

class CHelp_EnemyCount : public CHelp {
public:
    CHelp_EnemyCount(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {
        mTimer = 0;
    }

    virtual void reset();
    virtual int isTriggered();

    s32 mTimer;      // 0xC countdown to triggering (set to 60 while input is disabled)
    u32 mSavedFlags; // 0x10 saved enabled input flags, restored on trigger
};
} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
