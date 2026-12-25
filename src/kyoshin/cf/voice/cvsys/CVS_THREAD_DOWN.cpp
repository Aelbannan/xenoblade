// Voice thread for the lines when a member is knocked down.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_DOWN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
namespace cf {

// Factory for CVS_THREAD_DOWN. Both owners must have their factory-active
// flag (bit 1 of 0x3F00) set; the priority slot is reserved first, then the
// object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_DOWN* CVS_THREAD_DOWN::create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2) {
    if (!(owner1->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (!(owner2->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (CCharVoiceMan::dispatchById(0xF0, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_DOWN));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_DOWN* thread = new (mem) CVS_THREAD_DOWN(owner1, owner2);
    thread->mState = static_cast<State>(
        &CVS_THREAD_DOWN::advanceSlot1);
    return thread;
}

// Lets the first character speak.
void CVS_THREAD_DOWN::advanceSlot1() {
    mState = static_cast<State>(
        &CVS_THREAD_DOWN::advanceSlot2);
    cf::CfObjectActor* speaker = this->slot1;

    if (speaker != nullptr) {
        if (speaker->isDead() == 0) {
            // Voice is not active -- try to play a random voice
            speaker = this->slot1;
            if (tryRequestVoice(speaker, ml::math::mtRand(2) + 0x70C) == 0) {
                this->EndThread();
            }
        }
    }
}

// Advance/play function for voice slot 2 (slot2).
// Checks if the voice is still active, and if inactive, plays a voice ID
// chosen by mtRand(2): 0x713 when rand==0, otherwise 0x70E.
void CVS_THREAD_DOWN::advanceSlot2() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_DOWN::onComplete);
    cf::CfObjectActor* speaker = this->slot2;

    if (speaker != nullptr) {
        if (speaker->isDead() == 0) {
            int voiceId = (ml::math::mtRand(2) != 0) ? 0x70E : 0x713;
            speaker = this->slot2;
            if (tryRequestVoice(speaker, voiceId) == 0) {
                this->EndThread();
            }
        }
    }
}

// Completion callback: if no active voice, end the thread.
void CVS_THREAD_DOWN::onComplete() {
    if (isThreadVoiceActive() == 0) {
        EndThread();
    }
}

void CVS_THREAD_DOWN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = slot1;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        slot1 = nullptr;
    }

    handle = slot2;
    embedded = handle;
    if (embedded == voice) {
        slot2 = nullptr;
    }
}

int CVS_THREAD_DOWN::GetPriority() {
    return 0xF0;
}

} // namespace cf
