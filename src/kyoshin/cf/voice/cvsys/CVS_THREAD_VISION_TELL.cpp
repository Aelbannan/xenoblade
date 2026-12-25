// CVS_THREAD_VISION_TELL: Voice thread for "Vision Tell" audio events.
// Five functions: completion callback, voice removal, constructor,
// slot-1 advance/play, slot-2 advance/play.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_TELL.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

namespace cf {

// Factory for CVS_THREAD_VISION_TELL. The priority slot is reserved first,
// then the object is placement-constructed in the voice arena and the first
// voice-event handler is installed.
CVS_THREAD_VISION_TELL* CVS_THREAD_VISION_TELL::create(cf::CfObjectActor* teller, cf::CfObjectActor* target) {
    if (CCharVoiceMan::dispatchById(0x32, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_VISION_TELL));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_VISION_TELL* thread = new (mem) CVS_THREAD_VISION_TELL(teller, target);
    thread->mState = static_cast<State>(
        &CVS_THREAD_VISION_TELL::playSlot1);
    return thread;
}

// Advance/play function for voice slot 1 (slot1).
void CVS_THREAD_VISION_TELL::playSlot1() {
    mState = static_cast<State>(
        &CVS_THREAD_VISION_TELL::playSlot2);
    cf::CfObjectActor* speaker = this->slot1;

    // Both slots must be populated
    if (speaker == nullptr) return;
    if (this->slot2 == nullptr) return;

    if (speaker->isDead() != 0) return;

    // Get iterator from slot 2 handle
    if (isVoiceMemberId(getVoiceMemberId(this->slot2)) == 0) return;

    // Select voice ID based on iterator value
    int voiceId;
    switch (getVoiceMemberId(this->slot2)) {
    case cf::CHARA_REYN:
        voiceId = 0xC9;
        break;
    case cf::CHARA_SHARLA:
        voiceId = 0xCA;
        break;
    case cf::CHARA_DUNBAN:
        voiceId = 0xCB;
        break;
    case cf::CHARA_RIKI:
        voiceId = (isVoicePair26(this->slot1, this->slot2) == 0) ? 0xCC : 0x76F;
        break;
    case cf::CHARA_MELIA:
        voiceId = 0xCD;
        break;
    case cf::CHARA_FIORA:
        voiceId = 0xCE;
        break;
    case cf::CHARA_SHULK:
        voiceId = (checkVoicePairGate(this->slot1, this->slot2) == 0) ? 0xCF : 0x51A;
        break;
    default:
        this->EndThread();
        return;
    }

    cf::CfObjectMove* voicePtr = this->slot1;

    // Try to play the selected voice
    if (tryRequestVoice(voicePtr, voiceId) == 0) {
        this->EndThread();
    }
}

// Plays the answer of the second speaker.
void CVS_THREAD_VISION_TELL::playSlot2() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_VISION_TELL::notifyComplete);
    cf::CfObjectActor* speaker = this->slot2;

    // Initial active-state gate on the slot-2 handle (read once here).
    if (speaker == nullptr) return;
    if (speaker->isDead() != 0) return;

    // Iterator active?
    if (isVoiceMemberId(getVoiceMemberId(this->slot2)) != 0) {
        // Slot-1 voice is in an active state (1): play the scripted voice.
        if (this->slot1 != nullptr && getVoiceMemberId(this->slot1) == 1) {
            cf::CfObjectMove* voicePtr = this->slot2;
            if (tryRequestVoice(voicePtr, 0x12D) == 0) {
                this->EndThread();
            }
            return;
        }

        // Random slot-2 voice from the first table.
        cf::CfObjectMove* voicePtr = this->slot2;
        if (tryRequestVoice(voicePtr, visionTellActiveVoiceIds[ml::math::mtRand(4)]) == 0) {
            this->EndThread();
        }
        return;
    }

    if (getVoiceMemberId(this->slot2) == 8 ||
        getVoiceMemberId(this->slot2) == 10) {
        // Random slot-2 voice from the second table.
        cf::CfObjectMove* voicePtr = this->slot2;
        if (tryRequestVoice(voicePtr, visionTellInactiveVoiceIds[ml::math::mtRand(3)]) == 0) {
            this->EndThread();
        }
    }
}

// Completion callback: if no active voice, end the thread.
void CVS_THREAD_VISION_TELL::notifyComplete() {
    if (isThreadVoiceActive() == 0) {
        EndThread();
    }
}

void CVS_THREAD_VISION_TELL::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (slot1 == voicePtr) {
        this->slot1 = nullptr;
    }

    if (slot2 == voicePtr) {
        this->slot2 = nullptr;
    }
}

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
