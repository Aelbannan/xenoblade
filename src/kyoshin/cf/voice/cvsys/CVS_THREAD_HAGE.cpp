// Voice thread for the "Hage" lines.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Factory for CVS_THREAD_HAGE. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_HAGE* CVS_THREAD_HAGE::create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2) {
    if (!(owner1->mKindFlags & cf::CfObject::KIND_PC)) return NULL;
    if (!(owner2->mKindFlags & cf::CfObject::KIND_PC)) return NULL;

    if (CCharVoiceMan::dispatchById(0xF0, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_HAGE));
    if (mem == NULL) return NULL;

    CVS_THREAD_HAGE* self = new (mem) CVS_THREAD_HAGE(owner1, owner2);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HAGE::advanceSlot1);
    return self;
}

// Advance/play function for voice slot 1 (slot1). Uses a weighted
// random selection: mtRand(4) picks between three specific voice IDs
// (0xC24, 0xC25, 0xC26) or a dynamic ID based on the slot 2 iterator
// (iter + 0xC1C) if the iterator check and slot conflict check both pass.
// Retries until a voice ID is selected, then plays via CVS_THREAD::tryRequestVoice.
void CVS_THREAD_HAGE::advanceSlot1() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_HAGE::advanceSlot2);
    cf::CfObjectActor* handle = this->slot1;

    // Both slots must be populated (slot 2 is re-read from memory here)
    if (handle == NULL) return;
    if (this->slot2 == NULL) return;

    // Voice idle check: real CActorParam slot 138 (vtable 0x2BC).
    if (handle->isDead() != 0) return;

    // Get voice iterator from slot 2 handle
    int iter = getVoiceMemberId(this->slot2);
    int voiceId = -1;

    // Loop until a voice ID is selected
    while (voiceId == -1) {
        int roll = ml::math::mtRand(4);
        switch (roll) {
        default: // 0 -- dynamic selection: iterator must pass its check and
                 // the two slots must not conflict, otherwise retry.
            if (isVoiceMemberId(iter) != 0 &&
                isVoicePair26(this->slot1, this->slot2) == 0) {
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
    cf::CfObjectActor* playHandle = this->slot1;
    cf::CfObjectMove* voicePtr = playHandle;
    if (tryRequestVoice(voicePtr, voiceId) == 0) {
        // Playback failed -- call completion callback
        this->PlayThreadVoice();
    }
}

// Advance/play function for voice slot 2 (slot2).
// Installs onComplete as the next handler, checks if
// the voice is still active (CActorParam slot 138 at 0x2BC), and if
// inactive, plays a random voice ID (mtRand(2) + 0xC27).
void CVS_THREAD_HAGE::advanceSlot2() {
    if (isThreadVoiceActive() == 0) {
        mState = static_cast<void (CVS_THREAD::*)()>(
            &CVS_THREAD_HAGE::onComplete);
        cf::CfObjectActor* handle = this->slot2;

        if (handle != NULL) {
            // Voice idle check: real CActorParam slot 138 (vtable 0x2BC).
            if (handle->isDead() == 0) {
                cf::CfObjectActor* tmpHandle = this->slot2;
                cf::CfObjectMove* voicePtr = tmpHandle;
                int voiceId = ml::math::mtRand(2);
                voiceId += 0xC27;
                if (tryRequestVoice(voicePtr, voiceId) == 0) {
                    // Playback failed -- call completion callback
                    this->PlayThreadVoice();
                }
            }
        }
    }
}

// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_HAGE::onComplete() {
    if (isThreadVoiceActive() == 0) {
        PlayThreadVoice();
    }
}

// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_HAGE::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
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

int CVS_THREAD_HAGE::GetPriority() {
    return 0xF0;
}

} // namespace cf
