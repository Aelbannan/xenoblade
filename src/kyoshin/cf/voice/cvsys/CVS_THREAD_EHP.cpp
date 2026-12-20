// cf::CVS_THREAD_EHP: voice thread for EHP gauge sequences.
// Retail .text order: create, selectEhpVoiceByHp, startEhpVoice,
// advanceEhpSlotIndex, playEhpSlot2, EhpVxOnComplete, DetachThreadVoice,
// GetPriority, then the free selectEhpVoicePair and playEhpStartVoice. The
// vtable, RTTI and state PMF constants are emitted by the compiler (their
// .data order follows the first-use order below).

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_EHP.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/math/Random.hpp"
#include <string.h>
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// TU-local helper declarations (moved from CVS_THREAD_EHP.hpp).
// Manager-flag view over the voice-handle allocation: the flag word lives at
// +0x3F08 (bit 15 = EHP playback enabled).

// 4-byte-strided walk view over the rotating handle slots: each step lands
// one cf::CfObjectActor* later, with the slot always seen at offset 0x2C.
struct CVSlotWalk {
    u8 _00[0x2C];
    cf::CfObjectActor* slot;
};

extern "C" {
int RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);
cf::CfObjectActor* HpVoice_PickIdleVoice(cf::CfObjectActor* exclude);
}

namespace cf {

// us-802a8608 (factory __ct__802A5ED4)
// EHP thread factory. Gates on a negative third parameter and manager flag
// bit 2 (word at handle +0x3F00), then on the owner's HP ratio: the gauge
// fraction (max/cur) must be at most 0.0 (or 0.3 in the duplicated
// re-check) while (max-hp)/cur exceeds it. Allocates the 0xB4 handle buffer and the
// 0x48-byte object, placement-constructs it (the inline ctor zeroes the
// rotating slots and randomizes the rotation direction) and installs the
// first voice-event handler. Returns NULL on any gate failure.
CVS_THREAD_EHP* CVS_THREAD_EHP::create(cf::CfObjectActor* handle, cf::CfObjectActor* owner2, s32 hp) {
    if (hp >= 0) {
        return NULL;
    }
    if ((handle->unk64 & 4) == 0) {
        return NULL;
    }

    // Gauge test (same shape as selectEhpVoiceByHp): ratio = (max - hp) / cur,
    // frac = max / cur; first against 0.0, then against 0.3.
    {
        cf::CActorParam* gauge = (cf::CActorParam*)handle;
        float cur = gauge->CActorParam_getDamageScale();
        float ratio = (gauge->CActorParam_getHp() - hp) / cur;
        cur = gauge->CActorParam_getDamageScale();
        float frac = gauge->CActorParam_getHp() / cur;
        int ok = frac <= 0.0f && 0.0f < ratio;
        if (ok == 0) {
            float cur = gauge->CActorParam_getDamageScale();
            float ratio = (gauge->CActorParam_getHp() - hp) / cur;
            cur = gauge->CActorParam_getDamageScale();
            float frac = gauge->CActorParam_getHp() / cur;
            int ok = frac <= 0.3f && 0.3f < ratio;
            if (ok == 0) {
                return NULL;
            }
        }
    }

    // Reserve the priority slot, then placement-construct the object in
    // the voice arena and install the first voice-event handler.
    if (CCharVoiceMan_DispatchById(0xB4, 1) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_EHP));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_EHP* thread = new (mem) CVS_THREAD_EHP(handle, owner2, hp);
    thread->mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::selectEhpVoiceByHp);
    return thread;
}

// us-802a88b0 (selectEhpVoiceByHp)
// EHP playback selector driven by the owner's HP gauge. Gates on both owner
// slots being live, reads the HP ratio through the gauge object's float
// getters (CActorParam +0x128/+0x12C), and either collects free rotating slots (low-gauge
// case) or plays a random damage voice on slot 0x24's embedded CCharVoice
// (high-gauge case). Falls back to the playback-start virtual otherwise.
void CVS_THREAD_EHP::selectEhpVoiceByHp() {
    CVS_THREAD_EHP* self = this;
    if (self->mGaugeActor != NULL && self->mOwnerActor != NULL &&
        self->mOwnerActor->CActorParam_isBattleLocked() == 0) {
        // Gauge computation (textually duplicated in retail):
        //   ratio = (max - hp) / cur, then cur is re-fetched and
        //   frac = max / cur.
        float hp = (float)self->mHp;
        cf::CfObjectActor* gauge = self->mGaugeActor;
        float cur = gauge->CActorParam_getDamageScale();
        float ratio = (gauge->CActorParam_getHp() - hp) / cur;
        cur = gauge->CActorParam_getDamageScale();
        float frac = gauge->CActorParam_getHp() / cur;

        // Retail materializes the branch condition into a boolean.
        int lowGauge = frac <= 0.0f && 0.0f < ratio;
        if (lowGauge != 0) {
            // Low-gauge path: install the slot-state triple, collect free
            // rotating handles, pick a random index among them.
            mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::startEhpVoice);
            cf::CfObjectActor* exclude = self->mOwnerActor;

            int count = HpVoice_CollectIdle((cf::CfObjectActor**)self->mRotatingVoiceHandles, 3, exclude);
            self->mSlotCount = count;
            if (count > 0) {
                int idx = ml::math::mtRand(count);
                self->mStopSlotIndex = idx;
                self->mCurrentRotatingIndex = idx;
                return;
            }
        } else {
            // High-gauge path: duplicated gauge computation with the 0.3
            // threshold, then play a random damage voice on slot 0x24.
            float hp = (float)self->mHp;
            cf::CfObjectActor* gauge = self->mGaugeActor;
            float cur = gauge->CActorParam_getDamageScale();
            float ratio = (gauge->CActorParam_getHp() - hp) / cur;
            cur = gauge->CActorParam_getDamageScale();
            float frac = gauge->CActorParam_getHp() / cur;

            int highGauge = frac <= 0.3f && 0.3f < ratio;
            if (highGauge != 0) {
                mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::playEhpSlot2);
                cf::CfObjectActor* handle = self->mOwnerActor;

                // Bias a non-null handle to its embedded CCharVoice.
                cf::CfObjectMove* voicePtr = handle;
                int rand = ml::math::mtRand(2);
                if (TryRequestVoice(self, voicePtr, rand + 0x517) != 0) {
                    return;
                }
            }
        }
    }

    // Fallback: fire the playback-start virtual (vtable offset 8).
    self->PlayThreadVoice();
}

// us-802a8b3c (startEhpVoice)
// EHP start request: install advanceEhpSlotIndex as the next handler, then
// if both the owner (mOwnerActor) and the current rotating slot are idle, pick
// a voice ID from the owner's battle state and play it on the rotating slot's
// embedded CCharVoice. Any failure falls back to the playback-start virtual.
void CVS_THREAD_EHP::startEhpVoice() {
    CVS_THREAD_EHP* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::advanceEhpSlotIndex);
    cf::CfObjectActor* owner = self->mOwnerActor;

    int voiceId = -1;

    if (owner != NULL && owner->CActorParam_isBattleLocked() == 0) {
        cf::CfObjectActor* rot = self->mRotatingVoiceHandles[self->mCurrentRotatingIndex];
        if (rot != NULL && rot->CActorParam_isBattleLocked() == 0) {
            switch (HpVoice_MapSubState(self->mOwnerActor)) {
            case 1:
                voiceId = 0xAF1;
                break;
            case 2:
                voiceId = 0xAF2;
                break;
            case 3:
                voiceId = 0xAF3;
                break;
            case 4:
                voiceId = 0xAF4;
                break;
            case 5:
                voiceId = 0xAF5;
                break;
            case 6:
                // Ternary arm order matters: retail emits li 0x450; bne; li 0xAF6.
                voiceId =
                    (HpVoice_CheckPair26(self->mRotatingVoiceHandles[self->mCurrentRotatingIndex], self->mOwnerActor) == 0) ? 0xAF6 : 0x450;
                break;
            case 7:
                voiceId = 0xAF7;
                break;
            case 8:
                voiceId = 0xAF8;
                break;
            case 9:
                voiceId = 0xAF9;
                break;
            case 10:
                voiceId = 0xAFA;
                break;
            default:
                voiceId = -1;
                break;
            }

            if (voiceId > 0) {
                // Retail re-reads the rotating slot here (calls above may have
                // changed it); bias a non-null handle to its CCharVoice.
                cf::CfObjectActor* handle = self->mRotatingVoiceHandles[self->mCurrentRotatingIndex];
                cf::CfObjectMove* voicePtr = handle;
                if (TryRequestVoice(self, voicePtr, voiceId) != 0) {
                    return;
                }
            }
        }
    }

    // Fallback: invoke the playback-start virtual.
    self->PlayThreadVoice();
}

// us-802a8cc0 (advanceEhpSlotIndex)
// Advance the rotating index (mCurrentRotatingIndex) forward or backward depending on the
// direction flag (mReverseDirection), wrapping at the bounds (0..mSlotCount). When the
// index lands on the stop index (mStopSlotIndex), the playback-start virtual is
// invoked; otherwise startEhpVoice is re-installed as the next handler.
void CVS_THREAD_EHP::advanceEhpSlotIndex() {
    CVS_THREAD_EHP* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    if (self->mReverseDirection == 0) {
        // Forward: increment, wrap to 0 once past the bound.
        int newIdx = self->mCurrentRotatingIndex + 1;
        self->mCurrentRotatingIndex = newIdx;
        if (self->mSlotCount < newIdx) {
            self->mCurrentRotatingIndex = 0;
        }
    } else {
        // Backward: decrement, wrap to bound-1 on underflow.
        int newIdx = self->mCurrentRotatingIndex - 1;
        self->mCurrentRotatingIndex = newIdx;
        if (newIdx < 0) {
            self->mCurrentRotatingIndex = self->mSlotCount - 1;
        }
    }

    // Re-install startEhpVoice unless the index landed on the stop index.
    if (self->mCurrentRotatingIndex != self->mStopSlotIndex) {
        mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::startEhpVoice);
    } else {
        self->PlayThreadVoice();
    }
}

// us-802a8d84 (playEhpSlot2)
// Play function for slot 2. Installs EhpVxOnComplete as the next handler,
// finds a free voice handle (excluding slot 2's own handle), and if that handle
// is inactive plays a random voice ID (mtRand(2) + 0x51D). On any failure the
// playback-start virtual is invoked as a fallback.
void CVS_THREAD_EHP::playEhpSlot2() {
    CVS_THREAD_EHP* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::EhpVxOnComplete);
    cf::CfObjectActor* handle = self->mOwnerActor;

    handle = HpVoice_PickIdleVoice(handle);
    if (handle != NULL) {
        if (handle->CActorParam_isBattleLocked() == 0) {
            // Voice is not active -- play a random voice ID. Bias the handle
            // to its embedded CCharVoice in place (retail reuses the handle
            // register for the biased pointer).
            cf::CfObjectMove* voicePtr = handle;
            int voiceId = ml::math::mtRand(2);
            if (TryRequestVoice(self, voicePtr, voiceId + 0x51D) != 0) {
                return;
            }
        }
    }

    // Fallback: invoke the playback-start virtual.
    self->PlayThreadVoice();
}

// us-802a8e4c (EhpVxOnComplete)
// Completion callback: if no active voice is playing, invoke the
// playback-start virtual (CVS_THREAD::PlayThreadVoice, vtable slot 0).
void CVS_THREAD_EHP::EhpVxOnComplete() {
    if (IsThreadVoiceActive(this) == 0) {
        PlayThreadVoice();
    }
}

// us-802a8e94 (removeEhpVoice)
// Detach a voice: run the base detach, then clear it from all slots by matching its embedded CCharVoice pointer.
// A cf::CfObjectActor stores the CCharVoice at offset 0x3E9C, so a non-null handle
// is biased by 0x3E9C before comparing against the incoming voice pointer.
void CVS_THREAD_EHP::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD_EHP* self = this;
    CVS_THREAD::DetachThreadVoice(voicePtr);

    // Slot 0x20
    cf::CfObjectActor* handle = self->mGaugeActor;
    cf::CfObjectMove* biased = handle;
    if (biased == voicePtr) {
        self->mGaugeActor = NULL;
    }

    // Slot 0x24
    handle = self->mOwnerActor;
    biased = handle;
    if (biased == voicePtr) {
        self->mOwnerActor = NULL;
    }

    // Rotating slots 0x2C..0x34 (count in mSlotCount)
    CVSlotWalk* cursor = (CVSlotWalk*)self;
    int i;
    for (i = 0; i < self->mSlotCount; i++) {
        handle = cursor->slot;
        biased = handle;
        if (biased == voicePtr) {
            cursor->slot = NULL;
        }
        // advance one handle slot
        cursor = (CVSlotWalk*)((cf::CfObjectActor**)cursor + 1);
    }
}

// us-802a8f4c
int CVS_THREAD_EHP::GetPriority() {
    return 0xB4;
}

} // namespace cf

// us-802a8f54 (selectEhpVoicePair)
// Standalone EHP voice selector. Given two party-slot indices (a, b), it picks
// a voice ID based on their relationship, allocates a 0xAA-byte buffer, and
// plays the voice on the currently free handle. Returns NULL in all paths
// (it plays directly; no thread node is created).
cf::CVS_THREAD* selectEhpVoicePair(int a, int b) {
    if (a == b) {
        return NULL;
    }

    cf::CfObjectActor* handle = HpVoice_PickIdleVoice(NULL);
    if (handle == NULL || handle->CActorParam_isBattleLocked() != 0) {
        // Handle unusable (free-list miss or voice still active).
        return NULL;
    }

    // The actor's +0x04 Move sub-object (CObjectState::getStateData, +0x30)
    // yields the category value used by the testActorStatus gate.
    cf::CObjectState* subobj = static_cast<cf::CObjectState*>(handle->cf::CActorState::unk4);
    u32 value = *(u32*)subobj->getStateData();
    if (testActorStatus(handle, &value, 0x803) == 0) {
        return NULL;
    }

    // Choose the voice ID from the relationship between a and b.
    if (b < a && a >= 2) {
        b = ml::math::mtRand(2) + 0x6A5;
    } else if (a < b && a == 1) {
        b = 0x6A7;
    } else {
        return NULL;
    }

    // Allocate the 0xAA-byte playback buffer.
    if (CCharVoiceMan_DispatchById(0xAA, 1) == NULL) {
        return NULL;
    }

    // Play the selected voice on the (biased) handle.
    cf::CfObjectMove* voicePtr = handle;
    RequestVoicePlayback(voicePtr, b, 0xAA);
    return NULL;
}

// us-802a908c (playEhpStartVoice)
// EHP thread start request. Gated on manager flag bit 15 (word at handle
// +0x3F08) and on the handle itself being inactive. Scans the global voice
// handle list for any active handle whose category passes the
// testActorStatus gate; if none qualifies nothing plays. Otherwise allocates
// the 0x28-byte playback buffer and plays voice 0xA8D on this handle's
// embedded CCharVoice. Returns NULL in all paths
// (it plays directly; no thread node is created).
cf::CVS_THREAD* playEhpStartVoice(cf::CfObjectActor* voiceHandle) {
    cf::CfObjectActor* handle;
    reslist<cf::CfObject*>::iterator it;
    int played;
    reslist<cf::CfObject*>* list;
    played = 0;

    if ((voiceHandle->field_0x6C & 0x10000) == 0) {
        return NULL;
    }
    if (voiceHandle->CActorParam_isBattleLocked() != 0) {
        return NULL;
    }

    // Walk the enemy list; items are the actors' CfObjectMove bases.
    list = getReslistB48();
    for (it = list->begin(); it != list->end(); ++it) {
        handle = (cf::CfObjectActor*)static_cast<cf::CfObjectActor*>(*it);
        if (handle->CActorParam_isBattleLocked() == 0) {
            // Category check through the actor's +0x04 Move sub-object
            // (CObjectState::getStateData, +0x30).
            cf::CObjectState* subobj = static_cast<cf::CObjectState*>(handle->cf::CActorState::unk4);
            u32 value = *(u32*)subobj->getStateData();
            if (testActorStatus(handle, &value, 0x803) != 0) {
                played = 1;
                break;
            }
        }
    }

    if (played == 0) {
        return NULL;
    }
    // Allocate the 0x28-byte playback buffer.
    if (CCharVoiceMan_DispatchById(0x28, 1) == NULL) {
        return NULL;
    }
    if (HpVoice_CheckIdleGate(voiceHandle) != 0) {
        return NULL;
    }
    // Bias voiceHandle to its embedded CCharVoice and play.
    cf::CfObjectMove* voicePtr = voiceHandle;
    RequestVoicePlayback(voicePtr, 0xA8D, 0x28);
    return NULL;
}
