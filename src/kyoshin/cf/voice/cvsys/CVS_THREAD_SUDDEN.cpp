// cf::CVS_THREAD_SUDDEN: voice thread for "sudden" audio events.
// Retail .text order: create, clearIdleSlot, DetachThreadVoice, PlayVoice,
// GetPriority. The vtable, RTTI and state PMF constant are emitted by the
// compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_SUDDEN.hpp"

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
        field_0x20 = NULL;
    }
}

// us-802ab43c (SuddenVxRemoveVoice)
// Detach a voice: run the base detach, then clear the slot if its owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_SUDDEN::DetachThreadVoice(CCharVoice* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    CVoiceHandle* handle = field_0x20;
    CCharVoice* embedded = (CCharVoice*)handle;
    if (handle != NULL) {
        embedded = &handle->voice;
    }
    if (embedded == voice) {
        field_0x20 = NULL;
    }
}

// us-802ab494 (SuddenVxPlayVoice)
// Play a voice: stop the active one first, store the voice's owner (the
// CVoiceHandle embedding it at +0x3E9C) in the slot, then request playback
// through the owner's embedded voice.
int CVS_THREAD_SUDDEN::PlayVoice(CCharVoice* voice, int voiceId) {
    if (IsThreadVoiceActive(this) != 0) {
        StopThreadVoice(this);
    }

    CVoiceHandle* handle = (CVoiceHandle*)voice;
    if (voice != NULL) {
        handle = (CVoiceHandle*)((char*)voice - 0x3E9C);
    }
    field_0x20 = handle;

    CCharVoice* embedded = (CCharVoice*)handle;
    if (handle != NULL) {
        embedded = &handle->voice;
    }
    return TryRequestVoice(this, embedded, voiceId);
}

// us-802ab514 (SuddenVx_GetBufferSizeValue)
int CVS_THREAD_SUDDEN::GetPriority() {
    return 1;
}

} // namespace cf
