// Voice thread for the lines about the party gauge.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_PARTY_GAGE.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// name-guess: the two party-gauge voice IDs (0x659/0x65A) read by advanceA.
static u32 sPartyGageVoiceIds[2] = { 0x659, 0x65A };

namespace cf {

// Factory.  Picks a gauge threshold level from the two owner counts, picks
// the two idle voice owners, reserves the priority slot, then
// placement-constructs the thread in the voice arena and installs the first
// voice-event handler.
CVS_THREAD_PARTY_GAGE* CVS_THREAD_PARTY_GAGE::create(int owner1, int owner2) {
    if (owner1 <= owner2) return nullptr;
    if (countLivingMembers(nullptr) < 2) return nullptr;

    int level;
    if (owner1 >= 0x12c) {
        level = CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_HIGH;
    } else if (owner2 < 0xc8 && owner1 >= 0xc8) {
        level = CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_MID;
    } else if (owner2 < 0x64 && owner1 >= 0x64) {
        level = CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_LOW;
    } else {
        return nullptr;
    }

    cf::CfObjectActor* member = pickLivingMember(nullptr);
    cf::CfObjectActor* gauge = pickLivingMember(member);
    if (member == nullptr) return nullptr;
    if (CCharVoiceMan::dispatchById(0x8c, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_PARTY_GAGE));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_PARTY_GAGE* thread = new (mem) CVS_THREAD_PARTY_GAGE(member, gauge, (u32)level);
    thread->mState = static_cast<State>(
        &CVS_THREAD_PARTY_GAGE::advanceA);
    return thread;
}


// Advance/play function.  Copies init data into the base fields, then if the
// party-member handle is present and idle, plays a threshold-dependent voice;
// otherwise ends the thread.
void CVS_THREAD_PARTY_GAGE::advanceA() {
    mState = static_cast<State>(
        &CVS_THREAD_PARTY_GAGE::advanceB);
    cf::CfObjectActor* member = this->partyMember;

    if (member != nullptr && member->isDead() == 0) {
        // Choose the voice ID based on the gauge-change threshold level.
        int voiceId = -1;
        switch ((s32)this->thresholdLevel) {
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_LOW:
            voiceId = 0x641;
            break;
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_MID:
            voiceId = 0x641 + (checkVoiceHpBase(this->partyMember) == 0);
            break;
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_HIGH:
            voiceId = sPartyGageVoiceIds[ml::math::mtRand(2)];
            break;
        }

        cf::CfObjectMove* voicePtr = this->partyMember;
        if (tryRequestVoice(voicePtr, voiceId) != 0) return;
    }
    this->EndThread();
}

// Picks the voice by the party gauge.
void CVS_THREAD_PARTY_GAGE::advanceB() {
    if (isThreadVoiceActive() != 0) return;

    mState = static_cast<State>(
        &CVS_THREAD_PARTY_GAGE::notifyDone);

    if (this->partyMember != nullptr && this->gaugeData != nullptr &&
        this->gaugeData->isDead() == 0) {
        int iter = getVoiceMemberId(this->partyMember);
        int voiceId = -1;
        switch ((s32)this->thresholdLevel) {
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_LOW:
            if (isVoiceMemberId(iter) != 0) voiceId = iter + 0x643;
            break;
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_MID:
            if (isVoiceMemberId(iter) != 0) voiceId = iter + 0x64a;
            break;
        case CVS_THREAD_PARTY_GAGE::PARTY_GAGE_THRESHOLD_HIGH:
            voiceId = ml::math::mtRand(3) + 0x65b;
            break;
        }

        // Correction clauses: remap certain voice IDs based on companion state.
        if (voiceId == 0x649) {
            if (isVoicePair26(this->gaugeData, this->partyMember) != 0) voiceId = 0x65b;
        }
        if (voiceId == 0x657) {
            if (isVoicePair26(this->gaugeData, this->partyMember) != 0) voiceId = 0x65d;
        }
        if (voiceId == 0x64d) {
            if (isVoicePair13(this->gaugeData, this->partyMember) != 0) voiceId = 0x5e8;
        }

        if (voiceId > 0) {
            if (tryRequestVoice(this->gaugeData, voiceId) != 0) return;
        }
    }
    this->EndThread();
}

void CVS_THREAD_PARTY_GAGE::notifyDone() {
    if (isThreadVoiceActive() == 0) {
        EndThread();
    }
}

// Detach a voice: run the base detach, then clear any slot (partyMember,
// gaugeData) whose owner's embedded CCharVoice is that voice.
void CVS_THREAD_PARTY_GAGE::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = partyMember;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        partyMember = nullptr;
    }

    handle = gaugeData;
    embedded = handle;
    if (embedded == voice) {
        gaugeData = nullptr;
    }
}

// Priority of a party-gauge thread (also the size reserved by create()).
int CVS_THREAD_PARTY_GAGE::GetPriority() {
    return 0x8C;
}

} // namespace cf


// Voice-ID init helper.  If the handle has its manager flag set, is not
// actively playing, and a handle buffer can be allocated, play a random
// party-gauge voice (base 0x385) through the sound system.
cf::CVS_THREAD* playPartyGageVoice(cf::CfObjectActor* handle) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) return nullptr;
    if (handle->isDead() != 0) return nullptr;
    if (cf::CCharVoiceMan::dispatchById(0xc8, 1) == 0) return nullptr;

    RequestVoicePlayback(handle, ml::math::mtRand(2) + 0x385, 0xc8);
    return nullptr;
}
