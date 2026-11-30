// cf::CVS_THREAD_EHP: voice thread for EHP gauge sequences.
// Retail .text order: create, selectEhpVoiceByHp, startEhpVoice,
// advanceEhpSlotIndex, playEhpSlot2, EhpVxOnComplete, DetachThreadVoice,
// GetPriority, then the free selectEhpVoicePair and playEhpStartVoice. The
// vtable, RTTI and state PMF constants are emitted by the compiler (their
// .data order follows the first-use order below).

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_EHP.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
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

// Phantom vtable view over a CVoiceHandle so the is-active check at vtable
// byte offset 0x2BC dispatches as a real r12-chained virtual call matching
// retail. Only cast + call a slot, so no vtable is emitted in this TU.
struct CVoiceChainVTV {
#define EHP_VTV_N(n) virtual void s##n();
    EHP_VTV_N(0) EHP_VTV_N(1) EHP_VTV_N(2) EHP_VTV_N(3) EHP_VTV_N(4) EHP_VTV_N(5) EHP_VTV_N(6) EHP_VTV_N(7) EHP_VTV_N(8) EHP_VTV_N(9)
    EHP_VTV_N(10) EHP_VTV_N(11) EHP_VTV_N(12) EHP_VTV_N(13) EHP_VTV_N(14) EHP_VTV_N(15) EHP_VTV_N(16) EHP_VTV_N(17) EHP_VTV_N(18) EHP_VTV_N(19)
    EHP_VTV_N(20) EHP_VTV_N(21) EHP_VTV_N(22) EHP_VTV_N(23) EHP_VTV_N(24) EHP_VTV_N(25) EHP_VTV_N(26) EHP_VTV_N(27) EHP_VTV_N(28) EHP_VTV_N(29)
    EHP_VTV_N(30) EHP_VTV_N(31) EHP_VTV_N(32) EHP_VTV_N(33) EHP_VTV_N(34) EHP_VTV_N(35) EHP_VTV_N(36) EHP_VTV_N(37) EHP_VTV_N(38) EHP_VTV_N(39)
    EHP_VTV_N(40) EHP_VTV_N(41) EHP_VTV_N(42) EHP_VTV_N(43) EHP_VTV_N(44) EHP_VTV_N(45) EHP_VTV_N(46) EHP_VTV_N(47) EHP_VTV_N(48) EHP_VTV_N(49)
    EHP_VTV_N(50) EHP_VTV_N(51) EHP_VTV_N(52) EHP_VTV_N(53) EHP_VTV_N(54) EHP_VTV_N(55) EHP_VTV_N(56) EHP_VTV_N(57) EHP_VTV_N(58) EHP_VTV_N(59)
    EHP_VTV_N(60) EHP_VTV_N(61) EHP_VTV_N(62) EHP_VTV_N(63) EHP_VTV_N(64) EHP_VTV_N(65) EHP_VTV_N(66) EHP_VTV_N(67) EHP_VTV_N(68) EHP_VTV_N(69)
    EHP_VTV_N(70) EHP_VTV_N(71)
    virtual float getMax();  // effective slot 74 @ 0x128: maximum gauge value
    virtual float getCur();  // effective slot 75 @ 0x12C: current gauge value
    EHP_VTV_N(74) EHP_VTV_N(75) EHP_VTV_N(76) EHP_VTV_N(77) EHP_VTV_N(78) EHP_VTV_N(79)
    EHP_VTV_N(80) EHP_VTV_N(81) EHP_VTV_N(82) EHP_VTV_N(83) EHP_VTV_N(84) EHP_VTV_N(85) EHP_VTV_N(86) EHP_VTV_N(87) EHP_VTV_N(88) EHP_VTV_N(89)
    EHP_VTV_N(90) EHP_VTV_N(91) EHP_VTV_N(92) EHP_VTV_N(93) EHP_VTV_N(94) EHP_VTV_N(95) EHP_VTV_N(96) EHP_VTV_N(97) EHP_VTV_N(98) EHP_VTV_N(99)
    EHP_VTV_N(100) EHP_VTV_N(101) EHP_VTV_N(102) EHP_VTV_N(103) EHP_VTV_N(104) EHP_VTV_N(105) EHP_VTV_N(106) EHP_VTV_N(107) EHP_VTV_N(108) EHP_VTV_N(109)
    EHP_VTV_N(110) EHP_VTV_N(111) EHP_VTV_N(112) EHP_VTV_N(113) EHP_VTV_N(114) EHP_VTV_N(115) EHP_VTV_N(116) EHP_VTV_N(117) EHP_VTV_N(118) EHP_VTV_N(119)
    EHP_VTV_N(120) EHP_VTV_N(121) EHP_VTV_N(122) EHP_VTV_N(123) EHP_VTV_N(124) EHP_VTV_N(125) EHP_VTV_N(126) EHP_VTV_N(127) EHP_VTV_N(128) EHP_VTV_N(129)
    EHP_VTV_N(130) EHP_VTV_N(131) EHP_VTV_N(132) EHP_VTV_N(133) EHP_VTV_N(134) EHP_VTV_N(135) EHP_VTV_N(136) EHP_VTV_N(137) EHP_VTV_N(138) EHP_VTV_N(139)
    EHP_VTV_N(140) EHP_VTV_N(141) EHP_VTV_N(142) EHP_VTV_N(143) EHP_VTV_N(144) EHP_VTV_N(145) EHP_VTV_N(146) EHP_VTV_N(147) EHP_VTV_N(148) EHP_VTV_N(149)
    EHP_VTV_N(150) EHP_VTV_N(151) EHP_VTV_N(152) EHP_VTV_N(153) EHP_VTV_N(154) EHP_VTV_N(155) EHP_VTV_N(156) EHP_VTV_N(157) EHP_VTV_N(158) EHP_VTV_N(159)
    EHP_VTV_N(160) EHP_VTV_N(161) EHP_VTV_N(162) EHP_VTV_N(163) EHP_VTV_N(164) EHP_VTV_N(165) EHP_VTV_N(166) EHP_VTV_N(167) EHP_VTV_N(168) EHP_VTV_N(169)
    EHP_VTV_N(170) EHP_VTV_N(171) EHP_VTV_N(172)
#undef EHP_VTV_N
    virtual int isActive();  // slot 173 @ 0x2BC: handle is-active check
};

// Phantom vtable view over the polymorphic sub-object reached through a
// voice handle (CVoiceHandle+0x04): slot 12 (@ 0x30) returns a pointer that
// the caller dereferences for the category check. Only cast + call a slot,
// so no vtable is emitted in this TU.
struct CVSubChainVTV {
#define EHP_SUB_N(n) virtual void s##n();
    EHP_SUB_N(0) EHP_SUB_N(1) EHP_SUB_N(2) EHP_SUB_N(3) EHP_SUB_N(4) EHP_SUB_N(5)
    EHP_SUB_N(6) EHP_SUB_N(7) EHP_SUB_N(8) EHP_SUB_N(9)
#undef EHP_SUB_N
    virtual u32* getRef();   // dispatches @ 0x30 with this layout
};

// Forward declaration of a polymorphic sub-object reached through a voice
// handle (CVoiceHandle+0x04). Only the vtable pointer at offset 0 is used.
struct CVSubObj {
    void** vtable;               // 0x00: vtable pointer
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
extern "C" int playEhpStartVoice(CVoiceHandle* self);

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
        CVoiceChainVTV* gauge = (CVoiceChainVTV*)handle;
        float cur = gauge->getCur();
        float ratio = (gauge->getMax() - hp) / cur;
        cur = gauge->getCur();
        float frac = gauge->getMax() / cur;
        int ok = frac <= 0.0f && 0.0f < ratio;
        if (ok == 0) {
            float cur = gauge->getCur();
            float ratio = (gauge->getMax() - hp) / cur;
            cur = gauge->getCur();
            float frac = gauge->getMax() / cur;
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

    CVS_THREAD_EHP* self = new (mem) CVS_THREAD_EHP(handle, owner2, hp);
    self->mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_EHP::selectEhpVoiceByHp);
    return self;
}

// us-802a88b0 (selectEhpVoiceByHp)
// EHP playback selector driven by the owner's HP gauge. Gates on both owner
// slots being live, reads the HP ratio through the gauge object's float
// getters (slots 74/75), and either collects free rotating slots (low-gauge
// case) or plays a random damage voice on slot 0x24's embedded CCharVoice
// (high-gauge case). Falls back to the playback-start virtual otherwise.
void CVS_THREAD_EHP::selectEhpVoiceByHp() {
    CVS_THREAD_EHP* self = this;
    if (self->field_0x20 != NULL && self->field_0x24 != NULL &&
        ((CVoiceChainVTV*)self->field_0x24)->isActive() == 0) {
        // Gauge computation (textually duplicated in retail):
        //   ratio = (max - hp) / cur, then cur is re-fetched and
        //   frac = max / cur.
        float hp = (float)self->field_0x28;
        CVoiceHandle* gauge = self->field_0x20;
        float cur = ((CVoiceChainVTV*)gauge)->getCur();
        float ratio = (((CVoiceChainVTV*)gauge)->getMax() - hp) / cur;
        cur = ((CVoiceChainVTV*)gauge)->getCur();
        float frac = ((CVoiceChainVTV*)gauge)->getMax() / cur;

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
            float cur = ((CVoiceChainVTV*)gauge)->getCur();
            float ratio = (((CVoiceChainVTV*)gauge)->getMax() - hp) / cur;
            cur = ((CVoiceChainVTV*)gauge)->getCur();
            float frac = ((CVoiceChainVTV*)gauge)->getMax() / cur;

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

    if (owner != NULL && ((CVoiceChainVTV*)owner)->isActive() == 0) {
        CVoiceHandle* rot = self->field_0x2c[self->field_0x38];
        if (rot != NULL && ((CVoiceChainVTV*)rot)->isActive() == 0) {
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
        if (((CVoiceChainVTV*)handle)->isActive() == 0) {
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
    if (handle == NULL || ((CVoiceChainVTV*)handle)->isActive() != 0) {
        // Handle unusable (free-list miss or voice still active).
        return 0;
    }

    // Call the sub-object's virtual (slot 12 @ 0x30); it returns a pointer to
    // the category value used by the testActorStatus gate.
    CVSubObj* subobj = (CVSubObj*)handle->unk4;
    u32 value = *((CVSubChainVTV*)subobj)->getRef();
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
extern "C" int playEhpStartVoice(CVoiceHandle* self) {
    CVoiceHandle* handle;
    CVoiceHandleListNode* node;
    int played;
    CVoiceHandleList* list;
    played = 0;

    if ((((CVoiceHandleFlags*)self)->field_0x3F08 & 0x10000) == 0) {
        return 0;
    }
    if (((CVoiceChainVTV*)self)->isActive() != 0) {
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
        if (((CVoiceChainVTV*)handle)->isActive() == 0) {
            // Category check through the polymorphic sub-object reached via
            // handle+0x04 (virtual slot 12 @ 0x30).
            CVSubObj* subobj = (CVSubObj*)handle->unk4;
            u32 value = *((CVSubChainVTV*)subobj)->getRef();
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
    if (HpVoice_CheckIdleGate(self) != 0) {
        return 0;
    }
    // Bias self to its embedded CCharVoice and play.
    cf::CCharVoice* voicePtr = (cf::CCharVoice*)self;
    if (self != NULL) {
        voicePtr = &self->voice;
    }
    RequestVoicePlayback(voicePtr, 0xA8D, 0x28);
    return 0;
}
