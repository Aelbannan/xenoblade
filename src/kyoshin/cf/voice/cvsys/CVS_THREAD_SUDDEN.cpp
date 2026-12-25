// Voice thread for the lines about sudden events.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_SUDDEN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Factory: reserve the priority slot, placement-construct the thread in the
// voice arena, then install the first voice-event handler.
CVS_THREAD_SUDDEN* CVS_THREAD_SUDDEN::create() {
    if (CCharVoiceMan::dispatchById(1, 0) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_SUDDEN));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_SUDDEN* thread = new (mem) CVS_THREAD_SUDDEN();
    thread->mState = static_cast<State>(
        &CVS_THREAD_SUDDEN::clearIdleSlot);
    return thread;
}

// If no active voice, clear the handle slot.
void CVS_THREAD_SUDDEN::clearIdleSlot() {
    if (isThreadVoiceActive() == 0) {
        mVoiceHandle = nullptr;
    }
}

void CVS_THREAD_SUDDEN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    if (mVoiceHandle == voice) {
        mVoiceHandle = nullptr;
    }
}

int CVS_THREAD_SUDDEN::PlayVoice(cf::CfObjectMove* voice, int voiceId) {
    if (isThreadVoiceActive() != 0) {
        stopThreadVoice();
    }

    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    mVoiceHandle = handle;

    return tryRequestVoice(handle, voiceId);
}

int CVS_THREAD_SUDDEN::GetPriority() {
    return 1;
}

} // namespace cf
