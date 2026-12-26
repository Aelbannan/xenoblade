// Voice thread for the lines of a chain attack.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_CHAIN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// The thread only waits; its owner gives it the lines with CCharVoiceMan::playVoice and ends it with
// CCharVoiceMan::endVoice.
cf::CVS_THREAD_CHAIN* cf::CVS_THREAD_CHAIN::create() {
    if (CCharVoiceMan::claimChannel(1, 0) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_CHAIN));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_CHAIN* thread = new (mem) CVS_THREAD_CHAIN();
    thread->mState = static_cast<State>(
        &cf::CVS_THREAD_CHAIN::forgetSpeaker);
    return thread;
}

void cf::CVS_THREAD_CHAIN::forgetSpeaker() {
    if (!isThreadVoiceActive()) {
        mSpeaker = nullptr;
    }
}

void cf::CVS_THREAD_CHAIN::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    if (mSpeaker == voice) {
        mSpeaker = nullptr;
    }
}

int cf::CVS_THREAD_CHAIN::PlayVoice(cf::CfObjectMove* voice, int voiceId) {
    if (isThreadVoiceActive()) {
        stopThreadVoice();
    }

    cf::CfObjectActor* handle = static_cast<cf::CfObjectActor*>(voice);
    mSpeaker = handle;

    return tryRequestVoice(handle, voiceId);
}

int cf::CVS_THREAD_CHAIN::GetPriority() {
    return 1;
}

// A party member was hit; `heavy`: by a critical hit, or it was knocked or blown away. Always returns nullptr.
cf::CVS_THREAD* playHitVoice(cf::CfObjectActor* handle, int heavy) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return nullptr;
    }
    if (handle->isDead()) {
        return nullptr;
    }
    if (static_cast<cf::CfObjectMove&>(*handle).getVoicePriority() == 0x12C) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::claimChannel(0x12C, 1) == 0) {
        return nullptr;
    }
    if (heavy == 0) {
        RequestVoicePlayback(handle, ml::math::mtRand(2) + 0x2BD, 0x12C);
    } else {
        RequestVoicePlayback(handle, 0x2BF, 0x12C);
    }
    return nullptr;
}

// A party member falls. `flag` is not used. Always returns nullptr.
cf::CVS_THREAD* playDeathVoice(cf::CfObjectActor* handle, int flag) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::claimChannel(0xA, 1) == 0) {
        return nullptr;
    }
    RequestVoicePlayback(handle, ml::math::mtRand(2) + 0x321, 0xA);
    return nullptr;
}
