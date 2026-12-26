#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when a party member is low on HP.
class CVS_THREAD_HP : public CVS_THREAD {
public:
    CVS_THREAD_HP(cf::CfObjectActor* handle, int voiceId)
        : mSpeaker(handle), mVoiceId(voiceId) {}

    static CVS_THREAD_HP* create(cf::CfObjectActor* handle, int change);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void answer();
    void waitEnd();

    cf::CfObjectActor* mSpeaker;  // 0x20
    int mVoiceId;  // 0x24 the line of mSpeaker
};

} // namespace cf

// These play a line without a thread and always return nullptr. name-guess
cf::CVS_THREAD* playJumpVoice(cf::CfObjectActor* handle);
cf::CVS_THREAD* playLevelUpVoice(cf::CfObjectActor* handle);
