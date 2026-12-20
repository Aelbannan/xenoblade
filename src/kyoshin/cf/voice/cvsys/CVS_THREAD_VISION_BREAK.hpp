#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/util/reslist.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_VISION_BREAK - voice thread for the vision-break event.
 *
 * Retail __vt__Q22cf23CVS_THREAD_VISION_BREAK = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x28. 0x20 holds the voice owner, 0x24 the phase counter.
 */
class CVS_THREAD_VISION_BREAK : public CVS_THREAD {
public:
    CVS_THREAD_VISION_BREAK(cf::CfObjectActor* handle, int param)
        : mOwnerActor(handle), mPhase(param) {}

    static CVS_THREAD_VISION_BREAK* create(cf::CfObjectActor* handle, int param);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void dispatchPlayback();
    void tryRunSlotAction();

    cf::CfObjectActor* mOwnerActor;   // 0x20: voice owner actor (battle-lock check, voice target)
    s32 mPhase;                       // 0x24: phase counter / state selector (>= 3 selects late-phase voice table)
};

} // namespace cf

// Direct-play request (defined after the thread class in this TU): plays a
// line without creating a thread node, so it always returns NULL.
cf::CVS_THREAD* VisBreak_AllocVoiceHandle();
