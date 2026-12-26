// Voice thread for the lines about the party answerer.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_PARTY_GAGE.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// name-guess
static u32 sPartyGageFullVoiceIds[2] = { 0x659, 0x65A };

namespace cf {

// Only when the gauge fills one of its three parts (100 each); at 300 every gain counts.
CVS_THREAD_PARTY_GAGE* CVS_THREAD_PARTY_GAGE::create(int value, int oldValue) {
    if (value <= oldValue) return nullptr;
    if (countLivingMembers(nullptr) < 2) return nullptr;

    int level;
    if (value >= 300) {
        level = CVS_THREAD_PARTY_GAGE::LEVEL_FULL;
    } else if (oldValue < 200 && value >= 200) {
        level = CVS_THREAD_PARTY_GAGE::LEVEL_2;
    } else if (oldValue < 100 && value >= 100) {
        level = CVS_THREAD_PARTY_GAGE::LEVEL_1;
    } else {
        return nullptr;
    }

    cf::CfObjectActor* speaker = pickLivingMember(nullptr);
    cf::CfObjectActor* answerer = pickLivingMember(speaker);
    if (speaker == nullptr) return nullptr;
    if (CCharVoiceMan::claimChannel(0x8c, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_PARTY_GAGE));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_PARTY_GAGE* thread = new (mem) CVS_THREAD_PARTY_GAGE(speaker, answerer, (u32)level);
    thread->mState = static_cast<State>(
        &CVS_THREAD_PARTY_GAGE::speak);
    return thread;
}


// One member is glad about the gauge.
void CVS_THREAD_PARTY_GAGE::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_PARTY_GAGE::answer);
    cf::CfObjectActor* speaker = this->mSpeaker;

    if (speaker != nullptr && !speaker->isDead()) {
        // Choose the voice ID based on the answerer-change threshold level.
        int voiceId = -1;
        switch ((s32)this->mLevel) {
        case CVS_THREAD_PARTY_GAGE::LEVEL_1:
            voiceId = 0x641;
            break;
        case CVS_THREAD_PARTY_GAGE::LEVEL_2:
            voiceId = 0x641 + (isEarlyFiora(this->mSpeaker) == 0);
            break;
        case CVS_THREAD_PARTY_GAGE::LEVEL_FULL:
            voiceId = sPartyGageFullVoiceIds[ml::math::mtRand(2)];
            break;
        }

        cf::CfObjectMove* voicePtr = this->mSpeaker;
        if (tryRequestVoice(voicePtr, voiceId) != 0) return;
    }
    this->EndThread();
}

// Another one answers and calls the speaker by name.
void CVS_THREAD_PARTY_GAGE::answer() {
    if (isThreadVoiceActive()) return;

    mState = static_cast<State>(
        &CVS_THREAD_PARTY_GAGE::waitEnd);

    if (this->mSpeaker != nullptr && this->mAnswerer != nullptr &&
        !this->mAnswerer->isDead()) {
        int memberId = getVoiceMemberId(this->mSpeaker);
        int voiceId = -1;
        switch ((s32)this->mLevel) {
        case CVS_THREAD_PARTY_GAGE::LEVEL_1:
            if (isVoiceMemberId(memberId)) voiceId = memberId + 0x643;
            break;
        case CVS_THREAD_PARTY_GAGE::LEVEL_2:
            if (isVoiceMemberId(memberId)) voiceId = memberId + 0x64a;
            break;
        case CVS_THREAD_PARTY_GAGE::LEVEL_FULL:
            voiceId = ml::math::mtRand(3) + 0x65b;
            break;
        }

        // Members who do not know each other well yet say something else.
        if (voiceId == 0x649) {
            if (isEarlyReynAndRiki(this->mAnswerer, this->mSpeaker)) voiceId = 0x65b;
        }
        if (voiceId == 0x657) {
            if (isEarlyReynAndRiki(this->mAnswerer, this->mSpeaker)) voiceId = 0x65d;
        }
        if (voiceId == 0x64d) {
            if (isEarlyShulkAndFiora(this->mAnswerer, this->mSpeaker)) voiceId = 0x5e8;
        }

        if (voiceId > 0) {
            if (tryRequestVoice(this->mAnswerer, voiceId) != 0) return;
        }
    }
    this->EndThread();
}

// Ends the thread when the last line is over.
void CVS_THREAD_PARTY_GAGE::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

void CVS_THREAD_PARTY_GAGE::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    cf::CfObjectActor* handle = mSpeaker;
    cf::CfObjectMove* embedded = handle;
    if (embedded == voice) {
        mSpeaker = nullptr;
    }

    handle = mAnswerer;
    embedded = handle;
    if (embedded == voice) {
        mAnswerer = nullptr;
    }
}

int CVS_THREAD_PARTY_GAGE::GetPriority() {
    return 0x8C;
}

} // namespace cf


// A party member could not hurt an enemy with armour. Always returns nullptr.
cf::CVS_THREAD* playGuardedVoice(cf::CfObjectActor* handle) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) return nullptr;
    if (handle->isDead()) return nullptr;
    if (cf::CCharVoiceMan::claimChannel(0xc8, 1) == 0) return nullptr;

    RequestVoicePlayback(handle, ml::math::mtRand(2) + 0x385, 0xc8);
    return nullptr;
}
