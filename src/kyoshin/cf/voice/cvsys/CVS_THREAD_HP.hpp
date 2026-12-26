#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines about a change of HP.
class CVS_THREAD_HP : public CVS_THREAD {
public:
    CVS_THREAD_HP(cf::CfObjectActor* handle, int voiceId)
        : mVoiceHandle(handle), mVoiceId(voiceId) {}

    static CVS_THREAD_HP* create(cf::CfObjectActor* handle, int change);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void advancePlay();
    void playChange();
    void notifyComplete();

    cf::CfObjectActor* mVoiceHandle;  // 0x20: voice handle (actor whose voice plays; cleared on detach)
    int mVoiceId;                     // 0x24: voice ID for HP-change playback
};

} // namespace cf

// Both play a line directly and always return null, so the callers have no thread to add.
cf::CVS_THREAD* playPlayerHpVoice(cf::CfObjectActor* handle);
cf::CVS_THREAD* playHpVoice(cf::CfObjectActor* handle);
