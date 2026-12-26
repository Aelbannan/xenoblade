// Voice thread for the lines when a member wakes another one who fainted.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_FAINT.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_CHAIN.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Both must be party members.
CVS_THREAD_FAINT* CVS_THREAD_FAINT::create(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer) {
    if (!(speaker->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (!(answerer->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (CCharVoiceMan::claimChannel(0xF0, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_FAINT));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_FAINT* thread = new (mem) CVS_THREAD_FAINT(speaker, answerer);
    thread->mState = static_cast<State>(
        &CVS_THREAD_FAINT::speak);
    return thread;
}

// The helper speaks.
void CVS_THREAD_FAINT::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_FAINT::answer);

    cf::CfObjectActor* speaker = this->mSpeaker;
    if (speaker != nullptr) {
        if (!speaker->isDead()) {
            speaker = this->mSpeaker;
            if (tryRequestVoice(speaker, ml::math::mtRand(2) + 0x709) == 0) {
                this->EndThread();
            }
        }
    }
}

// The one who was woken answers.
void CVS_THREAD_FAINT::answer() {
    if (isThreadVoiceActive()) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_FAINT::waitEnd);

    cf::CfObjectActor* speaker = this->mAnswerer;
    if (speaker != nullptr) {
        if (!speaker->isDead()) {
            int voiceId = ml::math::mtRand(2) != 0 ? 0x70B : 0x712;
            speaker = this->mAnswerer;
            if (tryRequestVoice(speaker, voiceId) == 0) {
                this->EndThread();
            }
        }
    }
}

// Ends the thread when the last line is over.
void CVS_THREAD_FAINT::waitEnd() {
    if (!isThreadVoiceActive()) {
        this->EndThread();
    }
}

void CVS_THREAD_FAINT::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (mSpeaker == voicePtr) {
        this->mSpeaker = nullptr;
    }

    if (mAnswerer == voicePtr) {
        this->mAnswerer = nullptr;
    }
}

int CVS_THREAD_FAINT::GetPriority() {
    return 0xF0;
}

} // namespace cf

// The leader falls. Always returns nullptr.
cf::CVS_THREAD* playFaintVoice(cf::CfObjectActor* handle) {
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (cf::CCharVoiceMan::claimChannel(0xa, 1) == 0) return nullptr;
    if (static_cast<cf::CfObjectMove&>(*handle).getVoicePriority() == 0xa) return nullptr;

    RequestVoicePlayback(handle, 0x2bf, 0xa);
    return nullptr;
}
