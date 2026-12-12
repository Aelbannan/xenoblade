// cf::CVS_THREAD_REVIVE: voice thread variant for revival/healing audio.
// Retail .text order: create, playSlot1, playSlot2, onComplete,
// DetachThreadVoice, GetPriority, ReviveVxInitVoice6E, ReviveVxInitVoice3C.
// The vtable, RTTI and state PMF constants are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_REVIVE.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

int HpVoice_ValidIter(int iter);

namespace cf {

// us-802aae00
// Factory for CVS_THREAD_REVIVE. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_REVIVE* CVS_THREAD_REVIVE::create(CVoiceHandle* owner1, CVoiceHandle* owner2) {
    if (!(owner1->field_0x3F00 & 2)) return NULL;
    if (!(owner2->field_0x3F00 & 2)) return NULL;

    if (CCharVoiceMan_DispatchById(0xE6, 1) == NULL) return NULL;

    u8* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_REVIVE));
    if (mem == NULL) return NULL;

    CVS_THREAD_REVIVE* thread = new (mem) CVS_THREAD_REVIVE(owner1, owner2);
    thread->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_REVIVE::playSlot1);
    return thread;
}

// us-802aaf08 (ReviveVxPlaySlot1)
// Advance/play function. Copies init data from lbl_eu_80539CA4, then if both
// voice slots are populated and slot 1 is inactive, plays a state-based voice
// (slot-2 iterator + 0x204) or a fallback voice (0x21E) depending on iterator
// validity, slot conflict, and a random gate.
void CVS_THREAD_REVIVE::playSlot1() {
    CVS_THREAD_REVIVE* thread = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_REVIVE::playSlot2);
    CVoiceHandle* handle20 = thread->field_0x20;

    // Both voice slots must be populated
    if (handle20 == NULL) return;
    if (thread->field_0x24 == NULL) return;

    // Slot-1 owner must be voice-idle (CActorParam +0x2BC)
    if (((cf::CActorParam*)handle20)->CActorParam_isBattleLocked() != 0) return;

    // Get voice iterator from slot 2 handle
    int iter = HpVoice_MapSubState(thread->field_0x24);

    if (HpVoice_ValidIter(iter) != 0 &&
        HpVoice_CheckPair26((CVoiceHandleState*)thread->field_0x20, (CVoiceHandleState*)thread->field_0x24) == 0 &&
        ml::math::mtRand(2) != 0) {
        // Valid state -- play the state-specific voice (iter + 0x204)
        CVoiceHandle* tmpHandle = thread->field_0x20;
        CCharVoice* voicePtr = (CCharVoice*)tmpHandle;
        if (tmpHandle != NULL) {
            voicePtr = &tmpHandle->voice;
        }
        if (TryRequestVoice(thread, voicePtr, iter + 0x204) == 0) {
            thread->PlayThreadVoice();
        }
    } else {
        // Fallback voice 0x21E
        CVoiceHandle* tmpHandle = thread->field_0x20;
        CCharVoice* voicePtr = (CCharVoice*)tmpHandle;
        if (tmpHandle != NULL) {
            voicePtr = &tmpHandle->voice;
        }
        if (TryRequestVoice(thread, voicePtr, 0x21E) == 0) {
            thread->PlayThreadVoice();
        }
    }
}

// us-802ab038 (ReviveVxPlaySlot2)
// Advance/play function for voice slot 2 (field_0x24). Copies init data from
// lbl_eu_80539CB0, checks the slot-2 status count (CActorParam +0x308);
// if >= 3 plays 0x711, otherwise a random voice (0x714 when mtRand==0, else
// 0x710).
void CVS_THREAD_REVIVE::playSlot2() {
    CVS_THREAD_REVIVE* thread = this;
    if (IsThreadVoiceActive(thread) != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_REVIVE::onComplete);
    CVoiceHandle* handle24 = thread->field_0x24;

    if (handle24 != NULL) {
        // Status-count check (CActorParam +0x308).
        if (((cf::CActorParam*)handle24)->CActorParam_getStatusCount() >= 3) {
            // High state -- play 0x711
            CVoiceHandle* tmpHandle = thread->field_0x24;
            CCharVoice* voicePtr = (CCharVoice*)tmpHandle;
            if (tmpHandle != NULL) {
                voicePtr = &tmpHandle->voice;
            }
            if (TryRequestVoice(thread, voicePtr, 0x711) == 0) {
                thread->PlayThreadVoice();
            }
        } else {
            // Low state -- play weighted random voice
            int voiceId = ml::math::mtRand(2) != 0 ? 0x710 : 0x714;
            CVoiceHandle* tmpHandle = thread->field_0x24;
            CCharVoice* voicePtr = (CCharVoice*)tmpHandle;
            if (tmpHandle != NULL) {
                voicePtr = &tmpHandle->voice;
            }
            if (TryRequestVoice(thread, voicePtr, voiceId) == 0) {
                thread->PlayThreadVoice();
            }
        }
    }
}

// us-802ab134 (ReviveVxOnComplete)
// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_REVIVE::onComplete() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802ab17c (ReviveVxRemoveVoice)
// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_REVIVE::DetachThreadVoice(CCharVoice* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    CVoiceHandle* handle = field_0x20;
    CCharVoice* embedded = (CCharVoice*)handle;
    if (handle != NULL) {
        embedded = &handle->voice;
    }
    if (embedded == voice) {
        field_0x20 = NULL;
    }

    handle = field_0x24;
    embedded = (CCharVoice*)handle;
    if (handle != NULL) {
        embedded = &handle->voice;
    }
    if (embedded == voice) {
        field_0x24 = NULL;
    }
}

// us-802ab1f4 (blank1)
// Priority of a revive thread (also the size reserved by create()).
int CVS_THREAD_REVIVE::GetPriority() {
    return 0xE6;
}

} // namespace cf

// us-802ab1fc (ReviveVxInitVoice6E)
// Voice-ID init helper: if the handle is active-gated, allocate a 0x6E-byte
// handle buffer, then play voice (arg + 0x1005) via RequestVoicePlayback.
extern "C" int ReviveVxInitVoice6E(CVoiceHandle* handle, int arg) {
    // Handle must have its 0x3F00 field's bit 1 set
    if (!(handle->field_0x3F00 & 2)) return 0;

    // Handle must be voice-idle (CActorParam +0x2BC)
    if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() != 0) return 0;

    // Allocate voice-handle buffer (0x6E bytes)
    if (CCharVoiceMan_DispatchById(0x6E, 1) == NULL) return 0;

    cf::CCharVoice* voicePtr = (cf::CCharVoice*)handle;
    if (handle != NULL) {
        voicePtr = &handle->voice;
    }
    RequestVoicePlayback(voicePtr, arg + 0x1005, 0x6E);
    return 0;
}

// us-802ab2a0 (ReviveVxInitVoice3C)
// Voice-ID init helper: if the handle is active-gated, allocate a 0x3C-byte
// handle buffer, then play voice 0x100E via RequestVoicePlayback.
extern "C" int ReviveVxInitVoice3C(CVoiceHandle* handle) {
    // Handle must have its 0x3F00 field's bit 1 set
    if (!(handle->field_0x3F00 & 2)) return 0;

    // Handle must be voice-idle (CActorParam +0x2BC)
    if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() != 0) return 0;

    // Allocate voice-handle buffer (0x3C bytes)
    if (CCharVoiceMan_DispatchById(0x3C, 1) == NULL) return 0;

    cf::CCharVoice* voicePtr = (cf::CCharVoice*)handle;
    if (handle != NULL) {
        voicePtr = &handle->voice;
    }
    RequestVoicePlayback(voicePtr, 0x100E, 0x3C);
    return 0;
}