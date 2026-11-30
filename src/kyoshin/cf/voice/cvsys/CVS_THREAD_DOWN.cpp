// cf::CVS_THREAD_DOWN: voice thread for the "Down" (knocked-down) status.
// Retail .text order: create, advanceSlot1, advanceSlot2, onComplete,
// DetachThreadVoice, GetPriority. The vtable, RTTI and state PMF constants
// are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_DOWN.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

// TU-local helper declarations (moved from CVS_THREAD_DOWN.hpp).
// vtable-access helper: exposes the CVoiceHandle vtable method at slot 175
// (offset 0x2BC, the is-active check) as a real virtual so MWCC emits the
// retail r12 dispatch (`lwz r12,0(rS); lwz r12,0x2bc(r12)`).  MWCC places
// declared slot P at vtable offset (P+2)*4 (2 implicit leading slots), so
// declared slot 173 lands at 0x2BC.
#define CVT_PAD4(n)  virtual void v##n##0(); virtual void v##n##1(); virtual void v##n##2(); virtual void v##n##3();
#define CVT_PAD8(n)  CVT_PAD4(n##0) CVT_PAD4(n##1)
#define CVT_PAD16(n) CVT_PAD8(n##0) CVT_PAD8(n##1)
#define CVT_PAD32(n) CVT_PAD16(n##0) CVT_PAD16(n##1)
#define CVT_PAD64(n) CVT_PAD32(n##0) CVT_PAD32(n##1)

struct CVS_THREAD_DOWN_Vtbl {
    CVT_PAD64(0)   // slots 0-63
    CVT_PAD64(1)   // slots 64-127
    CVT_PAD32(2)   // slots 128-159
    CVT_PAD8(3)    // slots 160-167
    CVT_PAD4(4)    // slots 168-171
    virtual void v172();              // slot 172
    virtual int isVoiceActive();      // slot 173 -> vtable offset 0x2BC
};

#undef CVT_PAD4
#undef CVT_PAD8
#undef CVT_PAD16
#undef CVT_PAD32
#undef CVT_PAD64

namespace cf {

// us-802a82bc
// Factory for CVS_THREAD_DOWN. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_DOWN* CVS_THREAD_DOWN::create(CVoiceHandle* owner1, CVoiceHandle* owner2) {
    if (!(owner1->field_0x3F00 & 2)) return NULL;
    if (!(owner2->field_0x3F00 & 2)) return NULL;

    if (CCharVoiceMan_DispatchById(0xF0, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_DOWN));
    if (mem == NULL) return NULL;

    CVS_THREAD_DOWN* self = new (mem) CVS_THREAD_DOWN(owner1, owner2);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_DOWN::advanceSlot1);
    return self;
}

// us-802a83c4 (downVoiceAdvanceSlot1)
// Advance/play function for voice slot 1 (field_0x20).
// Copies init data from lbl_eu_80539A74 into the base state words 0x00-0x08,
// checks if the voice is still active (vtable method at offset 0x2BC), and
// if inactive, plays a random voice ID (mtRand(2) + 0x70C).
void CVS_THREAD_DOWN::advanceSlot1() {
    CVS_THREAD_DOWN* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_DOWN::advanceSlot2);
    CVoiceHandle* handle20 = self->field_0x20;

    if (handle20 != NULL) {
        // Call vtable method at offset 0x2BC (is-active check) as a real
        // virtual so MWCC emits the r12 dispatch retail shows.
        if (((CVS_THREAD_DOWN_Vtbl*)handle20)->isVoiceActive() == 0) {
            // Voice is not active -- try to play a random voice
            handle20 = self->field_0x20;
            CCharVoice* embedded = (CCharVoice*)handle20;
            if (handle20 != NULL) {
                embedded = &handle20->voice;
            }
            if (TryRequestVoice(self, embedded, ml::math::mtRand(2) + 0x70C) == 0) {
                self->PlayThreadVoice();
            }
        }
    }
}

// us-802a8480 (downVoiceAdvanceSlot2)
// Advance/play function for voice slot 2 (field_0x24).
// Copies init data from lbl_eu_80539A80 into the base state words 0x00-0x08,
// checks if the voice is still active, and if inactive, plays a voice ID
// chosen by mtRand(2): 0x713 when rand==0, otherwise 0x70E.
void CVS_THREAD_DOWN::advanceSlot2() {
    CVS_THREAD_DOWN* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_DOWN::onComplete);
    CVoiceHandle* handle24 = self->field_0x24;

    if (handle24 != NULL) {
        // Call vtable method at offset 0x2BC (is-active check) as a real
        // virtual so MWCC emits the r12 dispatch retail shows.
        if (((CVS_THREAD_DOWN_Vtbl*)handle24)->isVoiceActive() == 0) {
            // Voice is not active -- play a weighted random voice.
            // Retail computes the random voice ID first, then reloads the
            // slot handle so it is NOT live across the mtRand call.
            int voiceId = (ml::math::mtRand(2) != 0) ? 0x70E : 0x713;
            handle24 = self->field_0x24;
            CCharVoice* embedded = (CCharVoice*)handle24;
            if (handle24 != NULL) {
                embedded = &handle24->voice;
            }
            if (TryRequestVoice(self, embedded, voiceId) == 0) {
                self->PlayThreadVoice();
            }
        }
    }
}

// us-802a8540 (downVoiceCompletionKick)
// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_DOWN::onComplete() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802a8588
// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_DOWN::DetachThreadVoice(CCharVoice* voice) {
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

// us-802a8600
int CVS_THREAD_DOWN::GetPriority() {
    return 0xF0;
}

} // namespace cf
