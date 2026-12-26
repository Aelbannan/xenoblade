#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when a member is revived: the one who revives speaks, then the
// revived one answers.
class CVS_THREAD_REVIVE : public CVS_THREAD {
public:
    CVS_THREAD_REVIVE(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer)
        : mSpeaker(speaker), mAnswerer(answerer) {}

    static CVS_THREAD_REVIVE* create(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer);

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

// Plays a line without a thread, always returns nullptr. name-guess
cf::CVS_THREAD* playRandomArtsVoice(cf::CfObjectActor* handle, int result);
cf::CVS_THREAD* playItemVoice(cf::CfObjectActor* handle);
