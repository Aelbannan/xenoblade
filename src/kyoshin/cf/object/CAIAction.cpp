#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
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
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "monolib/coli/CTaskColiManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"

// The AI table is a little-endian file, its u16 fields are byte-swapped on read.
static inline u16 aiSwap16(u32 v) { return (u16)(((v >> 8) & 0xFF) | ((v << 8) & 0xFF00)); }

// Takes over the loaded AI table. The names of its entries are read and not used.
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
    mTableName.clear();
    mOwner = nullptr;
    mOrderTargetId = 0;
}

void cf::CAIAction::setOwner(cf::CfObjectActor* owner) {
    mOwner = owner;
}

} // namespace cf

cf::CAIActionTable* gAIActionTable;

// Copies the current action and the queue.
void cf::CAIAction::saveQueue(cf::CAIActionSlot* outCurrent, cf::CAIActionSlotQueue* outQueue) {
    *outCurrent = this->mCurrentAction;

    outQueue->clear();
    for (u32 i = 0; i < this->ring.queue.size(); i++) {
        outQueue->push_back(this->ring.queue[i]);
    }
}

// Takes over what saveQueue has copied.
void cf::CAIAction::restoreQueue(cf::CAIActionSlot* inCurrent, cf::CAIActionSlotQueue* inQueue) {
    this->ring.queue.clear();
    this->mCurrentAction = *inCurrent;

    for (u32 i = 0; i < inQueue->size(); i++) {
        this->ring.queue.push_back((*inQueue)[i]);
    }
}

// Puts an action in front of the queue and marks it so. Returns 0 when the same action waits already.
u32 cf::CAIAction::pushActionFront(const cf::CAIActionSlot* in) {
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
// Drops the actions that pushActionFront has put into the queue.
void cf::CAIAction::removeFrontActions() {
    for (u32 i = 0; i < ring.queue.size(); i++) {
        if (ring.queue[i].entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_PUT_IN_FRONT) {
            ring.erase(i);
            i--;
        }
    }
}
// Puts an action at the end of the queue. Returns 0 when the same action waits already.
int cf::CAIAction::pushActionBack(const cf::CAIActionSlot* in) {
    for (u32 i = 0; i < ring.queue.size(); i++) {
        if (ring.queue[i].entry.isSameAction(in->entry))
            return 0;
    }
    ring.queue.push_back(*in);
    return 1;
}
void cf::CAIAction::clearCurrentAction() {
    memset(&mCurrentAction, 0, sizeof(mCurrentAction));
}
// Counts down the time that the actions in the queue still have to wait.
void cf::CAIAction::updateDelays(f32 delta) {
    if (ring.testFlag(cf::CAIActionRing::RING_STOPPED))
        return;
    u32 i = 0;
    while (i < ring.queue.mSize) {
        u32 index = (ring.queue.mFront + i) % ring.queue.mCapacity;
        ring.queue.mArrayPtr[index].mDelay -= delta;
        ++i;
    }
}

// Takes the action at `index` out of the queue and makes it the current one. AI_ACTION_SET_1 to _10 switch to another
// set of actions instead, which empties the queue.
void cf::CAIAction::takeAction(u32 index) {
    cf::CAIActionSlot* slot = &this->ring.queue[index];

    u8 type = slot->entry.mType;
    if (cf::CAIActionEntry::AI_ACTION_SET_1 <= type) {
        if (type <= cf::CAIActionEntry::AI_ACTION_SET_10) {
            u32 set = type - (cf::CAIActionEntry::AI_ACTION_SET_1 - 1);
            this->ring.mSet = set;
            this->ring.mFlags = this->ring.mFlags | cf::CAIActionRing::RING_SET_SWITCHED;
            this->mRequestedSet = set;
            this->ring.queue.clear();
            return;
        }
    }

    if (slot->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES)
        slot->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;

    cf::CAIActionSlot* current = &this->mCurrentAction;
    *current = this->ring.queue[index];

    // The first action of the requested set ends the switch.
    if (this->ring.testFlag(cf::CAIActionRing::RING_SET_SWITCHED) && (int)this->mRequestedSet == current->entry.mSet)
        this->ring.mFlags &= ~cf::CAIActionRing::RING_SET_SWITCHED;

    this->ring.erase(index);
}
void cf::CAIAction::resetEntries() {
    cf::CAIActionEntry* p = ring.entries;
    for (int i = 0; i < cf::CAIActionRing::ENTRY_COUNT; i++) {
        memset(p, 0, sizeof(cf::CAIActionEntry));
        p++;
    }
}

// name-guess: a function the linker stripped. Only its "" is left, in front of the unit's
// other string; mTableName is the only string this class holds.
void cf::CAIAction::clearTableName() {
    mTableName = "";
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
    if (cond1 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_TENTHS || cond2 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_TENTHS)
        ring.entries[index].flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TIMED;
    if (cond1 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_SECONDS || cond2 == cf::CAIActionEntry::AI_ACTION_COND_DELAY_SECONDS)
        ring.entries[index].flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TIMED;
    if (cond1 == cf::CAIActionEntry::AI_ACTION_COND_NOT_ATTACKED_YET || cond2 == cf::CAIActionEntry::AI_ACTION_COND_NOT_ATTACKED_YET)
        ring.entries[index].flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
}

static inline int aiStatusActive(cf::CfObjectActor* obj, u32 id) {
    return obj->isStatusActive(id);
}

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
    cf::CAIActionSlot* cur = &actor->mCurrentAction;
    if (cur->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES) {
        *out = *cur;
        return 0;
    }

    if ((cur->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING) || actor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
        if (checkAction(cur)) {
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
            int hit = checkAction(s);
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
                takeAction(i);
                return 1;
            }

            u16 flags = s->entry.flags;
            if (!(flags & cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES) ||
                (flags & cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY) || s->mDelay < -15.0f) {
                if ((s->mReason >= cf::CAIActionSlot::REASON_NO_TARGET && s->mReason <= 12) || ((flags & cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY) &&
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
        cf::CfObjectActor* target = getObjectActor(findObjectById(mOwner->getTargetId()));
        if (target != nullptr && target->isSameSide(mOwner) &&
            !mOwner->checkObjFlags(cf::ACTOR_WANTS_TURN) && !mOwner->hasActorStatus(cf::ACTOR_STATE_COMMAND) &&
            !mOwner->checkObjFlags(cf::ACTOR_WANTS_COMMAND)) {
            mOwner->mImpl->changeTarget(0);
        }
    }

    if (ring.testFlag(cf::CAIActionRing::RING_NO_NEW_ACTIONS))
        return 0;
    if (mOwner->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE))
        return 0;
    if (mOwner->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS))
        return 0;
    if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE))
        return 0;

    if (mOwner->isStatusActive(cf::BATTLE_STATUS_SWAY) && !mOwner->hasActorStatus(cf::ACTOR_STATE_ORDER_PURSUE)) {
        cf::CAIActionSlot slot;
        slot.entry.mType = cf::CAIActionEntry::AI_ACTION_PURSUE;
        slot.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        pushActionBack(&slot);
        return 0;
    }

    for (int i = 0; i < cf::CAIActionRing::ENTRY_COUNT; i++) {
        cf::CAIActionSlot slot;
        cf::CAIActionEntry* e = &ring.entries[i];
        if (e->mSet == (int)ring.mSet && judgeAction(e, &slot)) {
            if (pending <= 0 || (slot.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TIMED)) {
                if (slot.mReason != cf::CAIActionSlot::REASON_CANNOT_ACT && slot.mTargetId != 0 && slot.mTargetId != mOwner->getTargetId() &&
                    (slot.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET)) {
                    mOwner->mImpl->changeTarget(slot.mTargetId);
                }
                pushActionBack(&slot);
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

// Whether the action of an entry fits now: its chance, its two conditions, its target and what its type needs. Fills
// the slot for it on the way.
int cf::CAIAction::judgeAction(const cf::CAIActionEntry* e, cf::CAIActionSlot* out) {
    using namespace cf;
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
            if (!mOwner->hasActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_SET_SWITCHED:
            if (!ring.testFlag(cf::CAIActionRing::RING_SET_SWITCHED))
                return 0;
            break;
        case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT: case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT_MIN:
        case cf::CAIActionEntry::AI_ACTION_COND_ALLY_COUNT_MAX: {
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
            if (!artsParam->canAIUse(mOwner, 0))
                return 0;
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT: case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT_MIN:
        case cf::CAIActionEntry::AI_ACTION_COND_ELEMENT_COUNT_MAX: {
            // Elements that wait around Melia.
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
            u16 id = getItemRow(ch->mItemIds[4]);
            if (id) {
                int type = getBdatStringColumnValue(::cf::CfBdat::spItmEquipListFileData, "arm_type", id).b - 3;
                if (type != values[i])
                    return 0;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_PARTY_GAUGE_MIN: case cf::CAIActionEntry::AI_ACTION_COND_PARTY_GAUGE_MAX:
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
            if (!(mOwner->mKindFlags & cf::CfObject::KIND_ENE))
                return 0;
            cf::CfObjectEne* obj = getObjectEne(mOwner);
            cf::CfPartyInfo* group =
                CfPopManager::getInstance()->findParty(obj->mPopSerial);
            if (group == nullptr)
                return 0;
            s16 memberCount = group->mMemberCount;
            switch (kinds[i]) {
            case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT:
                if (memberCount != values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT_MIN:
                if (memberCount < values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_GROUP_COUNT_MAX:
                if (memberCount > values[i])
                    return 0;
                break;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MIN: case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MAX: {
            // The status and the skills together.
            int cut = 0;
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT))
                cut = mOwner->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT)->mValue;
            if (mOwner->getStatusTable() != nullptr) {
                s32 val;
                if (mOwner->getStatusTable()->GetSum(cf::SKILL_SPIKE_DAMAGE_CUT, &val))
                    cut += val;
            }
            switch (kinds[i]) {
            case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MIN:
                if (cut < values[i])
                    return 0;
                break;
            case cf::CAIActionEntry::AI_ACTION_COND_SPIKE_CUT_MAX:
                if (cut > values[i])
                    return 0;
                break;
            }
            break;
        }
        }
    }

    if (out->entry.mTarget != cf::CAIActionEntry::AI_ACTION_TARGET_NONE) {
        u32 r = findActionTarget(out);
        out->mTargetId = r;
        if (r == 0)
            return 0;
    }
    if (e->mCheckFilter != cf::CAIActionEntry::AI_ACTION_FILTER_NONE &&
        e->mCheckTarget != cf::CAIActionEntry::AI_ACTION_TARGET_NONE) {
        if (findCheckTarget(out) == 0)
            return 0;
    }

    // The rest depends on the type of the action.
    if ((cf::CAIActionEntry::AI_ACTION_SET_1 <= out->entry.mType &&
         out->entry.mType <= cf::CAIActionEntry::AI_ACTION_SET_10)) {
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TYPE_1) {
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_REVIVE) {
        cf::CfObjectActor* obj = getObjectActor(findObjectById((int)out->mTargetId));
        if (obj != nullptr && !(obj->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (!(mOwner->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue < 100)
            return 0;
        return !aiGameFlagClear(FLAG_TUTORIAL_SUDDEN_COMMU);
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_WAKE ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_HELP_UP) {
        cf::CfObjectActor* obj = getObjectActor(findObjectById((int)out->mTargetId));
        if (obj != nullptr && !(obj->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (!(mOwner->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (obj->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY))
            return 0;
        return !aiGameFlagClear(FLAG_TUTORIAL_SUDDEN_COMMU);
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_LEVEL_UP ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_AIM_AT_ONE) {
        if (mOwner->mKindFlags & cf::CfObject::KIND_PC)
            return 0;
        if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_LEVEL_UP &&
            mOwner->isStatusActive(cf::BATTLE_STATUS_LEVEL_UP))
            return 0;
        if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_AIM_AT_ONE &&
            mOwner->isStatusActive(cf::BATTLE_STATUS_AIM_AT_ONE))
            return 0;
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL))
            return 0;
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_VISION_TELL ||
               (cf::CAIActionEntry::AI_ACTION_TYPE_58 <= out->entry.mType &&
                out->entry.mType <= cf::CAIActionEntry::AI_ACTION_TYPE_60)) {
        if (!(mOwner->mKindFlags & cf::CfObject::KIND_PC))
            return 0;
        if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_ENCOURAGE) {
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
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_SEND_STOCK ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_START_CHAIN) {
        return 1;
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_ATTACK ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_ATTACK_2 ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_COUNTER ||
               out->entry.mType == cf::CAIActionEntry::AI_ACTION_DOUBLE_ATTACK) {
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ATTACK))
            return 0;
        out->mArtsSlot = -1;
        return 1;
    } else if ((cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_0 <= out->entry.mType &&
                out->entry.mType <= cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_2)) {
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ATTACK))
            return 0;
        int idx = out->entry.mType - cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_0;
        if (mOwner->getAttackSet()->getArtsId(idx) != 0) {
            out->mArts = mOwner->getAttackSet()->getAtkParam(idx);
            out->mArtsSlot = idx;
            return 1;
        }
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS) {
        // While a vision that is not fatal shows somebody else, an enemy holds its arts back.
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
        if (vision != nullptr && !(mOwner->mKindFlags & cf::CfObject::KIND_PC)
            && vision->mActorId != mOwner->getObjectId() && !(vision->mFlags & cf::CVisionSub::VISION_FATAL))
            return 0;

        // So it does while a party member is helping another one.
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
                if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL) && isHeldStatus(param->mStType))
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
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL))
            return 0;
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_ARTS))
            return 0;
        out->mArtsSlot = -1;
        int idx = out->entry.mType - cf::CAIActionEntry::AI_ACTION_ARTS_0;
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
            if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL) && isHeldStatus(param->mStType))
                return 0;
            if (!param->isUsable(mOwner, cf::CAttackParam::USE_SPECIAL_RULES))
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

            // As with RANDOM_ARTS, but the art of the vision itself may be used.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
            if (vision != nullptr && !(mOwner->mKindFlags & cf::CfObject::KIND_PC)
                && !(param->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION)
                && vision->mActorId != mOwner->getObjectId() && !(vision->mFlags & cf::CVisionSub::VISION_FATAL))
                return 0;
            return 1;
        }
    } else if (out->entry.mType == cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0) {
        if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE))
            return 0;
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TALENT_ARTS))
            return 0;
        int idx = out->entry.mType - cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0;
        if (mOwner->getArtsSet()->getArtsSlotRC(2, idx)) {
            mOwner->getArtsSet()->getArtsParamRC2(2, idx);
            return 1;
        }
    }
    return 0;
}

// Checks whether a queued action can be done now, and finds its target and its art on the way. Returns 1 when it can;
// otherwise returns 0 with the reason code in mReason.
int cf::CAIAction::checkAction(cf::CAIActionSlot* in) {
    cf::CfObjectActor* obj;
    in->mReason = cf::CAIActionSlot::REASON_NONE;
    if (mOwner->hasActorStatus(cf::ACTOR_STATE_TURNS)
        || (mOwner->checkObjFlags(cf::ACTOR_WANTS_TURN) && mOwner != CfGameManager::getPlayer(0))) {
        in->mReason = cf::CAIActionSlot::REASON_CANNOT_ACT;
        return 0;
    }

    switch (in->entry.mType) {
    case cf::CAIActionEntry::AI_ACTION_SET_1: case cf::CAIActionEntry::AI_ACTION_SET_2:
    case cf::CAIActionEntry::AI_ACTION_SET_3: case cf::CAIActionEntry::AI_ACTION_SET_4:
    case cf::CAIActionEntry::AI_ACTION_SET_5:
    case cf::CAIActionEntry::AI_ACTION_SET_6: case cf::CAIActionEntry::AI_ACTION_SET_7:
    case cf::CAIActionEntry::AI_ACTION_SET_8: case cf::CAIActionEntry::AI_ACTION_SET_9:
    case cf::CAIActionEntry::AI_ACTION_SET_10:
        return 1;

    case cf::CAIActionEntry::AI_ACTION_TYPE_1:
        in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
        in->mTargetId = findActionTarget(in);
        if (in->mDelay > 0.0f) {
            in->mReason = cf::CAIActionSlot::REASON_DELAYED;
            return 0;
        }
        return 1;

    case cf::CAIActionEntry::AI_ACTION_SEND_STOCK: case cf::CAIActionEntry::AI_ACTION_START_CHAIN:
        return 1;

    case cf::CAIActionEntry::AI_ACTION_REVIVE: {
        in->mTargetId = findActionTarget(in);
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
        int r = pickPartyCommand(&pc->mPartyCommand, pc->mActor, cf::PARTY_COMMAND_REVIVE, obj);
        if (in->mDelay > -10.0f && r != cf::PARTY_COMMAND_REVIVE) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_WAKE: {
        in->mTargetId = findActionTarget(in);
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
        int r = pickPartyCommand(&pc->mPartyCommand, pc->mActor, cf::PARTY_COMMAND_WAKE, obj);
        if (in->mDelay > -10.0f && r != cf::PARTY_COMMAND_WAKE) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_HELP_UP: {
        in->mTargetId = findActionTarget(in);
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
        int r = pickPartyCommand(&pc->mPartyCommand, pc->mActor, cf::PARTY_COMMAND_HELP_UP, obj);
        if (in->mDelay > -10.0f && r != cf::PARTY_COMMAND_HELP_UP) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_ENCOURAGE: {
        in->mTargetId = findActionTarget(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickPartyCommand(&pc->mPartyCommand, pc->mActor, cf::PARTY_COMMAND_ENCOURAGE, nullptr);
        if (in->mDelay > -10.0f && r != cf::PARTY_COMMAND_ENCOURAGE) {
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
        in->mTargetId = findActionTarget(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickPartyCommand(&pc->mPartyCommand, pc->mActor, cf::PARTY_COMMAND_8, nullptr);
        if (r != cf::PARTY_COMMAND_8) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_VISION_TELL: {
        in->mTargetId = findActionTarget(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mImpl);
        int r = pickPartyCommand(&pc->mPartyCommand, pc->mActor, cf::PARTY_COMMAND_VISION_TELL, nullptr);
        if (r != cf::PARTY_COMMAND_VISION_TELL) {
            in->mReason = cf::CAIActionSlot::REASON_TOO_FAR;
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_RETRIES;
            if (mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
            return 0;
        }
        in->mTargetId = obj->getObjectId();
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_CIRCLE: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_5:
    case cf::CAIActionEntry::AI_ACTION_BACK_OFF_10: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_15:
    case cf::CAIActionEntry::AI_ACTION_BACK_OFF_20: case cf::CAIActionEntry::AI_ACTION_BACK_OFF_25:
    case cf::CAIActionEntry::AI_ACTION_APPROACH_0:
    case cf::CAIActionEntry::AI_ACTION_APPROACH_5: case cf::CAIActionEntry::AI_ACTION_APPROACH_10:
    case cf::CAIActionEntry::AI_ACTION_PURSUE: case cf::CAIActionEntry::AI_ACTION_GO_BESIDE:
    case cf::CAIActionEntry::AI_ACTION_GO_BEHIND: case cf::CAIActionEntry::AI_ACTION_WARP_BEHIND:
    case cf::CAIActionEntry::AI_ACTION_STOP:
    case cf::CAIActionEntry::AI_ACTION_FOLLOW_LEADER: {
        in->mTargetId = findActionTarget(in);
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

    case cf::CAIActionEntry::AI_ACTION_LEVEL_UP: case cf::CAIActionEntry::AI_ACTION_AIM_AT_ONE: {
        in->mTargetId = findActionTarget(in);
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

    case cf::CAIActionEntry::AI_ACTION_ATTACK: case cf::CAIActionEntry::AI_ACTION_ATTACK_2:
    case cf::CAIActionEntry::AI_ACTION_COUNTER: case cf::CAIActionEntry::AI_ACTION_DOUBLE_ATTACK: {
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
        in->mTargetId = findActionTarget(in);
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
        if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_COUNTER) {
            if (!mOwner->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_ATTACK)
                && !mOwner->hasActorStatus(cf::ACTOR_STATE_FLINCH)) {
                in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
                return 0;
            }
        } else if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_DOUBLE_ATTACK) {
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

    case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_0: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_1:
    case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_2: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_3:
    case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_4: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_5:
    case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_6: case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_7: {
        int i;
        int id = (s16)(in->entry.mType - cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_0);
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

    case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_0: case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_1:
    case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_2: {
        if (in->mArts == nullptr) {
            int idx = in->entry.mType - cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_0;
            if (mOwner->getAttackSet()->getArtsId(idx) != 0) {
                in->mArts = mOwner->getAttackSet()->getAtkParam(idx);
            } else {
                in->mReason = cf::CAIActionSlot::REASON_NO_ARTS;
                return 0;
            }
            in->mArtsSlot = idx;
        }
        in->mTargetId = findActionTarget(in);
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

    case cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS: case cf::CAIActionEntry::AI_ACTION_RANDOM_ATTACK_ARTS:
    case cf::CAIActionEntry::AI_ACTION_RANDOM_READY_ATTACK_ARTS:
    case cf::CAIActionEntry::AI_ACTION_ARTS_0: case cf::CAIActionEntry::AI_ACTION_ARTS_1:
    case cf::CAIActionEntry::AI_ACTION_ARTS_2: case cf::CAIActionEntry::AI_ACTION_ARTS_3:
    case cf::CAIActionEntry::AI_ACTION_ARTS_4: case cf::CAIActionEntry::AI_ACTION_ARTS_5:
    case cf::CAIActionEntry::AI_ACTION_ARTS_6: case cf::CAIActionEntry::AI_ACTION_ARTS_7:
    case cf::CAIActionEntry::AI_ACTION_ARTS_8: case cf::CAIActionEntry::AI_ACTION_ARTS_9:
    case cf::CAIActionEntry::AI_ACTION_ARTS_10: case cf::CAIActionEntry::AI_ACTION_ARTS_11:
    case cf::CAIActionEntry::AI_ACTION_ARTS_12: case cf::CAIActionEntry::AI_ACTION_ARTS_13:
    case cf::CAIActionEntry::AI_ACTION_ARTS_14: case cf::CAIActionEntry::AI_ACTION_ARTS_15:
    case cf::CAIActionEntry::AI_ACTION_OTHER_ARTS: case cf::CAIActionEntry::AI_ACTION_OTHER_ATTACK_ARTS: {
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
            } else if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_OTHER_ARTS ||
                       in->entry.mType == cf::CAIActionEntry::AI_ACTION_OTHER_ATTACK_ARTS) {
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
                        if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_OTHER_ATTACK_ARTS &&
                            (int)p->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL &&
                            (int)p->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_ETHER)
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
                        in->entry.mType = idx + cf::CAIActionEntry::AI_ACTION_ARTS_0;
                        in->entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_SLOT_GIVEN;
                    }
                }
            } else if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_RANDOM_ATTACK_ARTS ||
                       in->entry.mType == cf::CAIActionEntry::AI_ACTION_RANDOM_READY_ATTACK_ARTS) {
                idx = in->mArtsSlot;
                if (idx == -1) {
                    int buf[8];
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (!mOwner->getArtsSet()->getArtsSlotAtCnt((s16)i))
                            continue;
                        if (in->entry.mType == cf::CAIActionEntry::AI_ACTION_RANDOM_READY_ATTACK_ARTS &&
                            !mOwner->isStatusActive(cf::BATTLE_STATUS_NO_RECAST)
                            && mOwner->getArtsSet()->getParamAt(i)->mRecastLeft > 0.0f)
                            continue;
                        if (!mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TP_COST)) {
                            if (mOwner->getArtsSet()->getParamAt(i)->getTpCost() > mOwner->getTp())
                                continue;
                        }
                        if ((int)mOwner->getArtsSet()->getParamAt(i)->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL
                            && (int)mOwner->getArtsSet()->getParamAt(i)->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_ETHER)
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
                in->mArtsSlot = in->entry.mType - cf::CAIActionEntry::AI_ACTION_ARTS_0;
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

        u32 target = findActionTarget(in);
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
            || mOwner->hasActorStatus(cf::ACTOR_STATE_ANY_HURT) || mOwner->hasActorStatus(cf::ACTOR_STATE_TURNS)) {
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        if (mOwner->isKind(cf::CfObject::KIND_ENE) && CBattleManager::getInstance()->mSuddenCommu.isActive()) {
            in->mReason = cf::CAIActionSlot::REASON_WRONG_STATE;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)
            && isHeldStatus(in->mArts->mStType))
            return 0;
        if (isHeldStatus(in->mArts->mStType)) {
            if (mOwner->isHeldStatusId(in->mArts->mStType))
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
                if (ScnColi_QuerySegment(&from, &to, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0)) {
                    ml::CVec3 hit;
                    ScnColi_CopyHitPos(&hit, 0);
                    ml::CVec3 hitNormal;
                    ScnColi_CopyHitNormal(&hitNormal, 0);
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
            && !(in->entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL) && p->mRecastLeft > 0.0f) {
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
        } else if (p->mCast && !mOwner->isStatusActive(cf::BATTLE_STATUS_NO_CAST_TIME)) {
            in->entry.flags |= cf::CAIActionEntry::AI_ACTION_FLAG_CASTING;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_1:
    case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_2: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_3:
    case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_4: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_5:
    case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_6: case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_7: {
        u32 col = in->entry.mType - cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0;
        if (!mOwner->getArtsSet()->getArtsSlotRC(2, col)) {
            in->mReason = cf::CAIActionSlot::REASON_NO_ARTS;
            return 0;
        }
        if (in->mArts == nullptr) {
            in->mArtsSlot = (s16)col + 0x10;
            in->mArts = mOwner->getArtsSet()->getArtsParamRC2(2, col);
        }
        in->mTargetId = findActionTarget(in);
        obj = getObjectActor(findObjectById(in->mTargetId));
        if (obj == nullptr) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if ((int)in->mArts->mTargetType != cf::CAttackParam::ARTS_TARGET_FALLEN_ALLY && obj->isDead()) {
            in->mReason = cf::CAIActionSlot::REASON_NO_TARGET;
            return 0;
        }
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_NO_TALENT_ARTS)) {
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

// Finds the target of a queued action through selectTarget. An art goes to the side it is meant for: when the target
// found is on the other one, the target of the owner or the owner itself is taken.
u32 cf::CAIAction::findActionTarget(cf::CAIActionSlot* in) {

    CfEnumListHolder holder;

    cf::CAttackParam* arts = in->mArts;
    int atkType;
    if (arts == nullptr || (atkType = arts->mAtkType) == cf::CAttackParam::ARTS_ATK_TYPE_EFFECT ||
        atkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA) {
        if ((in->entry.mType >= cf::CAIActionEntry::AI_ACTION_REVIVE && in->entry.mType <= cf::CAIActionEntry::AI_ACTION_HELP_UP) ||
            in->entry.mType == cf::CAIActionEntry::AI_ACTION_ENCOURAGE)
            in->entry.flags = in->entry.flags | cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
    } else {
        in->entry.flags = in->entry.flags | cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET;
    }

    if (in->entry.mTarget == cf::CAIActionEntry::AI_ACTION_TARGET_GIVEN) {
        return in->mTargetId;
    }

    u32 result = selectTarget(in);

    arts = in->mArts;
    if (arts != nullptr) {
        switch (arts->mTargetType) {
        case cf::CAttackParam::ARTS_TARGET_ENEMY:
            if (result != 0) {
                cf::CfObjectActor* obj = getObjectActor(findObjectById((int)result));
                if (obj == nullptr) {
                    return 0;
                }
                // An object of the other side stays the target. For any other the target of the owner is taken.
                cf::CfObject& owner = *mOwner;
                u32 mf = owner.mKindFlags;
                if ((mf & cf::CfObject::KIND_PC) && (obj->mKindFlags & cf::CfObject::KIND_ENE))
                    break;
                if ((mf & cf::CfObject::KIND_ENE) && (obj->mKindFlags & cf::CfObject::KIND_PC))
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
                u32 mf = mOwner->mKindFlags;
                if ((mf & cf::CfObject::KIND_PC) && (obj->mKindFlags & cf::CfObject::KIND_PC))
                    break;
                if ((mf & cf::CfObject::KIND_ENE) && (obj->mKindFlags & cf::CfObject::KIND_ENE))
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

// Picks the target of an action: mTarget says who can be it, mTargetFilter which of them, and those that the two
// conditions turn down drop out, except when the vision is about the owner. Returns the id of the first one left.
u32 cf::CAIAction::selectTarget(cf::CAIActionSlot* q) {
    int filterKey = q->entry.mTargetFilter;   // TargetFilter
    int target = q->entry.mTarget;         // TargetType
    int cond1 = q->entry.mCond1;
    int value1 = q->entry.mCondValue1;
    int cond2 = q->entry.mCond2;
    int value2 = q->entry.mCondValue2;
    u32 result = 0;
    u32 savedCount = 0;

    CfEnumListHolder it;

    if (target == cf::CAIActionEntry::AI_ACTION_TARGET_SELF) {
        it.get()->appendObjectById(mOwner->getObjectId());
    } else if (target == cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE ||
               target == cf::CAIActionEntry::AI_ACTION_TARGET_WHOLE_OWN_SIDE) {
        u32 filter = cf::CfObjEnumList::ENUM_PC;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        it.get()->startEnumObjects(filter, 0);
    } else if (target == cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE_WITHOUT_SELF) {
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
    } else if (cf::CAIActionEntry::AI_ACTION_TARGET_PC_1 <= target &&
               target <= cf::CAIActionEntry::AI_ACTION_TARGET_PC_8) {
        getInstance();
        cf::CfObject* node = firstPcObject();
        while (node != nullptr) {
            if (target - cf::CAIActionEntry::AI_ACTION_TARGET_PC_1 + 1 == node->mDataIndex) {
                it.get()->appendObjectById(node->getObjectId());
                break;
            }
            getInstance();
            node = nextPcObject(node);
        }
    } else if (target == cf::CAIActionEntry::AI_ACTION_TARGET_TARGET_OF_VISION) {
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

        case cf::CAIActionEntry::AI_ACTION_TARGET_OPPONENTS:
        case cf::CAIActionEntry::AI_ACTION_TARGET_ALL_OPPONENTS:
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

        case cf::CAIActionEntry::AI_ACTION_TARGET_LEADER:
            it.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_TARGET_TARGET_OF_LEADER: {
            // The target of the leader.
            CfEnumListHolder leaders;
            leaders.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER, 0);
            if (leaders.get()->mObjList.mCount != 0) {
                cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>(leaders.get()->getObjectAt(0));
                it.get()->appendObjectById(obj->getTargetId());
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_TARGETS_OF_OWN_SIDE: {
            // Its own target and those of the other members of its side.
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

        case cf::CAIActionEntry::AI_ACTION_TARGET_ACTOR_OF_VISION: {
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
            if (vision != nullptr && vision->mActorId != 0) {
                it.get()->appendObjectById(vision->mActorId);
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_OPPONENTS_NOT_HIT_YET: {
            u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
            if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
                filter = cf::CfObjEnumList::ENUM_PC;
            it.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
            it.get()->filterActorStatus(cf::ACTOR_STATE_NOT_HIT_YET, 0);
            break;
        }
        }
    }

    if (it.get()->mObjList.mCount == 0) {
        return 0;
    }
    savedCount = it.get()->mObjList.mCount;

        switch (filterKey) {
        default:
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_MOST_HATED: {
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

        case cf::CAIActionEntry::AI_ACTION_FILTER_LEAST_HATED: {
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

        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_10: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_20:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_30: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_40:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_50:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_60: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_70:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_80: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_90:
            it.get()->filterHpRatioAtLeast(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_10 + 1) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_10: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_20:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_30: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_40:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_50:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_60: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_70:
        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_80: case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_90:
            it.get()->filterHpRatioBelow(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_10 + 1) / 10.0f);
            it.get()->filterActorStatus(cf::ACTOR_STATE_DEFEATED, 2);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_HP_FULL:
            it.get()->filterHpRatioAtLeast(0, 1.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_10: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_20:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_30: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_40:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_50: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_60:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_70: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_80:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_90:
            it.get()->filterTpRatioAtLeast(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_10 + 1) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_10: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_20:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_30: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_40:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_50: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_60:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_70: case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_80:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_90:
            it.get()->filterTpRatioBelow(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_10 + 1) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_TP_FULL:
            it.get()->filterTpRatioAtLeast(0, 1.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_NEAREST: {
            ml::CVec3* pos = mOwner->getPosVector();
            it.get()->sortEntriesByDistance(pos);
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_FILTER_HIGHEST_HP_BELOW_20:
            it.get()->sortEntriesByHp();
            it.get()->filterHpRatioBelow(0, 0.2f);
            it.get()->filterActorStatus(cf::ACTOR_STATE_DEFEATED, 2);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_DEFEATED:
            it.get()->sortEntriesByHp();
            it.get()->filterActorStatus(cf::ACTOR_STATE_DEFEATED, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_1: it.get()->filterArtsGroup(1, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_2: it.get()->filterArtsGroup(2, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_3: it.get()->filterArtsGroup(3, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_4: it.get()->filterArtsGroup(4, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_5: it.get()->filterArtsGroup(5, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_6: it.get()->filterArtsGroup(6, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_7: it.get()->filterArtsGroup(7, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_8: it.get()->filterArtsGroup(8, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_9: it.get()->filterArtsGroup(9, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_10: it.get()->filterArtsGroup(10, 0); break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS:
            it.get()->filterActorStatus(cf::ACTOR_STATE_ANY_CAST, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_FAINT_OR_SLEEP:
            it.get()->filterBattleStatus(cf::BATTLE_STATUS_FAINT, cf::BATTLE_STATUS_SLEEP, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF: case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_2: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_DEBUFF, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_BUFF, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_FIRE: case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_WATER:
        case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_ELECTRIC: case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_ICE:
        case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_WIND: case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_EARTH:
            it.get()->filterBattleStatus(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_FIRE + cf::BATTLE_STATUS_ANY_BUFF_FIRE, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_FIRE: case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_WATER:
        case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_ELECTRIC:
        case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_ICE: case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_WIND:
        case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_EARTH:
            it.get()->filterBattleStatus(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_FIRE + cf::BATTLE_STATUS_ANY_DEBUFF_FIRE, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ARTS_GUARD: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ARTS_GUARD, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_PIERCE_ARMOUR:
            it.get()->filterBattleStatus(cf::BATTLE_STATUS_PIERCE_ARMOUR, cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_EVADE: it.get()->filterBattleStatus(cf::BATTLE_STATUS_EVADE, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_REGENERATION: it.get()->filterBattleStatus(cf::BATTLE_STATUS_REGENERATION, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_HEAL_ON_HIT: it.get()->filterBattleStatus(cf::BATTLE_STATUS_HEAL_ON_HIT, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_PLAY_DEAD: it.get()->filterBattleStatus(cf::BATTLE_STATUS_PLAY_DEAD, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_BARRIER: it.get()->filterBattleStatus(cf::BATTLE_STATUS_BARRIER, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CURE_DEBUFFS: it.get()->filterBattleStatus(cf::BATTLE_STATUS_CURE_DEBUFFS, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_STR_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_STR_UP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_STR_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_STR_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_AGI_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_AGI_UP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_AGI_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_AGI_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ETH_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ETH_UP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ETH_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ETH_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_MAX_HP_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_MAX_HP_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_PHYS_RESIST_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_PHYS_RESIST_UP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_PHYS_RESIST_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_PHYS_RESIST_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ETHER_RESIST_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ETHER_RESIST_UP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ETHER_RESIST_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ETHER_RESIST_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_SLEEP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_SLEEP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_SWAY: it.get()->filterBattleStatus(cf::BATTLE_STATUS_SWAY, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ARTS_SEAL: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ARTS_SEAL, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ATTACK_SPEED_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ATTACK_SPEED_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ATTACK_SPEED_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ATTACK_SPEED_UP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_ACT_FAIL: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ACT_FAIL, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_MOVE_SPEED_DOWN: it.get()->filterBattleStatus(cf::BATTLE_STATUS_MOVE_SPEED_DOWN, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_BIND: it.get()->filterBattleStatus(cf::BATTLE_STATUS_BIND, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_STATUS_8: it.get()->filterBattleStatus(0x8, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CAST_SLOW: it.get()->filterBattleStatus(cf::BATTLE_STATUS_CAST_SLOW, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_RECAST_SLOW: it.get()->filterBattleStatus(cf::BATTLE_STATUS_RECAST_SLOW, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_CAST_FAST: it.get()->filterBattleStatus(cf::BATTLE_STATUS_CAST_FAST, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_RECAST_FAST: it.get()->filterBattleStatus(cf::BATTLE_STATUS_RECAST_FAST, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_TARGET_LOCK: it.get()->filterBattleStatus(cf::BATTLE_STATUS_TARGET_LOCK, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_BREAK: it.get()->filterBattleStatus(cf::BATTLE_STATUS_BREAK, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_GUARD_STANCE: it.get()->filterBattleStatus(cf::BATTLE_STATUS_GUARD_STANCE, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_NO_BUFF: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_BUFF, 2); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_NO_DEBUFF: it.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_DEBUFF, 2); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_LEVEL_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_LEVEL_UP, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIM_AT_ONE: it.get()->filterBattleStatus(cf::BATTLE_STATUS_AIM_AT_ONE, 0); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_NO_LEVEL_UP: it.get()->filterBattleStatus(cf::BATTLE_STATUS_LEVEL_UP, 2); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_NO_AIM_AT_ONE: it.get()->filterBattleStatus(cf::BATTLE_STATUS_AIM_AT_ONE, 2); break;
        case cf::CAIActionEntry::AI_ACTION_FILTER_NO_AURA_SEAL: it.get()->filterBattleStatus(cf::BATTLE_STATUS_AURA_SEAL, 2); break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_SPIKES_OFF: case cf::CAIActionEntry::AI_ACTION_FILTER_SPIKES_ON:
            // Those with a status SPIKE_x, by whether it works now.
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
                    if (filterKey == cf::CAIActionEntry::AI_ACTION_FILTER_SPIKES_ON) {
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

        case cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_STATUS: case cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_NO_STATUS:
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? getObjectActor(e->object) : nullptr;
                if (obj == nullptr) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                } else if (filterKey == cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_STATUS && obj->mHeldStatusId == 0) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                } else if (filterKey == cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_NO_STATUS && obj->mHeldStatusId != 0) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_ABOVE_NORMAL:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_BELOW_NORMAL:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_NORMAL:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_HIGH:
        case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_LOW:
            // The living, by their tension.
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? getObjectActor(e->object) : nullptr;
                if (obj == nullptr || obj->isDead()) {
                    e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    continue;
                }
                switch (filterKey) {
                case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_HIGH:
                    if (obj->getTensionLevel() <= TENSION_HIGH)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_ABOVE_NORMAL:
                    if (obj->getTensionLevel() <= TENSION_NORMAL)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_NORMAL:
                    if (obj->getTensionLevel() != TENSION_NORMAL)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_BELOW_NORMAL:
                    if (obj->getTensionLevel() >= TENSION_NORMAL)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_LOW:
                    if (obj->getTensionLevel() >= TENSION_LOW)
                        e->mMarks = e->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                    break;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_UNTARGETED:
            it.get()->filterUntargeted(mOwner->getObjectId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_OWNER:
            it.get()->filterTargeting(mOwner->getObjectId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_ELSEWHERE:
            it.get()->filterFreeOpponents(mOwner->getObjectId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_1:
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_2:
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_3:
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_4:
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_5:
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_6:
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_7:
        case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_8:
            if (findPcByDataId(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_1 + 1) != nullptr) {
                it.get()->filterTargeting(findPcByDataId(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_1 + 1)->mObjectId, 0);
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
                    switch (cond[i]) {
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

    if (target == cf::CAIActionEntry::AI_ACTION_TARGET_WHOLE_OWN_SIDE ||
        target == cf::CAIActionEntry::AI_ACTION_TARGET_ALL_OPPONENTS) {
        cf::CfObjEnumList* list = it.get();
        if (savedCount != list->mObjList.mCount) {
            return 0;
        }
    }
    {
        cf::CfObjEnumList* list = it.get();
        if (list->mObjList.mCount != 0) {
            result = it.get()->findFirstUnmarkedId();
        }
    }
    return result;
}

// The check that comes on top of the target: mCheckTarget says who is looked at, mCheckFilter what is asked of them.
// Returns the id of the first one that passes, or 0. All have to pass for WHOLE_OWN_SIDE and ALL_OPPONENTS.
u32 cf::CAIAction::findCheckTarget(const cf::CAIActionSlot* cmd) {
    s32 filterKey = cmd->entry.mCheckFilter;  // TargetFilter
    s32 target = cmd->entry.mCheckTarget; // TargetType
    u32 result = 0;

    CfEnumListHolder holder;

    switch (target) {
    case cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT: {
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            holder.get()->appendObjectById(mOwner->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK)->mValue);
        } else if (mOrderTargetId) {
            cf::CfObjectActor* v = getObjectActor(findObjectById((int)mOrderTargetId));
            if (v && !v->isDead())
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

    case cf::CAIActionEntry::AI_ACTION_TARGET_CHOSEN:
        holder.get()->appendObjectById(cmd->mTargetId);
        break;

    case cf::CAIActionEntry::AI_ACTION_TARGET_TARGET_OF_CHOSEN: {
        cf::CfObjectActor* v = getObjectActor(findObjectById(cmd->mTargetId));
        if (v)
            holder.get()->appendObjectById(v->getTargetId());
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_TARGET_OPPONENTS:
    case cf::CAIActionEntry::AI_ACTION_TARGET_ALL_OPPONENTS: {
        if (mOwner->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
            holder.get()->appendObjectById(mOwner->findStatusEntry(cf::BATTLE_STATUS_TARGET_LOCK)->mValue);
        } else if (mOrderTargetId) {
            cf::CfObjectActor* v = getObjectActor(findObjectById((int)mOrderTargetId));
            if (v && !v->isDead())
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

    case cf::CAIActionEntry::AI_ACTION_TARGET_SELF:
        holder.get()->appendObjectById(mOwner->getObjectId());
        break;

    case cf::CAIActionEntry::AI_ACTION_TARGET_LEADER:
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_LEADER, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_TARGET_TARGET_OF_LEADER: {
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

    case cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE:
    case cf::CAIActionEntry::AI_ACTION_TARGET_WHOLE_OWN_SIDE: {
        u32 filter = cf::CfObjEnumList::ENUM_PC;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        holder.get()->startEnumObjects(filter, 0);
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE_WITHOUT_SELF: {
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

    case cf::CAIActionEntry::AI_ACTION_TARGET_TARGETS_OF_OWN_SIDE: {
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

    case cf::CAIActionEntry::AI_ACTION_TARGET_ACTOR_OF_VISION: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->getActiveVision();
        if (b != nullptr) {
            u32 val = b->mActorId;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_TARGET_TARGET_OF_VISION: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->getActiveVision();
        if (b != nullptr) {
            u32 val = b->mTargetId;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_1:
    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_2:
    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_3:
    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_4:
    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_5:
    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_6:
    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_7:
    case cf::CAIActionEntry::AI_ACTION_TARGET_PC_8: {
        getInstance();
        cf::CfObject* node = firstPcObject();
        while (node != nullptr) {
            if (target - cf::CAIActionEntry::AI_ACTION_TARGET_PC_1 + 1 == node->mDataIndex) {
                holder.get()->appendObjectById(node->getObjectId());
                break;
            }
            getInstance();
            node = nextPcObject(node);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_TARGET_OPPONENTS_NOT_HIT_YET: {
        u32 filter = cf::CfObjEnumList::ENUM_BATTLE_ENE;
        if (mOwner->mKindFlags & cf::CfObject::KIND_ENE)
            filter = cf::CfObjEnumList::ENUM_PC;
        holder.get()->startEnumObjects(filter, cf::CfObjEnumList::ENUM_OPT_ALIVE);
        holder.get()->filterActorStatus(cf::ACTOR_STATE_NOT_HIT_YET, 0);
        break;
    }

    default:
        break;
    }

    if (holder.get()->mObjList.mCount == 0) {
        return 0;
    }
    u32 countBefore = holder.get()->mObjList.mCount;

    switch (filterKey) {
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_1:
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_2:
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_3:
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_4:
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_5:
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_6:
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_7:
    case cf::CAIActionEntry::AI_ACTION_FILTER_PC_8: {
        u32 i;
        cf::CfObjEnumList* list = holder.get();
        if (list->mObjList.mCount != 0) {
            for (i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
                cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
                if (!(obj && (obj->mKindFlags & cf::CfObject::KIND_PC) && (filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_PC_1 + 1) == (s32)obj->mDataIndex))
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            }
            holder.get()->removeMarked();
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_1:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_2:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_3:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_4:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_5:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_6:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_7:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_8:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_9:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_10:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_11:
    case cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_12: {
        if (holder.get()->mObjList.mCount != 0) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (!(obj && (obj->mKindFlags & cf::CfObject::KIND_ENE) &&
                  filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_FAMILY_1 + 1 == (s32)obj->getFamily()))
                aiListClear(holder.get());
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_MOST_HATED:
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

    case cf::CAIActionEntry::AI_ACTION_FILTER_LEAST_HATED:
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

    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_10:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_20:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_30:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_40:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_50:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_60:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_70:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_80:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_90:
        holder.get()->filterHpRatioAtLeast(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_HP_MIN_10 + 1) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_10:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_20:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_30:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_40:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_50:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_60:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_70:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_80:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_90:
        holder.get()->filterHpRatioBelow(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_HP_BELOW_10 + 1) / 10.0f);
        holder.get()->filterActorStatus(cf::ACTOR_STATE_DEFEATED, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_HP_FULL:
        holder.get()->filterHpRatioAtLeast(0, 1.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_10:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_20:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_30:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_40:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_50:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_60:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_70:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_80:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_90:
        holder.get()->filterTpRatioAtLeast(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_TP_MIN_10 + 1) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_10:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_20:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_30:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_40:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_50:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_60:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_70:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_80:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_90:
        holder.get()->filterTpRatioBelow(0, (f32)(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_TP_BELOW_10 + 1) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_TP_FULL:
        holder.get()->filterTpRatioAtLeast(0, 1.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_NEAREST: {
        holder.get()->sortEntriesByDistance(mOwner->getPosVector());
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_HIGHEST_HP_BELOW_20:
        holder.get()->sortEntriesByHp();
        holder.get()->filterHpRatioBelow(0, 0.2f);
        holder.get()->filterActorStatus(cf::ACTOR_STATE_DEFEATED, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_DEFEATED:
        holder.get()->sortEntriesByHp();
        holder.get()->filterActorStatus(cf::ACTOR_STATE_DEFEATED, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_1: holder.get()->filterArtsGroup(1, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_2: holder.get()->filterArtsGroup(2, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_3: holder.get()->filterArtsGroup(3, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_4: holder.get()->filterArtsGroup(4, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_5: holder.get()->filterArtsGroup(5, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_6: holder.get()->filterArtsGroup(6, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_7: holder.get()->filterArtsGroup(7, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_8: holder.get()->filterArtsGroup(8, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_9: holder.get()->filterArtsGroup(9, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS_TYPE_10: holder.get()->filterArtsGroup(10, 0); break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_CASTS:
        holder.get()->filterActorStatus(cf::ACTOR_STATE_ANY_CAST, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_FAINT_OR_SLEEP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_FAINT, cf::BATTLE_STATUS_SLEEP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF:
    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_2:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_DEBUFF, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_BUFF, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_FIRE:
    case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_WATER:
    case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_ELECTRIC:
    case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_ICE:
    case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_WIND:
    case cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_EARTH:
        holder.get()->filterBattleStatus(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_BUFF_FIRE + cf::BATTLE_STATUS_ANY_BUFF_FIRE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_FIRE:
    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_WATER:
    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_ELECTRIC:
    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_ICE:
    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_WIND:
    case cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_EARTH:
        holder.get()->filterBattleStatus(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_DEBUFF_FIRE + cf::BATTLE_STATUS_ANY_DEBUFF_FIRE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ARTS_GUARD:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ARTS_GUARD, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_PIERCE_ARMOUR:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_PIERCE_ARMOUR, cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_EVADE:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_EVADE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_REGENERATION:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_REGENERATION, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_HEAL_ON_HIT:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_HEAL_ON_HIT, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_PLAY_DEAD:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_PLAY_DEAD, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_BARRIER:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_BARRIER, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_CURE_DEBUFFS:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_CURE_DEBUFFS, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_STR_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_STR_UP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_STR_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_STR_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_AGI_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_AGI_UP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_AGI_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_AGI_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ETH_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ETH_UP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ETH_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ETH_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_MAX_HP_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_MAX_HP_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_PHYS_RESIST_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_PHYS_RESIST_UP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_PHYS_RESIST_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_PHYS_RESIST_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ETHER_RESIST_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ETHER_RESIST_UP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ETHER_RESIST_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ETHER_RESIST_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_SLEEP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_SLEEP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_SWAY:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_SWAY, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ARTS_SEAL:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ARTS_SEAL, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ATTACK_SPEED_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ATTACK_SPEED_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ATTACK_SPEED_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ATTACK_SPEED_UP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_ACT_FAIL:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ACT_FAIL, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_MOVE_SPEED_DOWN:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_MOVE_SPEED_DOWN, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_BIND:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_BIND, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_STATUS_8:
        holder.get()->filterBattleStatus(0x8, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_CAST_SLOW:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_CAST_SLOW, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_RECAST_SLOW:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_RECAST_SLOW, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_CAST_FAST:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_CAST_FAST, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_RECAST_FAST:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_RECAST_FAST, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_TARGET_LOCK:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_TARGET_LOCK, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_BREAK:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_BREAK, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_NO_BUFF:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_BUFF, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_NO_DEBUFF:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_ANY_DEBUFF, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_LEVEL_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_LEVEL_UP, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_AIM_AT_ONE:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_AIM_AT_ONE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_NO_LEVEL_UP:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_LEVEL_UP, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_NO_AIM_AT_ONE:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_AIM_AT_ONE, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_NO_AURA_SEAL:
        holder.get()->filterBattleStatus(cf::BATTLE_STATUS_AURA_SEAL, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_SPIKES_OFF:
    case cf::CAIActionEntry::AI_ACTION_FILTER_SPIKES_ON: {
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
                if (filterKey == cf::CAIActionEntry::AI_ACTION_FILTER_SPIKES_ON) {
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

    case cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_STATUS:
    case cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_NO_STATUS: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (!obj) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            } else if (filterKey == cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_STATUS && obj->mHeldStatusId == 0) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            } else if (filterKey == cf::CAIActionEntry::AI_ACTION_FILTER_HOLDS_NO_STATUS && obj->mHeldStatusId != 0) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_ABOVE_NORMAL:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_BELOW_NORMAL:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_NORMAL:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_HIGH:
    case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_LOW: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? getObjectActor(slot->object) : nullptr;
            if (!obj || obj->isDead()) {
                slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                continue;
            }
            switch (filterKey) {
            case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_HIGH:
                if (obj->getTensionLevel() <= TENSION_HIGH)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_ABOVE_NORMAL:
                if (obj->getTensionLevel() <= TENSION_NORMAL)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_NORMAL:
                if (obj->getTensionLevel() != TENSION_NORMAL)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_BELOW_NORMAL:
                if (obj->getTensionLevel() >= TENSION_NORMAL)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_TENSION_VERY_LOW:
                if (obj->getTensionLevel() >= TENSION_LOW)
                    slot->mMarks = slot->mMarks | cf::CfObjEnumList::MARK_REJECTED;
                break;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_UNTARGETED:
        holder.get()->filterUntargeted(mOwner->getObjectId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_OWNER:
        holder.get()->filterTargeting(mOwner->getObjectId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_ELSEWHERE:
        holder.get()->filterFreeOpponents(mOwner->getObjectId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_1:
    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_2:
    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_3:
    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_4:
    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_5:
    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_6:
    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_7:
    case cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_8: {
        if (findPcByDataId(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_1 + 1) != nullptr) {
            cf::CfObjectActor* actor = findPcByDataId(filterKey - cf::CAIActionEntry::AI_ACTION_FILTER_AIMS_AT_PC_1 + 1);
            holder.get()->filterTargeting(actor->getObjectId(), 0);
        } else {
            aiListClear(holder.get());
        }
        break;
    }

    default:
        break;
    }

    if (target >= cf::CAIActionEntry::AI_ACTION_TARGET_WHOLE_OWN_SIDE &&
        target <= cf::CAIActionEntry::AI_ACTION_TARGET_ALL_OPPONENTS) {
        if (holder.get()->mObjList.mCount != countBefore) {
            return 0;
        }
    }
    if (holder.get()->mObjList.mCount != 0)
        result = holder.get()->findFirstUnmarkedId();
    return result;
}



void cf::CAIAction::clearHoldFlags() {
    ring.mFlags &= ~(cf::CAIActionRing::RING_STOPPED | cf::CAIActionRing::RING_NO_NEW_ACTIONS);
}

void cf::CAIAction::rebootAction() {
    ring.mFlags |= cf::CAIActionRing::RING_NO_NEW_ACTIONS;
    ring.queue.clear();
    std::memset(&mCurrentAction, 0, 0x20);
    if (!mOwner->hasActorStatus(cf::ACTOR_STATE_IDLE) && !mOwner->hasActorStatus(cf::ACTOR_STATE_DEFEATED) &&
        !mOwner->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN))
        mOwner->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
    cf::CfObjectActor* obj = getObjectActor(findObjectById(mOwner->getTargetId()));
    if (obj == mOwner || mOwner->isSameSide(obj))
        mOwner->setTargetId(0);
}

// Takes over the name and the actions of a table entry (name-guess).
inline void cf::CAIAction::installEntry(const cf::CAIActionTableEntry* entry) {
    char name[0x11];
    std::memcpy(name, entry->name, 0x10);
    name[0x10] = 0;
    mTableName = name;
    const cf::CAIActionSubEntry* s = entry->actions;
    for (int j = 0; j < entry->actionCount; j++) {
        storeEntry(j, s->mSet, s->mTargetFilter, s->mTarget, s->mCheckFilter, s->mCheckTarget, s->mCond1, s->mCondValue1, s->mCond2, s->mCondValue2,
                   s->mType, s->mRate, 0);
        s++;
    }
}

// Puts the actions of an entry of the AI table (gAIActionTable, little-endian, hence aiSwap16) into the action table.
// With `kind` 0 it takes the entry of the owner among those of its kind ('p' for a party member, 'e' for an enemy), or
// entry 0 of the common ones ('c') when there is none; otherwise the entry `ownerId` of that kind.
void cf::CAIAction::installTable(u32 kind, u32 ownerId) {
    cf::CAIActionTable* table = gAIActionTable;
    u16 count = aiSwap16(table->count);
    const cf::CAIActionTableEntry* p;
    const cf::CAIActionTableEntry* e = table->entries;

    if (kind == 0) {
        u32 flags = mOwner->mKindFlags;
        if (flags & cf::CfObject::KIND_PC)
            kind = 'p';
        else if (flags & cf::CfObject::KIND_ENE)
            kind = 'e';
        if (kind != 0) {
            resetEntries();
            for (int k = 0; k < count; k++) {
                u16 id = aiSwap16(e->ownerId);
                if (e->kind == kind && id == mOwner->mDataIndex) {
                    installEntry(e);
                    return;
                }
                e = e->next();
            }
        }
        kind = 'c';
        ownerId = 0;
    }

    p = table->entries;
    for (int k = 0; k < count; k++) {
        u16 id = aiSwap16(p->ownerId);
        if (p->kind == kind && id == ownerId) {
            installEntry(p);
            return;
        }
        p = p->next();
    }
}
