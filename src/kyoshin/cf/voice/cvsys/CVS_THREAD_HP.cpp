// Voice thread for the lines when a party member is low on HP.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HP.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// name-guess. Chooses the line for a change of HP; -1 when there is none.
static int selectHpVoice(cf::CfObjectActor* handle, int change) {
    if (!handle->isDead()) {
        f32 den = handle->getMaxHp();
        f32 before = (handle->getHp() - change) / den;
        den = handle->getMaxHp();
        f32 now = handle->getHp() / den;
        if (now <= 0.1f && 0.1f < before) {
            return 0x516;
        }
        if (now <= 0.5f && 0.5f < before) {
            return 0x515;
        }
    }
    return -1;
}

// Creates the thread when a loss of HP (`change` < 0) crosses 50 or 10 percent.
CVS_THREAD_HP* CVS_THREAD_HP::create(cf::CfObjectActor* handle, int change) {
    if (change >= 0) {
        return nullptr;
    }
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return nullptr;
    }

    int voiceId = selectHpVoice(handle, change);

    if (voiceId <= 0) {
        return nullptr;
    }

    if (CCharVoiceMan::claimChannel(0xD2, 1) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_HP));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_HP* thread = new (mem) CVS_THREAD_HP(handle, voiceId);
    thread->mState = static_cast<State>(
        &CVS_THREAD_HP::speak);
    return thread;
}

// The member itself speaks.
void CVS_THREAD_HP::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_HP::answer);

    cf::CfObjectActor* handle = this->mSpeaker;
    if (handle != nullptr && !handle->isDead()) {
        if (tryRequestVoice(this->mSpeaker, this->mVoiceId) == 0) {
            this->EndThread();
        }
    }
}

// Another one answers.
void CVS_THREAD_HP::answer() {
    if (isThreadVoiceActive()) {
        return;
    }
    mState = static_cast<State>(
        &CVS_THREAD_HP::waitEnd);

    cf::CfObjectActor* handle = pickLivingMember(this->mSpeaker);
    if (handle == nullptr) {
        this->EndThread();
        return;
    }
    if (tryRequestVoice(handle, ml::math::mtRand(2) + 0x51F) == 0) {
        this->EndThread();
    }
}

void CVS_THREAD_HP::waitEnd() {
    if (!isThreadVoiceActive()) {
        this->EndThread();
    }
}

void CVS_THREAD_HP::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);

    if (mSpeaker == voice) {
        mSpeaker = nullptr;
    }
}

int CVS_THREAD_HP::GetPriority() {
    return 0xD2;
}

} // namespace cf

// The leader jumps. Always returns nullptr.
cf::CVS_THREAD* playJumpVoice(cf::CfObjectActor* handle) {
    if (handle == nullptr) {
        return nullptr;
    }
    if (handle != cf::CfGameManager::getPlayer(0)) {
        return nullptr;
    }
    if (handle->isDead()) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::claimChannel(0x136, 1) == 0) {
        return nullptr;
    }
    RequestVoicePlayback(handle, ml::math::mtRand(2) + 0xED9, 0x136);
    return nullptr;
}

// A party member reaches a new level. Always returns nullptr.
cf::CVS_THREAD* playLevelUpVoice(cf::CfObjectActor* handle) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return nullptr;
    }
    if (handle->isDead()) {
        return nullptr;
    }
    if (cf::CCharVoiceMan::claimChannel(0x41, 1) == 0) {
        return nullptr;
    }

    RequestVoicePlayback(handle, ml::math::mtRand(3) + 0xC81, 0x41);
    return nullptr;
}
