#pragma once

#include <types.h>
#include <cstring>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "monolib/math/Random.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_BATTLE_END - voice thread state machine for battle-end
 * sequences.
 *
 * Retail __vt__Q22cf21CVS_THREAD_BATTLE_END = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0x46), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size 0x3C. 0x20 is an array of voice-handle slots, 0x2C/0x30 are a
 * start-index / active-index pair, 0x34 the slot count, and 0x38-0x3A are
 * small state flags.
 */
class CVS_THREAD_BATTLE_END : public CVS_THREAD {
public:
    CVS_THREAD_BATTLE_END(int forced) : forced(forced) {
        memset(slots, 0, sizeof(slots));
        startIndex = 0;
        activeIndex = 0;
        slotCount = 0;
        activeVoice = 0;
        reverseDirection = (ml::math::mtRand(2) != 0);
    }

    static CVS_THREAD_BATTLE_END* create(int forced);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void initSlots();
    void playVoice();
    void advanceSlot();

    cf::CfObjectActor* slots[3];  // 0x20: voice-handle slots
    s32 startIndex;               // 0x2c: starting slot index
    s32 activeIndex;              // 0x30: active-slot index
    s32 slotCount;                // 0x34: slot count
    u8  reverseDirection;         // 0x38: counter direction flag
    u8  activeVoice;              // 0x39: active-voice flag
    u8  forced;                   // 0x3a: forced flag (create argument)
};

} // namespace cf
