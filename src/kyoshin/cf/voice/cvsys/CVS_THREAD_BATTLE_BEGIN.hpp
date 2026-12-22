#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

namespace cf {

// TU-local mixins of CVS_THREAD_BATTLE_BEGIN. Retail RTTI:
//   __RTTI__Q22cf14CVS_THREAD_LIB = {"cf::CVS_THREAD_LIB", 0}       (no bases)
//   __RTTI__Q22cf14EVS_THREAD_LIB = {"cf::EVS_THREAD_LIB", {CVS_THREAD_LIB, 0}}
// Neither is polymorphic and neither has data members.
class CVS_THREAD_LIB {
};

class EVS_THREAD_LIB : public CVS_THREAD_LIB {
};

/**
 * cf::CVS_THREAD_BATTLE_BEGIN - voice thread for battle-start audio events.
 *
 * Retail __vt__Q22cf23CVS_THREAD_BATTLE_BEGIN = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0x1E), IsReleasable,
 * PlayVoice}. Retail base list:
 *   {__RTTI__Q22cf10CVS_THREAD, 0},
 *   {__RTTI__Q22cf14EVS_THREAD_LIB, 0x80000021}, 1,
 *   {__RTTI__Q22cf14CVS_THREAD_LIB, 0x21}, 0
 * i.e. CVS_THREAD public at 0, plus two private (unlisted / flagged) empty
 * bases: CVS_THREAD_LIB at 0x20 and EVS_THREAD_LIB at 0x21 (its own
 * CVS_THREAD_LIB subobject must not share 0x20 with the direct one).
 *
 * Layout: 0x24 is a single dedicated voice-handle slot, 0x28 a small array of
 * handle slots, 0x36 is the active index/counter, 0x38 the slot count/limit,
 * and 0x3A a direction flag. Allocation size 0x3C.
 */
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

// Direct-play request (defined after the thread class in this TU): plays a
// line without creating a thread node, so it always returns NULL.
cf::CVS_THREAD* BtlBeg_PlayLine_0344(cf::CfObjectActor* handle);
// Nonzero when the handle's battle-begin voice id has bit 1 set.
int BtlBeg_IsVoiceBit_03A4(cf::CfObjectActor* handle);
