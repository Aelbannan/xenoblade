// Voice thread for the lines when a member encourages another one ("hage" is short for the Japanese hagemasu, name-guess).

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {

// Both must be party members.
CVS_THREAD_HAGE* CVS_THREAD_HAGE::create(cf::CfObjectActor* speaker, cf::CfObjectActor* answerer) {
    if (!(speaker->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;
    if (!(answerer->mKindFlags & cf::CfObject::KIND_PC)) return nullptr;

    if (CCharVoiceMan::claimChannel(0xF0, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_HAGE));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_HAGE* thread = new (mem) CVS_THREAD_HAGE(speaker, answerer);
    thread->mState = static_cast<State>(
        &CVS_THREAD_HAGE::speak);
    return thread;
}

// The one who encourages speaks.
void CVS_THREAD_HAGE::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_HAGE::answer);
    cf::CfObjectActor* handle = this->mSpeaker;

    if (handle == nullptr) return;
    if (this->mAnswerer == nullptr) return;

    if (handle->isDead()) return;

    int memberId = getVoiceMemberId(this->mAnswerer);
    int voiceId = -1;

    while (voiceId == -1) {
        int roll = ml::math::mtRand(4);
        switch (roll) {
        default: // a line with the name of the other one, else another try
            if (isVoiceMemberId(memberId) &&
                !isEarlyReynAndRiki(this->mSpeaker, this->mAnswerer)) {
                voiceId = memberId + 0xC1C;
            }
            break;
        case 1:
            voiceId = 0xC24;
            break;
        case 2:
            voiceId = 0xC25;
            break;
        case 3:
            voiceId = 0xC26;
            break;
        }
    }

    cf::CfObjectActor* playHandle = this->mSpeaker;
    if (tryRequestVoice(playHandle, voiceId) == 0) {
        this->EndThread();
    }
}

// The other one answers.
void CVS_THREAD_HAGE::answer() {
    if (!isThreadVoiceActive()) {
        mState = static_cast<State>(
            &CVS_THREAD_HAGE::waitEnd);
        cf::CfObjectActor* handle = this->mAnswerer;

        if (handle != nullptr) {
            if (!handle->isDead()) {
                cf::CfObjectActor* tmpHandle = this->mAnswerer;
                cf::CfObjectMove* voicePtr = tmpHandle;
                int voiceId = ml::math::mtRand(2);
                voiceId += 0xC27;
                if (tryRequestVoice(voicePtr, voiceId) == 0) {
                    this->EndThread();
                }
            }
        }
    }
}

// Ends the thread when the last line is over.
void CVS_THREAD_HAGE::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

void CVS_THREAD_HAGE::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (mSpeaker == voicePtr) {
        this->mSpeaker = nullptr;
    }

    if (mAnswerer == voicePtr) {
        this->mAnswerer = nullptr;
    }
}

int CVS_THREAD_HAGE::GetPriority() {
    return 0xF0;
}

} // namespace cf
