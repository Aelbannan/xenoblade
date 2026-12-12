// cf::CVS_THREAD_TENSION_UP: voice thread for tension-up audio events.
// Retail .text order: create, update, selectAndPlay, tryRunSlotAction,
// DetachThreadVoice, GetPriority. The vtable, RTTI and state PMF constants
// are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_TENSION_UP.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"

extern "C" CVoiceHandle* HpVoice_PickIdleVoice(CVoiceHandle* exclude);

namespace cf {

// us-802ab51c
// Factory for CVS_THREAD_TENSION_UP. The owner's factory-active flag (bit 1
// of 0x3F00) must be set and the thread index must be >= 3; the priority
// slot is reserved first, then the object is placement-constructed in the
// voice arena and the first voice-event handler is installed.
CVS_THREAD_TENSION_UP* CVS_THREAD_TENSION_UP::create(CVoiceHandle* owner, int index) {
    if ((owner->field_0x3F00 & 2) == 0) return NULL;
    if (index < 3) return NULL;

    if (CCharVoiceMan_DispatchById(0x82, 1) == NULL) return NULL;

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_TENSION_UP));
    if (mem == NULL) return NULL;

    CVS_THREAD_TENSION_UP* self = new (mem) CVS_THREAD_TENSION_UP(owner, index);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_TENSION_UP::update);
    return self;
}

// us-802ab628 (TensUp_Update)
// Update function: reloads the slot-state triple, checks voice state,
// plays appropriate voice ID (0x5DE standard or 0x5DD reversed).
// Control flow: a live voice (or a successful play) returns directly;
// otherwise the playback-start virtual runs as a common tail.
void CVS_THREAD_TENSION_UP::update() {
    CVS_THREAD_TENSION_UP* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_TENSION_UP::selectAndPlay);
    CVoiceHandle* handle = self->field_0x20;

    if (handle != NULL) {
        // Voice still active: nothing to do.
        if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() != 0) {
            goto tail;
        }

        if (self->field_0x24 == 4) {
            handle = self->field_0x20;
            self->field_0x28 = 0;
            CCharVoice* embedded = (CCharVoice*)handle;
            if (handle != NULL) {
                embedded = &handle->voice;
            }
            if (TryRequestVoice(self, embedded, 0x5DE) != 0) {
                return;
            }
        }

        if (self->field_0x24 == 3) {
            int ownerState = HpVoice_MapSubState(self->field_0x20);
            int isThird;
            if (ownerState != 4) {
                isThird = 0;
            } else {
                u32 x = cf::CfGameManager::getQueuedFileEventCount();
                // Retail lowers this unsigned compare via the branchless
                // subfic/li/orc/srwi/subf/srwi idiom.
                isThird = (int)(x <= 3);
            }

            if (isThird != 0) {
                handle = self->field_0x20;
                self->field_0x28 = 0;
                CCharVoice* embedded = (CCharVoice*)handle;
                if (handle != NULL) {
                    embedded = &handle->voice;
                }
                if (TryRequestVoice(self, embedded, 0x5DE) != 0) {
                    return;
                }
            } else {
                handle = self->field_0x20;
                self->field_0x28 = 1;
                CCharVoice* embedded = (CCharVoice*)handle;
                if (handle != NULL) {
                    embedded = &handle->voice;
                }
                if (TryRequestVoice(self, embedded, 0x5DD) != 0) {
                    return;
                }
            }
        }
    }

tail:
    self->PlayThreadVoice();
}

// us-802ab784 (TensUp_SelectAndPlay)
// Voice-select and play function. Reloads slot-state, finds a free handle,
// selects voice ID based on owner state and flag.
void CVS_THREAD_TENSION_UP::selectAndPlay() {
    CVS_THREAD_TENSION_UP* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    int voiceId;

    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_TENSION_UP::tryRunSlotAction);
    CVoiceHandle* handle = self->field_0x20;

    handle = HpVoice_PickIdleVoice(handle);
    if (handle == NULL) {
        goto fallback;
    }

    // Retail lowers this as a sequential cmpwi/beq chain over the owner state;
    // each arm re-reads the flag byte.
    switch (HpVoice_MapSubState(self->field_0x20)) {
    case 1:
        voiceId = (self->field_0x28 != 0) ? 0x5DF : 0x5E6;
        break;
    case 2:
        voiceId = (self->field_0x28 != 0) ? 0x5E0 : 0x5E7;
        break;
    case 3:
        voiceId = (self->field_0x28 != 0) ? 0x5E1 : 0x5E8;
        break;
    case 4:
        voiceId = (self->field_0x28 != 0) ? 0x5E2 : 0x5E9;
        break;
    case 5:
        voiceId = (self->field_0x28 != 0) ? 0x5E3 : 0x5EA;
        break;
    case 6:
        voiceId = (self->field_0x28 != 0) ? 0x5E4 : 0x5EB;
        break;
    case 7:
        voiceId = (self->field_0x28 != 0) ? 0x5E5 : 0x5EC;
        break;
    default:
        voiceId = -1;
        break;
    }

    // Special-case overrides checked against the freshly selected ID.
    if (voiceId == 0x5E4 && HpVoice_CheckPair26((CVoiceHandleState*)handle, (CVoiceHandleState*)self->field_0x20) != 0) {
        voiceId = 0x89F;
    }
    if (voiceId == 0x5EB && HpVoice_CheckPair26((CVoiceHandleState*)handle, (CVoiceHandleState*)self->field_0x20) != 0) {
        voiceId = 0x451;
    }

    if (voiceId > 0) {
        // Bias the handle to its embedded CCharVoice (+0x3E9C) IN PLACE -
        // retail reuses the handle register for the biased pointer.
        if (handle != NULL) {
            handle = (CVoiceHandle*)&handle->voice;
        }
        if (TryRequestVoice(self, (CCharVoice*)handle, voiceId) != 0) {
            return;
        }
    }

fallback:
    self->PlayThreadVoice();
}

// us-802ab968 (TensUp_TryRunSlotAction)
// Completion callback: if no active voice is playing, invoke the
// playback-start virtual (CVS_THREAD::PlayThreadVoice, vtable slot 2).
void CVS_THREAD_TENSION_UP::tryRunSlotAction() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802ab9b0 (TensUp_RemoveVoice)
// Remove a voice by matching its embedded CCharVoice pointer against the
// single slot (field_0x20). A CVoiceHandle stores the CCharVoice at offset
// 0x3E9C, so a non-null handle is biased by 0x3E9C before comparing.
void CVS_THREAD_TENSION_UP::DetachThreadVoice(CCharVoice* voicePtr) {
    CVS_THREAD_TENSION_UP* self = this;
    CVS_THREAD::DetachThreadVoice(voicePtr);

    CVoiceHandle* handle = self->field_0x20;
    CCharVoice* biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->field_0x20 = NULL;
    }
}

// us-802aba08
int CVS_THREAD_TENSION_UP::GetPriority() {
    return 0x82;
}

} // namespace cf
