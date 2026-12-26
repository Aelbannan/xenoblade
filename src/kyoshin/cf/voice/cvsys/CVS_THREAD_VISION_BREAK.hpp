#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/util/reslist.hpp"

namespace cf {

// Voice thread for the line of the one who averted a vision.
class CVS_THREAD_VISION_BREAK : public CVS_THREAD {
public:
    CVS_THREAD_VISION_BREAK(cf::CfObjectActor* handle, int degree)
        : mSpeaker(handle), mDegree(degree) {}

    static CVS_THREAD_VISION_BREAK* create(cf::CfObjectActor* handle, int degree);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void waitEnd();

    cf::CfObjectActor* mSpeaker;  // 0x20
    s32 mDegree;  // 0x24 how well the vision was averted, see CVision
};

} // namespace cf

// Plays a line without a thread, always returns nullptr. name-guess
cf::CVS_THREAD* playVisionStartVoice();

extern s16 sVisionBreakHighVoiceIds[4];
extern s16 sVisionBreakVoiceIds[4];
