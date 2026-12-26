#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when the leader tells another member about a vision.
class CVS_THREAD_VISION_TELL : public CVS_THREAD {
public:
    CVS_THREAD_VISION_TELL(cf::CfObjectActor* teller, cf::CfObjectActor* target)
        : mSpeaker(teller), mAnswerer(target) {}

    static CVS_THREAD_VISION_TELL* create(cf::CfObjectActor* teller, cf::CfObjectActor* target);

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

extern s16 sVisionTellAnswerVoiceIds[4];
extern s16 sVisionTellGuestAnswerVoiceIds[4];
