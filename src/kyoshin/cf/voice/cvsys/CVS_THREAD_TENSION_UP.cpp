// Voice thread for the lines when the tension rises.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_TENSION_UP.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

namespace cf {

// Only for a party member whose tension is high or highest now.
CVS_THREAD_TENSION_UP* CVS_THREAD_TENSION_UP::create(cf::CfObjectActor* speaker, int tensionLevel) {
    if ((speaker->mKindFlags & cf::CfObject::KIND_PC) == 0) return nullptr;
    if (tensionLevel < TENSION_HIGH) return nullptr;

    if (CCharVoiceMan::claimChannel(0x82, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_TENSION_UP));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_TENSION_UP* thread = new (mem) CVS_THREAD_TENSION_UP(speaker, tensionLevel);
    thread->mState = static_cast<State>(
        &CVS_THREAD_TENSION_UP::speak);
    return thread;
}

// The line for the highest tension, or the one for high tension. Dunban has only the former early in the story.
void CVS_THREAD_TENSION_UP::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_TENSION_UP::answer);

    if (this->mSpeaker != nullptr && !this->mSpeaker->isDead()) {
        if (this->mTensionLevel == TENSION_HIGHEST) {
            this->mIsHighLine = 0;
            if (tryRequestVoice(this->mSpeaker, 0x5DE) != 0) {
                return;
            }
        }

        if (this->mTensionLevel == TENSION_HIGH) {
            int early;
            if (getVoiceMemberId(this->mSpeaker) != cf::CHARA_DUNBAN) {
                early = 0;
            } else {
                early = cf::CfGameManager::getStoryProgress() <= 3;
            }
            if (early) {
                this->mIsHighLine = 0;
                if (tryRequestVoice(this->mSpeaker, 0x5DE) != 0) {
                    return;
                }
            } else {
                this->mIsHighLine = 1;
                if (tryRequestVoice(this->mSpeaker, 0x5DD) != 0) {
                    return;
                }
            }
        }
    }
    this->EndThread();
}

// Another member answers and calls the speaker by name.
void CVS_THREAD_TENSION_UP::answer() {
    if (isThreadVoiceActive()) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_TENSION_UP::waitEnd);
    cf::CfObjectActor* handle = pickLivingMember(this->mSpeaker);
    if (handle != nullptr) {
        int voiceId;
        switch (getVoiceMemberId(this->mSpeaker)) {
        case cf::CHARA_SHULK:
            voiceId = (this->mIsHighLine != 0) ? 0x5DF : 0x5E6;
            break;
        case cf::CHARA_REYN:
            voiceId = (this->mIsHighLine != 0) ? 0x5E0 : 0x5E7;
            break;
        case cf::CHARA_FIORA:
            voiceId = (this->mIsHighLine != 0) ? 0x5E1 : 0x5E8;
            break;
        case cf::CHARA_DUNBAN:
            voiceId = (this->mIsHighLine != 0) ? 0x5E2 : 0x5E9;
            break;
        case cf::CHARA_SHARLA:
            voiceId = (this->mIsHighLine != 0) ? 0x5E3 : 0x5EA;
            break;
        case cf::CHARA_RIKI:
            voiceId = (this->mIsHighLine != 0) ? 0x5E4 : 0x5EB;
            break;
        case cf::CHARA_MELIA:
            voiceId = (this->mIsHighLine != 0) ? 0x5E5 : 0x5EC;
            break;
        default:
            voiceId = -1;
            break;
        }

        // Reyn does not know Riki well yet.
        if (voiceId == 0x5E4 && isEarlyReynAndRiki(handle, this->mSpeaker)) {
            voiceId = 0x89F;
        }
        if (voiceId == 0x5EB && isEarlyReynAndRiki(handle, this->mSpeaker)) {
            voiceId = 0x451;
        }

        if (voiceId > 0) {
            if (tryRequestVoice(handle, voiceId) != 0) {
                return;
            }
        }
    }
    this->EndThread();
}

// Ends the thread when the last line is over.
void CVS_THREAD_TENSION_UP::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

// Removes a voice that goes away.
void CVS_THREAD_TENSION_UP::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (this->mSpeaker == voicePtr) {
        this->mSpeaker = nullptr;
    }
}

int CVS_THREAD_TENSION_UP::GetPriority() {
    return 0x82;
}

} // namespace cf
