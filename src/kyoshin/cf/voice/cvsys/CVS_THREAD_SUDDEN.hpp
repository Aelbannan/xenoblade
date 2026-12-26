#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines of a sudden heart-to-heart in battle (CSuddenCommu).
class CVS_THREAD_SUDDEN : public CVS_THREAD {
public:
    CVS_THREAD_SUDDEN() : mSpeaker(nullptr) {}

    static CVS_THREAD_SUDDEN* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);
    virtual int GetPriority();

    void forgetSpeaker();

    cf::CfObjectActor* mSpeaker;  // 0x20
};

} // namespace cf
