// CVS_THREAD_FAINT: Voice thread for the "faint" status effect.
// Retail .text order: create, advanceSlot1, advanceSlot2, onPlaybackComplete,
// DetachThreadVoice, GetPriority, then the owner-level playFaintVoice. The
// vtable, RTTI and state PMF constants are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_FAINT.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_CHAIN.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"

// TU-local helper declarations (moved from CVS_THREAD_FAINT.hpp).
extern "C" int playFaintVoice(CVoiceHandle* handle);

namespace cf {

// us-802a91dc
// Factory for CVS_THREAD_FAINT. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_FAINT* CVS_THREAD_FAINT::create(CVoiceHandle* owner1, CVoiceHandle* owner2) {
    if (!(owner1->field_0x3F00 & 2)) return NULL;
    if (!(owner2->field_0x3F00 & 2)) return NULL;

    if (CCharVoiceMan_DispatchById(0xF0, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_FAINT));
    if (mem == NULL) return NULL;

    CVS_THREAD_FAINT* thread = new (mem) CVS_THREAD_FAINT(owner1, owner2);
    thread->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_FAINT::advanceSlot1);
    return thread;
}

// us-802a92e4 (advanceFaintSlot1)
// Advance/play function for voice slot 1 (field_0x20).
// Installs advanceSlot2 as the next handler, checks if
// the voice is still active (vtable method at offset 0x2BC), and if
// inactive, plays a random voice ID (mtRand(2) + 0x709).
void CVS_THREAD_FAINT::advanceSlot1() {
    CVS_THREAD_FAINT* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_FAINT::advanceSlot2);

    CVoiceHandle* handle20 = self->slot1;
    if (handle20 != NULL) {
        // Is-active check: CActorParam_isBattleLocked (vtable +0x2BC) on
        // the handle's actor.
        if (((cf::CActorParam*)handle20)->CActorParam_isBattleLocked() == 0) {
            // Voice is not active -- try to play a random faint voice.
            handle20 = self->slot1;
            CCharVoice* voicePtr = (CCharVoice*)handle20;
            if (handle20 != NULL) {
                voicePtr = &handle20->voice;
            }
            if (TryRequestVoice(self, voicePtr, ml::math::mtRand(2) + 0x709) == 0) {
                self->PlayThreadVoice();
            }
        }
    }
}

// us-802a93a0 (advanceFaintSlot2)
// Advance/play function for voice slot 2 (field_0x24).
// Installs onPlaybackComplete as the next handler, checks if
// the voice is still active, and if inactive, plays a voice ID chosen by
// mtRand(2): 0x712 when rand==0, otherwise 0x70B.
void CVS_THREAD_FAINT::advanceSlot2() {
    CVS_THREAD_FAINT* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_FAINT::onPlaybackComplete);

    CVoiceHandle* handle24 = self->slot2;
    if (handle24 != NULL) {
        // Is-active check: CActorParam_isBattleLocked (vtable +0x2BC) on
        // the handle's actor.
        if (((cf::CActorParam*)handle24)->CActorParam_isBattleLocked() == 0) {
            // Voice is not active -- play a weighted random voice.
            // Retail computes the random voice ID first, then reloads the
            // slot handle so it is NOT live across the mtRand call.
            int voiceId = ml::math::mtRand(2) != 0 ? 0x70B : 0x712;
            handle24 = self->slot2;
            CCharVoice* voicePtr = (CCharVoice*)handle24;
            if (handle24 != NULL) {
                voicePtr = &handle24->voice;
            }
            if (TryRequestVoice(self, voicePtr, voiceId) == 0) {
                self->PlayThreadVoice();
            }
        }
    }
}

// us-802a9460 (triggerFaintPlayback)
// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_FAINT::onPlaybackComplete() {
    CVS_THREAD_FAINT* self = this;
    if (IsThreadVoiceActive(self) == 0) {
        self->PlayThreadVoice();
    }
}

// us-802a94a8 (removeFaintVoice)
// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_FAINT::DetachThreadVoice(CCharVoice* voicePtr) {
    CVS_THREAD_FAINT* self = this;
    CVS_THREAD::DetachThreadVoice(voicePtr);

    // Slot 1 (0x20): load handle, bias to its embedded CCharVoice if non-null,
    // and clear the slot when it references the removed voice.
    CVoiceHandle* handle = self->slot1;
    CCharVoice* biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->slot1 = NULL;
    }

    // Slot 2 (0x24): same pattern.
    handle = self->slot2;
    biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->slot2 = NULL;
    }
}

// us-802a9520
int CVS_THREAD_FAINT::GetPriority() {
    return 0xF0;
}

} // namespace cf

// us-802a9528 (playFaintVoice)
// Owner-level voice play: requires factory flags set, allocates a throwaway
// handle, bails if the owner voice is already the current one (0xA), and
// otherwise plays the 0x2BF line.
extern "C" int playFaintVoice(CVoiceHandle* handle) {
    if (!(handle->field_0x3F00 & 2)) return 0;
    if (CCharVoiceMan_DispatchById(0xa, 1) == NULL) return 0;
    if (func_800BE8F4(&handle->voice) == 0xa) return 0;

    cf::CCharVoice* voice = (cf::CCharVoice*)handle;
    if (handle != NULL) {
        voice = &handle->voice;
    }
    RequestVoicePlayback(voice, 0x2bf, 0xa);
    return 0;
}
