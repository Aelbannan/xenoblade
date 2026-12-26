#pragma once

#include <types.h>
#include "kyoshin/cf/voice/CCharVoice.hpp"
namespace cf {
class CfObjectMove;
class CfObjectActor;
}
#include <new>

namespace cf {

// Base of all character voice threads: a node of the voice list of CCharVoiceMan with
// a state function that runs every frame. The member names are guesses.
class CVS_THREAD {
public:
    typedef void (CVS_THREAD::*State)();
    State mState;               // 0x00  the current step, runs every frame
    CVS_THREAD* mNext;  // 0x0C the next thread in the list of CCharVoiceMan
    cf::CfObjectMove* mPlayingActor;  // 0x10 who speaks now, or null
    s32 mPlayingVoiceId;  // 0x14 the line he speaks, or -1
    u32 mId;  // 0x18 see CCharVoiceMan::makeVoiceEventId

    CVS_THREAD();                                            // CVS_THREAD.cpp

    // State of an idle thread.
    void voiceNoop();

    // name-guess: whether the thread has a state other than the idle one.
    bool isActive() const {
        bool active = false;
        if (mState != &CVS_THREAD::voiceNoop && mState)
            active = true;
        return active;
    }

    virtual void EndThread();                          // +0x08  CVS_THREAD.cpp
    virtual void DetachThreadVoice(cf::CfObjectMove* voice);       // +0x0C  CVS_THREAD.cpp
    // The lower number goes first, see CCharVoiceMan::claimChannel.
    virtual int GetPriority() = 0;                           // +0x10  pure
    virtual bool IsReleasable();                             // +0x14  CCharVoiceMan.cpp
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);   // +0x18  CCharVoiceMan.cpp

    // Runs the current step.
    void runHandler();
    int tryRequestVoice(CfObjectMove* voice, int voiceId);
    void stopThreadVoice();
    void releaseThreadVoice();
    bool isThreadVoiceActive();
};

} // namespace cf

// Plays a line without a thread.
int  RequestVoicePlayback(cf::CfObjectMove* voice, int voiceId, int priority);

// These play a line without a thread and always return nullptr (BattleVoiceSelect.cpp). name-guess
cf::CVS_THREAD* playArtsVoice(cf::CfObjectActor* actor);
cf::CVS_THREAD* playAttackVoice(cf::CfObjectActor* actor);

