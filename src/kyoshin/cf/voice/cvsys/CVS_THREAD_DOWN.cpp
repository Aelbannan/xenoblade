// Voice thread for the lines when a member helps up another one who was knocked down.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_DOWN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
namespace cf {

// Both must be party members.
CVS_THREAD_DOWN* CVS_THREAD_DOWN::create(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer) {
    if (!(speaker->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (!(answerer->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (CCharVoiceMan::claimChannel(0xF0, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_DOWN));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_DOWN* thread = new (mem) CVS_THREAD_DOWN(speaker, answerer);
    thread->mState = static_cast<State>(
        &CVS_THREAD_DOWN::speak);
    return thread;
}

// The helper speaks.
void CVS_THREAD_DOWN::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_DOWN::answer);
    cf::CfObjectActor* speaker = this->mSpeaker;

    if (speaker != nullptr) {
        if (!speaker->isDead()) {
            speaker = this->mSpeaker;
            if (tryRequestVoice(speaker, ml::math::mtRand(2) + 0x70C) == 0) {
                this->EndThread();
            }
        }
    }
}

// The one who was helped answers.
void CVS_THREAD_DOWN::answer() {
    if (isThreadVoiceActive()) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_DOWN::waitEnd);
    cf::CfObjectActor* speaker = this->mAnswerer;

    if (speaker != nullptr) {
        if (!speaker->isDead()) {
            int voiceId = (ml::math::mtRand(2) != 0) ? 0x70E : 0x713;
            speaker = this->mAnswerer;
            if (tryRequestVoice(speaker, voiceId) == 0) {
                this->EndThread();
            }
        }
    }
}

// Ends the thread when the last line is over.
void CVS_THREAD_DOWN::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

void CVS_THREAD_DOWN::DetachThreadVoice(cf::CfObjectMove* voice) {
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

int CVS_THREAD_DOWN::GetPriority() {
    return 0xF0;
}

} // namespace cf
