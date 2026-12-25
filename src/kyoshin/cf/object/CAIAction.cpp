#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

#include <cstring>
#include "kyoshin/cf/chain/CChainActorListImports.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "monolib/coli/CTaskColiManager.hpp"
#include "kyoshin/cf/CtrlRemote.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"

// Loads the AI config table pointer into gAIActionTable and walks the
// variable-length entries once (copying each art name to a scratch buffer),
// so that later lookups can rely on the cached table pointer.
// The AI action table is a little-endian export: its u16 fields are
// byte-swapped on read.
static inline u16 aiSwap16(u32 v) { return (u16)(((v >> 8) & 0xFF) | ((v << 8) & 0xFF00)); }

void initAIActionTable(cf::CAIActionTable* table) {
    gAIActionTable = table;
    u32 raw = table->count;
    s32 count = (s32)aiSwap16(raw);
    const cf::CAIActionTableEntry* e = table->entries;
    char name[0x11];
    for (s32 i = 0; i < count; i++) {
        std::memcpy(name, e->name, 0x10);
        name[0x10] = 0;
        e = e->next();
    }
}

void clearAIActionTable() {
    gAIActionTable = nullptr;
}

namespace cf {

CAIAction::CAIAction() : mRequestedSet(1) {
    ring.mSet = 1;
    mArtsName.clear();
    mOwner = nullptr;
    mOrderTargetId = 0;
}

void cf::CAIAction::setOwner(cf::CfObjectActor* owner) {
    mOwner = owner;
}

} // namespace cf

cf::CAIActionTable* gAIActionTable;

// Exports the trailer slot to outA and the queued ring slots to outB.
void cf::CAIAction::saveQueue(cf::CAIActionSlot* outA, cf::CAIActionSlotQueue* outB) {
    *outA = this->trailer;

    outB->clear();
    for (u32 i = 0; i < this->ring.queue.size(); i++) {
        outB->push_back(this->ring.queue[i]);
    }
}

// Inverse of saveQueue: imports the trailer from inA and the ring
// entries from inB.
void cf::CAIAction::restoreQueue(cf::CAIActionSlot* inA, cf::CAIActionSlotQueue* inB) {
    this->ring.queue.clear();
    this->trailer = *inA;

    for (u32 i = 0; i < inB->size(); i++) {
        this->ring.queue.push_back((*inB)[i]);
    }
}

// Appends a slot to the ring buffer, inserting before the current head
// (decrementing ring.queue.mFront with modulo wraparound). If an existing ring entry
// already matches bytes [0x5..0xD] of `in`, returns 0 (duplicate); otherwise
// stores the slot, increments ring.queue.mSize, marks the new slot AI_ACTION_FLAG_PUT_IN_FRONT,
// and returns 1.
u32 cf::CAIAction::ringPrepend(const cf::CAIActionSlot* in) {
    u32 count = ring.queue.mSize;
    for (u32 i = 0; i < count; i++) {
        u32 ringIdx = (ring.queue.mFront + i) % ring.queue.mCapacity;
        const cf::CAIActionSlot* sb = &ring.queue.mArrayPtr[ringIdx];
        if (sb->entry.isSameAction(in->entry))
            return 0;
    }
    ring.queue.push_front(*in);
    ring.queue.front().entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_PUT_IN_FRONT;
    return 1;
}
// Erases every queued slot with AI_ACTION_FLAG_PUT_IN_FRONT (fixed_ring::erase, so
// the loop re-examines the offset that now holds the next entry).
void cf::CAIAction::ringCompact() {
    for (u32 i = 0; i < ring.queue.size(); i++) {
        if (ring.queue[i].entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_PUT_IN_FRONT) {
            ring.erase(i);
            i--;
        }
    }
}
int cf::CAIAction::ringAppend(const cf::CAIActionSlot* in) {
    for (u32 i = 0; i < ring.queue.size(); i++) {
        if (ring.queue[i].entry.isSameAction(in->entry))
            return 0;
    }
    ring.queue.push_back(*in);
    return 1;
}
void cf::CAIAction::clearTrailer() {
    memset(&trailer, 0, sizeof(trailer));
}
void cf::CAIAction::updateEntriesDelta(f32 delta) {
    if (ring.testFlag(cf::CAIActionRing::RING_STOPPED))
        return;
    u32 i = 0;
    while (i < ring.queue.mSize) {
        u32 index = (ring.queue.mFront + i) % ring.queue.mCapacity;
        ring.queue.mArrayPtr[index].mDelay -= delta;
        ++i;
    }
}

// Consumes the AI action queued at ring offset `index`: a terminal id byte
// (0x3F..0x48) latches `id-0x3E` into ring.mSet/trailer and flushes the ring;
// otherwise the entry is copied to the trailer and compacted out of the ring.
void cf::CAIAction::ringConsume(u32 index) {
    cf::CAIActionSlot* slot = &this->ring.queue[index];

    u8 tag = slot->entry.mType;
    if (cf::CAIActionEntry::AI_ACTION_SET_1 <= tag) {
        if (tag <= cf::CAIActionEntry::AI_ACTION_SET_10) {
            u32 v = tag - 0x3E;
            this->ring.mSet = v;
            this->ring.mFlags = this->ring.mFlags | cf::CAIActionRing::RING_SET_SWITCHED;
            this->mRequestedSet = v;
            this->ring.queue.clear();
            return;
        }
    }

    if (slot->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES)
        slot->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;

    cf::CAIActionSlot* trailer = &this->trailer;
    *trailer = this->ring.queue[index];

    // The first action of the requested set ends the switch.
    if (this->ring.testFlag(cf::CAIActionRing::RING_SET_SWITCHED) && (int)this->mRequestedSet == trailer->entry.mSet)
        this->ring.mFlags &= ~cf::CAIActionRing::RING_SET_SWITCHED;

    this->ring.erase(index);
}
void cf::CAIAction::resetEntries() {
    cf::CAIActionEntry* p = ring.entries;
    for (int i = 0; i < 160; i++) {
        memset(p, 0, sizeof(cf::CAIActionEntry));
        p++;
    }
}

// name-guess: a function the linker stripped. Only its "" is left, in front of the unit's
// other string; mArtsName is the only string this class holds.
void cf::CAIAction::clearArtsName() {
    mArtsName = "";
}

void cf::CAIAction::storeEntry(int index, int set, int targetFilter, int target, int checkFilter,
                               int checkTarget, int cond1, int condValue1, int cond2, int condValue2, int type,
                               int rate, int flags) {
    ring.entries[index].mSet = set;
    ring.entries[index].mTargetFilter = targetFilter;
    ring.entries[index].mTarget = target;
    ring.entries[index].mCheckFilter = checkFilter;
    ring.entries[index].mCheckTarget = checkTarget;
    ring.entries[index].mCond1 = cond1;
    ring.entries[index].mCondValue1 = condValue1;
    ring.entries[index].mCond2 = cond2;
    ring.entries[index].mCondValue2 = condValue2;
    ring.entries[index].mType = type;
    ring.entries[index].mRate = rate;
    ring.entries[index].flags = flags;
    if (cond1 == 11 || cond2 == 11) ring.entries[index].flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TIMED;
    if (cond1 == 10 || cond2 == 10) ring.entries[index].flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TIMED;
    if (cond1 == 7 || cond2 == 7) ring.entries[index].flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
}

static inline int aiStatusActive(cf::CfObjectActor* obj, u32 id) {
    return obj->isStatusActive(id);
}

// True when the remote touch bit `id` is clear.
static inline bool aiGameFlagClear(int id) {
    return !getGameFlag(id);
}

// Picks the next action of the AI; returns 1 when one is ready. An action that is held goes first, then the queue: one
// whose time has come is taken, one that is out of date is dropped. When nothing waits, all entries are judged and
// those that fit are put into the queue.
int cf::CAIAction::fetchAction(cf::CAIActionSlot* out) {
    if (ring.testFlag(cf::CAIActionRing::RING_STOPPED))
        return 0;

    cf::CfObjectActor* actor = mOwner;
    cf::CAIActionSlot* cur = &actor->trailer;
    if (cur->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES) {
        *out = *cur;
        return 0;
    }

    if ((cur->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING) || actor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
        if (tagDispatch(cur)) {
            *out = *cur;
            return 1;
        }
        u32 id = cur->mTargetId;
        if (id != 0 && id != mOwner->getTargetId() &&
            id != mOwner->getObjectId() && (cur->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET)) {
            mOwner->mImpl->changeTarget(id);
        }
        *out = *cur;
        if (cur->entry.mType == cf::CAIActionEntry::AI_ACTION_NONE &&
            mOwner->getMove()->mTargetId == 0) {
            rebootAction();
            clearHoldFlags();
        }
        if (cur->mReason == cf::CAIActionSlot::REASON_NO_TP) {
            rebootAction();
            clearHoldFlags();
        }
        return 0;
    }

    if (mOwner->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END))
        return 0;
    if (mOwner->isStatusActive(cf::BATTLE_STATUS_FAINT) || mOwner->isStatusActive(cf::BATTLE_STATUS_SLEEP))
        return 0;
    if (!CBattleManager::getInstance()->isChainActive() && mOwner->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER))
        return 0;

    int pending = 0;
    CVisionSub* vision = CBattleManager::getInstance()->getActiveVision();
    if (ring.queue.mSize != 0) {
        bool rebound = false;
        for (int i = 0; i < (int)ring.queue.mSize; i++) {
            cf::CAIActionSlot* s = &ring.queue[i];
            // name-guess: the time an entry may still have to wait. The first test of flag 1 has no branch in the
            // original: something was chosen with the same result both ways.
            f32 limit = 0.0f;
            if (s->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TIMED)
                limit = 0.0f;
            else
                pending++;
            int hit = tagDispatch(s);
            if (s->mDelay <= limit && hit) {
                u32 id = s->mTargetId;
                if (id != 0 && id != mOwner->getTargetId() &&
                    id != mOwner->getObjectId() && (s->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET)) {
                    s->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_CASTING;
                    if (!rebound)
                        mOwner->mImpl->changeTarget(s->mTargetId);
                    rebound = true;
                    continue;
                }
                if (vision != nullptr && vision->mActorId == mOwner->getObjectId()) {
                    if (mOwner->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) || mOwner->hasActorStatus(cf::ACTOR_STATE_ARTS) ||
                        mOwner->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS))
                        continue;
                }
                *out = *s;
                ringConsume(i);
                return 1;
            }

            u16 flags = s->entry.flags;
            if (!(flags & cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES) ||
                (flags & cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY) || s->mDelay < -15.0f) {
                if ((s->mReason >= 6 && s->mReason <= 12) || ((flags & cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY) &&
                    s->mReason != cf::CAIActionSlot::REASON_CANNOT_ACT)) {
                    ring.erase(i);
                    i--;
                    continue;
                }
                if ((s->getReason() == cf::CAIActionSlot::REASON_TOO_FAR || s->getReason() == cf::CAIActionSlot::REASON_WRONG_STATE) &&
                    s->mDelay < -3.0f) {
                    ring.erase(i);
                    ring.mFlags &= ~cf::CAIActionRing::RING_SET_SWITCHED;
                    i--;
                    continue;
                }
            }

            if (s->mReason != cf::CAIActionSlot::REASON_CANNOT_ACT) {
                u32 id = s->mTargetId;
                if (id != 0 && id != mOwner->getTargetId() &&
                    id != mOwner->getObjectId() && (s->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET) &&
                    !mOwner->checkObjFlags(cf::ACTOR_WANTS_TURN)) {
                    mOwner->mImpl->changeTarget(s->mTargetId);
                }
            }
        }
        if (pending > 0)
            return 0;
    } else {
        cf::CfObjectActor* owner = getObjectActor(findObjectById(mOwner->getTargetId()));
        if (owner != nullptr && owner->isSameSide(mOwner) &&
            !mOwner->checkObjFlags(cf::ACTOR_WANTS_TURN) && !mOwner->hasActorStatus(cf::ACTOR_STATE_COMMAND) &&
            !mOwner->checkObjFlags(cf::ACTOR_WANTS_COMMAND)) {
            mOwner->mImpl->changeTarget(0);
        }
    }

    if (ring.testFlag(cf::CAIActionRing::RING_NO_NEW_ACTIONS))
        return 0;
    if (mOwner->isStatusActive(0xF0))
        return 0;
    if (mOwner->isStatusActive(0xF1))
        return 0;
    if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE))
        return 0;

    if (mOwner->isStatusActive(cf::BATTLE_STATUS_SWAY) && !mOwner->hasActorStatus(cf::ACTOR_STATE_ORDER_PURSUE)) {
        cf::CAIActionSlot slot;
        slot.entry.mType = cf::CAIActionEntry::AI_ACTION_PURSUE;
        slot.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        ringAppend(&slot);
        return 0;
    }

    for (int i = 0; i < 160; i++) {
        cf::CAIActionSlot slot;
        cf::CAIActionEntry* e = &ring.entries[i];
        if (e->mSet == (int)ring.mSet && judgeAction(e, &slot)) {
            if (pending <= 0 || (slot.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TIMED)) {
                if (slot.mReason != cf::CAIActionSlot::REASON_CANNOT_ACT && slot.mTargetId != 0 && slot.mTargetId != mOwner->getTargetId() &&
                    (slot.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET)) {
                    mOwner->mImpl->changeTarget(slot.mTargetId);
                }
                ringAppend(&slot);
                if (!(e->flags & cf::CAIActionEntry::AI_ACTION_FLAG_TIMED))
                    return 0;
            }
        }
    }
    return 0;
}



// Weighted random pick out of n items, 100 tickets each: the position of the winner.
static inline int aiPick(int n) {
    int tickets = n * 100;
    int lot = rand() % tickets;
    return lot / 100;
}

// One column of an entry's two conditions (name-guess): retail reads the element again after
// every call, with one unsigned byte offset for both columns.
class AIConditionPair {
public:
    AIConditionPair(int first, int second) {
        mItems[0] = first;
        mItems[1] = second;
    }
    const int& operator[](u32 index) const { return mItems[index]; }

private:
    int mItems[2];
};

// Evaluate one AI action entry for the owner and fill
// the 0x20-byte result slot. Returns 1 when the action is usable.
int cf::CAIAction::judgeAction(const cf::CAIActionEntry* e, cf::CAIActionSlot* out) {
    using namespace cf;
    // Gate 1: weight bytes must be non-zero, then a rand()%100 roll vs weight.
    if (e->mType == cf::CAIActionEntry::AI_ACTION_NONE || e->mRate == 0)
        return 0;
    if (rand() % 100 >= e->mRate)
        return 0;

    if (e->mCond1 == cf::CAIActionEntry::AI_ACTION_COND_ATTACK_DELAY || e->mCond2 == cf::CAIActionEntry::AI_ACTION_COND_ATTACK_DELAY) {
        out->mDelay = mOwner->getAttackDelay();
    } else if (e->mCond1 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_TENTHS || e->mCond1 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_TENTHS_2) {
        out->mDelay = (f32)(u32)e->mCondValue1 / 10.0f;
    } else if (e->mCond1 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_SECONDS || e->mCond1 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_SECONDS_2) {
        out->mDelay = (f32)(u32)e->mCondValue1;
    } else if (e->mCond2 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_TENTHS || e->mCond2 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_TENTHS_2) {
        out->mDelay = (f32)(u32)e->mCondValue2 / 10.0f;
    } else if (e->mCond2 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_SECONDS || e->mCond2 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_SECONDS_2) {
        out->mDelay = (f32)(u32)e->mCondValue2;
    }

    // Copy the entry into the result slot (the action record + its flags).
    out->entry = *e;

    // Kinds and values of the two conditions.
    AIConditionPair kinds(e->mCond1, e->mCond2);
    AIConditionPair values(e->mCondValue1, e->mCondValue2);

    for (int i = 0; i < 2; i++) {
        const int& kind = kinds[i];
        switch (kind) {
        case cf::CAIActionEntry::AI_ACTION_COND_NOT_ATTACKED_YET:
            // State-tag probe must be accepted by the handler.
            if (!mOwner->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_SET_SWITCHED:
            if (!ring.testFlag(cf::CAIActionRing::RING_SET_SWITCHED))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT: case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT_MIN:
        case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT_MAX: {
            // Enumerated member count vs the pair value.
            CfEnumListHolder h;
            u32 sel = cf::CfObjEnumList::ENUM_PC;
            if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                sel = cf::CfObjEnumList::ENUM_BATTLE_ENE;
            h.get()->startEnumObjects(sel, cf::CfObjEnumList::ENUM_OPT_ALIVE);
            switch (kinds[i]) {
            case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT:
                if ((u32)values[i] != h.get()->mObjList.size())
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT_MIN:
                if (h.get()->mObjList.size() < (u32)values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT_MAX:
                if (h.get()->mObjList.size() > (u32)values[i])
                    return 0;
                break;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_OPPONENT_COUNT: case cf::CAIActionEntry::AI_ACTION_COND_OPPONENT_COUNT_MIN:
        case cf::CAIActionEntry::AI_ACTION_COND_OPPONENT_COUNT_MAX: {
            // Same gate with the inverted selector.
            CfEnumListHolder h;
            u32 sel = cf::CfObjEnumList::ENUM_BATTLE_ENE;
            if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                sel = cf::CfObjEnumList::ENUM_PC;
            h.get()->startEnumObjects(sel, cf::CfObjEnumList::ENUM_OPT_ALIVE);
            switch (kinds[i]) {
            case cf::CAIActionEntry::AI_ACTION_COND_OPPONENT_COUNT:
                if ((u32)values[i] != h.get()->mObjList.size())
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_OPPONENT_COUNT_MIN:
                if (h.get()->mObjList.size() < (u32)values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_OPPONENT_COUNT_MAX:
                if (h.get()->mObjList.size() > (u32)values[i])
                    return 0;
                break;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_RING_MARKED:
            if (!mOwner->ring.testFlag(cf::CAIActionRing::RING_MARKED))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_RING_NOT_MARKED:
            if (mOwner->ring.testFlag(cf::CAIActionRing::RING_MARKED))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_0: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_1:
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_2: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_3:
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_4: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_5:
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_6: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_7:
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_8: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_9:
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_10: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_11:
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_12: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_13:
        case cf::CAIActionEntry::AI_ACTION_COND_ARTS_14: case cf::CAIActionEntry::AI_ACTION_COND_ARTS_15: {
            cf::CArtsParam* artsParam = mOwner->getArtsSet()->findParamById(kind - cf::CAIActionEntry::AI_ACTION_COND_ARTS_0);
            if (artsParam->canAIUse(mOwner, 0) == 0)
                return 0;
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT: case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT_MIN:
        case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT_MAX: {
            // Count active PC effect slots and compare against the pair value.
            int cnt = 0;
            if (CPcEffect07::isWaiting(0))
                cnt++;
            if (CPcEffect07::isWaiting(1))
                cnt++;
            if (CPcEffect07::isWaiting(2))
                cnt++;
            switch (kinds[i]) {
            case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT:
                if (cnt != values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT_MIN:
                if (cnt < values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT_MAX:
                if (cnt > values[i])
                    return 0;
                break;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_1: case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_2:
        case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_3: case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_4:
        case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_5: case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_6:
        case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_7:
        case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_8: case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_9:
        case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_10: case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_11:
        case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_12: case cf::CAIActionEntry::AI_ACTION_COND_WEATHER_13: {
            // The weather (1..13) must be the one named.
            int weather = kind - cf::CAIActionEntry::AI_ACTION_COND_WEATHER_1 + 1;
            if (weather != getWeather())
                return 0;
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_WEAPON_TYPE: {
            // Type of the character's weapon.
            cf::CtrlObjectParamEntry* ch = CtrlObjectParamWork::getCharEntry(mOwner->mDataIndex);
            if (values[i] != (int)ch->getWeaponType())
                return 0;
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_ARMOUR_TYPE: {
            // Type of the character's armour.
            cf::CtrlObjectParamEntry* ch = CtrlObjectParamWork::getCharEntry(mOwner->mDataIndex);
            u16 id = getItemNameIdFromFamily(ch->mItemIds[4]);
            if (id) {
                int type = getBdatStringColumnValue(::cf::CfBdat::spItmEquipListFileData, "arm_type", id).b - 3;
                if (type != values[i])
                    return 0;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_PARTY_GAUGE_MIN: case cf::CAIActionEntry::AI_ACTION_COND_PARTY_GAUGE_MAX:
            // Battle-time window.
            switch (kind) {
            case cf::CAIActionEntry::AI_ACTION_COND_PARTY_GAUGE_MIN:
                if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue < values[i] * 10)
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_PARTY_GAUGE_MAX:
                if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue > values[i] * 10)
                    return 0;
                break;
            }
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_NO_ORDER:
            if (mOwner->mOrderTargetId != 0 || mOwner->ring.testFlag(cf::CAIActionRing::RING_ORDER_GIVEN))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_HAS_ORDER:
            if (mOwner->mOrderTargetId == 0)
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_ORDER_GIVEN:
            if (!mOwner->ring.testFlag(cf::CAIActionRing::RING_ORDER_GIVEN))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT: case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT_MIN:
        case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT_MAX: {
            // Enemy part row gate.
            if (!(mOwner->mKindFlags & cf::CfObject::KIND_ENE))
                return 0;
            cf::CfObjectEne* obj = getObjectEne(mOwner);
            cf::CfPartyInfo* work =
                CfPopManager::getInstance()->findParty(obj->mPopSerial);
            if (work == nullptr)
                return 0;
            s16 ev = work->mMemberCount;
            switch (kinds[i]) {
            case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT:
                if (ev != values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT_MIN:
                if (ev < values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT_MAX:
                if (ev > values[i])
                    return 0;
                break;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MIN: case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MAX: {
            // Status 0x8D counter plus status table sum vs the pair value.
            int acc = 0;
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT))
                acc = mOwner->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT)->mValue;
            if (mOwner->getStatusTable() != nullptr) {
                s32 val;
                if (mOwner->getStatusTable()->GetSum(0x57, &val))
                    acc += val;
            }
            switch (kinds[i]) {
            case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MIN:
                if (acc < values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MAX:
                if (acc > values[i])
                    return 0;
                break;
            }
            break;
        }
        }
    }

    // Post-loop: optional target selection, then an extra filter.
    if (out->entry.mTarget != cf::CAIActionEntry::AI_ACTION_TARGET_NONE) {
        u32 r = targetQuery(out);
        out->mTargetId = r;
        if (r == 0)
            return 0;
    }
    if (e->mCheckFilter != cf::CAIActionEntry::AI_ACTION_FILTER_0 &&
        e->mCheckTarget != cf::CAIActionEntry::AI_ACTION_CANDIDATE_0) {
        if (dispatchAct(out) == 0)
            return 0;
    }

    // The rest depends on the type of the action.
    if ((cf::CAIActionEntry::AI_ACTION_SET_1 <= out->entry.mType &&
         out->entry.mType <= cf::CAIActionEntry::AI_ACTION_SET_10)) {
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_1) {
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_53) {
        cf::CfObjectActor* obj = getObjectActor(findObjectById((int)out->mTargetId));
        if (obj != nullptr && !(obj->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (!(mOwner->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue < 100)
            return 0;
        return !aiGameFlagClear(FLAG_TUTORIAL_SUDDEN_COMMU);
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_54 ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_55) {
        cf::CfObjectActor* obj = getObjectActor(findObjectById((int)out->mTargetId));
        if (obj != nullptr && !(obj->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (!(mOwner->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (obj->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY))
            return 0;
        return !aiGameFlagClear(FLAG_TUTORIAL_SUDDEN_COMMU);
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_61 ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_62) {
        if (mOwner->mKindFlags & cf::CfObject::KIND_PC)
            return 0;
        if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_61 &&
            mOwner->isStatusActive(cf::BATTLE_STATUS_LEVEL_UP))
            return 0;
        if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_62 &&
            mOwner->isStatusActive(cf::BATTLE_STATUS_AIM_AT_ONE))
            return 0;
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL))
            return 0;
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_56 ||
               (cf::CAIActionEntry::AI_ACTION_TYPE_58 <= out->entry.mType &&
                out->entry.mType <= cf::CAIActionEntry::AI_ACTION_TYPE_60)) {
        if (!(mOwner->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_59) {
            cf::CfObjectActor* obj = getObjectActor(findObjectById((int)out->mTargetId));
            if (obj != nullptr && obj->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY))
                return 0;
            if (aiGameFlagClear(FLAG_TUTORIAL_SUDDEN_COMMU))
                return 0;
        }
        return 1;
    } else if ((cf::CAIActionEntry::AI_ACTION_CIRCLE <= out->entry.mType &&
                out->entry.mType <= cf::CAIActionEntry::AI_ACTION_STOP) ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_FOLLOW_LEADER) {
        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_BIND))
            return 1;
    } else if ((cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_0 <= out->entry.mType &&
                out->entry.mType <= cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_7)) {
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_81 ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_82) {
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_2 ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_3 ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_84 ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_85) {
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ATTACK))
            return 0;
        out->mArtsSlot = -1;
        return 1;
    } else if ((cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_0 <= out->entry.mType &&
                out->entry.mType <= cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_2)) {
        // Attack-slot pick with parameter fetch.
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ATTACK))
            return 0;
        int idx = out->entry.mType - 0x56;
        if (mOwner->getAttackSet()->getArtsId(idx) != 0) {
            out->mArts = mOwner->getAttackSet()->getAtkParam(idx);
            out->mArtsSlot = idx;
            return 1;
        }
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS) {
        // Vision exclusion sweep + arts-slot lottery with power gates.
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
        if (vision != nullptr && !(mOwner->mKindFlags & cf::CfObject::KIND_PC)
            && vision->mActorId != mOwner->getObjectId() && !(vision->mFlags & cf::CVisionSub::VISION_FATAL))
            return 0;

        // Sweep the enumerator: no tagged member may be busy.
        if (!(mOwner->mKindFlags & cf::CfObject::KIND_PC)) {
            CfEnumListHolder h;
            h.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
            for (u32 i = 0; i < h.get()->mObjList.size(); i++) {
                cf::CfObjectActor* obj = getObjectActor(h.get()->getObjectAt(i));
                if (obj != nullptr) {
                    if (obj->hasActorStatus(cf::ACTOR_STATE_COMMAND) || obj->checkObjFlags(cf::ACTOR_WANTS_COMMAND))
                        return 0;
                }
            }
        }

        if (mOwner->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL))
            return 0;
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ARTS))
            return 0;

        // Collect usable arts slot indices.
        int buf[8];
        int count = 0;
        for (int j = 0; j < 8; j++) {
            if (mOwner->getArtsSet()->getArtsSlotAtCnt((s16)j)) {
                buf[count] = j;
                count++;
            }
        }
        if (count != 0) {
            // The test below takes the position that was drawn, not the number of the slot: a bug.
            int idx = aiPick(count);
            out->mArtsSlot = buf[idx];
            if (out->mArts == nullptr
                && mOwner->getArtsSet()->getArtsSlotAtCnt((s16)idx))
                out->mArts = mOwner->getArtsSet()->getArtsParamByIdx(idx);

            cf::CAttackParam* param = out->mArts;
            if (param != nullptr) {
                if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL) && isBattleStatusKind3(param->mStType))
                    return 0;
                if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_RECAST) && param->mRecastLeft - out->mDelay > 0.0f)
                    return 0;
                if (!mOwner->isStatusActive(0x30)
                    && 0.0f > mOwner->getValue08())
                    return 0;
                if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
                    if (param->getTpCost() > mOwner->getTp())
                        return 0;
                }
                return 1;
            }
        }
    } else if ((cf::CAIActionEntry::AI_ACTION_ARTS_0 <= out->entry.mType &&
                out->entry.mType <= cf::CAIActionEntry::AI_ACTION_ARTS_15)) {
        // Scan the arts list for a category match, then the full gate chain.
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL))
            return 0;
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ARTS))
            return 0;
        out->mArtsSlot = -1;
        int idx = out->entry.mType - 0x11;
        for (int j = 0; j < 0x10; j++) {
            if (mOwner->getArtsSet()->getSlotByFlatIdx((s16)j)) {
                if (idx == mOwner->getArtsSet()->getArtsParamByIdx(j)->mIdx) {
                    idx = out->mArtsSlot = j;
                    break;
                }
            }
        }
        if (out->mArtsSlot == -1)
            return 0;

        if (mOwner->getArtsSet()->getSlotByFlatIdx((s16)idx)) {
            cf::CArtsParam* param = mOwner->getArtsSet()->getArtsParamByIdx(idx);
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL) && isBattleStatusKind3(param->mStType))
                return 0;
            if (param->isUsable(mOwner, cf::CAttackParam::USE_SPECIAL_RULES) == 0)
                return 0;
            if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_RECAST)) {
                if (!((int)param->mStType == cf::BATTLE_STATUS_GUARD_STANCE && mOwner->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE))
                    && param->mRecastLeft - out->mDelay > 0.0f)
                    return 0;
            }
            if (!mOwner->isStatusActive(0x30)
                && 0.0f > mOwner->getValue08())
                return 0;
            if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
                if (param->getTpCost() > mOwner->getTp())
                    return 0;
            }

            // Vision exclusion, relaxed when either flag bit is set.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
            if (vision != nullptr && !(mOwner->mKindFlags & cf::CfObject::KIND_PC)
                && !(param->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION)
                && vision->mActorId != mOwner->getObjectId() && !(vision->mFlags & cf::CVisionSub::VISION_FATAL))
                return 0;
            return 1;
        }
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0) {
        // State probe + arts row 2 parameter fetch.
        if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE))
            return 0;
        if (mOwner->isStatusActive(0xCC))
            return 0;
        int idx = out->entry.mType - 5;
        if (mOwner->getArtsSet()->getArtsSlotRC(2, idx)) {
            mOwner->getArtsSet()->getArtsParamRC2(2, idx);
            return 1;
        }
    }
    return 0;
}

// Checks whether the queued action (class tag at byte 0xD) can run now,
// resolving its target and arts record on the way. Returns 1 when it can;
// otherwise returns 0 with the reason code in mReason.
int cf::CAIAction::tagDispatch(cf::CAIActionSlot* in) {
    cf::CfObjectActor* obj;
    in->mReason = cf::CAIActionSlot::REASON_NONE;
    if (mOwner->hasActorStatus(cf::ACTOR_STATE_TURNS)
        || (mOwner->checkObjFlags(cf::ACTOR_WANTS_TURN) && mOwner != CfGameManager::getPlayer(0))) {
        in->mReason = cf::CAIActionSlot::REASON_CANNOT_ACT;
        return 0;
    }

    switch (in->entry.mType) {
    case cf::CAIActionEntry::AI_ACTION_SET_1: case cf::CAIActionEntry::AI_ACTION_SET_2: case cf::CAIActionEntry::AI_ACTION_SET_3: case cf::CAIActionEntry::AI_ACTION_SET_4: case cf::CAIActionEntry::AI_ACTION_SET_5:
    case cf::CAIActionEntry::AI_ACTION_SET_6: case cf::CAIActionEntry::AI_ACTION_SET_7: case cf::CAIActionEntry::AI_ACTION_SET_8: case cf::CAIActionEntry::AI_ACTION_SET_9: case cf::CAIActionEntry::AI_ACTION_SET_10:
        return 1;

    case cf::CAIActionEntry::AI_ACTION_TYPE_1:
        in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
        in->mTargetId = targetQuery(in);
        if (in->mDelay > 0.0f) {
            in->mReason = cf::CAIActionSlot::REASON_DELAYED;
            return 0;
        }
        return 1;

    case cf::CAIActionEntry::AI_ACTION_TYPE_81: case cf::CAIActionEntry::AI_ACTION_TYPE_82:
        return 1;

    case cf::CAIActionEntry::AI_ACTION_TYPE_53: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr || (obj != nullptr && !(obj->mKindFlags & cf::CfObject::KIND_PC))) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)
            && !mOwner->hasActorStatus(cf::ACTOR_STATE_GUARD) && !mOwner->hasActorStatus(cf::ACTOR_STATE_REPELLED)) {
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickChainTarget(&pc->mChainPick, pc->mActor, 1, obj);
        if (in->mDelay > -10.0f && r != 1) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_54: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr || (obj != nullptr && !(obj->mKindFlags & cf::CfObject::KIND_PC))) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)
            && !mOwner->hasActorStatus(cf::ACTOR_STATE_GUARD) && !mOwner->hasActorStatus(cf::ACTOR_STATE_REPELLED)) {
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickChainTarget(&pc->mChainPick, pc->mActor, 2, obj);
        if (in->mDelay > -10.0f && r != 2) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_55: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr || (obj != nullptr && !(obj->mKindFlags & cf::CfObject::KIND_PC))) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)
            && !mOwner->hasActorStatus(cf::ACTOR_STATE_GUARD) && !mOwner->hasActorStatus(cf::ACTOR_STATE_REPELLED)) {
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickChainTarget(&pc->mChainPick, pc->mActor, 3, obj);
        if (in->mDelay > -10.0f && r != 3) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_59: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickChainTarget(&pc->mChainPick, pc->mActor, 7, nullptr);
        if (in->mDelay > -10.0f && r != 7) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_60: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickChainTarget(&pc->mChainPick, pc->mActor, 8, nullptr);
        if (r != 8) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_56: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickChainTarget(&pc->mChainPick, pc->mActor, 4, nullptr);
        if (r != 4) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_CIRCLE: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_5: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_10: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_15: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_20: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_25: case cf::CAIActionEntry::AI_ACTION_APPROACH_0:
    case cf::CAIActionEntry::AI_ACTION_APPROACH_5: case cf::CAIActionEntry::AI_ACTION_APPROACH_10: case cf::CAIActionEntry::AI_ACTION_PURSUE: case cf::CAIActionEntry::AI_ACTION_GO_BESIDE: case cf::CAIActionEntry::AI_ACTION_GO_BEHIND: case cf::CAIActionEntry::AI_ACTION_WARP_BEHIND: case cf::CAIActionEntry::AI_ACTION_STOP:
    case cf::CAIActionEntry::AI_ACTION_FOLLOW_LEADER: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE)) {
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_61: case cf::CAIActionEntry::AI_ACTION_TYPE_62: {
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) {
            in->mReason = cf::CAIActionSlot::REASON_STATUS;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_2: case cf::CAIActionEntry::AI_ACTION_TYPE_3: case cf::CAIActionEntry::AI_ACTION_TYPE_84: case cf::CAIActionEntry::AI_ACTION_TYPE_85: {
        in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
        if (in->mArts == nullptr) {
            int idx = in->mArtsSlot;
            if (idx == -1) {
                int buf[6];
                int n = 0;
                for (int i = 0; i < 6; i++) {
                    if (mOwner->getAttackSet()->getArtsId(i) != 0)
                        { buf[n] = i; n++; }
                }
                if (n != 0) {
                    in->mArtsSlot = buf[aiPick(n)];
                    idx = in->mArtsSlot;
                }
            }
            if (mOwner->getAttackSet()->getArtsId(idx) != 0) {
                in->mArts = mOwner->getAttackSet()->getAtkParam(idx);
            } else {
                in->mReason = cf::CAIActionSlot::REASON_NO_ARTS;
                return 0;
            }
        }
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        if (obj == nullptr || obj->isDead() || obj->isSameSide(mOwner)) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (in->mDelay > 0.0f) {
            in->mReason = cf::CAIActionSlot::REASON_DELAYED;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ATTACK)) {
            in->mReason = cf::CAIActionSlot::REASON_STATUS;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL)) {
            int rate = mOwner->getActFailRate();
            if (rand() % 100 < rate) {
                in->mReason = cf::CAIActionSlot::REASON_STATUS;
                in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
                return 0;
            }
        }
        if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_84) {
            if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_ATTACK)
                && !mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)) {
                in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
                return 0;
            }
        } else if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_85) {
            if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_ATTACK)) {
                in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
                return 0;
            }
        } else {
            if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)) {
                in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
                return 0;
            }
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
                in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
                return 0;
            }
        }
        ml::CVec3 d = *obj->getPosVector() - *mOwner->getPosVector();
        d.length();
        f32 dir = d.getYaw();
        f32 angle = dir - mOwner->getRotY();
        while (ml::pi <= angle)
            angle -= ml::tau;
        while (angle < -ml::pi)
            angle += ml::tau;
        if (!in->mArts->isUsable(mOwner, cf::CAttackParam::USE_NO_TARGET)) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_0: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_1: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_2: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_3:
    case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_4: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_5: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_6: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_7: {
        int i;
        int id = (s16)(in->entry.mType - 0x49);
        in->mArtsSlot = id;
        if (!(in->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_SLOT_GIVEN)) {
            for (i = 0; i < 0x10; i++) {
                if (mOwner->getArtsSet()->getSlotByFlatIdx((s16)i)
                    && mOwner->getArtsSet()->getArtsParamByIdx(i)->mIdx == id) {
                    in->mArtsSlot = i;
                    break;
                }
            }
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_0: case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_1: case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_2: {
        if (in->mArts == nullptr) {
            int idx = in->entry.mType - 0x56;
            if (mOwner->getAttackSet()->getArtsId(idx) != 0) {
                in->mArts = mOwner->getAttackSet()->getAtkParam(idx);
            } else {
                in->mReason = cf::CAIActionSlot::REASON_NO_ARTS;
                return 0;
            }
            in->mArtsSlot = idx;
        }
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        if (obj == nullptr || obj->isDead() || obj->isSameSide(mOwner)) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (in->mDelay > 0.0f) {
            in->mReason = cf::CAIActionSlot::REASON_DELAYED;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ATTACK)) {
            in->mReason = cf::CAIActionSlot::REASON_STATUS;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL)) {
            int rate = mOwner->getActFailRate();
            if (rand() % 100 < rate) {
                in->mReason = cf::CAIActionSlot::REASON_STATUS;
                in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
                return 0;
            }
        }
        ml::CVec3 d = *obj->getPosVector() - *mOwner->getPosVector();
        f32 dist = d.length();
        f32 dir = d.getYaw();
        f32 angle = dir - mOwner->getRotY();
        while (ml::pi <= angle)
            angle -= ml::tau;
        while (angle < -ml::pi)
            angle += ml::tau;
        if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)) {
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        f32 radius = obj->mColi.mBodySize.x;
        if (dist > radius + *mOwner->getHitRangeNear()) {
            int far = 1;
            if ((obj->mObjectFlags & cf::CfObject::OBJ_DISTANCE_TO_BODY)
                && obj->mColi.touchesSphere((const nw4r::math::VEC3*)mOwner->getPosVector(),
                                     *mOwner->getHitRangeNear()))
                far = 0;
            if (far) {
                in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
                return 0;
            }
        }
        if (-(*mOwner->getAttackAngle() / 2.0f) > angle
            || angle >= *mOwner->getAttackAngle() / 2.0f) {
            in->mReason = cf::CAIActionSlot::REASON_NOT_IN_LINE;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS: case cf::CAIActionEntry::AI_ACTION_TYPE_13: case cf::CAIActionEntry::AI_ACTION_TYPE_14:
    case cf::CAIActionEntry::AI_ACTION_ARTS_0: case cf::CAIActionEntry::AI_ACTION_ARTS_1: case cf::CAIActionEntry::AI_ACTION_ARTS_2: case cf::CAIActionEntry::AI_ACTION_ARTS_3: case cf::CAIActionEntry::AI_ACTION_ARTS_4: case cf::CAIActionEntry::AI_ACTION_ARTS_5: case cf::CAIActionEntry::AI_ACTION_ARTS_6: case cf::CAIActionEntry::AI_ACTION_ARTS_7:
    case cf::CAIActionEntry::AI_ACTION_ARTS_8: case cf::CAIActionEntry::AI_ACTION_ARTS_9: case cf::CAIActionEntry::AI_ACTION_ARTS_10: case cf::CAIActionEntry::AI_ACTION_ARTS_11: case cf::CAIActionEntry::AI_ACTION_ARTS_12: case cf::CAIActionEntry::AI_ACTION_ARTS_13: case cf::CAIActionEntry::AI_ACTION_ARTS_14: case cf::CAIActionEntry::AI_ACTION_ARTS_15:
    case cf::CAIActionEntry::AI_ACTION_TYPE_89: case cf::CAIActionEntry::AI_ACTION_TYPE_90: {
        in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
        if (in->mArts == nullptr) {
            s32 idx;
            if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS) {
                idx = in->mArtsSlot;
                if (idx == -1) {
                    int buf[8];
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (mOwner->getArtsSet()->getArtsSlotAtCnt((s16)i))
                            { buf[n] = i; n++; }
                    }
                    if (n != 0) {
                        idx = buf[aiPick(n)];
                        int row = mOwner->getArtsSet()->mActiveRow;
                        idx = artsFlatIndex(row, idx);
                        in->mArtsSlot = idx;
                    }
                }
            } else if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_89 ||
                       in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_90) {
                idx = in->mArtsSlot;
                if (idx >= 0) {
                    int buf[8];
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (!mOwner->getArtsSet()->getArtsSlotAtCnt((s16)i))
                            continue;
                        CArtsParam* p = mOwner->getArtsSet()->getParamAt(i);
                        if (mOwner->getArtsSet()->getParamAt(i)->mIdx == idx)
                            continue;
                        if (p->mRecastLeft > 0.0f)
                            continue;
                        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
                            if (p->getTpCost() > mOwner->getTp()) {
                                in->mReason = cf::CAIActionSlot::REASON_NO_TP;
                                continue;
                            }
                            if ((p->mFlags & cf::CAttackParam::ARTS_FLAG_NEEDS_TP) && mOwner->getTp() < 10.0f) {
                                in->mReason = cf::CAIActionSlot::REASON_NO_TP;
                                continue;
                            }
                        }
                        if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_90 &&
                            (int)p->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_1 &&
                            (int)p->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_2)
                            continue;
                        buf[n] = i;
                        n++;
                    }
                    if (n != 0) {
                        idx = buf[aiPick(n)];
                        int row = mOwner->getArtsSet()->mActiveRow;
                        idx = artsFlatIndex(row, idx);
                        in->entry.mType = cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS;
                        in->mArtsSlot = idx;
                    } else {
                        in->entry.mType = idx + 0x11;
                        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_SLOT_GIVEN;
                    }
                }
            } else if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_13 ||
                       in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_14) {
                idx = in->mArtsSlot;
                if (idx == -1) {
                    int buf[8];
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (!mOwner->getArtsSet()->getArtsSlotAtCnt((s16)i))
                            continue;
                        if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_14 &&
                            !mOwner->isStatusActive(cf::BATTLE_STATUS_NO_RECAST)
                            && mOwner->getArtsSet()->getParamAt(i)->mRecastLeft > 0.0f)
                            continue;
                        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
                            if (mOwner->getArtsSet()->getParamAt(i)->getTpCost() > mOwner->getTp())
                                continue;
                        }
                        if ((int)mOwner->getArtsSet()->getParamAt(i)->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_1
                            && (int)mOwner->getArtsSet()->getParamAt(i)->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_2)
                            continue;
                        buf[n] = i;
                        n++;
                    }
                    if (n != 0) {
                        idx = buf[aiPick(n)];
                        int row = mOwner->getArtsSet()->mActiveRow;
                        idx = artsFlatIndex(row, idx);
                        in->mArtsSlot = idx;
                    }
                }
            } else {
                in->mArtsSlot = in->entry.mType - 0x11;
                idx = in->mArtsSlot;
                if (!(in->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_SLOT_GIVEN)) {
                    in->mArtsSlot = -1;
                    for (int i = 0; i < 0x10; i++) {
                        if (mOwner->getArtsSet()->getSlotByFlatIdx((s16)i)
                            && mOwner->getArtsSet()->getArtsParamByIdx(i)->mIdx == idx) {
                            in->mArtsSlot = i;
                            idx = in->mArtsSlot;
                            break;
                        }
                    }
                }
            }
            if (in->mArtsSlot != -1 && mOwner->getArtsSet()->getSlotByFlatIdx((s16)idx)) {
                in->mArts = mOwner->getArtsSet()->getArtsParamByIdx(idx);
            } else {
                in->mReason = cf::CAIActionSlot::REASON_NO_ARTS;
                return 0;
            }
        }

        u32 target = targetQuery(in);
        if (in->mTargetId != 0 && in->mTargetId != target) {
            in->mTargetId = target;
            return 0;
        }
        in->mTargetId = target;
        obj = getObjectActor(findObjectById(in->mTargetId));
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        CAttackParam* arts = in->mArts;
        if ((int)arts->mTargetType != cf::CAttackParam::ARTS_TARGET_FALLEN_ALLY && obj->isDead()) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (mOwner->hasActorStatus(cf::ACTOR_STATE_GET_UP) || mOwner->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN)
            || mOwner->hasActorStatus(cf::ACTOR_STATE_GUARD) || mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)
            || mOwner->hasActorStatus(0x800) || mOwner->hasActorStatus(cf::ACTOR_STATE_TURNS)) {
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        if (mOwner->isKind(cf::CfObject::KIND_ENE) && CBattleManager::getInstance()->mSuddenCommu.isStateActive()) {
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)
            && isBattleStatusKind3(in->mArts->mStType))
            return 0;
        if (isBattleStatusKind3(in->mArts->mStType)) {
            if (mOwner->isStatusCue(in->mArts->mStType))
                return 1;
        } else if ((int)in->mArts->mStType == cf::BATTLE_STATUS_GUARD_STANCE && mOwner->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
            return 1;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ARTS)) {
            in->mReason = cf::CAIActionSlot::REASON_ARTS_FORBIDDEN;
            return 0;
        }
        if (in->mDelay > 0.0f) {
            in->mReason = cf::CAIActionSlot::REASON_DELAYED;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL)) {
            u32 f = in->mArts->mFlags;
            if ((f & cf::CAttackParam::ARTS_FLAG_IS_ARTS) &&
                !(f & (cf::CAttackParam::ARTS_FLAG_MONADO | cf::CAttackParam::ARTS_FLAG_TALENT))) {
                in->mReason = cf::CAIActionSlot::REASON_STATUS;
                return 0;
            }
        }
        if ((int)in->mArts->mTargetType != cf::CAttackParam::ARTS_TARGET_SELF) {
            if (!in->mArts->isUsable(mOwner, cf::CAttackParam::USE_NO_TARGET)) {
                in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
                return 0;
            }
            ml::CVec3 d = *obj->getPosVector() - *mOwner->getPosVector();
            f32 dist = PSVECMag(d);
            if (in->mArts->mFlags & cf::CAttackParam::ARTS_FLAG_NEEDS_SIGHT) {
                // From one effect point 0x64 to the other; without such a point one unit above the position. An inline
                // function for both changes the code.
                ml::CVec3 from;
                ml::CMat34* mf = mOwner->getEffectPointMatrix(0x64);
                from.set(mf ? mf->getTranslation()
                            : *mOwner->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f));
                ml::CVec3 to;
                ml::CMat34* mt = obj->getEffectPointMatrix(0x64);
                to.set(mt ? mt->getTranslation()
                          : *obj->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f));
                if (ScnColi_QuerySegment(&from, &to, 0x44A05, 0, 0)) {
                    ml::CVec3 hit;
                    ScnColi_CopyHitPos(&hit, 0);
                    ml::CVec3 hitMid;
                    ScnColi_CopyHitNormal(&hitMid, 0);
                    f32 len = ml::CVec3::difference(hit, *mOwner->getPosVector()).length();
                    f32 margin = 0.0f;
                    if (dist > len - margin) {
                        in->mReason = cf::CAIActionSlot::REASON_NOT_IN_LINE;
                        return 0;
                    }
                }
                if (sColiManager->querySegment(&to, &from, 1, nullptr)) {
                    in->mReason = cf::CAIActionSlot::REASON_NOT_IN_LINE;
                    return 0;
                }
            }
        }
        CAttackParam* p = in->mArts;
        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_RECAST)
            && !((int)p->mStType == cf::BATTLE_STATUS_GUARD_STANCE && mOwner->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE))
            && !(in->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_BY_CHAIN) && p->mRecastLeft > 0.0f) {
            in->mReason = cf::CAIActionSlot::REASON_RECAST;
            return 0;
        }
        if (!mOwner->isStatusActive(0x30) && 0.0f > mOwner->getValue08()) {
            in->mReason = 7;
            return 0;
        }
        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
            if (p->getTpCost() > mOwner->getTp()) {
                in->mReason = cf::CAIActionSlot::REASON_NO_TP;
                return 0;
            }
            if ((in->mArts->mFlags & cf::CAttackParam::ARTS_FLAG_NEEDS_TP) && mOwner->getTp() < 10.0f) {
                in->mReason = cf::CAIActionSlot::REASON_NO_TP;
                return 0;
            }
        }
        if (in->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING) {
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_FAINT) || mOwner->isStatusActive(cf::BATTLE_STATUS_SLEEP)) {
                in->mReason = cf::CAIActionSlot::REASON_STATUS;
                return 0;
            }
            f32 ratio = p->mCast ? p->mCastLeft / p->mCast : -1.0f;
            if (0.0f < ratio) {
                in->mReason = cf::CAIActionSlot::REASON_CASTING;
                return 0;
            }
            in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_CASTING;
        } else if (p->mCast && !mOwner->isStatusActive(0x2E)) {
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_CASTING;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_1: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_2: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_3: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_4: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_5: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_6: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_7: {
        u32 col = in->entry.mType - 5;
        if (!mOwner->getArtsSet()->getArtsSlotRC(2, col)) {
            in->mReason = cf::CAIActionSlot::REASON_NO_ARTS;
            return 0;
        }
        if (in->mArts == nullptr) {
            in->mArtsSlot = (s16)col + 0x10;
            in->mArts = mOwner->getArtsSet()->getArtsParamRC2(2, col);
        }
        in->mTargetId = targetQuery(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if ((int)in->mArts->mTargetType != cf::CAttackParam::ARTS_TARGET_FALLEN_ALLY && obj->isDead()) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (mOwner->isStatusActive(0xCC)) {
            in->mReason = cf::CAIActionSlot::REASON_TALENT_ARTS_FORBIDDEN;
            return 0;
        }
        if (in->mDelay > 0.0f) {
            in->mReason = cf::CAIActionSlot::REASON_DELAYED;
            return 0;
        }
        if (!in->mArts->isUsable(mOwner, cf::CAttackParam::USE_NO_TARGET)) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            return 0;
        }
        ml::CVec3 d = *obj->getPosVector() - *mOwner->getPosVector();
        PSVECMag(d);
        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
            if (in->mArts->getTpCost() > mOwner->getTp()) {
                in->mReason = cf::CAIActionSlot::REASON_NO_TP;
                return 0;
            }
        }
        return 1;
    }
    }
    return 0;
}

// Resolves the target object id for the queued action: sets flag 0x400 for
// most action classes, picks the candidate through queryHandle, then lets the
// selected arts record's target type (mTargetType 1/2/3) redirect it to the owner.
// A null result also sets reason code 6.
u32 cf::CAIAction::targetQuery(cf::CAIActionSlot* in) {

    CfEnumListHolder holder;

    cf::CAttackParam* tgt = in->mArts;
    int cls; // action-class tag, compared as int
    if (tgt == nullptr || (cls = tgt->mAtkType) == cf::CAttackParam::ARTS_ATK_TYPE_3 ||
        cls == cf::CAttackParam::ARTS_ATK_TYPE_4) {
        // Action-class filter: bytes 0xCB..0xCD or the 0x3B sentinel also
        // request AI_ACTION_FLAG_TAKES_TARGET.
        u8 byteD = in->entry.mType;
        if ((u8)(byteD + 0xCB) <= 2 ||
            byteD == cf::CAIActionEntry::AI_ACTION_TYPE_59)
            in->entry.flags = in->entry.flags | cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
    } else {
        in->entry.flags = in->entry.flags | cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
    }

    if (in->entry.mTarget == cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH) {
        return in->mTargetId;
    }

    // CAIAction::queryHandle returns the primary handle; on success one of the three
    // sub-cases (1/2/3 by mTargetType) refines it.
    u32 result = queryHandle(in);

    tgt = in->mArts;
    if (tgt != nullptr) {
        switch (tgt->mTargetType) {
        case cf::CAttackParam::ARTS_TARGET_ENEMY:
            if (result != 0) {
                cf::CfObjectActor* obj = getObjectActor(findObjectById((int)result));
                if (obj == nullptr) {
                    return 0;
                }
                // An object of the other side stays the target. For any other the target of the owner is taken.
                cf::CfObject& owner = *mOwner;
                u32 mf = owner.mKindFlags;
                if ((mf & 2) && (obj->mKindFlags & cf::CfObject::KIND_ENE))
                    break;
                if ((mf & 4) && (obj->mKindFlags & cf::CfObject::KIND_PC))
                    break;
                result = owner.getTargetId();
            }
            break;
        case cf::CAttackParam::ARTS_TARGET_SELF: {
            u32 v = mOwner->getObjectId();
            if (result != v)
                result = v;
            break;
        }
        case cf::CAttackParam::ARTS_TARGET_ALLY:
            if (result != 0) {
                cf::CfObjectActor* obj = getObjectActor(findObjectById((int)result));
                if (obj == nullptr) {
                    return 0;
                }
                // Same-pair exclusion: matching bits suppress the fallback.
                u32 mf = mOwner->mKindFlags;
                if ((mf & 2) && (obj->mKindFlags & cf::CfObject::KIND_PC))
                    break;
                if ((mf & 4) && (obj->mKindFlags & cf::CfObject::KIND_ENE))
                    break;
                result = mOwner->getObjectId();
            }
            break;
        }
    }

    if (result == 0)
        in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
    return result;
}

static inline void aiListClear(cf::CfObjEnumList* list) {
    list->mObjList.mCount = 0;
    list->mObjInfo.mCount = 0;
}

// Same shape as dispatchAct for the primary target: entry.mTarget picks the
// candidate set, entry.mTargetFilter filters it, and the two (condition, value) pairs in
// entry.mCond1..mCondValue2 apply distance/angle/level gates unless the vision owner is us.
u32 cf::CAIAction::queryHandle(cf::CAIActionSlot* q) {
    int filterKey = q->entry.mTargetFilter;   // QueryKey
    int target = q->entry.mTarget;         // TargetType
    int cond1 = q->entry.mCond1;
    int value1 = q->entry.mCondValue1;
    int cond2 = q->entry.mCond2;
    int value2 = q->entry.mCondValue2;
    u32 result = 0;
    u32 savedCount = 0;

    CfEnumListHolder it;

    // ---- first switch: target class ---------------------------------------
    if (target == cf::CAIActionEntry::AI_ACTION_TARGET_ENEMY) {
        it.get()->appendObjectById(mOwner->getObjectId());
    } else if (target == cf::CAIActionEntry::AI_ACTION_TARGET_PARTY_A ||
               target == cf::CAIActionEntry::AI_ACTION_TARGET_PARTY_B) {
        u32 filter = cf::CfObjEnumList::ENUM_PC;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        it.get()->startEnumObjects(filter, 0);
    } else if (target == cf::CAIActionEntry::AI_ACTION_TARGET_ALLIES_EXCEPT_SELF) {
        // All allies except this actor.
        u32 filter = cf::CfObjEnumList::ENUM_PC;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        it.get()->startEnumObjects(filter, 0);
        for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
            cf::CfObjectActor* obj = e ? getObjectActor(e->object) : nullptr;
            if (obj != nullptr && obj == mOwner) {
                e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            }
        }
        it.get()->removeMarked();
    } else if (cf::CAIActionEntry::AI_ACTION_TARGET_NODE_TAG_FIRST <= target &&
               target <= cf::CAIActionEntry::AI_ACTION_TARGET_NODE_TAG_LAST) {
        getInstance();
        cf::CfObject* node = firstPcObject();
        while (node != nullptr) {
            if (target - 13 == node->mDataIndex) {
                it.get()->appendObjectById(node->getObjectId());
                break;
            }
            getInstance();
            node = nextPcObject(node);
        }
    } else if (target == cf::CAIActionEntry::AI_ACTION_TARGET_VISION_B) {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
        if (vision != nullptr && vision->mTargetId != 0) {
            it.get()->appendObjectById(vision->mTargetId);
        }
    } else if (mOwner->isStatusActive(cf::BATTLE_STATUS_AIM_AT_ONE)) {
        it.get()->appendObjectById(mOwner->findStatusEntry(cf::BATTLE_STATUS_AIM_AT_ONE)->mValue);
    } else {
        switch (target) {
        case cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT:
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
                it.get()->appendObjectById(mOwner->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK)->mValue);
                break;
            }
            if (mOrderTargetId != 0) {
                cf::CfObjectActor* obj = getObjectActor(findObjectById((int)mOrderTargetId));
                if (obj != nullptr && !obj->isDead())
                    it.get()->appendObjectById(mOrderTargetId);
                else
                    mOrderTargetId = 0;
                break;
            }
            {
                cf::CfObjectActor* obj = getObjectActor(findObjectById((int)mOwner->getTargetId()));
                if (obj != nullptr) {
                    if (!obj->isDead()) {
                        cf::CfObject& owner = *mOwner;
                        if (owner.mKindFlags & cf::CfObject::KIND_PC) {
                            if (!(obj->mKindFlags & cf::CfObject::KIND_PC))
                                it.get()->appendObjectById(owner.getTargetId());
                        } else {
                            if (!(obj->mKindFlags & cf::CfObject::KIND_ENE))
                                it.get()->appendObjectById(owner.getTargetId());
                        }
                    } else {
                        u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
                        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                            filter = cf::CfObjEnumList::ENUM_PC;
                        it.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                    }
                } else {
                    u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
                    if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                        filter = cf::CfObjEnumList::ENUM_PC;
                    it.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                }
            }
            break;

        case cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE:
        case cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE_FALLBACK:
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
                it.get()->appendObjectById(mOwner->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK)->mValue);
                break;
            }
            if (mOrderTargetId != 0) {
                cf::CfObjectActor* obj = getObjectActor(findObjectById((int)mOrderTargetId));
                if (obj != nullptr && !obj->isDead())
                    it.get()->appendObjectById(mOrderTargetId);
                else
                    mOrderTargetId = 0;
                break;
            }
            {
                u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
                if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                    filter = cf::CfObjEnumList::ENUM_PC;
                it.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                if (it.get()->mObjList.mCount == 0)
                    it.get()->appendObjectById(mOwner->getTargetId());
            }
            break;

        case cf::CAIActionEntry::AI_ACTION_TARGET_ENUM16:
            it.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_TARGET_ENUM16_FIRST: {
            // Target of the first object in category 16.
            CfEnumListHolder leaders;
            leaders.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER, 0);
            if (leaders.get()->mObjList.mCount != 0) {
                cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>(leaders.get()->getObjectAt(0));
                it.get()->appendObjectById(obj->getTargetId());
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_SIDE: {
            // This actor plus every other member of its side.
            CfEnumListHolder members;
            u32 filter = cf::CfObjEnumList::ENUM_PC;
            if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
            members.get()->startEnumObjects(filter, 0);
            it.get()->appendObjectById(mOwner->getTargetId());
            for (u32 i = 0; i < members.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>(members.get()->getObjectAt(i));
                if (obj != mOwner)
                    it.get()->appendObjectById(obj->getTargetId());
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_VISION_A: {
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
            if (vision != nullptr && vision->mActorId != 0) {
                it.get()->appendObjectById(vision->mActorId);
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_FILTER_STATUS: {
            u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
            if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                filter = cf::CfObjEnumList::ENUM_PC;
            it.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
            it.get()->filterActorStatus(0x10000000, 0);
            break;
        }
        }
    }

    if (it.get()->mObjList.mCount == 0) {
        return 0;
    }
    savedCount = it.get()->mObjList.mCount;

        // ---- second switch (jumptable_eu_8052EEE0, 179 entries 0..178) ----
        switch (filterKey) {
        default:
            break;  // -> +0x7470 (no-op case; includes 0, 3..18, 58, 92, 93,
                    //    113..115, 122, 140, 143..162)

        case cf::CAIActionEntry::AI_ACTION_QUERY_1: {
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) break;
            if (mOrderTargetId != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfo.mCount = 0;
            u32 id = mOwner->findMostHated();
            if (id == 0) {
                id = mOwner->getTargetId();
                cf::CfObjectActor* obj = getObjectActor(findObjectById(id));
                if ((obj != nullptr && obj->isDead()) || obj == nullptr) {
                    if (mOwner->mKindFlags & cf::CfObject::KIND_PC) {
                        id = cf::CfGameManager::getPlayer(0)->getTargetId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_QUERY_2: {
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) break;
            if (mOrderTargetId != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfo.mCount = 0;
            u32 id = mOwner->findLeastHated();
            if (id == 0) {
                id = mOwner->getTargetId();
                cf::CfObjectActor* obj = getObjectActor(findObjectById(id));
                if ((obj != nullptr && obj->isDead()) || obj == nullptr) {
                    if (mOwner->mKindFlags & cf::CfObject::KIND_PC) {
                        id = cf::CfGameManager::getPlayer(0)->getTargetId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_QUERY_19: case cf::CAIActionEntry::AI_ACTION_QUERY_20: case cf::CAIActionEntry::AI_ACTION_QUERY_21: case cf::CAIActionEntry::AI_ACTION_QUERY_22: case cf::CAIActionEntry::AI_ACTION_QUERY_23:
        case cf::CAIActionEntry::AI_ACTION_QUERY_24: case cf::CAIActionEntry::AI_ACTION_QUERY_25: case cf::CAIActionEntry::AI_ACTION_QUERY_26: case cf::CAIActionEntry::AI_ACTION_QUERY_27:
            it.get()->filterValueAtLeast(0, (f32)(filterKey - 18) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_28: case cf::CAIActionEntry::AI_ACTION_QUERY_29: case cf::CAIActionEntry::AI_ACTION_QUERY_30: case cf::CAIActionEntry::AI_ACTION_QUERY_31: case cf::CAIActionEntry::AI_ACTION_QUERY_32:
        case cf::CAIActionEntry::AI_ACTION_QUERY_33: case cf::CAIActionEntry::AI_ACTION_QUERY_34: case cf::CAIActionEntry::AI_ACTION_QUERY_35: case cf::CAIActionEntry::AI_ACTION_QUERY_36:
            it.get()->filterValueBelow(0, (f32)(filterKey - 27) / 10.0f);
            it.get()->filterActorStatus(28, 2);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_37:
            it.get()->filterValueAtLeast(0, 1.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_38: case cf::CAIActionEntry::AI_ACTION_QUERY_39: case cf::CAIActionEntry::AI_ACTION_QUERY_40: case cf::CAIActionEntry::AI_ACTION_QUERY_41: case cf::CAIActionEntry::AI_ACTION_QUERY_42: case cf::CAIActionEntry::AI_ACTION_QUERY_43:
        case cf::CAIActionEntry::AI_ACTION_QUERY_44: case cf::CAIActionEntry::AI_ACTION_QUERY_45: case cf::CAIActionEntry::AI_ACTION_QUERY_46:
            it.get()->filterValue2AtLeast(0, (f32)(filterKey - 37) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_47: case cf::CAIActionEntry::AI_ACTION_QUERY_48: case cf::CAIActionEntry::AI_ACTION_QUERY_49: case cf::CAIActionEntry::AI_ACTION_QUERY_50: case cf::CAIActionEntry::AI_ACTION_QUERY_51: case cf::CAIActionEntry::AI_ACTION_QUERY_52:
        case cf::CAIActionEntry::AI_ACTION_QUERY_53: case cf::CAIActionEntry::AI_ACTION_QUERY_54: case cf::CAIActionEntry::AI_ACTION_QUERY_55:
            it.get()->filterValue2Below(0, (f32)(filterKey - 46) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_56:
            it.get()->filterValue2AtLeast(0, 1.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_57: {
            ml::CVec3* pos = mOwner->getPosVector();
            it.get()->sortEntriesByDistance(pos);
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_QUERY_59:
            it.get()->resortByActorValue();
            it.get()->filterValueBelow(0, 0.2f);
            it.get()->filterActorStatus(28, 2);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_60:
            it.get()->resortByActorValue();
            it.get()->filterActorStatus(28, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_61: it.get()->filterArtsGroup(1, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_62: it.get()->filterArtsGroup(2, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_63: it.get()->filterArtsGroup(3, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_64: it.get()->filterArtsGroup(4, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_65: it.get()->filterArtsGroup(5, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_66: it.get()->filterArtsGroup(6, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_67: it.get()->filterArtsGroup(7, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_68: it.get()->filterArtsGroup(8, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_69: it.get()->filterArtsGroup(9, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_70: it.get()->filterArtsGroup(10, 0); break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_71:
            it.get()->filterActorStatus(2054, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_72:
            it.get()->filterBattleStatus(15, 9, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_73:  it.get()->filterBattleStatus(16, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_74: case cf::CAIActionEntry::AI_ACTION_QUERY_88: it.get()->filterBattleStatus(306, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_81:  it.get()->filterBattleStatus(305, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_75: case cf::CAIActionEntry::AI_ACTION_QUERY_76: case cf::CAIActionEntry::AI_ACTION_QUERY_77: case cf::CAIActionEntry::AI_ACTION_QUERY_78: case cf::CAIActionEntry::AI_ACTION_QUERY_79: case cf::CAIActionEntry::AI_ACTION_QUERY_80:
            it.get()->filterBattleStatus(filterKey + 238, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_82: case cf::CAIActionEntry::AI_ACTION_QUERY_83: case cf::CAIActionEntry::AI_ACTION_QUERY_84: case cf::CAIActionEntry::AI_ACTION_QUERY_85: case cf::CAIActionEntry::AI_ACTION_QUERY_86: case cf::CAIActionEntry::AI_ACTION_QUERY_87:
            it.get()->filterBattleStatus(filterKey + 237, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_89:  it.get()->filterBattleStatus(206, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_90:
            it.get()->filterBattleStatus(207, 208, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_91:  it.get()->filterBattleStatus(209, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_95:  it.get()->filterBattleStatus(52, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_96:  it.get()->filterBattleStatus(54, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_94:  it.get()->filterBattleStatus(248, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_97:  it.get()->filterBattleStatus(51, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_98:  it.get()->filterBattleStatus(215, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_99:  it.get()->filterBattleStatus(88, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_100: it.get()->filterBattleStatus(82, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_101: it.get()->filterBattleStatus(89, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_102: it.get()->filterBattleStatus(83, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_103: it.get()->filterBattleStatus(90, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_104: it.get()->filterBattleStatus(84, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_105: it.get()->filterBattleStatus(87, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_106: it.get()->filterBattleStatus(68, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_107: it.get()->filterBattleStatus(60, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_108: it.get()->filterBattleStatus(69, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_109: it.get()->filterBattleStatus(61, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_110: it.get()->filterBattleStatus(9, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_111: it.get()->filterBattleStatus(11, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_112: it.get()->filterBattleStatus(12, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_116: it.get()->filterBattleStatus(4, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_117: it.get()->filterBattleStatus(2, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_118: it.get()->filterBattleStatus(7, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_119: it.get()->filterBattleStatus(5, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_120: it.get()->filterBattleStatus(6, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_121: it.get()->filterBattleStatus(8, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_123: it.get()->filterBattleStatus(42, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_124: it.get()->filterBattleStatus(43, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_125: it.get()->filterBattleStatus(44, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_126: it.get()->filterBattleStatus(45, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_127: it.get()->filterBattleStatus(17, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_128: it.get()->filterBattleStatus(18, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_172: it.get()->filterBattleStatus(235, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_129: it.get()->filterBattleStatus(305, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_130: it.get()->filterBattleStatus(306, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_131: it.get()->filterBattleStatus(273, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_132: it.get()->filterBattleStatus(274, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_133: it.get()->filterBattleStatus(273, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_134: it.get()->filterBattleStatus(274, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_176: it.get()->filterBattleStatus(279, 2); break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_177: case cf::CAIActionEntry::AI_ACTION_QUERY_178:
            // Drop members under status 279, members without any of 110..113,
            // then filter on the 0x40000 flag (178) or flag/status 16 (177).
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? getObjectActor(e->object) : nullptr;
                if (obj == nullptr) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                } else if (aiStatusActive(obj, cf::BATTLE_STATUS_AURA_SEAL)) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                } else if (aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_A)
                           || aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_B)
                           || aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_C)
                           || aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_D)) {
                    if (filterKey == cf::CAIActionEntry::AI_ACTION_QUERY_178) {
                        if (!(obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES))
                            e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    } else if ((obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) || aiStatusActive(obj, cf::BATTLE_STATUS_DOWN)) {
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    }
                } else {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_135: case cf::CAIActionEntry::AI_ACTION_QUERY_136:
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? getObjectActor(e->object) : nullptr;
                if (obj == nullptr) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                } else if (filterKey == cf::CAIActionEntry::AI_ACTION_QUERY_135 && obj->mHeldStatusId == 0) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                } else if (filterKey == cf::CAIActionEntry::AI_ACTION_QUERY_136 && obj->mHeldStatusId != 0) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_137: case cf::CAIActionEntry::AI_ACTION_QUERY_138: case cf::CAIActionEntry::AI_ACTION_QUERY_173: case cf::CAIActionEntry::AI_ACTION_QUERY_174: case cf::CAIActionEntry::AI_ACTION_QUERY_175:
            // Locked members only, filtered by their status count.
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? getObjectActor(e->object) : nullptr;
                if (obj == nullptr || obj->isDead()) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    continue;
                }
                switch (filterKey) {
                case cf::CAIActionEntry::AI_ACTION_QUERY_174:
                    if (obj->getTensionLevel() <= TENSION_HIGH)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_137:
                    if (obj->getTensionLevel() <= TENSION_NORMAL)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_173:
                    if (obj->getTensionLevel() != TENSION_NORMAL)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_138:
                    if (obj->getTensionLevel() >= TENSION_NORMAL)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_175:
                    if (obj->getTensionLevel() >= TENSION_LOW)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_139:
            it.get()->filterHasRival(mOwner->getObjectId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_141:
            it.get()->filterNotTargeting(mOwner->getObjectId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_142:
            it.get()->filterNotEngaged(mOwner->getObjectId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_164: case cf::CAIActionEntry::AI_ACTION_QUERY_165: case cf::CAIActionEntry::AI_ACTION_QUERY_166: case cf::CAIActionEntry::AI_ACTION_QUERY_167:
        case cf::CAIActionEntry::AI_ACTION_QUERY_168: case cf::CAIActionEntry::AI_ACTION_QUERY_169: case cf::CAIActionEntry::AI_ACTION_QUERY_170: case cf::CAIActionEntry::AI_ACTION_QUERY_171:
            // Not targeting reserve-list member filterKey - 163.
            if (findPcByDataId(filterKey - 163) != nullptr) {
                it.get()->filterNotTargeting(findPcByDataId(filterKey - 163)->mObjectId, 0);
            } else {
                aiListClear(it.get());
            }
            break;
        }

    {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
        if (vision == nullptr || vision->mActorId != mOwner->getObjectId()) {
            // Two (condition, threshold) pairs.
            int cond[2];
            int limits[2];
            cond[0] = cond1;
            cond[1] = cond2;
            limits[0] = value1;
            limits[1] = value2;
            for (int i = 0; i < 2; i++) {
                if (cond[i] == 0) continue;
                for (u32 j = 0; j < it.get()->mObjList.mCount; j++) {
                    cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(j);
                    cf::CfObjectActor* obj = e ? getObjectActor(e->object) : nullptr;
                    if (obj == nullptr) continue;
                    switch (cond[i]) {  // jumptable_eu_8052EDEC
                    case cf::CAIActionEntry::AI_ACTION_COND_TARGET_IN_FRONT: case cf::CAIActionEntry::AI_ACTION_COND_TARGET_AT_SIDE:
                    case cf::CAIActionEntry::AI_ACTION_COND_TARGET_BEHIND:
                        if (mOwner->getDistTo(obj) > (f32)limits[i]) {
                            e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        } else {
                            int st = mOwner->getAngleState(obj);
                            if ((cond[i] == cf::CAIActionEntry::AI_ACTION_COND_TARGET_IN_FRONT && (u8)st != cf::CfObject::ANGLE_FRONT) ||
                                (cond[i] == cf::CAIActionEntry::AI_ACTION_COND_TARGET_AT_SIDE && (u8)st != cf::CfObject::ANGLE_SIDE) ||
                                (cond[i] == cf::CAIActionEntry::AI_ACTION_COND_TARGET_BEHIND && (u8)st != cf::CfObject::ANGLE_BACK)) {
                                e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                            }
                        }
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_DISTANCE_MAX:
                        if (mOwner->getDistTo(obj) >= (f32)limits[i]) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_DISTANCE_MIN:
                        if (mOwner->getDistTo(obj) < (f32)limits[i]) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_HEIGHT_MAX:
                        {
                            f32 d = __fabs(mOwner->getPosVector()->y - obj->getPosVector()->y);
                            if (d >= (f32)limits[i]) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        }
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_HEIGHT_MIN:
                        {
                            f32 d = __fabs(mOwner->getPosVector()->y - obj->getPosVector()->y);
                            if (d < (f32)limits[i]) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        }
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_OWNER_IN_FRONT:
                        if ((u8)obj->getAngleState(mOwner) != cf::CfObject::ANGLE_FRONT) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_OWNER_AT_SIDE:
                        if ((u8)obj->getAngleState(mOwner) != cf::CfObject::ANGLE_SIDE) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_OWNER_BEHIND:
                        if ((u8)obj->getAngleState(mOwner) != cf::CfObject::ANGLE_BACK) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_NOT_OPEN_FRONT:
                        if (*obj->getElemTolDir() & cf::CActorParam::TOL_DIR_FRONT) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_NOT_OPEN_SIDE:
                        if (*obj->getElemTolDir() & cf::CActorParam::TOL_DIR_SIDE) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_NOT_OPEN_BACK:
                        if (*obj->getElemTolDir() & cf::CActorParam::TOL_DIR_BACK) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_TARGET_LEVEL_ABOVE_MIN:
                        if ((int)(obj->getLevel() - mOwner->getLevel()) < limits[i])
                            e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_TARGET_LEVEL_ABOVE_MAX:
                        if ((int)(obj->getLevel() - mOwner->getLevel()) > limits[i])
                            e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_OWN_LEVEL_ABOVE_MIN:
                        if ((int)(mOwner->getLevel() - obj->getLevel()) < limits[i])
                            e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_OWN_LEVEL_ABOVE_MAX:
                        if ((int)(mOwner->getLevel() - obj->getLevel()) > limits[i])
                            e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_TARGET_HAS_SPIKES:
                        if (!(obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES)) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    case cf::CAIActionEntry::AI_ACTION_COND_TARGET_NO_SPIKES:
                        if (obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) e->mMarks |= cf::CfObjEnumList::MARK_REJECTED;
                        break;
                    }
                }
            }
            it.get()->removeMarked();
        }
    }

    if (target == cf::CAIActionEntry::AI_ACTION_TARGET_PARTY_B ||
        target == cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE_FALLBACK) {
        cf::CfObjEnumList* list = it.get();
        if (savedCount != list->mObjList.mCount) {
            return 0;
        }
    }
    {
        cf::CfObjEnumList* list = it.get();
        if (list->mObjList.mCount != 0) {
            result = it.get()->findFirstCleanObjectId();
        }
    }
    return result;
}

// Builds the candidate list for an action's secondary target: entry.mCheckTarget picks
// the candidate set, entry.mCheckFilter filters it; returns the first surviving object
// id, or 0 (also 0 for sets 9/10 when the filter dropped anyone).
u32 cf::CAIAction::dispatchAct(const cf::CAIActionSlot* cmd) {
    s32 op = cmd->entry.mCheckFilter;  // filter key
    s32 sel = cmd->entry.mCheckTarget; // candidate-set key
    u32 result = 0;

    CfEnumListHolder holder;

    switch (sel) {
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_6: {
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            holder.get()->appendObjectById(mOwner->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK)->mValue);
        } else if (mOrderTargetId) {
            cf::CfObjectActor* v = getObjectActor(findObjectById((int)mOrderTargetId));
            if (v && v->isDead() == 0)
                holder.get()->appendObjectById(mOrderTargetId);
            else
                mOrderTargetId = 0;
        } else {
            cf::CfObjectActor* v = getObjectActor(findObjectById(mOwner->getTargetId()));
            if (v) {
                cf::CfObjectMove& move = *mOwner;
                if (move.mKindFlags & cf::CfObject::KIND_PC) {
                    if (!(v->mKindFlags & cf::CfObject::KIND_PC))
                        holder.get()->appendObjectById(move.getTargetId());
                } else if (!(v->mKindFlags & cf::CfObject::KIND_ENE)) {
                    holder.get()->appendObjectById(move.getTargetId());
                }
            }
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_35:
        holder.get()->appendObjectById(cmd->mTargetId);
        break;

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_36: {
        cf::CfObjectActor* v = getObjectActor(findObjectById(cmd->mTargetId));
        if (v)
            holder.get()->appendObjectById(v->getTargetId());
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_1:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_10: {
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            holder.get()->appendObjectById(mOwner->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK)->mValue);
        } else if (mOrderTargetId) {
            cf::CfObjectActor* v = getObjectActor(findObjectById((int)mOrderTargetId));
            if (v && v->isDead() == 0)
                holder.get()->appendObjectById(mOrderTargetId);
            else
                mOrderTargetId = 0;
        } else {
            u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
            if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                filter = cf::CfObjEnumList::ENUM_PC;
            holder.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
            if (holder.get()->mObjList.mCount == 0)
                holder.get()->appendObjectById(mOwner->getTargetId());
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_2:
        holder.get()->appendObjectById(mOwner->getObjectId());
        break;

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_4:
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_5: {
        cf::CfObjectActor* obj;
        {
            CfEnumListHolder leaders;
            leaders.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER, 0);
            if (leaders.get()->mObjList.mCount != 0) {
                obj = static_cast<cf::CfObjectActor*>(leaders.get()->getObjectAt(0));
                holder.get()->appendObjectById(obj->getTargetId());
            }
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_7:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_9: {
        u32 filter = cf::CfObjEnumList::ENUM_PC;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        holder.get()->startEnumObjects(filter, 0);
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_8: {
        u32 filter = cf::CfObjEnumList::ENUM_PC;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        holder.get()->startEnumObjects(filter, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (obj && obj == mOwner) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_11: {
        u32 i;
        {
            CfEnumListHolder members;
            {
                u32 filter = cf::CfObjEnumList::ENUM_PC;
                if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                    filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
                members.get()->startEnumObjects(filter, 0);
            }
            holder.get()->appendObjectById(mOwner->getTargetId());
            for (i = 0; i < members.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(members.get()->getObjectAt(i));
                if (base != mOwner)
                    holder.get()->appendObjectById(base->getTargetId());
            }
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_12: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->getActiveVision();
        if (b != nullptr) {
            u32 val = b->mActorId;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_13: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->getActiveVision();
        if (b != nullptr) {
            u32 val = b->mTargetId;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_14:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_15:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_16:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_17:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_18:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_19:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_20:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_21: {
        getInstance();
        cf::CfObject* node = firstPcObject();
        while (node != nullptr) {
            if (sel - 13 == node->mDataIndex) {
                holder.get()->appendObjectById(node->getObjectId());
                break;
            }
            getInstance();
            node = nextPcObject(node);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_34: {
        u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_PC;
        holder.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
        holder.get()->filterActorStatus(0x10000000, 0);
        break;
    }

    default:
        break;
    }

    // ---- .L_80153344 : common pre-dispatch check ------------------------
    if (holder.get()->mObjList.mCount == 0) {
        return 0;
    }
    u32 countBefore = holder.get()->mObjList.mCount;

    // ---- second dispatch on op (byte 7), 0..178 -------------------------
    switch (op) {
    case cf::CAIActionEntry::AI_ACTION_FILTER_144:
    case cf::CAIActionEntry::AI_ACTION_FILTER_145:
    case cf::CAIActionEntry::AI_ACTION_FILTER_146:
    case cf::CAIActionEntry::AI_ACTION_FILTER_147:
    case cf::CAIActionEntry::AI_ACTION_FILTER_148:
    case cf::CAIActionEntry::AI_ACTION_FILTER_149:
    case cf::CAIActionEntry::AI_ACTION_FILTER_150:
    case cf::CAIActionEntry::AI_ACTION_FILTER_151: {
        u32 i;
        cf::CfObjEnumList* list = holder.get();
        if (list->mObjList.mCount != 0) {
            for (i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
                cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
                if (!(obj && (obj->mKindFlags & cf::CfObject::KIND_PC) && (op - 143) == (s32)obj->mDataIndex))
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            }
            holder.get()->removeMarked();
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_152:
    case cf::CAIActionEntry::AI_ACTION_FILTER_153:
    case cf::CAIActionEntry::AI_ACTION_FILTER_154:
    case cf::CAIActionEntry::AI_ACTION_FILTER_155:
    case cf::CAIActionEntry::AI_ACTION_FILTER_156:
    case cf::CAIActionEntry::AI_ACTION_FILTER_157:
    case cf::CAIActionEntry::AI_ACTION_FILTER_158:
    case cf::CAIActionEntry::AI_ACTION_FILTER_159:
    case cf::CAIActionEntry::AI_ACTION_FILTER_160:
    case cf::CAIActionEntry::AI_ACTION_FILTER_161:
    case cf::CAIActionEntry::AI_ACTION_FILTER_162:
    case cf::CAIActionEntry::AI_ACTION_FILTER_163: {
        if (holder.get()->mObjList.mCount != 0) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (!(obj && (obj->mKindFlags & cf::CfObject::KIND_ENE) &&
                  op - 151 == (s32)obj->getFamily()))
                aiListClear(holder.get());
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_1:
        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            aiListClear(holder.get());
            u32 id = mOwner->findMostHated();
            if (id == 0) {
                id = mOwner->getTargetId();
                cf::CfObjectActor* obj = getObjectActor(findObjectById(id));
                if ((obj != nullptr && obj->isDead()) || obj == nullptr) {
                    if (mOwner->mKindFlags & cf::CfObject::KIND_PC)
                        id = cf::CfGameManager::getPlayer(0)->getTargetId();
                }
            }
            holder.get()->appendObjectById(id);
        }
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_2:
        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            aiListClear(holder.get());
            u32 id = mOwner->findLeastHated();
            if (id == 0) {
                id = mOwner->getTargetId();
                cf::CfObjectActor* obj = getObjectActor(findObjectById(id));
                if ((obj != nullptr && obj->isDead()) || obj == nullptr) {
                    if (mOwner->mKindFlags & cf::CfObject::KIND_PC)
                        id = cf::CfGameManager::getPlayer(0)->getTargetId();
                }
            }
            holder.get()->appendObjectById(id);
        }
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_19:
    case cf::CAIActionEntry::AI_ACTION_FILTER_20:
    case cf::CAIActionEntry::AI_ACTION_FILTER_21:
    case cf::CAIActionEntry::AI_ACTION_FILTER_22:
    case cf::CAIActionEntry::AI_ACTION_FILTER_23:
    case cf::CAIActionEntry::AI_ACTION_FILTER_24:
    case cf::CAIActionEntry::AI_ACTION_FILTER_25:
    case cf::CAIActionEntry::AI_ACTION_FILTER_26:
    case cf::CAIActionEntry::AI_ACTION_FILTER_27:
        holder.get()->filterValueAtLeast(0, (f32)(op - 18) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_28:
    case cf::CAIActionEntry::AI_ACTION_FILTER_29:
    case cf::CAIActionEntry::AI_ACTION_FILTER_30:
    case cf::CAIActionEntry::AI_ACTION_FILTER_31:
    case cf::CAIActionEntry::AI_ACTION_FILTER_32:
    case cf::CAIActionEntry::AI_ACTION_FILTER_33:
    case cf::CAIActionEntry::AI_ACTION_FILTER_34:
    case cf::CAIActionEntry::AI_ACTION_FILTER_35:
    case cf::CAIActionEntry::AI_ACTION_FILTER_36:
        holder.get()->filterValueBelow(0, (f32)(op - 27) / 10.0f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_37:
        holder.get()->filterValueAtLeast(0, 1.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_38:
    case cf::CAIActionEntry::AI_ACTION_FILTER_39:
    case cf::CAIActionEntry::AI_ACTION_FILTER_40:
    case cf::CAIActionEntry::AI_ACTION_FILTER_41:
    case cf::CAIActionEntry::AI_ACTION_FILTER_42:
    case cf::CAIActionEntry::AI_ACTION_FILTER_43:
    case cf::CAIActionEntry::AI_ACTION_FILTER_44:
    case cf::CAIActionEntry::AI_ACTION_FILTER_45:
    case cf::CAIActionEntry::AI_ACTION_FILTER_46:
        holder.get()->filterValue2AtLeast(0, (f32)(op - 37) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_47:
    case cf::CAIActionEntry::AI_ACTION_FILTER_48:
    case cf::CAIActionEntry::AI_ACTION_FILTER_49:
    case cf::CAIActionEntry::AI_ACTION_FILTER_50:
    case cf::CAIActionEntry::AI_ACTION_FILTER_51:
    case cf::CAIActionEntry::AI_ACTION_FILTER_52:
    case cf::CAIActionEntry::AI_ACTION_FILTER_53:
    case cf::CAIActionEntry::AI_ACTION_FILTER_54:
    case cf::CAIActionEntry::AI_ACTION_FILTER_55:
        holder.get()->filterValue2Below(0, (f32)(op - 46) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_56:
        holder.get()->filterValue2AtLeast(0, 1.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_57: {
        holder.get()->sortEntriesByDistance(mOwner->getPosVector());
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_59:
        holder.get()->resortByActorValue();
        holder.get()->filterValueBelow(0, 0.2f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_60:
        holder.get()->resortByActorValue();
        holder.get()->filterActorStatus(0x1C, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_61: holder.get()->filterArtsGroup(1, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_62: holder.get()->filterArtsGroup(2, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_63: holder.get()->filterArtsGroup(3, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_64: holder.get()->filterArtsGroup(4, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_65: holder.get()->filterArtsGroup(5, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_66: holder.get()->filterArtsGroup(6, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_67: holder.get()->filterArtsGroup(7, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_68: holder.get()->filterArtsGroup(8, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_69: holder.get()->filterArtsGroup(9, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_70: holder.get()->filterArtsGroup(10, 0); break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_71:
        holder.get()->filterActorStatus(0x806, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_72:
        holder.get()->filterBattleStatus(0xF, 0x9, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_73:
        holder.get()->filterBattleStatus(0x10, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_74:
    case cf::CAIActionEntry::AI_ACTION_FILTER_88:
        holder.get()->filterBattleStatus(0x132, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_81:
        holder.get()->filterBattleStatus(0x131, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_75:
    case cf::CAIActionEntry::AI_ACTION_FILTER_76:
    case cf::CAIActionEntry::AI_ACTION_FILTER_77:
    case cf::CAIActionEntry::AI_ACTION_FILTER_78:
    case cf::CAIActionEntry::AI_ACTION_FILTER_79:
    case cf::CAIActionEntry::AI_ACTION_FILTER_80:
        holder.get()->filterBattleStatus(op + 0xEE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_82:
    case cf::CAIActionEntry::AI_ACTION_FILTER_83:
    case cf::CAIActionEntry::AI_ACTION_FILTER_84:
    case cf::CAIActionEntry::AI_ACTION_FILTER_85:
    case cf::CAIActionEntry::AI_ACTION_FILTER_86:
    case cf::CAIActionEntry::AI_ACTION_FILTER_87:
        holder.get()->filterBattleStatus(op + 0xED, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_89:
        holder.get()->filterBattleStatus(0xCE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_90:
        holder.get()->filterBattleStatus(0xCF, 0xD0, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_91:
        holder.get()->filterBattleStatus(0xD1, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_95:
        holder.get()->filterBattleStatus(0x34, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_96:
        holder.get()->filterBattleStatus(0x36, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_94:
        holder.get()->filterBattleStatus(0xF8, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_97:
        holder.get()->filterBattleStatus(0x33, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_98:
        holder.get()->filterBattleStatus(0xD7, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_99:
        holder.get()->filterBattleStatus(0x58, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_100:
        holder.get()->filterBattleStatus(0x52, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_101:
        holder.get()->filterBattleStatus(0x59, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_102:
        holder.get()->filterBattleStatus(0x53, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_103:
        holder.get()->filterBattleStatus(0x5A, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_104:
        holder.get()->filterBattleStatus(0x54, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_105:
        holder.get()->filterBattleStatus(0x57, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_106:
        holder.get()->filterBattleStatus(0x44, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_107:
        holder.get()->filterBattleStatus(0x3C, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_108:
        holder.get()->filterBattleStatus(0x45, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_109:
        holder.get()->filterBattleStatus(0x3D, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_110:
        holder.get()->filterBattleStatus(0x9, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_111:
        holder.get()->filterBattleStatus(0xB, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_112:
        holder.get()->filterBattleStatus(0xC, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_116:
        holder.get()->filterBattleStatus(0x4, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_117:
        holder.get()->filterBattleStatus(0x2, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_118:
        holder.get()->filterBattleStatus(0x7, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_119:
        holder.get()->filterBattleStatus(0x5, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_120:
        holder.get()->filterBattleStatus(0x6, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_121:
        holder.get()->filterBattleStatus(0x8, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_123:
        holder.get()->filterBattleStatus(0x2A, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_124:
        holder.get()->filterBattleStatus(0x2B, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_125:
        holder.get()->filterBattleStatus(0x2C, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_126:
        holder.get()->filterBattleStatus(0x2D, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_127:
        holder.get()->filterBattleStatus(0x11, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_128:
        holder.get()->filterBattleStatus(0x12, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_129:
        holder.get()->filterBattleStatus(0x131, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_130:
        holder.get()->filterBattleStatus(0x132, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_131:
        holder.get()->filterBattleStatus(0x111, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_132:
        holder.get()->filterBattleStatus(0x112, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_133:
        holder.get()->filterBattleStatus(0x111, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_134:
        holder.get()->filterBattleStatus(0x112, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_176:
        holder.get()->filterBattleStatus(0x117, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_177:
    case cf::CAIActionEntry::AI_ACTION_FILTER_178: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (!obj) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            } else if (aiStatusActive(obj, cf::BATTLE_STATUS_AURA_SEAL)) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            } else if (aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_A)
                       || aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_B)
                       || aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_C)
                       || aiStatusActive(obj, cf::BATTLE_STATUS_SPIKE_D)) {
                if (op == cf::CAIActionEntry::AI_ACTION_FILTER_178) {
                    if (!(obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES))
                        slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                } else if (obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) {
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                }
            } else {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_135:
    case cf::CAIActionEntry::AI_ACTION_FILTER_136: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (!obj) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            } else if (op == cf::CAIActionEntry::AI_ACTION_FILTER_135 && obj->mHeldStatusId == 0) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            } else if (op == cf::CAIActionEntry::AI_ACTION_FILTER_136 && obj->mHeldStatusId != 0) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_137:
    case cf::CAIActionEntry::AI_ACTION_FILTER_138:
    case cf::CAIActionEntry::AI_ACTION_FILTER_173:
    case cf::CAIActionEntry::AI_ACTION_FILTER_174:
    case cf::CAIActionEntry::AI_ACTION_FILTER_175: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (!obj || obj->isDead() != 0) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                continue;
            }
            switch (op) {
            case cf::CAIActionEntry::AI_ACTION_FILTER_174:
                if (obj->getTensionLevel() <= TENSION_HIGH)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_137:
                if (obj->getTensionLevel() <= TENSION_NORMAL)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_173:
                if (obj->getTensionLevel() != TENSION_NORMAL)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_138:
                if (obj->getTensionLevel() >= TENSION_NORMAL)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_175:
                if (obj->getTensionLevel() >= TENSION_LOW)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_139:
        holder.get()->filterHasRival(mOwner->getObjectId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_141:
        holder.get()->filterNotTargeting(mOwner->getObjectId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_142:
        holder.get()->filterNotEngaged(mOwner->getObjectId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_164:
    case cf::CAIActionEntry::AI_ACTION_FILTER_165:
    case cf::CAIActionEntry::AI_ACTION_FILTER_166:
    case cf::CAIActionEntry::AI_ACTION_FILTER_167:
    case cf::CAIActionEntry::AI_ACTION_FILTER_168:
    case cf::CAIActionEntry::AI_ACTION_FILTER_169:
    case cf::CAIActionEntry::AI_ACTION_FILTER_170:
    case cf::CAIActionEntry::AI_ACTION_FILTER_171: {
        if (findPcByDataId(op - 163) != nullptr) {
            cf::CfObjectActor* actor = findPcByDataId(op - 163);
            holder.get()->filterNotTargeting(actor->getObjectId(), 0);
        } else {
            aiListClear(holder.get());
        }
        break;
    }

    default:
        break;
    }

    // ---- .L_801541A4 : epilogue checks ---------------------------------
    if (sel >= cf::CAIActionEntry::AI_ACTION_CANDIDATE_9 &&
        sel <= cf::CAIActionEntry::AI_ACTION_CANDIDATE_10) {
        if (holder.get()->mObjList.mCount != countBefore) {
            return 0;
        }
    }
    if (holder.get()->mObjList.mCount != 0)
        result = holder.get()->findFirstCleanObjectId();
    return result;
}



void cf::CAIAction::clearHoldFlags() {
    ring.mFlags &= ~(cf::CAIActionRing::RING_STOPPED | cf::CAIActionRing::RING_NO_NEW_ACTIONS);
}

void cf::CAIAction::rebootAction() {
    ring.mFlags |= cf::CAIActionRing::RING_NO_NEW_ACTIONS;
    ring.queue.clear();
    std::memset(&trailer, 0, 0x20);
    if (!mOwner->hasActorStatus(cf::ACTOR_STATE_IDLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_DEFEATED) &&
        !mOwner->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN))
        mOwner->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
    cf::CfObjectActor* obj = getObjectActor(findObjectById(mOwner->getTargetId()));
    if (obj == mOwner || mOwner->isSameSide(obj))
        mOwner->setTargetId(0);
}

// Copies the entry's art name and its action sub-entries into the action table (name-guess).
inline void cf::CAIAction::installEntry(const cf::CAIActionTableEntry* entry) {
    char name[0x11];
    std::memcpy(name, entry->name, 0x10);
    name[0x10] = 0;
    mArtsName = name;
    const cf::CAIActionSubEntry* s = entry->actions;
    for (int j = 0; j < entry->actionCount; j++) {
        storeEntry(j, s->mSet, s->mTargetFilter, s->mTarget, s->mCheckFilter, s->mCheckTarget, s->mCond1, s->mCondValue1, s->mCond2, s->mCondValue2,
                   s->mType, s->mRate, 0);
        s++;
    }
}

// Puts the actions of an entry of the AI table (gAIActionTable, little-endian, hence aiSwap16) into the action table.
// With `sel` 0 it takes the entry of the owner in the set of its kind (0x70 for a PC, 0x65 for an enemy), and the one
// of set 0x63 with number 0 when there is none; otherwise the entry `want` of set `sel`.
void cf::CAIAction::installArts(u32 sel, u32 want) {
    cf::CAIActionTable* table = gAIActionTable;
    u16 count = aiSwap16(table->count);
    const cf::CAIActionTableEntry* p;
    const cf::CAIActionTableEntry* e = table->entries;

    if (sel == 0) {
        // Default by the kind of the owner: set 0x70 for party members, 0x65 for enemies,
        // keyed by the owner's arts id.
        u32 flags = mOwner->mKindFlags;
        if (flags & cf::CfObject::KIND_PC)
            sel = 0x70;
        else if (flags & cf::CfObject::KIND_ENE)
            sel = 0x65;
        if (sel != 0) {
            resetEntries();
            for (int k = 0; k < count; k++) {
                u16 arts = aiSwap16(e->artsId);
                if (e->id == sel && arts == mOwner->mDataIndex) {
                    installEntry(e);
                    return;
                }
                e = e->next();
            }
        }
        // Fallback set 0x63 with no arts key.
        sel = 0x63;
        want = 0;
    }

    p = table->entries;
    for (int k = 0; k < count; k++) {
        u16 arts = aiSwap16(p->artsId);
        if (p->id == sel && arts == want) {
            installEntry(p);
            return;
        }
        p = p->next();
    }
}
