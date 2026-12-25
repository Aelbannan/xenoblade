// CScheduleItem, one item of a running effect: the effect objects it started. Taken for a file
// of its own: CSchedule calls TickLifetime and FeedDistance, which the compiler would inline within one file.

#include "monolib/core/CSchedule.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/ScheduleList.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/code_804DB938.hpp"

void CScheduleItem::clear() {
    mEntryData = NULL;
    mOwner = NULL;
    mFlags = 0;
    mLifetime = 0;
    mCount = 0;
    mPoolIndex = -1;
    for (int i = 0; i < 32; i++) {
        mSlots[i] = -1;
    }
}

void CScheduleItem::release() {
    for (int i = 0; i < 32; i++) {
        SchedFx_ReleaseHandle(mSlots[i]);
        mSlots[i] = -1;
    }
    mEntryData = NULL;
    mOwner = NULL;
    mFlags = 0;
    mLifetime = 0;
    mPoolIndex = -1;
    mCount = 0;
}

int CScheduleItem::InitFromData(ScheduleEntry* entries, const ScheduleEntry* data, CSchedule* owner) {
    mLifetime = data->mLifetime;
    u16 offset = data->mOffset;
    CItemEntry* entryData = (offset != 0) ? (CItemEntry*)((u8*)entries + offset) : NULL;
    mEntryData = entryData;
    mOwner = owner;
    if (entryData == NULL) {
        return 0;
    }
    return 1;
}

int CScheduleItem::TickLifetime(f32 time, f32 delta, ScheduleEntry* entries, CSchedule* sched) {
    if (!((mFlags >> 7) & 1)) {
        LoadSlots(entries, sched);
        mFlags |= 0x80;
    }
    if (mLifetime != 0) {
        if (time < (f32)mLifetime) {
            return 1;
        }
    }
    StepSlots(delta);
    return mCount != 0;
}

void CScheduleItem::LoadSlots(ScheduleEntry* entries, CSchedule* sched) {
    s16 slotVal;
    s16 count = 0;
    CItemEntry* entry = mEntryData;
    while (entry->mStartFrame != 0x4000) {
        if (entry->mParentIndex >= 0) {
            if (entry->mParentIndex < 32) {
                slotVal = mSlots[entry->mParentIndex];
            } else {
                slotVal = -1;
            }
        } else {
            slotVal = -1;
        }
        s16 handle = SchedFx_ClaimConstruct(entries, entry, sched, slotVal, count & 0xFF);
        mSlots[(u32)count] = handle;
        if (mSlots[(u32)count] >= 0) {
            if (entry->mParentIndex >= 0) {
                CEffectObj* obj = SchedFx_FetchByHandle(slotVal);
                if (obj != NULL) {
                    obj = SchedFx_FetchByHandle(slotVal);
                    obj->mObjFlags.mBit13 = 1;
                }
            }
            count++;
        }
        entry++;
    }
    mCount = (u8)count;
}

// Is the handle still the parent of an object in one of the slots?
inline bool CScheduleItem::IsReferenced(const s16& handle) const {
    for (int j = 0; j < mCount; j++) {
        CEffectObj* other = SchedFx_FetchByHandle(mSlots[j]);
        if (other != NULL && handle == other->mParentHandle) {
            return true;
        }
    }
    return false;
}

// An object that has run out stays while another one spawns from its nodes.
void CScheduleItem::StepSlots(f32 delta) {
    if (mCount == 0) {
        return;
    }
    for (int i = 0; i < 32; i++) {
        CEffectObj* obj = SchedFx_FetchByHandle(mSlots[i]);
        if (obj != NULL) {
            if (!obj->mObjFlags.mAlive) {
                if (!IsReferenced(mSlots[i])) {
                    SchedFx_ReleaseHandle(mSlots[i]);
                    mSlots[i] = -1;
                    if (mCount != 0) {
                        mCount--;
                    }
                }
            } else {
                obj->EffObj_Update(delta);
            }
        }
    }
    for (int i = 0; i < 32; i++) {
        CEffectObj* obj = SchedFx_FetchByHandle(mSlots[i]);
        if (obj != NULL) {
            obj->EffSys_AdvanceChain();
        }
    }
}

void CScheduleItem::ReleaseObjects() {
    if (mCount == 0) {
        return;
    }
    for (int i = 0; i < 32; i++) {
        CEffectObj* obj = SchedFx_FetchByHandle(mSlots[i]);
        if (obj != NULL) {
            obj->EffFrame_Update();
        }
    }
    for (int i = 0; i < 32; i++) {
        CEffectObj* obj = SchedFx_FetchByHandle(mSlots[i]);
        if (obj != NULL) {
            obj->EffObj_StepNode();
        }
    }
}

void CScheduleItem::FeedDistance(f32 delta, CSchedule* sched) {
    if (mCount == 0) {
        return;
    }
    CEffectObj* obj;
    for (int i = 0; i < 32; i++) {
        obj = SchedFx_FetchByHandle(mSlots[i]);
        if (obj != NULL && obj->mNodeHead.mCount > 0) {
            EffDrawList_Add(sched, obj->EffObj_GetPriority(), obj, delta);
        }
    }
}
