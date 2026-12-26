// Voice thread for the lines about sudden events.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_SUDDEN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// The thread only waits; its owner gives it the lines with CCharVoiceMan::playVoice and ends it with
// CCharVoiceMan::endVoice.
CVS_THREAD_SUDDEN* CVS_THREAD_SUDDEN::create() {
    if (CCharVoiceMan::claimChannel(1, 0) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_SUDDEN));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_SUDDEN* thread = new (mem) CVS_THREAD_SUDDEN();
    thread->mState = static_cast<State>(
        &CVS_THREAD_SUDDEN::forgetSpeaker);
    return thread;
}

void CVS_THREAD_SUDDEN::forgetSpeaker() {
    if (!isThreadVoiceActive()) {
        mSpeaker = nullptr;
    }
}

void CVS_THREAD_SUDDEN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    if (mSpeaker == voice) {
        mSpeaker = nullptr;
    }
}

int CVS_THREAD_SUDDEN::PlayVoice(cf::CfObjectMove* voice, int voiceId) {
    if (isThreadVoiceActive()) {
        stopThreadVoice();
    }

    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    mSpeaker = handle;

    return tryRequestVoice(handle, voiceId);
}

int CVS_THREAD_SUDDEN::GetPriority() {
    return 1;
}

} // namespace cf
