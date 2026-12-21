// CVS_THREAD_VISION_TELL: Voice thread for "Vision Tell" audio events.
// Five functions: completion callback, voice removal, constructor,
// slot-1 advance/play, slot-2 advance/play.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_TELL.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

// TU-local helper declarations (moved from CVS_THREAD_VISION_TELL.hpp).
// The handle is-active check is cf::CActorParam::CActorParam_isBattleLocked
// (vtable +0x2BC), dispatched through the real class.
//
#include "kyoshin/cf/object/CActorParam.hpp"
// Voice-ID tables indexed by mtRand(4)/mtRand(3).
extern s16 visionTellActiveVoiceIds[4];
extern s16 visionTellInactiveVoiceIds[4];

int HpVoice_ValidIter(int iter);

namespace cf {

// us-802abdf8
// Factory for CVS_THREAD_VISION_TELL. The priority slot is reserved first,
// then the object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_VISION_TELL* CVS_THREAD_VISION_TELL::create(cf::CfObjectActor* h1, cf::CfObjectActor* h2) {
    if (CCharVoiceMan_DispatchById(0x32, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_VISION_TELL));
    if (mem == NULL) return NULL;

    CVS_THREAD_VISION_TELL* self = new (mem) CVS_THREAD_VISION_TELL(h1, h2);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_TELL::playSlot1);
    return self;
}

// us-802abed8 (VisionTell_PlaySlot1)
// Advance/play function for voice slot 1 (slot1).
void CVS_THREAD_VISION_TELL::playSlot1() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_TELL::playSlot2);
    cf::CfObjectActor* handle20 = this->slot1;

    // Both slots must be populated
    if (handle20 == NULL) return;
    if (this->slot2 == NULL) return;

    // Check if slot 1 voice is still active (virtual dispatch -> r12 chain)
    if (handle20->CActorParam_isBattleLocked() != 0) return;

    // Get iterator from slot 2 handle
    if (HpVoice_ValidIter(HpVoice_MapSubState(this->slot2)) == 0) return;

    // Select voice ID based on iterator value
    int voiceId;
    switch (HpVoice_MapSubState(this->slot2)) {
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
        voiceId = (HpVoice_CheckPair26(this->slot1, this->slot2) == 0) ? 0xCC : 0x76F;
        break;
    case 7:
        voiceId = 0xCD;
        break;
    case 3:
        voiceId = 0xCE;
        break;
    case 1:
        voiceId = (HpVoice_CheckPairGate((cf::CfObjectActor*)this->slot1, (cf::CfObjectActor*)this->slot2) == 0) ? 0xCF : 0x51A;
        break;
    default:
        this->PlayThreadVoice();
        return;
    }

    // Get voice pointer from slot 1 handle. Retail re-reads slot1 from
    // memory here (does not reuse the init-time handle cache).
    cf::CfObjectMove* voicePtr = this->slot1;

    // Try to play the selected voice
    if (TryRequestVoice(this, voicePtr, voiceId) == 0) {
        this->PlayThreadVoice();
    }
}

// us-802ac05c (VisionTell_PlaySlot2)
// Advance/play function for voice slot 2 (slot2). Retail re-reads
// self->slot2/slot1 from memory at each use (no long-lived caches).
void CVS_THREAD_VISION_TELL::playSlot2() {
    if (IsThreadVoiceActive(this) != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_VISION_TELL::notifyComplete);
    cf::CfObjectActor* handle24 = this->slot2;

    // Initial active-state gate on the slot-2 handle (read once here).
    if (handle24 == NULL) return;
    if (handle24->CActorParam_isBattleLocked() != 0) return;

    // Iterator active?
    if (HpVoice_ValidIter(HpVoice_MapSubState(this->slot2)) != 0) {
        // Slot-1 voice is in an active state (1): play the scripted voice.
        if (this->slot1 != NULL && HpVoice_MapSubState(this->slot1) == 1) {
            cf::CfObjectMove* voicePtr = this->slot2;
            if (TryRequestVoice(this, voicePtr, 0x12D) == 0) {
                this->PlayThreadVoice();
            }
            return;
        }

        // Random slot-2 voice from the first table.
        cf::CfObjectMove* voicePtr = this->slot2;
        if (TryRequestVoice(this, voicePtr, visionTellActiveVoiceIds[ml::math::mtRand(4)]) == 0) {
            this->PlayThreadVoice();
        }
        return;
    }

    // Iterator inactive: allow only slot-2 states 8 or 10. Retail re-reads
    // slot2 and re-calls HpVoice_MapSubState for EACH state test (two calls),
    // so use a short-circuit || (not a cached local) to reproduce the second
    // lwz + bl pair.
    if (HpVoice_MapSubState(this->slot2) == 8 ||
        HpVoice_MapSubState(this->slot2) == 10) {
        // Random slot-2 voice from the second table.
        cf::CfObjectMove* voicePtr = this->slot2;
        if (TryRequestVoice(this, voicePtr, visionTellInactiveVoiceIds[ml::math::mtRand(3)]) == 0) {
            this->PlayThreadVoice();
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
void CVS_THREAD_VISION_TELL::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    // Slot 0x20: load handle, bias if non-null, compare with voicePtr
    cf::CfObjectActor* handle = this->slot1;
    cf::CfObjectMove* biased = handle;
    if (biased == voicePtr) {
        this->slot1 = NULL;
    }

    // Slot 0x24: same pattern
    handle = this->slot2;
    biased = handle;
    if (biased == voicePtr) {
        this->slot2 = NULL;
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
