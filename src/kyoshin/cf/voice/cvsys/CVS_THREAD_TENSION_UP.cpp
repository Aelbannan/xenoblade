// Voice thread for the lines when the tension rises.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_TENSION_UP.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"


namespace cf {

// Factory for CVS_THREAD_TENSION_UP. The owner's factory-active flag (bit 1
// of 0x3F00) must be set and the thread index must be >= 3; the priority
// slot is reserved first, then the object is placement-constructed in the
// voice arena and the first voice-event handler is installed.
CVS_THREAD_TENSION_UP* CVS_THREAD_TENSION_UP::create(cf::CfObjectActor* owner, int index) {
    if ((owner->unk64 & 2) == 0) return NULL;
    if (index < 3) return NULL;

    if (CCharVoiceMan_DispatchById(0x82, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_TENSION_UP));
    if (mem == NULL) return NULL;

    CVS_THREAD_TENSION_UP* self = new (mem) CVS_THREAD_TENSION_UP(owner, index);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_TENSION_UP::update);
    return self;
}

// Plays the first line: 0x5DE, or 0x5DD (with the answers reversed) at step 3
// unless member 4 speaks early in the story.
void CVS_THREAD_TENSION_UP::update() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_TENSION_UP::selectAndPlay);

    if (this->voiceHandle != NULL && this->voiceHandle->CActorParam_isBattleLocked() == 0) {
        if (this->threadIndex == 4) {
            this->reversedFlag = 0;
            if (TryRequestVoice(this, this->voiceHandle, 0x5DE) != 0) {
                return;
            }
        }

        if (this->threadIndex == 3) {
            int early;
            if (HpVoice_MapSubState(this->voiceHandle) != 4) {
                early = 0;
            } else {
                early = cf::CfGameManager::getQueuedFileEventCount() <= 3;
            }
            if (early) {
                this->reversedFlag = 0;
                if (TryRequestVoice(this, this->voiceHandle, 0x5DE) != 0) {
                    return;
                }
            } else {
                this->reversedFlag = 1;
                if (TryRequestVoice(this, this->voiceHandle, 0x5DD) != 0) {
                    return;
                }
            }
        }
    }
    this->PlayThreadVoice();
}

// Voice-select and play function. Reloads slot-state, finds a free handle,
// selects voice ID based on owner state and flag.
void CVS_THREAD_TENSION_UP::selectAndPlay() {
    if (IsThreadVoiceActive(this) != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_TENSION_UP::tryRunSlotAction);
    cf::CfObjectActor* handle = HpVoice_PickIdleVoice(this->voiceHandle);
    if (handle != NULL) {
        int voiceId;
        switch (HpVoice_MapSubState(this->voiceHandle)) {
        case 1:
            voiceId = (this->reversedFlag != 0) ? 0x5DF : 0x5E6;
            break;
        case 2:
            voiceId = (this->reversedFlag != 0) ? 0x5E0 : 0x5E7;
            break;
        case 3:
            voiceId = (this->reversedFlag != 0) ? 0x5E1 : 0x5E8;
            break;
        case 4:
            voiceId = (this->reversedFlag != 0) ? 0x5E2 : 0x5E9;
            break;
        case 5:
            voiceId = (this->reversedFlag != 0) ? 0x5E3 : 0x5EA;
            break;
        case 6:
            voiceId = (this->reversedFlag != 0) ? 0x5E4 : 0x5EB;
            break;
        case 7:
            voiceId = (this->reversedFlag != 0) ? 0x5E5 : 0x5EC;
            break;
        default:
            voiceId = -1;
            break;
        }

        // Special-case overrides checked against the freshly selected ID.
        if (voiceId == 0x5E4 && HpVoice_CheckPair26(handle, this->voiceHandle) != 0) {
            voiceId = 0x89F;
        }
        if (voiceId == 0x5EB && HpVoice_CheckPair26(handle, this->voiceHandle) != 0) {
            voiceId = 0x451;
        }

        if (voiceId > 0) {
            if (TryRequestVoice(this, handle, voiceId) != 0) {
                return;
            }
        }
    }
    this->PlayThreadVoice();
}

// Completion callback: if no active voice is playing, invoke the
// playback-start virtual (CVS_THREAD::PlayThreadVoice, vtable slot 2).
void CVS_THREAD_TENSION_UP::tryRunSlotAction() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// Removes a voice that goes away.
void CVS_THREAD_TENSION_UP::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    cf::CfObjectActor* handle = this->voiceHandle;
    cf::CfObjectMove* biased = handle;
    if (biased == voicePtr) {
        this->voiceHandle = NULL;
    }
}

int CVS_THREAD_TENSION_UP::GetPriority() {
    return 0x82;
}

} // namespace cf
