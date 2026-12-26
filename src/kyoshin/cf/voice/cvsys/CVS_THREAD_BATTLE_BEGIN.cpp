// CVS_THREAD_BATTLE_BEGIN: voice thread for battle-start audio events.
// Minimal 30-byte thread buffer; walks a small slot array driving the
// battle-start voice lines.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/voice/cvsys/BmVoiceTable.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <cstring>
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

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
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

namespace cf {

// Factory/constructor for the battle-begin voice thread.  Verifies the voice
// handle's embedded character matches player 0 (and the data source is
// ready), computes a phase count from the handle/data sizes (0, 1 or 2),
// then allocates and initialises a new CVS_THREAD_BATTLE_BEGIN object.
CVS_THREAD_BATTLE_BEGIN* CVS_THREAD_BATTLE_BEGIN::create(cf::CfObjectActor* handle, cf::CfObjectActor* A) {
    // Bias the handle to its embedded character voice (or keep NULL).
    if (handle != cf::CfGameManager::getPlayer(0)) {
        return nullptr;
    }
    if (hasBattleVoice(A)) {
        return nullptr;
    }

    int count;
    if ((int)A->getLevel() <= (int)handle->getLevel() - 6)
        count = 0;
    else
        count = ((int)A->getLevel() < (int)handle->getLevel() + 6 ? 1 : 2);

    // Reserve the priority slot, then placement-construct the object in the
    // voice arena and install the first voice-event handler.
    if (CCharVoiceMan::dispatchById(0x1e, 1) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_BATTLE_BEGIN));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_BATTLE_BEGIN* obj = new (mem) CVS_THREAD_BATTLE_BEGIN(A, count);
    obj->mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::initSlots);
    return obj;
}

// Init: restore the base state triple, seed the slot array from the manager
// (capacity 3), then dispatch to the process virtual when the slot count is
// non-positive.
void CVS_THREAD_BATTLE_BEGIN::initSlots() {
    mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::reinitSlots);

    int cnt = collectLivingMembers(&mVoiceHandleSlots[0], 3, nullptr);
    s16 scnt = (s16)cnt;
    mSlotCount = scnt;
    if (scnt > 0) return;
    EndThread();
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
    u32 row = actor->getFamily() - 1;
    if ((int)row >= 0 && (int)row < 10) return row;
    return -1;
}

inline bool CVS_THREAD_BATTLE_BEGIN::checkRelation(cf::CfObjectActor* handle, int relation) {
    if (mDedicatedVoiceHandle == nullptr || mDedicatedVoiceHandle->isDead()) {
        return false;
    }
    int row = getVoiceRelationRow(mDedicatedVoiceHandle);
    return getVoiceRelation(row, selectVoiceId(handle)) == relation;
}

// Line of the first speaker: special lines for a lone speaker, otherwise one
// picked by the level gap.
inline int CVS_THREAD_BATTLE_BEGIN::selectFirstVoiceId(cf::CfObjectActor* handle) {
    int voiceId;
    if (mSlotCount == 1 && getVoiceMemberId(handle) == 1) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0xdbb : 0x25b;
    } else if (mSlotCount == 1 && getVoiceMemberId(handle) == 3) {
        voiceId = (ml::math::mtRand(100) < 50) ? 0x259 : 0x25e;
    } else if (mSlotCount == 1 && getVoiceMemberId(handle) == 7) {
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
    mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::advanceSlot);

    cf::CfObjectActor* handle = mVoiceHandleSlots[mActiveSlotIndex];
    if (handle == nullptr) return;
    if (handle->isDead()) return;

    int voiceId;
    if (mActiveSlotIndex == 0) {
        voiceId = selectFirstVoiceId(mVoiceHandleSlots[mActiveSlotIndex]);
        cf::CfObjectActor* slot = mVoiceHandleSlots[mActiveSlotIndex];
        if (tryRequestVoice(slot, voiceId) == 0) {
            EndThread();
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
        if (tryRequestVoice(slot, voiceId) == 0) {
            EndThread();
        }
    }
}

// Advance the active-slot counter (up or down, per the direction flag).  When
// the counter wraps back to 0 the process virtual is dispatched again.
void CVS_THREAD_BATTLE_BEGIN::advanceSlot() {
    if (isThreadVoiceActive()) return;

    mState = static_cast<State>(&CVS_THREAD_BATTLE_BEGIN::reinitSlots);

    if (mReverseDirection == 0) {
        // forward direction: bump the counter, wrap to 0 at the limit
        mActiveSlotIndex++;
        if (mSlotCount <= mActiveSlotIndex) mActiveSlotIndex = 0;
    } else {
        // reverse direction: decrement, wrap to limit-1 on underflow
        if (--mActiveSlotIndex < 0) mActiveSlotIndex = (s16)(mSlotCount - 1);
    }

    if (mActiveSlotIndex != 0) return;
    EndThread();
}

// Removes a voice that goes away from the slots.
void CVS_THREAD_BATTLE_BEGIN::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);
    for (int i = 0; i < mSlotCount; i++) {
        if (mVoiceHandleSlots[i] == voicePtr) {
            mVoiceHandleSlots[i] = nullptr;
        }
    }
    if (mDedicatedVoiceHandle == voicePtr) {
        mDedicatedVoiceHandle = nullptr;
    }
}

// Select a battle-start voice ID from the current handle playback state.
// Dispatches on getVoiceMemberId(handle); `this` is unused.
int CVS_THREAD_BATTLE_BEGIN::selectVoiceId(cf::CfObjectActor* handle) {
    int r;
    switch (getVoiceMemberId(handle)) {
    case cf::CHARA_SHULK: {
        int x = (int)handle->mActorFlags;
        if ((x & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) != 0) {
            r = 1;
        } else {
            r = -(x >> 15 & 1) & 2;
        }
        break;
    }
    case cf::CHARA_REYN:
        r = 3;
        break;
    case cf::CHARA_FIORA: {
        int y = handle->mDataIndex;
        r = (((y - 8) == 0) ? 1 : 0) + 4;
        break;
    }
    case cf::CHARA_DUNBAN: {
        int x = (int)handle->mActorFlags;
        if ((x & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) != 0) {
            r = 7;
        } else {
            r = 6;
            if ((x & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) != 0) {
                r = 8;
            }
        }
        break;
    }
    case cf::CHARA_SHARLA:
        r = 9;
        break;
    case cf::CHARA_RIKI:
        r = 10;
        break;
    case cf::CHARA_MELIA:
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
cf::CVS_THREAD* playBattleBeginVoice(cf::CfObjectActor* handle) {
    if (!(handle->mKindFlags & cf::CfObject::KIND_ENE)) return nullptr;
    RequestVoicePlayback(handle, findBattleVoiceA(handle), 0x1e);
    return nullptr;
}

// Whether the actor has a voice for the start of a battle.
bool isBattleBeginVoiceBit(cf::CfObjectActor* handle) {
    return findBattleVoiceA(handle) > 0;
}
