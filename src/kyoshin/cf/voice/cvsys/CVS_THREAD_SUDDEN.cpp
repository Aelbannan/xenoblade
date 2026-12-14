// cf::CVS_THREAD_SUDDEN: voice thread for "sudden" audio events.
// Retail .text order: create, clearIdleSlot, DetachThreadVoice, PlayVoice,
// GetPriority. The vtable, RTTI and state PMF constant are emitted by the
// compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_SUDDEN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

namespace cf {

// us-802ab338
// Factory: reserve the priority slot, placement-construct the thread in the
// voice arena, then install the first voice-event handler.
CVS_THREAD_SUDDEN* CVS_THREAD_SUDDEN::create() {
    if (CCharVoiceMan_DispatchById(1, 0) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_SUDDEN));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_SUDDEN* self = new (mem) CVS_THREAD_SUDDEN();
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_SUDDEN::clearIdleSlot);
    return self;
}

// us-802ab400 (SuddenVxClearIdleSlot)
// If no active voice, clear the handle slot.
void CVS_THREAD_SUDDEN::clearIdleSlot() {
    if (IsThreadVoiceActive(this) == 0) {
        mVoiceHandle = NULL;
    }
}

// us-802ab43c (SuddenVxRemoveVoice)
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

// us-802ab494 (SuddenVxPlayVoice)
// Play a voice: stop the active one first, store the voice's owner (the
// cf::CfObjectActor embedding it at +0x3E9C) in the slot, then request playback
// through the owner's embedded voice.
int CVS_THREAD_SUDDEN::PlayVoice(cf::CfObjectMove* voice, int voiceId) {
    if (IsThreadVoiceActive(this) != 0) {
        StopThreadVoice(this);
    }

    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    mVoiceHandle = handle;

    cf::CfObjectMove* embedded = handle;
    return TryRequestVoice(this, embedded, voiceId);
}

// us-802ab514 (SuddenVx_GetBufferSizeValue)
int CVS_THREAD_SUDDEN::GetPriority() {
    return 1;
}

} // namespace cf
