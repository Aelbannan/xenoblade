// Voice thread for the lines when the tension rises.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_TENSION_UP.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId


namespace cf {

// Factory for CVS_THREAD_TENSION_UP. The owner's factory-active flag (bit 1
// of 0x3F00) must be set and the thread index must be >= 3; the priority
// slot is reserved first, then the object is placement-constructed in the
// voice arena and the first voice-event handler is installed.
CVS_THREAD_TENSION_UP* CVS_THREAD_TENSION_UP::create(cf::CfObjectActor* owner, int index) {
    if ((owner->mKindFlags & cf::CfObject::KIND_PC) == 0) return nullptr;
    if (index < 3) return nullptr;

    if (CCharVoiceMan::dispatchById(0x82, 1) == 0) return nullptr;

    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_TENSION_UP));
    if (mem == nullptr) return nullptr;

    CVS_THREAD_TENSION_UP* thread = new (mem) CVS_THREAD_TENSION_UP(owner, index);
    thread->mState = static_cast<State>(
        &CVS_THREAD_TENSION_UP::update);
    return thread;
}

// Plays the first line: 0x5DE, or 0x5DD (with the answers reversed) at step 3
// unless member 4 speaks early in the story.
void CVS_THREAD_TENSION_UP::update() {
    mState = static_cast<State>(
        &CVS_THREAD_TENSION_UP::selectAndPlay);

    if (this->voiceHandle != nullptr && this->voiceHandle->isDead() == 0) {
        if (this->threadIndex == 4) {
            this->reversedFlag = 0;
            if (tryRequestVoice(this->voiceHandle, 0x5DE) != 0) {
                return;
            }
        }

        if (this->threadIndex == 3) {
            int early;
            if (getVoiceMemberId(this->voiceHandle) != 4) {
                early = 0;
            } else {
                early = cf::CfGameManager::getStoryProgress() <= 3;
            }
            if (early) {
                this->reversedFlag = 0;
                if (tryRequestVoice(this->voiceHandle, 0x5DE) != 0) {
                    return;
                }
            } else {
                this->reversedFlag = 1;
                if (tryRequestVoice(this->voiceHandle, 0x5DD) != 0) {
                    return;
                }
            }
        }
    }
    this->EndThread();
}

// Voice-select and play function. Reloads slot-state, finds a free handle,
// selects voice ID based on owner state and flag.
void CVS_THREAD_TENSION_UP::selectAndPlay() {
    if (isThreadVoiceActive() != 0) {
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_TENSION_UP::tryRunSlotAction);
    cf::CfObjectActor* handle = pickLivingMember(this->voiceHandle);
    if (handle != nullptr) {
        int voiceId;
        switch (getVoiceMemberId(this->voiceHandle)) {
        case cf::CHARA_SHULK:
            voiceId = (this->reversedFlag != 0) ? 0x5DF : 0x5E6;
            break;
        case cf::CHARA_REYN:
            voiceId = (this->reversedFlag != 0) ? 0x5E0 : 0x5E7;
            break;
        case cf::CHARA_FIORA:
            voiceId = (this->reversedFlag != 0) ? 0x5E1 : 0x5E8;
            break;
        case cf::CHARA_DUNBAN:
            voiceId = (this->reversedFlag != 0) ? 0x5E2 : 0x5E9;
            break;
        case cf::CHARA_SHARLA:
            voiceId = (this->reversedFlag != 0) ? 0x5E3 : 0x5EA;
            break;
        case cf::CHARA_RIKI:
            voiceId = (this->reversedFlag != 0) ? 0x5E4 : 0x5EB;
            break;
        case cf::CHARA_MELIA:
            voiceId = (this->reversedFlag != 0) ? 0x5E5 : 0x5EC;
            break;
        default:
            voiceId = -1;
            break;
        }

        // Special-case overrides checked against the freshly selected ID.
        if (voiceId == 0x5E4 && isVoicePair26(handle, this->voiceHandle) != 0) {
            voiceId = 0x89F;
        }
        if (voiceId == 0x5EB && isVoicePair26(handle, this->voiceHandle) != 0) {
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

void CVS_THREAD_TENSION_UP::tryRunSlotAction() {
    if (isThreadVoiceActive() == 0) {
        EndThread();
    }
}

// Removes a voice that goes away.
void CVS_THREAD_TENSION_UP::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    if (this->voiceHandle == voicePtr) {
        this->voiceHandle = nullptr;
    }
}

int CVS_THREAD_TENSION_UP::GetPriority() {
    return 0x82;
}

} // namespace cf
