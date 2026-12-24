// CVS_THREAD_BATTLE_BEGIN: voice thread for battle-start audio events.
// Minimal 30-byte thread buffer; walks a small slot array driving the
// battle-start voice lines.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>

// Lines of the two speakers at the start of a battle: table[row][column].
int btlBegVoiceRelationTable[10][12] = {
    {0, 2, 2, 0, 0, 2, 0, 2, 2, 0, 1, 0},
    {0, 0, 2, 0, 0, 2, 0, 0, 2, 0, 1, 0},
    {0, 0, 0, 2, 2, 2, 2, 2, 2, 0, 0, 0},
    {0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 2, 1},
    {0, 0, 0, 1, 0, 0, 0, 0, 0, 2, 0, 0},
    {0, 0, 0, 2, 0, 0, 2, 2, 2, 0, 2, 1},
    {1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 2},
    {0, 0, 0, 2, 1, 1, 0, 0, 0, 1, 2, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

#include "kyoshin/cf/object/CActorParam.hpp"

namespace cf {

// Factory/constructor for the battle-begin voice thread.  Verifies the voice
// handle's embedded character matches player 0 (and the data source is
// ready), computes a phase count from the handle/data sizes (0, 1 or 2),
// then allocates and initialises a new CVS_THREAD_BATTLE_BEGIN object.
CVS_THREAD_BATTLE_BEGIN* CVS_THREAD_BATTLE_BEGIN::create(cf::CfObjectActor* handle, cf::CfObjectActor* A) {
    // Bias the handle to its embedded character voice (or keep NULL).
    cf::CfObjectMove* biased = handle;
    if (biased != (cf::CfObjectMove*)cf::CfGameManager::getPlayer(0)) {
        return NULL;
    }
    if (BmVoice_HasEntry(A) != 0) {
        return NULL;
    }

    int count;
    if ((int)A->CActorParam_getActorLevel() <= (int)handle->CActorParam_getActorLevel() - 6)
        count = 0;
    else
        count = ((int)A->CActorParam_getActorLevel() < (int)handle->CActorParam_getActorLevel() + 6 ? 1 : 2);

    // Reserve the priority slot, then placement-construct the object in the
    // voice arena and install the first voice-event handler.
    if (CCharVoiceMan_DispatchById(0x1e, 1) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_BATTLE_BEGIN));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_BATTLE_BEGIN* obj = new (mem) CVS_THREAD_BATTLE_BEGIN(A, count);
    obj->mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::initSlots);
    return obj;
}

// Init: restore the base state triple, seed the slot array from the manager
// (capacity 3), then dispatch to the process virtual when the slot count is
// non-positive.
void CVS_THREAD_BATTLE_BEGIN::initSlots() {
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::reinitSlots);

    int cnt = HpVoice_CollectIdle((cf::CfObjectActor**)&mVoiceHandleSlots[0], 3, 0);
    s16 scnt = (s16)cnt;
    mSlotCount = scnt;
    if (scnt > 0) return;
    PlayThreadVoice();
}

// Relation of the voice class @p col to the character row @p row; 0 when either
// index is outside the table.
static inline int getVoiceRelation(u32 row, u32 col) {
    if ((int)col < 0 || (int)col >= 12) return 0;
    if ((int)row < 0 || (int)row >= 10) return 0;
    return btlBegVoiceRelationTable[row][col];
}

// Table row of a character (actor type 1-10), or -1.
static inline int getVoiceRelationRow(cf::CfObjectActor* actor) {
    u32 row = actor->CActorParam_getActorType() - 1;
    if ((int)row >= 0 && (int)row < 10) return row;
    return -1;
}

inline bool CVS_THREAD_BATTLE_BEGIN::checkRelation(cf::CfObjectActor* handle, int relation) {
    if (mDedicatedVoiceHandle == NULL || mDedicatedVoiceHandle->CActorParam_isBattleLocked()) {
        return false;
    }
    int row = getVoiceRelationRow(mDedicatedVoiceHandle);
    return getVoiceRelation(row, selectVoiceId(handle)) == relation;
}

// Line of the first speaker: special lines for a lone speaker, otherwise one
// picked by the level gap.
inline int CVS_THREAD_BATTLE_BEGIN::selectFirstVoiceId(cf::CfObjectActor* handle) {
    int voiceId;
    if (mSlotCount == 1 && HpVoice_MapSubState(handle) == 1) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0xdbb : 0x25b;
    } else if (mSlotCount == 1 && HpVoice_MapSubState(handle) == 3) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0x259 : 0x25e;
    } else if (mSlotCount == 1 && HpVoice_MapSubState(handle) == 7) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0x25b : 0x25c;
    } else {
        switch (mPhase) {
        default:
            voiceId = 0x25d;
            break;
        case 1:
            voiceId = ml::math::mtRand(3) + 0x259;
            break;
        case 2:
            voiceId = 0x25c;
            break;
        }
    }
    return voiceId;
}

// Play the line of the active slot. The first speaker's line depends on the
// party size, the speaker and the level gap; later speakers answer it, using
// the relation table for the special replies.
void CVS_THREAD_BATTLE_BEGIN::reinitSlots() {
    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::advanceSlot);

    cf::CfObjectActor* handle = mVoiceHandleSlots[mActiveSlotIndex];
    if (handle == NULL) return;
    if (handle->CActorParam_isBattleLocked()) return;

    int voiceId;
    if (mActiveSlotIndex == 0) {
        voiceId = selectFirstVoiceId(mVoiceHandleSlots[mActiveSlotIndex]);
        cf::CfObjectActor* slot = mVoiceHandleSlots[mActiveSlotIndex];
        cf::CfObjectMove* voice = slot;
        if (TryRequestVoice(this, voice, voiceId) == 0) {
            PlayThreadVoice();
        }
    } else {
        if (ml::math::mtRand(100) < 50 && mPhase >= 2) {
            voiceId = 0x8a0;
        } else if (ml::math::mtRand(100) < 20 && checkRelation(mVoiceHandleSlots[mActiveSlotIndex], 1)) {
            voiceId = 0x89e;
        } else if (ml::math::mtRand(100) < 25 && checkRelation(mVoiceHandleSlots[mActiveSlotIndex], 2)) {
            voiceId = 0x89f;
        } else {
            switch (mPhase) {
            default:
                voiceId = 0x261;
                break;
            case 1:
                voiceId = ml::math::mtRand(2) + 0x25e;
                break;
            case 2:
                voiceId = 0x260;
                break;
            }
        }
        cf::CfObjectActor* slot = mVoiceHandleSlots[mActiveSlotIndex];
        cf::CfObjectMove* voice = slot;
        if (TryRequestVoice(this, voice, voiceId) == 0) {
            PlayThreadVoice();
        }
    }
}

// Advance the active-slot counter (up or down, per the direction flag).  When
// the counter wraps back to 0 the process virtual is dispatched again.
void CVS_THREAD_BATTLE_BEGIN::advanceSlot() {
    if (IsThreadVoiceActive(this) != 0) return;

    mState = static_cast<void (CVS_THREAD::*)()>(&CVS_THREAD_BATTLE_BEGIN::reinitSlots);

    if (mReverseDirection == 0) {
        // forward direction: bump the counter, wrap to 0 at the limit
        int nv = mActiveSlotIndex + 1;
        mActiveSlotIndex = (s16)nv;
        if (mSlotCount <= (s16)nv) mActiveSlotIndex = 0;
    } else {
        // reverse direction: decrement, wrap to limit-1 on underflow
        s16 newv = (s16)(mActiveSlotIndex - 1);
        mActiveSlotIndex = newv;
        if (newv < 0) mActiveSlotIndex = (s16)(mSlotCount - 1);
    }

    if (mActiveSlotIndex != 0) return;
    PlayThreadVoice();
}

// Removes a voice that goes away from the slots.
void CVS_THREAD_BATTLE_BEGIN::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);
    cf::CfObjectActor* handle;
    cf::CfObjectMove* vp;
    u32* w = (u32*)this;
    int i = 0;
    while (i < mSlotCount) {
        handle = *(cf::CfObjectActor**)(w + 0xA);
        vp = handle;
        if (vp == voicePtr) {
            *(cf::CfObjectActor**)(w + 0xA) = NULL;
        }
        w++;
        i++;
    }
    handle = mDedicatedVoiceHandle;
    vp = handle;
    if (vp == voicePtr) {
        mDedicatedVoiceHandle = NULL;
    }
}

// Select a battle-start voice ID from the current handle playback state.
// Dispatches on HpVoice_MapSubState(handle); `this` is unused.
int CVS_THREAD_BATTLE_BEGIN::selectVoiceId(cf::CfObjectActor* handle) {
    int r;
    switch (HpVoice_MapSubState(handle)) {
    case 1: {
        int x = (int)handle->unk3374;
        if ((x & 0x4000) != 0) {
            r = 1;
        } else {
            r = -(x >> 15 & 1) & 2;
        }
        break;
    }
    case 2:
        r = 3;
        break;
    case 3: {
        int y = handle->unk8C_3;
        r = (((y - 8) == 0) ? 1 : 0) + 4;
        break;
    }
    case 4: {
        int x = (int)handle->unk3374;
        if ((x & 0x4000) != 0) {
            r = 7;
        } else {
            r = 6;
            if ((x & 0x8000) != 0) {
                r = 8;
            }
        }
        break;
    }
    case 5:
        r = 9;
        break;
    case 6:
        r = 10;
        break;
    case 7:
        r = 11;
        break;
    default:
        r = -1;
        break;
    }
    return r;
}

int CVS_THREAD_BATTLE_BEGIN::GetPriority() {
    return 0x1E;
}

} // namespace cf

// Play a battle-start line: when the manager flags are active, compute the
// embedded voice pointer and play the 0x1E-byte voice for the current ID.
cf::CVS_THREAD* BtlBeg_PlayLine_0344(cf::CfObjectActor* handle) {
    if (!(handle->unk64 & 0x04)) return NULL;
    cf::CfObjectActor* h = handle;
    cf::CfObjectMove* vp = h;
    RequestVoicePlayback(vp, BmVoice_FindPoolA(handle), 0x1e);
    return NULL;
}

// Bit test on the shared voice-ID helper: report whether its second-lowest
// bit is set.
int BtlBeg_IsVoiceBit_03A4(cf::CfObjectActor* handle) {
    int x = BmVoice_FindPoolA(handle);
    return (int)((((u32)(-x) & (u32)(~x)) >> 31) & 1);
}
