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

// TU-local helper declarations (moved from CVS_THREAD_EHP.hpp).
// Manager-flag view over the voice-handle allocation: the flag word lives at
// +0x3F08 (bit 15 = EHP playback enabled).
struct CVoiceHandleFlags {
    u8 _00[0x3F08];
    u32 field_0x3F08;
};

// 4-byte-strided walk view over the rotating handle slots: each step lands
// one CVoiceHandle* later, with the slot always seen at offset 0x2C.
struct CVSlotWalk {
    u8 _00[0x2C];
    CVoiceHandle* slot;
};

// Voice-handle type. The actual CCharVoice is embedded at offset 0x3E9C
// within the handle allocation (0x3E9C bytes of handle data + CCharVoice).
struct CVoiceHandleListNode {
    CVoiceHandleListNode* next;
    CVoiceHandleListNode* previous;
    CVoiceHandle* value;
};

struct CVoiceHandleList {
    CVoiceHandleListNode* head;
    CVoiceHandleListNode* end;
};

extern "C" {
int RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);
CVoiceHandle* HpVoice_PickIdleVoice(CVoiceHandle* exclude);
}
CVoiceHandleList* getReslistB48();

int selectEhpVoicePair(int a, int b);
extern "C" int playEhpStartVoice(CVoiceHandle* voiceHandle);

namespace cf {

// us-802a8608 (factory __ct__802A5ED4)
// EHP thread factory. Gates on a negative third parameter and manager flag
// bit 2 (word at handle +0x3F00), then on the owner's HP ratio: the gauge
// fraction (max/cur) must be at most 0.0 (or 0.3 in the duplicated
// re-check) while (max-hp)/cur exceeds it. Allocates the 0xB4 handle buffer and the
// 0x48-byte object, placement-constructs it (the inline ctor zeroes the
// rotating slots and randomizes the rotation direction) and installs the
// first voice-event handler. Returns NULL on any gate failure.
CVS_THREAD_EHP* CVS_THREAD_EHP::create(CVoiceHandle* handle, CVoiceHandle* owner2, s32 hp) {
    if (hp >= 0) {
        return NULL;
    }
    if ((handle->field_0x3F00 & 4) == 0) {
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
    if (self->field_0x20 != NULL && self->field_0x24 != NULL &&
        ((cf::CActorParam*)self->field_0x24)->CActorParam_isBattleLocked() == 0) {
        // Gauge computation (textually duplicated in retail):
        //   ratio = (max - hp) / cur, then cur is re-fetched and
        //   frac = max / cur.
        float hp = (float)self->field_0x28;
        CVoiceHandle* gauge = self->field_0x20;
        float cur = ((cf::CActorParam*)gauge)->CActorParam_getDamageScale();
        float ratio = (((cf::CActorParam*)gauge)->CActorParam_getHp() - hp) / cur;
        cur = ((cf::CActorParam*)gauge)->CActorParam_getDamageScale();
        float frac = ((cf::CActorParam*)gauge)->CActorParam_getHp() / cur;

        // Retail materializes the branch condition into a boolean.
        int lowGauge = frac <= 0.0f && 0.0f < ratio;
        if (lowGauge != 0) {
            // Low-gauge path: install the slot-state triple, collect free
            // rotating handles, pick a random index among them.
            mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::startEhpVoice);
            CVoiceHandle* exclude = self->field_0x24;

            int count = HpVoice_CollectIdle((CVoiceHandle**)self->field_0x2c, 3, exclude);
            self->field_0x3c = count;
            if (count > 0) {
                int idx = ml::math::mtRand(count);
                self->field_0x40 = idx;
                self->field_0x38 = idx;
                return;
            }
        } else {
            // High-gauge path: duplicated gauge computation with the 0.3
            // threshold, then play a random damage voice on slot 0x24.
            float hp = (float)self->field_0x28;
            CVoiceHandle* gauge = self->field_0x20;
            float cur = ((cf::CActorParam*)gauge)->CActorParam_getDamageScale();
            float ratio = (((cf::CActorParam*)gauge)->CActorParam_getHp() - hp) / cur;
            cur = ((cf::CActorParam*)gauge)->CActorParam_getDamageScale();
            float frac = ((cf::CActorParam*)gauge)->CActorParam_getHp() / cur;

            int highGauge = frac <= 0.3f && 0.3f < ratio;
            if (highGauge != 0) {
                mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::playEhpSlot2);
                CVoiceHandle* handle = self->field_0x24;

                // Bias a non-null handle to its embedded CCharVoice.
                CCharVoice* voicePtr = (CCharVoice*)handle;
                if (handle != NULL) {
                    voicePtr = &handle->voice;
                }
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
// if both the owner (field_0x24) and the current rotating slot are idle, pick
// a voice ID from the owner's battle state and play it on the rotating slot's
// embedded CCharVoice. Any failure falls back to the playback-start virtual.
void CVS_THREAD_EHP::startEhpVoice() {
    CVS_THREAD_EHP* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::advanceEhpSlotIndex);
    CVoiceHandle* owner = self->field_0x24;

    int voiceId = -1;

    if (owner != NULL && ((cf::CActorParam*)owner)->CActorParam_isBattleLocked() == 0) {
        CVoiceHandle* rot = self->field_0x2c[self->field_0x38];
        if (rot != NULL && ((cf::CActorParam*)rot)->CActorParam_isBattleLocked() == 0) {
            switch (HpVoice_MapSubState(self->field_0x24)) {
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
                    (HpVoice_CheckPair26((CVoiceHandleState*)self->field_0x2c[self->field_0x38], (CVoiceHandleState*)self->field_0x24) == 0) ? 0xAF6 : 0x450;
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
                CVoiceHandle* handle = self->field_0x2c[self->field_0x38];
                CCharVoice* voicePtr = (CCharVoice*)handle;
                if (handle != NULL) {
                    voicePtr = &handle->voice;
                }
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
// Advance the rotating index (field_0x38) forward or backward depending on the
// direction flag (field_0x44), wrapping at the bounds (0..field_0x3c). When the
// index lands on the stop index (field_0x40), the playback-start virtual is
// invoked; otherwise startEhpVoice is re-installed as the next handler.
void CVS_THREAD_EHP::advanceEhpSlotIndex() {
    CVS_THREAD_EHP* self = this;
    if (IsThreadVoiceActive(self) != 0) {
        return;
    }

    if (self->field_0x44 == 0) {
        // Forward: increment, wrap to 0 once past the bound.
        int newIdx = self->field_0x38 + 1;
        self->field_0x38 = newIdx;
        if (self->field_0x3c < newIdx) {
            self->field_0x38 = 0;
        }
    } else {
        // Backward: decrement, wrap to bound-1 on underflow.
        int newIdx = self->field_0x38 - 1;
        self->field_0x38 = newIdx;
        if (newIdx < 0) {
            self->field_0x38 = self->field_0x3c - 1;
        }
    }

    // Re-install startEhpVoice unless the index landed on the stop index.
    if (self->field_0x38 != self->field_0x40) {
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
    CVoiceHandle* handle = self->field_0x24;

    handle = HpVoice_PickIdleVoice(handle);
    if (handle != NULL) {
        if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() == 0) {
            // Voice is not active -- play a random voice ID. Bias the handle
            // to its embedded CCharVoice in place (retail reuses the handle
            // register for the biased pointer).
            CCharVoice* voicePtr = (CCharVoice*)handle;
            if (handle != NULL) {
                voicePtr = &handle->voice;
            }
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
// A CVoiceHandle stores the CCharVoice at offset 0x3E9C, so a non-null handle
// is biased by 0x3E9C before comparing against the incoming voice pointer.
void CVS_THREAD_EHP::DetachThreadVoice(CCharVoice* voicePtr) {
    CVS_THREAD_EHP* self = this;
    CVS_THREAD::DetachThreadVoice(voicePtr);

    // Slot 0x20
    CVoiceHandle* handle = self->field_0x20;
    CCharVoice* biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->field_0x20 = NULL;
    }

    // Slot 0x24
    handle = self->field_0x24;
    biased = (CCharVoice*)handle;
    if (handle != NULL) {
        biased = &handle->voice;
    }
    if (biased == voicePtr) {
        self->field_0x24 = NULL;
    }

    // Rotating slots 0x2C..0x34 (count in field_0x3c)
    CVSlotWalk* cursor = (CVSlotWalk*)self;
    int i;
    for (i = 0; i < self->field_0x3c; i++) {
        handle = cursor->slot;
        biased = (CCharVoice*)handle;
        if (handle != NULL) {
            biased = &handle->voice;
        }
        if (biased == voicePtr) {
            cursor->slot = NULL;
        }
        // advance one handle slot
        cursor = (CVSlotWalk*)((CVoiceHandle**)cursor + 1);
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
// plays the voice on the currently free handle. Returns 0 in all paths.
int selectEhpVoicePair(int a, int b) {
    if (a == b) {
        return 0;
    }

    CVoiceHandle* handle = HpVoice_PickIdleVoice(NULL);
    if (handle == NULL || ((cf::CActorParam*)handle)->CActorParam_isBattleLocked() != 0) {
        // Handle unusable (free-list miss or voice still active).
        return 0;
    }

    // The actor's +0x04 Move sub-object (CObjectState::getStateData, +0x30)
    // yields the category value used by the testActorStatus gate.
    cf::CObjectState* subobj = (cf::CObjectState*)handle->unk4;
    u32 value = *(u32*)subobj->getStateData();
    if (testActorStatus(handle, &value, 0x803) == 0) {
        return 0;
    }

    // Choose the voice ID from the relationship between a and b.
    if (b < a && a >= 2) {
        b = ml::math::mtRand(2) + 0x6A5;
    } else if (a < b && a == 1) {
        b = 0x6A7;
    } else {
        return 0;
    }

    // Allocate the 0xAA-byte playback buffer.
    if (CCharVoiceMan_DispatchById(0xAA, 1) == NULL) {
        return 0;
    }

    // Play the selected voice on the (biased) handle.
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)handle;
    if (handle != NULL) {
        voicePtr = &handle->voice;
    }
    RequestVoicePlayback(voicePtr, b, 0xAA);
    return 0;
}

// us-802a908c (playEhpStartVoice)
// EHP thread start request. Gated on manager flag bit 15 (word at handle
// +0x3F08) and on the handle itself being inactive. Scans the global voice
// handle list for any active handle whose category passes the
// testActorStatus gate; if none qualifies nothing plays. Otherwise allocates
// the 0x28-byte playback buffer and plays voice 0xA8D on this handle's
// embedded CCharVoice. Returns 0 in all paths.
extern "C" int playEhpStartVoice(CVoiceHandle* voiceHandle) {
    CVoiceHandle* handle;
    CVoiceHandleListNode* node;
    int played;
    CVoiceHandleList* list;
    played = 0;

    if ((((CVoiceHandleFlags*)voiceHandle)->field_0x3F08 & 0x10000) == 0) {
        return 0;
    }
    if (((cf::CActorParam*)voiceHandle)->CActorParam_isBattleLocked() != 0) {
        return 0;
    }

    // Walk the global handle list; each node's value is biased by +0x3E9C
    // (points at the embedded CCharVoice), so undo the bias to recover the
    // handle base before dispatching virtuals.
    list = getReslistB48();
    for (node = list->end->next; node != list->end; node = node->next) {
        handle = node->value;
        if (handle != NULL) {
            handle = (CVoiceHandle*)((u8*)handle - 0x3E9C);
        }
        if (((cf::CActorParam*)handle)->CActorParam_isBattleLocked() == 0) {
            // Category check through the actor's +0x04 Move sub-object
            // (CObjectState::getStateData, +0x30).
            cf::CObjectState* subobj = (cf::CObjectState*)handle->unk4;
            u32 value = *(u32*)subobj->getStateData();
            if (testActorStatus(handle, &value, 0x803) != 0) {
                played = 1;
                break;
            }
        }
    }

    if (played == 0) {
        return 0;
    }
    // Allocate the 0x28-byte playback buffer.
    if (CCharVoiceMan_DispatchById(0x28, 1) == NULL) {
        return 0;
    }
    if (HpVoice_CheckIdleGate(voiceHandle) != 0) {
        return 0;
    }
    // Bias voiceHandle to its embedded CCharVoice and play.
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)voiceHandle;
    if (voiceHandle != NULL) {
        voicePtr = &voiceHandle->voice;
    }
    RequestVoicePlayback(voicePtr, 0xA8D, 0x28);
    return 0;
}
