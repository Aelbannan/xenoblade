#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

#include "kyoshin/cf/object/CActorParam.hpp"
namespace cf {

// Voice thread for the lines when the tension rises.
class CVS_THREAD_TENSION_UP : public CVS_THREAD {
public:
    CVS_THREAD_TENSION_UP(cf::CfObjectActor* speaker, int tensionLevel)
        : mSpeaker(speaker), mTensionLevel(tensionLevel), mIsHighLine(0) {}

    static CVS_THREAD_TENSION_UP* create(cf::CfObjectActor* speaker, int tensionLevel);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void answer();
    void waitEnd();

    cf::CfObjectActor* mSpeaker;  // 0x20
    s32 mTensionLevel;  // 0x24 TENSION_HIGH or TENSION_HIGHEST
    u8 mIsHighLine;  // 0x28 the speaker said the line for high tension
};

} // namespace cf
