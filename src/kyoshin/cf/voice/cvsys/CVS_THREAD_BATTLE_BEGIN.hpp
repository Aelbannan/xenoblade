#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

namespace cf {

// Two empty bases of CVS_THREAD_BATTLE_BEGIN, known from its RTTI.
class CVS_THREAD_LIB {
};

class EVS_THREAD_LIB : public CVS_THREAD_LIB {
};

// Lines at the start of a battle. Size 0x3C. CVS_THREAD_LIB and EVS_THREAD_LIB are private bases without members; the
// RTTI lists them, too.
class CVS_THREAD_BATTLE_BEGIN : public CVS_THREAD, private CVS_THREAD_LIB, private EVS_THREAD_LIB {
public:
    CVS_THREAD_BATTLE_BEGIN(cf::CfObjectActor* handle, int phase)
        : mDedicatedVoiceHandle(handle), mPhase(phase) {
        memset(mVoiceHandleSlots, 0, sizeof(mVoiceHandleSlots));
        mActiveSlotIndex = 0;
        mSlotCount = 0;
        mReverseDirection = (ml::math::mtRand(2) != 0);
    }

    static CVS_THREAD_BATTLE_BEGIN* create(cf::CfObjectActor* handle, cf::CfObjectActor* A);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void initSlots();
    void reinitSlots();
    void advanceSlot();

    int selectVoiceId(cf::CfObjectActor* handle);
    inline int selectFirstVoiceId(cf::CfObjectActor* handle);
    // True when the relation between the opponent and @p handle is @p relation.
    inline bool checkRelation(cf::CfObjectActor* handle, int relation);

    cf::CfObjectActor*  mDedicatedVoiceHandle;  // 0x24: single voice handle
    cf::CfObjectActor*  mVoiceHandleSlots[3];   // 0x28-0x33: voice-handle slot array
    s16            mPhase;               // 0x34: sub-state / phase
    s16            mActiveSlotIndex;     // 0x36: active-slot index / counter
    s16            mSlotCount;           // 0x38: slot count / limit
    u8             mReverseDirection;    // 0x3a: direction flag (0 = forward, nonzero = reverse)
};

} // namespace cf

// Plays a line without creating a thread, so it always returns NULL.
cf::CVS_THREAD* playBattleBeginVoice(cf::CfObjectActor* handle);
// Nonzero when the handle's battle-begin voice id has bit 1 set.
bool isBattleBeginVoiceBit(cf::CfObjectActor* handle);
