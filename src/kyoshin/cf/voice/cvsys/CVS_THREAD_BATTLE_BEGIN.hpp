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
        : field_0x24(handle), field_0x34(phase) {
        memset(field_0x28, 0, sizeof(field_0x28));
        field_0x36 = 0;
        field_0x38 = 0;
        field_0x3a = (ml::math::mtRand(2) != 0);
    }

    static CVS_THREAD_BATTLE_BEGIN* create(cf::CfObjectActor* handle, cf::CfObjectActor* A);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void initSlots();
    void reinitSlots();
    void advanceSlot();

    int selectVoiceId(cf::CfObjectActor* handle);

    cf::CfObjectActor*  field_0x24;           // 0x24: single voice handle
    cf::CfObjectActor*  field_0x28[3];        // 0x28-0x33: voice-handle slot array
    s16            field_0x34;           // 0x34: sub-state / phase
    s16            field_0x36;           // 0x36: active-slot index / counter
    s16            field_0x38;           // 0x38: slot count / limit
    u8             field_0x3a;           // 0x3a: direction flag
};

} // namespace cf
