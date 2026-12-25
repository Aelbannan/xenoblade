// Voice thread for the lines about sudden events.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_SUDDEN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Factory: reserve the priority slot, placement-construct the thread in the
// voice arena, then install the first voice-event handler.
CVS_THREAD_SUDDEN* CVS_THREAD_SUDDEN::create() {
    if (CCharVoiceMan::dispatchById(1, 0) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_SUDDEN));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_SUDDEN* self = new (mem) CVS_THREAD_SUDDEN();
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_SUDDEN::clearIdleSlot);
    return self;
}

// If no active voice, clear the handle slot.
void CVS_THREAD_SUDDEN::clearIdleSlot() {
    if (isThreadVoiceActive() == 0) {
        mVoiceHandle = NULL;
    }
}

// Detach a voice: run the base detach, then clear the slot if its owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_SUDDEN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = mVoiceHandle;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        mVoiceHandle = NULL;
    }
}

// Play a voice: stop the active one first, store the voice's owner (the
// cf::CfObjectActor embedding it at +0x3E9C) in the slot, then request playback
// through the owner's embedded voice.
int CVS_THREAD_SUDDEN::PlayVoice(cf::CfObjectMove* voice, int voiceId) {
    if (isThreadVoiceActive() != 0) {
        stopThreadVoice();
    }

    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    mVoiceHandle = handle;

    cf::CfObjectMove* embedded = handle;
    return tryRequestVoice(embedded, voiceId);
}

int CVS_THREAD_SUDDEN::GetPriority() {
    return 1;
}

} // namespace cf
