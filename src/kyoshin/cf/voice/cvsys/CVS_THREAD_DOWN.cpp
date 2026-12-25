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
    if (!(owner1->mKindFlags & cf::CfObject::KIND_PC)) return NULL;
    if (!(owner2->mKindFlags & cf::CfObject::KIND_PC)) return NULL;

    if (CCharVoiceMan::dispatchById(0xF0, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_DOWN));
    if (mem == NULL) return NULL;

    CVS_THREAD_DOWN* self = new (mem) CVS_THREAD_DOWN(owner1, owner2);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_DOWN::advanceSlot1);
    return self;
}

// Advance/play function for voice slot 1 (slot1).
// Copies init data from lbl_eu_80539A74 into the base state words 0x00-0x08,
// checks if the voice is still active (vtable method at offset 0x2BC), and
// if inactive, plays a random voice ID (mtRand(2) + 0x70C).
void CVS_THREAD_DOWN::advanceSlot1() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_DOWN::advanceSlot2);
    cf::CfObjectActor* handle20 = this->slot1;

    if (handle20 != NULL) {
        if (handle20->isDead() == 0) {
            // Voice is not active -- try to play a random voice
            handle20 = this->slot1;
            cf::CfObjectMove* embedded = handle20;
            if (tryRequestVoice(embedded, ml::math::mtRand(2) + 0x70C) == 0) {
                this->PlayThreadVoice();
            }
        }
    }
}

// Advance/play function for voice slot 2 (slot2).
// Copies init data from lbl_eu_80539A80 into the base state words 0x00-0x08,
// checks if the voice is still active, and if inactive, plays a voice ID
// chosen by mtRand(2): 0x713 when rand==0, otherwise 0x70E.
void CVS_THREAD_DOWN::advanceSlot2() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_DOWN::onComplete);
    cf::CfObjectActor* handle24 = this->slot2;

    if (handle24 != NULL) {
        if (handle24->isDead() == 0) {
            int voiceId = (ml::math::mtRand(2) != 0) ? 0x70E : 0x713;
            handle24 = this->slot2;
            cf::CfObjectMove* embedded = handle24;
            if (tryRequestVoice(embedded, voiceId) == 0) {
                this->PlayThreadVoice();
            }
        }
    }
}

// Completion callback: if no active voice, call the playback-start virtual.
void CVS_THREAD_DOWN::onComplete() {
    if (isThreadVoiceActive() == 0) {
        PlayThreadVoice();
    }
}

// Detach a voice: run the base detach, then clear any slot whose owner's
// embedded CCharVoice (+0x3E9C, or NULL for an empty slot) is that voice.
void CVS_THREAD_DOWN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = slot1;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        slot1 = NULL;
    }

    handle = slot2;
    embedded = handle;
    if (embedded == voice) {
        slot2 = NULL;
    }
}

int CVS_THREAD_DOWN::GetPriority() {
    return 0xF0;
}

} // namespace cf
