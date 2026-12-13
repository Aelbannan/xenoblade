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
    CVS_THREAD_BATTLE_END(int forced) : field_0x3a(forced) {
        memset(field_0x20, 0, sizeof(field_0x20));
        field_0x2c = 0;
        field_0x30 = 0;
        field_0x34 = 0;
        field_0x39 = 0;
        field_0x38 = (ml::math::mtRand(2) != 0);
    }

    static CVS_THREAD_BATTLE_END* create(int forced);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void initSlots();
    void playVoice();
    void advanceSlot();

    cf::CfObjectActor* field_0x20[3];  // 0x20: voice-handle slots
    s32 field_0x2c;               // 0x2c: starting slot index
    s32 field_0x30;               // 0x30: active-slot index
    s32 field_0x34;               // 0x34: slot count
    u8  field_0x38;               // 0x38: counter direction flag
    u8  field_0x39;               // 0x39: active-voice flag
    u8  field_0x3a;               // 0x3a: forced flag (create argument)
};

} // namespace cf
