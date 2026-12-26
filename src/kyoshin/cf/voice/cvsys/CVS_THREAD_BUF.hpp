#pragma once

#include <types.h>
#include <cstring>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf { struct CActorMove; }

// The lines that CVS_THREAD_BUF::create collects; the arrays are its own.
struct CVSPlayQueue {
    int fillLines(cf::CfObjectActor* target, cf::CfObjectActor* giver, cf::CActorMove* move);
    bool push(cf::CfObjectActor* speaker, int voiceId);
    cf::CfObjectActor** speakers;  // 0x0
    int*           voiceIds;      // 0x4
    int            count;      // 0x8
};


namespace cf {

// Voice thread for the lines when a member heals or strengthens another one: thanks, answers and remarks, each with its
// own speaker.
class CVS_THREAD_BUF : public CVS_THREAD {
public:
    CVS_THREAD_BUF(cf::CfObjectActor** speakers, int* voiceIds, int count) : mCurrent(0) {
        memcpy(mSpeakers, speakers, sizeof(mSpeakers));
        memcpy(mVoiceIds, voiceIds, sizeof(mVoiceIds));
        mLineCount = count;
    }

    static CVS_THREAD_BUF* create(cf::CfObjectActor* target, cf::CfObjectActor* giver, cf::CActorMove* move);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // The steps, values of mState. name-guess
    void speak();
    void next();

    cf::CfObjectActor* mSpeakers[3];  // 0x20
    int           mVoiceIds[3];  // 0x2C
    int           mLineCount;  // 0x38
    int           mCurrent;  // 0x3C
};

} // namespace cf
