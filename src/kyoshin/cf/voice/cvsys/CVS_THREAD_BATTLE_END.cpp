// cf::CVS_THREAD_BATTLE_END: voice thread for battle-end audio sequences.
// A voice-slot state machine that cycles through character-voice lines.
// Retail .text order: create, initSlots, playVoice, advanceSlot,
// DetachThreadVoice, GetPriority. The vtable, RTTI and state PMF constants
// are emitted by the compiler.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

// TU-local helper declarations (moved from CVS_THREAD_BATTLE_END.hpp).
// Intrusive voice list returned by the global voice-item manager.
// Layout mirrors kyoshin/cf/CfGameManagerUnityHelpers.hpp.
struct ItemListNode {
    ItemListNode* next;   // 0x00
    u32 field_0x4;        // 0x04
    u8*  object;          // 0x08: embedded CCharVoice (handle+0x3E9C)
};
struct ItemListManager {
    u32 field_0x0;        // 0x00
    ItemListNode* sentinel; // 0x04
};
// Voice/actor-manager list accessor (retail mangled name getListB28__Fv -
// a global-scope C++ function with no args, so plain C++ linkage is correct).
ItemListManager* getListB28();

// Voice-ID tables defined at the end of this TU (name-guess markers are
// attached to the definitions).
extern u32 BattleEndVoiceIds[];
extern u32 BattleEndAltVoiceIds[];
extern u32 BattleEndForcedVoiceIdsA[2];
extern u32 BattleEndForcedVoiceIdsB[2];

#include "kyoshin/cf/object/CActorParam.hpp"

namespace cf {

// us-802a6fa4
// Factory for CVS_THREAD_BATTLE_END: reserve the priority slot, then
// placement-construct the thread in the voice arena (the inline ctor seeds
// the slot array and picks a random scan direction) and install the first
// voice-event handler.
CVS_THREAD_BATTLE_END* CVS_THREAD_BATTLE_END::create(int forced) {
    if (CCharVoiceMan_DispatchById(0x46, 1) == NULL) {
        return NULL;
    }

    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_BATTLE_END));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_BATTLE_END* self = new (mem) CVS_THREAD_BATTLE_END(forced);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_END::initSlots);
    return self;
}

// us-802a70b0 (func_802A497C)
// (Re)initialise the thread: seed the slot array, pick a random starting
// slot, and set the active flag based on whether any listed voice is live.
void CVS_THREAD_BATTLE_END::initSlots() {
    CVS_THREAD_BATTLE_END* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_END::playVoice);

    int cnt = HpVoice_CollectIdle((CVoiceHandle**)self->field_0x20, 3, 0);
    self->field_0x34 = cnt;
    if (cnt <= 0) {
        self->PlayThreadVoice();
        return;
    }

    int rnd = ml::math::mtRand(cnt);
    self->field_0x30 = rnd;
    self->field_0x2c = rnd;

    // Flag value never crosses a call site (constants assigned after the
    // calls), so MWCC keeps it in r0 and converges both paths onto one stb.
    // Scan written as the fall-through of a ==0 test to match retail layout.
    u8 live = self->field_0x3a;
    if (live == 0) {
        // No forced direction: scan the manager's voice list for a live one.
        ItemListManager* mgr = getListB28();
        ItemListNode* node = mgr->sentinel->next;
        while (node != mgr->sentinel) {
            // node->object points at the embedded CCharVoice (handle+0x3E9C);
            // recover the owning CVoiceHandle.
            CVoiceHandle* handle = (CVoiceHandle*)node->object;
            if (handle != NULL) {
                handle = (CVoiceHandle*)((u8*)handle - 0x3E9C);
            }
            // Real virtual call -> lwz r12,0(r3) dispatch (not r4 FP temp).
            if (reinterpret_cast<cf::CActorParam*>(handle)->CActorParam_isBattleLocked() != 0) {
                live = 1;
                goto store;
            }
            node = node->next;
        }
        live = 0;
    }
store:
    self->field_0x39 = live;
}

// us-802a71ac (func_802A4A78)
// Play/advance the battle-end voice.  When the counter is not at the limit,
// pick a random ending line; otherwise gate on the thread sub-state (via
// HpVoice_MapSubState mode) and play the appropriate variant ID.
void CVS_THREAD_BATTLE_END::playVoice() {
    CVS_THREAD_BATTLE_END* self = this;
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_END::advanceSlot);

    int idx = self->field_0x30;
    CVoiceHandle* handle = self->field_0x20[idx];
    if (handle == NULL) return;
    if (reinterpret_cast<cf::CActorParam*>(handle)->CActorParam_isBattleLocked() != 0) return;

    int voiceId;
    if (self->field_0x30 == self->field_0x2c) {
        // Counter at limit: choose a battle-end variant line by sub-state.
        // Each side carries its own request tail (retail emits the
        // slot-fetch/TryRequestVoice/PlayThreadVoice sequence twice).
        CVoiceHandle* h = self->field_0x20[self->field_0x30];
        if (self->field_0x34 == 1 && HpVoice_MapSubState(h) == 1) {
            if (ml::math::mtRand(100) < 0x1e) {
                voiceId = (ml::math::mtRand(100) < 0x32) ? 0xb55 : 0xb63;
            } else {
                voiceId = -1;
            }
        } else if (self->field_0x34 == 1 && HpVoice_MapSubState(h) == 3) {
            if (ml::math::mtRand(100) < 0x1e) {
                voiceId = (ml::math::mtRand(100) < 0x32) ? 0xb57 : 0xb61;
            } else {
                voiceId = -1;
            }
        } else if (self->field_0x34 == 1 && HpVoice_MapSubState(h) == 7) {
            if (ml::math::mtRand(100) < 0x1e) {
                voiceId = (ml::math::mtRand(100) < 0x32) ? 0x5dd : 0x5de;
            } else {
                voiceId = -1;
            }
        } else {
            if (self->field_0x39 != 0) voiceId = BattleEndForcedVoiceIdsA[ml::math::mtRand(2)];
            else voiceId = BattleEndVoiceIds[ml::math::mtRand(7)];
        }
        CVoiceHandle* sl = self->field_0x20[self->field_0x30];
        CCharVoice* vp = (CCharVoice*)sl;
        if (sl != NULL) {
            vp = &sl->voice;
        }
        if (TryRequestVoice(self, vp, voiceId) == 0) {
            self->PlayThreadVoice();
        }
    } else {
        // Counter not at limit: simpler random pick.
        if (self->field_0x39 != 0) voiceId = BattleEndForcedVoiceIdsB[ml::math::mtRand(2)];
        else voiceId = BattleEndAltVoiceIds[ml::math::mtRand(4)];
        CVoiceHandle* sl = self->field_0x20[self->field_0x30];
        CCharVoice* vp = (CCharVoice*)sl;
        if (sl != NULL) {
            vp = &sl->voice;
        }
        if (TryRequestVoice(self, vp, voiceId) == 0) {
            self->PlayThreadVoice();
        }
    }
}

// us-802a7438 (EndVoice_AdvanceSlot)
// Advance the active-slot counter (up or down depending on field_0x38).
// When the counter reaches field_0x2c, fire the end virtual; otherwise the
// init triple is re-copied into the base fields.
void CVS_THREAD_BATTLE_END::advanceSlot() {
    CVS_THREAD_BATTLE_END* self = this;
    if (IsThreadVoiceActive(self) != 0) return;

    if (self->field_0x38 == 0) {
        // forward direction: bump the counter, wrap to 0 at the limit
        int old = self->field_0x30;
        int cnt = self->field_0x34;
        int newv = old + 1;
        self->field_0x30 = newv;
        if (cnt <= newv) self->field_0x30 = 0;
    } else {
        // reverse direction: decrement, wrap to limit-1 on underflow
        if (--self->field_0x30 < 0) self->field_0x30 = self->field_0x34 - 1;
    }

    if (self->field_0x30 != self->field_0x2c) {
        // Pointer increment reproduces the lwzu/spread load-with-update.
        // v0 declared first so MWCC colours the lwzu destination into r3
        // and the base pointer into r4, matching retail.
        mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_END::playVoice);
    } else {
        // Advance/process virtual (vtable offset 8 = PlayThreadVoice), not the
        // size-getter blank1 (offset 0x10).
        self->PlayThreadVoice();
    }
}

// us-802a74fc (EndVoice_RemoveVoice)
// Detach a voice: run the base detach, then clear every slot whose owner's
// embedded CCharVoice matches the one being freed.
void CVS_THREAD_BATTLE_END::DetachThreadVoice(CCharVoice* voice) {
    CVS_THREAD::DetachThreadVoice(voice);
    CVoiceHandle* handle;
    CCharVoice* vp;
    CVS_THREAD_BATTLE_END* p = this;
    int i;
    for (i = 0; i < field_0x34; i++) {
        handle = p->field_0x20[0];
        vp = (CCharVoice*)handle;
        if (handle != NULL) {
            vp = &handle->voice;
        }
        if (vp == voice) {
            p->field_0x20[0] = NULL;
        }
        // Walk one word per iteration (reproduces retail's cursor register).
        p = (CVS_THREAD_BATTLE_END*)((u8*)p + 4);
    }
}

// us-802a7574 (EndVoice_AllocSize)
int CVS_THREAD_BATTLE_END::GetPriority() {
    return 0x46;
}

} // namespace cf

// name-guess: battle-end voice ID table used by playVoice()
u32 BattleEndVoiceIds[8] = {
    0xB55,
    0xB56,
    0xB61,
    0xB62,
    0xB63,
    0xB59,
    0xB5A,
    0,
};

// name-guess: alternate battle-end voice ID table used by playVoice()
u32 BattleEndAltVoiceIds[4] = {
    0xB5B,
    0xB5C,
    0xB5F,
    0xB60,
};

// name-guess: forced-direction battle-end voice ID pair
extern u32 BattleEndForcedVoiceIdsA[2] = {
    0xB57,
    0xB58,
};

// name-guess: forced-direction battle-end voice ID pair
extern u32 BattleEndForcedVoiceIdsB[2] = {
    0xB5D,
    0xB5E,
};
