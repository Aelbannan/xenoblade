// CVS_THREAD_VISION_TELL: Voice thread for "Vision Tell" audio events.
// Five functions: completion callback, voice removal, constructor,
// slot-1 advance/play, slot-2 advance/play.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_TELL.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

// TU-local helper declarations (moved from CVS_THREAD_VISION_TELL.hpp).
// Phantom vtable view over CVoiceHandle so virtual dispatch is emitted as a
// true r12-chained indirect call (`lwz r12,0(rS); lwz r12,0x2BC(r12); ...`),
// matching retail. Never instantiated (only cast + slot call), so no vtable
// is emitted and no method needs a definition. MWCC places declared slot P at
// vtable offset (P+2)*4 (2 implicit leading slots), so declared slot 173
// lands at 0x2BC (is-active check).
#define CVT_PAD4(n)  virtual void v##n##0(); virtual void v##n##1(); virtual void v##n##2(); virtual void v##n##3();
#define CVT_PAD8(n)  CVT_PAD4(n##0) CVT_PAD4(n##1)
#define CVT_PAD16(n) CVT_PAD8(n##0) CVT_PAD8(n##1)
#define CVT_PAD32(n) CVT_PAD16(n##0) CVT_PAD16(n##1)
#define CVT_PAD64(n) CVT_PAD32(n##0) CVT_PAD32(n##1)

struct CVS_THREAD_VISION_TELL_Vtbl {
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

// Voice-ID tables indexed by mtRand(4)/mtRand(3).
extern s16 visionTellActiveVoiceIds[4];
extern s16 visionTellInactiveVoiceIds[4];

int HpVoice_ValidIter(int iter);

namespace cf {

// us-802abdf8
// Factory for CVS_THREAD_VISION_TELL. The priority slot is reserved first,
// then the object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_VISION_TELL* CVS_THREAD_VISION_TELL::create(CVoiceHandle* h1, CVoiceHandle* h2) {
    if (CCharVoiceMan_DispatchById(0x32, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_VISION_TELL));
    if (mem == NULL) return NULL;

    CVS_THREAD_VISION_TELL* self = new (mem) CVS_THREAD_VISION_TELL(h1, h2);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_TELL::playSlot1);
    return self;
}

// us-802abed8 (VisionTell_PlaySlot1)
// Advance/play function for voice slot 1 (field_0x20).
void CVS_THREAD_VISION_TELL::playSlot1() {
    CVS_THREAD_VISION_TELL* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_TELL::playSlot2);
    CVoiceHandle* handle20 = self->field_0x20;

    // Both slots must be populated
    if (handle20 == NULL) return;
    if (self->field_0x24 == NULL) return;

    // Check if slot 1 voice is still active (virtual dispatch -> r12 chain)
    if (((CVS_THREAD_VISION_TELL_Vtbl*)handle20)->isVoiceActive() != 0) return;

    // Get iterator from slot 2 handle
    if (HpVoice_ValidIter(HpVoice_MapSubState(self->field_0x24)) == 0) return;

    // Select voice ID based on iterator value
    int voiceId;
    switch (HpVoice_MapSubState(self->field_0x24)) {
    case 2:
        voiceId = 0xC9;
        break;
    case 5:
        voiceId = 0xCA;
        break;
    case 4:
        voiceId = 0xCB;
        break;
    case 6:
        // Ternary arm order matters: retail emits li 0x76F; bne; li 0xCC.
        voiceId = (HpVoice_CheckPair26((CVoiceHandleState*)self->field_0x20, (CVoiceHandleState*)self->field_0x24) == 0) ? 0xCC : 0x76F;
        break;
    case 7:
        voiceId = 0xCD;
        break;
    case 3:
        voiceId = 0xCE;
        break;
    case 1:
        voiceId = (HpVoice_CheckPairGate((CVoiceHandle*)self->field_0x20, (CVoiceHandle*)self->field_0x24) == 0) ? 0xCF : 0x51A;
        break;
    default:
        self->PlayThreadVoice();
        return;
    }

    // Get voice pointer from slot 1 handle. Retail re-reads field_0x20 from
    // memory here (does not reuse the init-time handle cache).
    CCharVoice* voicePtr = (CCharVoice*)self->field_0x20;
    if (self->field_0x20 != NULL) {
        voicePtr = &self->field_0x20->voice;
    }

    // Try to play the selected voice
    if (TryRequestVoice(self, voicePtr, voiceId) == 0) {
        self->PlayThreadVoice();
    }
}

// us-802ac05c (VisionTell_PlaySlot2)
// Advance/play function for voice slot 2 (field_0x24). Retail re-reads
// self->field_0x24/field_0x20 from memory at each use (no long-lived caches).
void CVS_THREAD_VISION_TELL::playSlot2() {
    CVS_THREAD_VISION_TELL* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_TELL::notifyComplete);
    CVoiceHandle* handle24 = self->field_0x24;

    // Initial active-state gate on the slot-2 handle (read once here).
    if (handle24 == NULL) return;
    if (((CVS_THREAD_VISION_TELL_Vtbl*)handle24)->isVoiceActive() != 0) return;

    // Iterator active?
    if (HpVoice_ValidIter(HpVoice_MapSubState(self->field_0x24)) != 0) {
        // Slot-1 voice is in an active state (1): play the scripted voice.
        if (self->field_0x20 != NULL && HpVoice_MapSubState(self->field_0x20) == 1) {
            CCharVoice* voicePtr = (CCharVoice*)self->field_0x24;
            if (self->field_0x24 != NULL) {
                voicePtr = &self->field_0x24->voice;
            }
            if (TryRequestVoice(self, voicePtr, 0x12D) == 0) {
                self->PlayThreadVoice();
            }
            return;
        }

        // Random slot-2 voice from the first table.
        CCharVoice* voicePtr = (CCharVoice*)self->field_0x24;
        if (self->field_0x24 != NULL) {
            voicePtr = &self->field_0x24->voice;
        }
        if (TryRequestVoice(self, voicePtr, visionTellActiveVoiceIds[ml::math::mtRand(4)]) == 0) {
            self->PlayThreadVoice();
        }
        return;
    }

    // Iterator inactive: allow only slot-2 states 8 or 10. Retail re-reads
    // field_0x24 and re-calls HpVoice_MapSubState for EACH state test (two calls),
    // so use a short-circuit || (not a cached local) to reproduce the second
    // lwz + bl pair.
    if (HpVoice_MapSubState(self->field_0x24) == 8 ||
        HpVoice_MapSubState(self->field_0x24) == 10) {
        // Random slot-2 voice from the second table.
        CCharVoice* voicePtr = (CCharVoice*)self->field_0x24;
        if (self->field_0x24 != NULL) {
            voicePtr = &self->field_0x24->voice;
        }
        if (TryRequestVoice(self, voicePtr, visionTellInactiveVoiceIds[ml::math::mtRand(3)]) == 0) {
            self->PlayThreadVoice();
        }
    }
}

// us-802ac1fc (VisionTell_NotifyComplete)
// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_VISION_TELL::notifyComplete() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802ac244 (VisionTell_RemoveVoice)
// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_VISION_TELL::DetachThreadVoice(CCharVoice* voicePtr) {
    CVS_THREAD_VISION_TELL* self = this;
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

// us-802ac2bc
int CVS_THREAD_VISION_TELL::GetPriority() {
    return 0x32;
}

} // namespace cf

// name-guess: active-phase vision-tell voice IDs from usage in playSlot2.
s16 visionTellActiveVoiceIds[4] = {
    0x12E,
    0x131,
    0x132,
    0x133,
};

// name-guess: inactive-phase vision-tell voice IDs from usage in playSlot2.
s16 visionTellInactiveVoiceIds[4] = {
    0x131,
    0x132,
    0x133,
    0,
};
