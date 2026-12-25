#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines about sudden events.
class CVS_THREAD_SUDDEN : public CVS_THREAD {
public:
    CVS_THREAD_SUDDEN() : mVoiceHandle(nullptr) {}

    static CVS_THREAD_SUDDEN* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);
    virtual int GetPriority();

    void clearIdleSlot();

    cf::CfObjectActor* mVoiceHandle;  // 0x20: voice handle (actor whose voice plays; cleared on detach/idle)
};

} // namespace cf
