#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines about the party answerer.
class CVS_THREAD_PARTY_GAGE : public CVS_THREAD {
public:
    CVS_THREAD_PARTY_GAGE(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer, u32 level)
        : mSpeaker(speaker), mAnswerer(answerer), mLevel(level) {}

    static CVS_THREAD_PARTY_GAGE* create(int value, int oldValue);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void answer();
    void waitEnd();

    cf::CfObjectActor* mSpeaker;   // 0x20
    cf::CfObjectActor* mAnswerer;  // 0x24
    u32 mLevel;                    // 0x28 a Level

    // How many parts of the gauge are full.
    enum Level {
        LEVEL_1 = 0,
        LEVEL_2 = 1,
        LEVEL_FULL = 2
    };
};

} // namespace cf

// Plays a line without a thread, always returns nullptr. name-guess
cf::CVS_THREAD* playGuardedVoice(cf::CfObjectActor* handle);
