// Voice thread for the lines when a member is revived.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_REVIVE.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Both must be party members.
CVS_THREAD_REVIVE* CVS_THREAD_REVIVE::create(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer) {
    if (!(speaker->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (!(answerer->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (CCharVoiceMan::claimChannel(0xE6, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_REVIVE));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_REVIVE* thread = new (mem) CVS_THREAD_REVIVE(speaker, answerer);
    thread->mState = static_cast<State>(
        &CVS_THREAD_REVIVE::speak);
    return thread;
}

// The one who revives speaks.
void CVS_THREAD_REVIVE::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_REVIVE::answer);

    if (mSpeaker == nullptr) return;
    if (mAnswerer == nullptr) return;

    if (mSpeaker->isDead()) return;

    int memberId = getVoiceMemberId(mAnswerer);

    if (isVoiceMemberId(memberId) &&
        !isEarlyReynAndRiki(mSpeaker, mAnswerer) &&
        ml::math::mtRand(2) != 0) {
        // A line with the name of the other one.
        if (tryRequestVoice(mSpeaker, memberId + 0x204) == 0) {
            EndThread();
        }
    } else {
        if (tryRequestVoice(mSpeaker, 0x21E) == 0) {
            EndThread();
        }
    }
}

// The revived member answers; another line when the tension is high.
void CVS_THREAD_REVIVE::answer() {
    if (isThreadVoiceActive()) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_REVIVE::waitEnd);

    if (mAnswerer != nullptr) {
        if (mAnswerer->getTensionLevel() >= TENSION_HIGH) {
            if (tryRequestVoice(mAnswerer, 0x711) == 0) {
                EndThread();
            }
        } else {
            int voiceId = ml::math::mtRand(2) != 0 ? 0x710 : 0x714;
            if (tryRequestVoice(mAnswerer, voiceId) == 0) {
                EndThread();
            }
        }
    }
}

// Ends the thread when the last line is over.
void CVS_THREAD_REVIVE::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

void CVS_THREAD_REVIVE::DetachThreadVoice(cf::CfObjectMove* voice) {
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

int CVS_THREAD_REVIVE::GetPriority() {
    return 0xE6;
}

} // namespace cf

// The line for the result of an art with a random effect; `result` is the number of the effect.
cf::CVS_THREAD* playRandomArtsVoice(cf::CfObjectActor* handle, int result) {
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (handle->isDead()) return nullptr;

    if (cf::CCharVoiceMan::claimChannel(0x6E, 1) == 0) return nullptr;

    RequestVoicePlayback(handle, result + 0x1005, 0x6E);
    return nullptr;
}

// Riki hands out battle items.
cf::CVS_THREAD* playItemVoice(cf::CfObjectActor* handle) {
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (handle->isDead()) return nullptr;

    if (cf::CCharVoiceMan::claimChannel(0x3C, 1) == 0) return nullptr;

    RequestVoicePlayback(handle, 0x100E, 0x3C);
    return nullptr;
}
