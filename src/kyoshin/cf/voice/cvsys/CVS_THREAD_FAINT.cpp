// Voice thread for the lines when a member faints.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_FAINT.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_CHAIN.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Factory for CVS_THREAD_FAINT. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_FAINT* CVS_THREAD_FAINT::create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2) {
    if (!(owner1->mKindFlags & cf::CfObject::KIND_PC)) return NULL;
    if (!(owner2->mKindFlags & cf::CfObject::KIND_PC)) return NULL;

    if (CCharVoiceMan::dispatchById(0xF0, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_FAINT));
    if (mem == NULL) return NULL;

    CVS_THREAD_FAINT* thread = new (mem) CVS_THREAD_FAINT(owner1, owner2);
    thread->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_FAINT::advanceSlot1);
    return thread;
}

// Advance/play function for voice slot 1 (field_0x20).
// Installs advanceSlot2 as the next handler, checks if
// the voice is still active (vtable method at offset 0x2BC), and if
// inactive, plays a random voice ID (mtRand(2) + 0x709).
void CVS_THREAD_FAINT::advanceSlot1() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_FAINT::advanceSlot2);

    cf::CfObjectActor* handle20 = this->slot1;
    if (handle20 != NULL) {
        // Is-active check: isDead (vtable +0x2BC) on
        // the handle's actor.
        if (handle20->isDead() == 0) {
            // Voice is not active -- try to play a random faint voice.
            handle20 = this->slot1;
            cf::CfObjectMove* voicePtr = handle20;
            if (tryRequestVoice(voicePtr, ml::math::mtRand(2) + 0x709) == 0) {
                this->PlayThreadVoice();
            }
        }
    }
}

// Advance/play function for voice slot 2 (field_0x24).
// Installs onPlaybackComplete as the next handler, checks if
// the voice is still active, and if inactive, plays a voice ID chosen by
// mtRand(2): 0x712 when rand==0, otherwise 0x70B.
void CVS_THREAD_FAINT::advanceSlot2() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_FAINT::onPlaybackComplete);

    cf::CfObjectActor* handle24 = this->slot2;
    if (handle24 != NULL) {
        // Is-active check: isDead (vtable +0x2BC) on
        // the handle's actor.
        if (handle24->isDead() == 0) {
            int voiceId = ml::math::mtRand(2) != 0 ? 0x70B : 0x712;
            handle24 = this->slot2;
            cf::CfObjectMove* voicePtr = handle24;
            if (tryRequestVoice(voicePtr, voiceId) == 0) {
                this->PlayThreadVoice();
            }
        }
    }
}

// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_FAINT::onPlaybackComplete() {
    if (isThreadVoiceActive() == 0) {
        this->PlayThreadVoice();
    }
}

// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_FAINT::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    // Slot 1 (0x20): load handle, bias to its embedded CCharVoice if non-null,
    // and clear the slot when it references the removed voice.
    cf::CfObjectActor* handle = this->slot1;
    cf::CfObjectMove* biased = handle;
    if (biased == voicePtr) {
        this->slot1 = NULL;
    }

    // Slot 2 (0x24): same pattern.
    handle = this->slot2;
    biased = handle;
    if (biased == voicePtr) {
        this->slot2 = NULL;
    }
}

int CVS_THREAD_FAINT::GetPriority() {
    return 0xF0;
}

} // namespace cf

// Owner-level voice play: requires factory flags set, allocates a throwaway
// handle, bails if the owner voice is already the current one (0xA), and
// otherwise plays the 0x2BF line.
cf::CVS_THREAD* playFaintVoice(cf::CfObjectActor* handle) {
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) return NULL;
    if (cf::CCharVoiceMan::dispatchById(0xa, 1) == NULL) return NULL;
    if (getVoicePriority(&static_cast<cf::CfObjectMove&>(*handle)) == 0xa) return NULL;

    cf::CfObjectMove* voice = handle;
    RequestVoicePlayback(voice, 0x2bf, 0xa);
    return NULL;
}
