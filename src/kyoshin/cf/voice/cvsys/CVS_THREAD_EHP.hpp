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
        : mGaugeActor(handle), mOwnerActor(owner2), mHp(hp) {
        memset(mRotatingVoiceHandles, 0, sizeof mRotatingVoiceHandles);
        mSlotCount = 0;
        mCurrentRotatingIndex = 0;
        mStopSlotIndex = 0;
        mReverseDirection = ml::math::mtRand(2) != 0;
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

    cf::CfObjectActor* mGaugeActor;              // 0x20: gauge owner actor (HP-gauge reads)
    cf::CfObjectActor* mOwnerActor;              // 0x24: owner actor (battle-lock / sub-state reads)
    s32 mHp;                                     // 0x28: HP value passed to create() (third parameter)
    cf::CfObjectActor* mRotatingVoiceHandles[3]; // 0x2C: rotating voice handle slots
    s32 mCurrentRotatingIndex;                   // 0x38: current rotating slot index
    s32 mSlotCount;                              // 0x3C: collected slot count / wrap bound
    s32 mStopSlotIndex;                          // 0x40: stop/target rotating index
    u8 mReverseDirection;                        // 0x44: direction flag (0 = forward, nonzero = backward)
};

} // namespace cf

// Direct-play request (defined after the thread class in this TU): plays a
// line without creating a thread node, so it always returns NULL.
cf::CVS_THREAD* selectEhpVoicePair(int a, int b);
cf::CVS_THREAD* playEhpStartVoice(cf::CfObjectActor* voiceHandle);
