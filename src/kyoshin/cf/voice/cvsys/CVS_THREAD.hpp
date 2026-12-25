#pragma once

#include <types.h>
#include "kyoshin/cf/voice/CCharVoice.hpp"
namespace cf {
class CfObjectMove;
class CfObjectActor;
}
#include <new>

// ── Helper types for voice-ID selector functions ──────────────────────────

namespace cf {

class CCharVoice;

// Base of all character voice threads: a node of the voice list of CCharVoiceMan with
// a state function that runs every frame. The member names are guesses.
class CVS_THREAD {
public:
    // 0x00-0x0B: installed voice-event handler ptmf. Subclasses install
    // their own state handlers here.
    typedef void (CVS_THREAD::*State)();
    State mState;
    CVS_THREAD* mNext;          // 0x0C  CCharVoiceMan node list (ctor zeroes it)
    cf::CfObjectMove* mTarget;        // 0x10  playing voice (released by DetachThreadVoice)
    s32 mTargetSub;             // 0x14
    u32 mId;                    // 0x18  CCharVoiceMan::makeVoiceEventId(...)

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

    virtual void PlayThreadVoice();                          // +0x08  CVS_THREAD.cpp
    virtual void DetachThreadVoice(cf::CfObjectMove* voice);       // +0x0C  CVS_THREAD.cpp
    // Slot +0x10: each create() passes this class's value to
    // CCharVoiceMan::dispatchById, which compares it against the live nodes.
    virtual int GetPriority() = 0;                           // +0x10  pure
    virtual bool IsReleasable();                             // +0x14  CCharVoiceMan.cpp
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);   // +0x18  CCharVoiceMan.cpp

    // Node sweep entry point: invokes each voice-event node's stored handler.
    void runHandler();
    int tryRequestVoice(CfObjectMove* voice, int voiceId);
    void stopThreadVoice();
    void releaseThreadVoice();
    int isThreadVoiceActive();
};

} // namespace cf

int  RequestVoicePlayback(cf::CfObjectMove* voice, int voiceId, int priority);


// Direct-play requests (CVS_THREAD.cpp): play a line without creating a
// thread node, so they always return NULL.
cf::CVS_THREAD* FindThreadVoiceNode(cf::CfObjectActor* actor);
cf::CVS_THREAD* PlayRandomVoice(cf::CfObjectActor* actor);


// Equipment-category table lookup + category check used by CheckEquipVoiceTarget.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
