#pragma once

#include <types.h>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when a member helps up another one who was knocked down:
// the helper speaks, then the one who was helped answers.
class CVS_THREAD_DOWN : public CVS_THREAD {
public:
    CVS_THREAD_DOWN(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer)
        : mSpeaker(speaker), mAnswerer(answerer) {}

    static CVS_THREAD_DOWN* create(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void answer();
    void waitEnd();

    cf::CfObjectActor* mSpeaker;  // 0x20
    cf::CfObjectActor* mAnswerer;  // 0x24
};

} // namespace cf
