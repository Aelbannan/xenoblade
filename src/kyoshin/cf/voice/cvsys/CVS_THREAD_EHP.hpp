#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "monolib/math/Random.hpp"
#include <string.h>

namespace cf {

/**
 * cf::CVS_THREAD_EHP - voice thread for EHP (enemy HP) gauge sequences.
 *
 * Retail __vt__Q22cf14CVS_THREAD_EHP = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0xB4), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size 0x48 (base CVS_THREAD occupies 0x00-0x1F, vptr at 0x1C).
 */
class CVS_THREAD_EHP : public CVS_THREAD {
public:
    CVS_THREAD_EHP(cf::CfObjectActor* handle, cf::CfObjectActor* owner2, s32 hp)
        : field_0x20(handle), field_0x24(owner2), field_0x28(hp) {
        memset(field_0x2c, 0, sizeof field_0x2c);
        field_0x3c = 0;
        field_0x38 = 0;
        field_0x40 = 0;
        field_0x44 = ml::math::mtRand(2) != 0;
    }

    static CVS_THREAD_EHP* create(cf::CfObjectActor* handle, cf::CfObjectActor* owner2, s32 hp);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void selectEhpVoiceByHp();
    void startEhpVoice();
    void advanceEhpSlotIndex();
    void playEhpSlot2();
    void EhpVxOnComplete();

    cf::CfObjectActor* field_0x20;    // 0x20: voice handle slot 1 (gauge owner)
    cf::CfObjectActor* field_0x24;    // 0x24: voice handle slot 2
    s32 field_0x28;              // 0x28: third constructor parameter
    cf::CfObjectActor* field_0x2c[3]; // 0x2C: rotating voice handle slots
    s32 field_0x38;              // 0x38: current rotating index
    s32 field_0x3c;              // 0x3C: slot count / wrap bound
    s32 field_0x40;              // 0x40: stop/target index
    u8 field_0x44;               // 0x44: direction flag (0 = forward)
};

} // namespace cf
