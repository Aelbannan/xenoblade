// Voice thread for the lines after a battle: the party members speak one after the
// other.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

extern u32 BattleEndVoiceIds[];
extern u32 BattleEndAltVoiceIds[];
extern u32 BattleEndForcedVoiceIdsA[2];
extern u32 BattleEndForcedVoiceIdsB[2];

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

namespace cf {

// Creates the thread unless a voice with a higher priority is playing.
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

// name-guess
static inline bool isAnyActorLocked() {
    reslist<cf::CfObject*>* list = getListB28();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if (static_cast<cf::CfObjectActor*>(*it)->CActorParam_isBattleLocked() != 0) {
            return true;
        }
    }
    return false;
}

// (Re)initialise the thread: seed the slot array, pick a random starting
// slot, and set the active flag based on whether any listed voice is live.
void CVS_THREAD_BATTLE_END::initSlots() {
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_END::playVoice);

    int cnt = HpVoice_CollectIdle((cf::CfObjectActor**)this->slots, 3, 0);
    this->slotCount = cnt;
    if (cnt <= 0) {
        this->PlayThreadVoice();
        return;
    }

    int rnd = ml::math::mtRand(cnt);
    this->activeIndex = rnd;
    this->startIndex = rnd;

    u8 live = this->forced;
    if (live == 0) {
        live = isAnyActorLocked();
    }
    this->activeVoice = live;
}

// Play/advance the battle-end voice.  When the counter is not at the limit,
// pick a random ending line; otherwise gate on the thread sub-state (via
// HpVoice_MapSubState mode) and play the appropriate variant ID.
void CVS_THREAD_BATTLE_END::playVoice() {
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_END::advanceSlot);

    int idx = this->activeIndex;
    cf::CfObjectActor* handle = this->slots[idx];
    if (handle == NULL) return;
    if (reinterpret_cast<cf::CActorParam*>(handle)->CActorParam_isBattleLocked() != 0) return;

    int voiceId;
    if (this->activeIndex == this->startIndex) {
        // After the last member: a closing line that depends on the speaker.
        cf::CfObjectActor* h = this->slots[this->activeIndex];
        if (this->slotCount == 1 && HpVoice_MapSubState(h) == 1) {
            if (ml::math::mtRand(100) < 0x1e) {
                voiceId = (ml::math::mtRand(100) < 0x32) ? 0xb55 : 0xb63;
            } else {
                voiceId = -1;
            }
        } else if (this->slotCount == 1 && HpVoice_MapSubState(h) == 3) {
            if (ml::math::mtRand(100) < 0x1e) {
                voiceId = (ml::math::mtRand(100) < 0x32) ? 0xb57 : 0xb61;
            } else {
                voiceId = -1;
            }
        } else if (this->slotCount == 1 && HpVoice_MapSubState(h) == 7) {
            if (ml::math::mtRand(100) < 0x1e) {
                voiceId = (ml::math::mtRand(100) < 0x32) ? 0x5dd : 0x5de;
            } else {
                voiceId = -1;
            }
        } else {
            if (this->activeVoice != 0) voiceId = BattleEndForcedVoiceIdsA[ml::math::mtRand(2)];
            else voiceId = BattleEndVoiceIds[ml::math::mtRand(7)];
        }
        cf::CfObjectActor* sl = this->slots[this->activeIndex];
        cf::CfObjectMove* vp = sl;
        if (TryRequestVoice(this, vp, voiceId) == 0) {
            this->PlayThreadVoice();
        }
    } else {
        // Counter not at limit: simpler random pick.
        if (this->activeVoice != 0) voiceId = BattleEndForcedVoiceIdsB[ml::math::mtRand(2)];
        else voiceId = BattleEndAltVoiceIds[ml::math::mtRand(4)];
        cf::CfObjectActor* sl = this->slots[this->activeIndex];
        cf::CfObjectMove* vp = sl;
        if (TryRequestVoice(this, vp, voiceId) == 0) {
            this->PlayThreadVoice();
        }
    }
}

// Advance the active-slot counter (up or down depending on reverseDirection).
// When the counter reaches startIndex, fire the end virtual; otherwise the
// init triple is re-copied into the base fields.
void CVS_THREAD_BATTLE_END::advanceSlot() {
    if (IsThreadVoiceActive(this) != 0) return;

    if (this->reverseDirection == 0) {
        // forward direction: bump the counter, wrap to 0 at the limit
        int old = this->activeIndex;
        int cnt = this->slotCount;
        int newv = old + 1;
        this->activeIndex = newv;
        if (cnt <= newv) this->activeIndex = 0;
    } else {
        // reverse direction: decrement, wrap to limit-1 on underflow
        if (--this->activeIndex < 0) this->activeIndex = this->slotCount - 1;
    }

    if (this->activeIndex != this->startIndex) {
        mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_END::playVoice);
    } else {
        // Advance/process virtual (vtable offset 8 = PlayThreadVoice), not the
        // size-getter blank1 (offset 0x10).
        this->PlayThreadVoice();
    }
}

// Detach a voice: run the base detach, then clear every slot whose owner's
// embedded CCharVoice matches the one being freed.
void CVS_THREAD_BATTLE_END::DetachThreadVoice(cf::CfObjectMove* voice) {
    CVS_THREAD::DetachThreadVoice(voice);
    cf::CfObjectActor* handle;
    cf::CfObjectMove* vp;
    CVS_THREAD_BATTLE_END* p = this;
    int i;
    for (i = 0; i < slotCount; i++) {
        handle = p->slots[0];
        vp = handle;
        if (vp == voice) {
            p->slots[0] = NULL;
        }
        p = (CVS_THREAD_BATTLE_END*)((u8*)p + 4);
    }
}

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
