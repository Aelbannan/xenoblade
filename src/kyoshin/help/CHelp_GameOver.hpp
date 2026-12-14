#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_GameOver : public CHelp {
public:
    CHelp_GameOver(u32 owner, u32 param, s32 minQueuedFileEventCount, u8 flag) : CHelp(owner, param) {
        mMinQueuedFileEventCount = minQueuedFileEventCount;
        mFlag10 = flag;
    }

    virtual UNKWORD isTriggered();

    // Minimum CfGameManager::getQueuedFileEventCount() for this help to
    // trigger; 0 disables the gate (see isTriggered).
    s32 mMinQueuedFileEventCount; // 0xC
    u8 mFlag10; // 0x10
};
} // namespace cf
