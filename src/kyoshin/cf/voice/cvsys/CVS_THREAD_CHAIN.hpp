#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines of a chain attack.
class CVS_THREAD_CHAIN : public CVS_THREAD {
public:
    CVS_THREAD_CHAIN() : mSpeaker(nullptr) {}

    static CVS_THREAD_CHAIN* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);
    virtual int GetPriority();

    void forgetSpeaker();

    cf::CfObjectActor* mSpeaker;  // 0x20
};

} // namespace cf

// Plays a line without a thread, always returns nullptr. name-guess
cf::CVS_THREAD* playHitVoice(cf::CfObjectActor* handle, int heavy);
cf::CVS_THREAD* playDeathVoice(cf::CfObjectActor* handle, int flag);
