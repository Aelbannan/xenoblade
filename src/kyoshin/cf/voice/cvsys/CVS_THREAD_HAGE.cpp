// CVS_THREAD_HAGE: Voice thread variant for "Hage" (bald/bare) audio.
// Retail .text order: create, advanceSlot1, advanceSlot2, onComplete,
// DetachThreadVoice, GetPriority. The vtable, RTTI and state PMF constants
// are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

namespace cf {

// us-802a95b8
// Factory for CVS_THREAD_HAGE. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_HAGE* CVS_THREAD_HAGE::create(CVoiceHandle* owner1, CVoiceHandle* owner2) {
    if (!(owner1->field_0x3F00 & 2)) return NULL;
    if (!(owner2->field_0x3F00 & 2)) return NULL;

    if (CCharVoiceMan_DispatchById(0xF0, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_HAGE));
    if (mem == NULL) return NULL;

    CVS_THREAD_HAGE* self = new (mem) CVS_THREAD_HAGE(owner1, owner2);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HAGE::advanceSlot1);
    return self;
}

// us-802a96c0 (HageAdvanceSlot1)
// Advance/play function for voice slot 1 (field_0x20). Uses a weighted
// random selection: mtRand(4) picks between three specific voice IDs
// (0xC24, 0xC25, 0xC26) or a dynamic ID based on the slot 2 iterator
// (iter + 0xC1C) if the iterator check and slot conflict check both pass.
// Retries until a voice ID is selected, then plays via TryRequestVoice.
void CVS_THREAD_HAGE::advanceSlot1() {
    CVS_THREAD_HAGE* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HAGE::advanceSlot2);
    CVoiceHandle* handle = self->field_0x20;

    // Both slots must be populated (slot 2 is re-read from memory here)
    if (handle == NULL) return;
    if (self->field_0x24 == NULL) return;

    // Voice idle check: real CActorParam slot 138 (vtable 0x2BC).
    if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() != 0) return;

    // Get voice iterator from slot 2 handle
    int iter = HpVoice_MapSubState(self->field_0x24);
    int voiceId = -1;

    // Loop until a voice ID is selected
    while (voiceId == -1) {
        int roll = ml::math::mtRand(4);
        // Default listed first so MWCC lays it out inline after the compare
        // chain, with the constant-ID cases as forward branches (retail).
        switch (roll) {
        default: // 0 -- dynamic selection: iterator must pass its check and
                 // the two slots must not conflict, otherwise retry.
            if (HpVoice_ValidIter(iter) != 0 &&
                HpVoice_CheckPair26((CVoiceHandleState*)self->field_0x20, (CVoiceHandleState*)self->field_0x24) == 0) {
                voiceId = iter + 0xC1C;
            }
            break;
        case 1:
            voiceId = 0xC24;
            break;
        case 2:
            voiceId = 0xC25;
            break;
        case 3:
            voiceId = 0xC26;
            break;
        }
    }

    // Try to play the selected voice on slot 1's embedded CCharVoice
    // (conditional bias pattern, no else branch).
    CVoiceHandle* playHandle = self->field_0x20;
    CCharVoice* voicePtr = (CCharVoice*)playHandle;
    if (playHandle != NULL) {
        voicePtr = &playHandle->voice;
    }
    if (TryRequestVoice(self, voicePtr, voiceId) == 0) {
        // Playback failed -- call completion callback
        self->PlayThreadVoice();
    }
}

// us-802a97fc (HageAdvanceSlot2)
// Advance/play function for voice slot 2 (field_0x24).
// Installs onComplete as the next handler, checks if
// the voice is still active (CActorParam slot 138 at 0x2BC), and if
// inactive, plays a random voice ID (mtRand(2) + 0xC27).
void CVS_THREAD_HAGE::advanceSlot2() {
    CVS_THREAD_HAGE* self = this;
    if (IsThreadVoiceActive(self) == 0) {
        mState = static_cast<void (CVS_THREAD::*)()>(
            &CVS_THREAD_HAGE::onComplete);
        CVoiceHandle* handle = self->field_0x24;

        if (handle != NULL) {
            // Voice idle check: real CActorParam slot 138 (vtable 0x2BC).
            if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() == 0) {
                // Voice is not active -- try to play a random voice
                // Use conditional bias pattern to match retail (no else branch)
                CVoiceHandle* tmpHandle = self->field_0x24;
                CCharVoice* voicePtr = (CCharVoice*)tmpHandle;
                if (tmpHandle != NULL) {
                    voicePtr = &tmpHandle->voice;
                }
                int voiceId = ml::math::mtRand(2);
                voiceId += 0xC27;
                if (TryRequestVoice(self, voicePtr, voiceId) == 0) {
                    // Playback failed -- call completion callback
                    self->PlayThreadVoice();
                }
            }
        }
    }
}

// us-802a98c0 (HageVxOnComplete)
// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_HAGE::onComplete() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802a9908 (HageRemoveVoice)
// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_HAGE::DetachThreadVoice(CCharVoice* voicePtr) {
    CVS_THREAD_HAGE* self = this;
    CVS_THREAD::DetachThreadVoice(voicePtr);

    // Slot 0x20: load handle, bias if non-null, compare with voicePtr
    CVoiceHandle* handle = self->field_0x20;
    CCharVoice* biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->field_0x20 = NULL;
    }

    // Slot 0x24: same pattern
    handle = self->field_0x24;
    biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->field_0x24 = NULL;
    }
}

// us-802a9980
int CVS_THREAD_HAGE::GetPriority() {
    return 0xF0;
}

} // namespace cf
