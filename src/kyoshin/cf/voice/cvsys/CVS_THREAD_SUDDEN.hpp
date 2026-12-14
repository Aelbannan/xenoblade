#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_SUDDEN - voice thread for "sudden" audio events.
 *
 * Retail __vt__Q22cf17CVS_THREAD_SUDDEN = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override), IsReleasable,
 * PlayVoice (override)}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x24 (a single voice-handle slot at 0x20).
 */
class CVS_THREAD_SUDDEN : public CVS_THREAD {
public:
    CVS_THREAD_SUDDEN() : mVoiceHandle(NULL) {}

    static CVS_THREAD_SUDDEN* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);
    virtual int GetPriority();

    void clearIdleSlot();

    cf::CfObjectActor* mVoiceHandle;  // 0x20: voice handle (actor whose voice plays; cleared on detach/idle)
};

} // namespace cf
