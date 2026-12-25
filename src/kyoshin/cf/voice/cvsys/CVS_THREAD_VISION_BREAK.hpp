#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/util/reslist.hpp"

namespace cf {

// Voice thread for the lines when a vision is broken: 0x20 is the speaker, 0x24 the
// step.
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

// Plays a line without creating a thread, so it always returns NULL.
cf::CVS_THREAD* playVisionBreakVoice();

// Voice-ID tables indexed by mtRand(3) (halfword entries).
extern s16 visionBreakLateVoiceIds[4]; // Voice IDs for mPhase >= 3 phase
extern s16 visionBreakEarlyVoiceIds[4]; // Voice IDs for mPhase < 3 phase
