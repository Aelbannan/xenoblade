#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"

namespace cf {

// Voice thread for the lines when a member encourages another one ("hage" is short for the Japanese hagemasu, name-guess):
// the one who encourages speaks, then the other one answers.
class CVS_THREAD_HAGE : public CVS_THREAD {
public:
    CVS_THREAD_HAGE(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer)
        : mSpeaker(speaker), mAnswerer(answerer) {}

    static CVS_THREAD_HAGE* create(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer);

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
