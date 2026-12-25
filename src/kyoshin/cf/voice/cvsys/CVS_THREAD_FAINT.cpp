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
    if (!(owner1->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (!(owner2->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (CCharVoiceMan::dispatchById(0xF0, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_FAINT));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_FAINT* thread = new (mem) CVS_THREAD_FAINT(owner1, owner2);
    thread->mState = static_cast<State>(
        &CVS_THREAD_FAINT::advanceSlot1);
    return thread;
}

// Lets the first character speak.
void CVS_THREAD_FAINT::advanceSlot1() {
    mState = static_cast<State>(
        &CVS_THREAD_FAINT::advanceSlot2);

    cf::CfObjectActor* speaker = this->slot1;
    if (speaker != nullptr) {
        if (speaker->isDead() == 0) {
            // Voice is not active -- try to play a random faint voice.
            speaker = this->slot1;
            if (tryRequestVoice(speaker, ml::math::mtRand(2) + 0x709) == 0) {
                this->EndThread();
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

    mState = static_cast<State>(
        &CVS_THREAD_FAINT::onPlaybackComplete);

    cf::CfObjectActor* speaker = this->slot2;
    if (speaker != nullptr) {
        if (speaker->isDead() == 0) {
            int voiceId = ml::math::mtRand(2) != 0 ? 0x70B : 0x712;
            speaker = this->slot2;
            if (tryRequestVoice(speaker, voiceId) == 0) {
                this->EndThread();
            }
        }
    }
}

// Completion callback: if no active voice, end the thread.
void CVS_THREAD_FAINT::onPlaybackComplete() {
    if (isThreadVoiceActive() == 0) {
        this->EndThread();
    }
}

void CVS_THREAD_FAINT::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    // Slot 1 (0x20): load handle, bias to its embedded CCharVoice if non-null,
    // and clear the slot when it references the removed voice.
    if (slot1 == voicePtr) {
        this->slot1 = nullptr;
    }

    // Slot 2 (0x24): same pattern.
    if (slot2 == voicePtr) {
        this->slot2 = nullptr;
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
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (cf::CCharVoiceMan::dispatchById(0xa, 1) == 0) return nullptr;
    if (static_cast<cf::CfObjectMove&>(*handle).getVoicePriority() == 0xa) return nullptr;

    RequestVoicePlayback(handle, 0x2bf, 0xa);
    return nullptr;
}
