// Translation unit: monolib/src/core/CSchedule
// CSchedule manages a list of schedule entries, resolving each to a handle.

#include "monolib/core/CSchedule.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include <string.h>

// CSchedule::CSchedule()
CSchedule::CSchedule() {
    mEntries = nullptr;
    field_0x08 = nullptr;
    mResource = nullptr;
    mScene = nullptr;
    mEntryCount = 0;
    for (int i = 0; i < 32; i++) {
        mHandles[i] = -1;
    }
}

// Release resolved handles (inlined into ~CSchedule).
inline void CSchedule::ReleaseHandles() {
    if (mEntryCount > 0) {
        for (int i = 0; i < 0x20; i++) {
            if (mHandles[i] >= 0) {
                SchedItem_ReleaseHandle(mHandles[i]);
                mHandles[i] = -1;
            }
        }
        mEntryCount = 0;
    }
}

// CSchedule::~CSchedule()
CSchedule::~CSchedule() {
    if (mEntries != nullptr) {
        // Notify each registered child
        for (u32 i = 0; i < 4; i++) {
            CScheduleChild* child = mChildren[i];
            if (child != nullptr) {
                child->OnScheduleDelete(this);
            }
        }
        ReleaseHandles();
        mEntries = nullptr;
        field_0x08 = nullptr;
        mResource = nullptr;
        mScene = nullptr;
        mEntryCount = 0;
    }
}

// CSchedule::Sched_Init()
// Full initialization: sets up all fields and resolves schedule entries.
int CSchedule::Init(ScheduleEntry* entries, u8* data, CResEntry* resource, unsigned int flags_a, unsigned int flags_b, CScn* scene) {
    if (entries == nullptr) return 0;
    if (data == nullptr) return 0;

    mEntries = entries;
    field_0x08 = data;

    CScheduleFlags flags = {0};
    flags.b15 = 1;
    flags.b14 = 1;
    flags.b10 = flags_a;
    flags.b9 = flags_b;
    field_0x00 = flags;
    mResource = resource;
    mScene = scene;
    field_0x14 = NULL;
    field_0x18 = NULL;

    field_0x50 = 1.0f;
    field_0x54 = 0.0f;
    mPos.set(0.0f, 0.0f, 0.0f);
    mRot.set(0.0f, 0.0f, 0.0f);
    mScale.set(1.0f, 1.0f, 1.0f);
    mColor.a = 1.0f;
    mColor.b = 1.0f;
    mColor.g = 1.0f;
    mColor.r = 1.0f;

    // Copy identity matrix
    mMatrix = ml::CMat34::identity;

    field_0x90 = 0.0f;
    field_0x94 = 1.0f;

    field_0x58 = 0x40;
    mChannel = 0;
    field_0x5c = 0;

    for (int i = 0; i < 32; i++) {
        mHandles[i] = -1;
    }
    memset(mChildren, 0, sizeof(mChildren));

    mEntryCount = 0;
    field_0xd9 = 0;

    return RebuildHandles();
}

// CSchedule::Sched_RebuildHandles()
int CSchedule::RebuildHandles() {
    mEntryCount = 0;
    ScheduleEntry* entry = mEntries;
    s16 count = 0;
    while (entry->mLifetime != 0xFFFF) {
        // No more room -> bail out success (converges on the post-loop return 1).
        if (count >= 0x20) break;
        if (entry->mOffset == 0 || entry->mOffset >= 0xFFFF) {
            return 0;
        }
        s16 handle = SchedItem_ClaimFree(mEntries, entry, this);
        if (handle < 0) {
            return 0;
        }
        mHandles[(u32)count] = handle;
        count++;
        entry++;
        mEntryCount++;
    }
    return 1;
}

// ---------------------------------------------------------------------------
// Second half of the CSchedule TU (retail 0x804E7B78..0x804E87D0, formerly
// split out as code_804E36DC): Init above and Update below share one .sdata2
// literal pool.
//
// CSchedule runtime (update/step/draw/distance/child management) plus the
// CScheduleItem pool element methods (setup, entry loading, slot update).
// CSchedule layout: see monolib/core/CSchedule.hpp. CScheduleItem layout:
// see CScheduleItem.hpp.

#include <types.h>
#include <decomp.h>
#include <revolution/MTX.h>
#include "monolib/core/CSchedule.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/code_804E36DC.hpp"


// ---------------------------------------------------------------------------
// CSchedule methods
// ---------------------------------------------------------------------------

// main update: transform flags, fixed-timestep stepping.
void CSchedule::Update(f32 dt) {
    if (field_0x00.b8) {
        return;
    }

    f32 step = dt * field_0x50 * mScene->getFrameDelta();

    u32 hasTranslation =
        (0.0f != mPos.x) || (0.0f != mPos.y) || (0.0f != mPos.z);
    field_0x00.b13 = hasTranslation;

    u32 hasRotation =
        (0.0f != mRot.x) || (0.0f != mRot.y) || (0.0f != mRot.z);
    field_0x00.b12 = hasRotation;

    u32 hasScale =
        (mScale.x != 1.0f) || (mScale.y != 1.0f) || (mScale.z != 1.0f);
    field_0x00.b11 = hasScale;

    if (field_0x00.b13 || field_0x00.b12 || field_0x00.b11) {
        CERotEulerXYZ(&mMatrix, mRot);
        mMatrix.m[0][3] += mPos.x;
        mMatrix.m[1][3] += mPos.y;
        mMatrix.m[2][3] += mPos.z;
    } else {
        mMatrix = ml::CMat34::identity;
    }

    if (mEntryCount == 0) {
        field_0x90 = 0.0f;
        field_0x94 = 1.0f;
        return;
    }

    if (field_0x90) {
        int j;
        s32 i;
        s32 numer;
        s32 denom = (s32)field_0x94;
        numer = (s32)(step + field_0x90);
        s32 count = numer / denom;
        s32 rem = numer - count * denom;
        step = (f32)rem;
        if (step <= 0) {
            step = (f32)denom;
            count--;
        }
        for (i = 0; i < count; i++) {
            StepEntries((f32)denom);
            if (mEntryCount != 0) {
                s16* h = (s16*)this;
                for (j = 0; j < 32; j++, h++) {
                    CScheduleItem* item = SchedItem_FetchByHandle(h[76]);
                    if (item != NULL) {
                        item->ReleaseObjects();
                    }
                }
            }
        }
        field_0x90 = 0.0f;
        field_0x94 = 1.0f;
    }

    StepEntries(step);
}

// step all resolved entries once; retire when none remain active.
void CSchedule::StepEntries(f32 delta) {
    if (mEntryCount == 0) {
        return;
    }
    field_0xd9 = 0;
    for (int i = 0; i < 32; i++) {
        CScheduleItem* item = SchedItem_FetchByHandle(mHandles[i]);
        if (item != NULL) {
            if (item->TickLifetime(field_0x54, delta, mEntries, this) != 0) {
                field_0xd9++;
            }
        }
    }
    if (field_0xd9 <= 0) {
        field_0x00.b15 = 0;
        ReleaseHandles();
    }
    field_0x54 += delta;
}

// emit/update every resolved item.
void CSchedule::ReleaseAllItems() {
    if (mEntryCount == 0) {
        return;
    }
    for (int i = 0; i < 32; i++) {
        CScheduleItem* item = SchedItem_FetchByHandle(mHandles[i]);
        if (item != NULL) {
            item->ReleaseObjects();
        }
    }
}

// compute distance to the schedule target and feed it to items.
void CSchedule::FeedTargetDist() {
    if (mEntryCount == 0) {
        return;
    }
    f32 dist;
    if (field_0x14 != 0) {
        const ml::CVec3* pos = field_0x14->EffectActNw4rGetPrevPos();
        const CScnItemCamera* camera = mScene->findCamera(-1);
        ml::CVec3 diff = camera->mTransform.mPrevPos - *pos;
        dist = diff.length();
    } else {
        const CScnItemCamera* camera = mScene->findCamera(-1);
        ml::CVec3 diff = camera->mTransform.mPrevPos - mPos;
        dist = diff.length();
    }
    for (int i = 0; i < 32; i++) {
        CScheduleItem* item = SchedItem_FetchByHandle(mHandles[i]);
        if (item != NULL) {
            item->FeedDistance(dist, this);
        }
    }
}

// clear the retired flag and notify listeners.
void CSchedule::Retire() {
    field_0x00.b15 = 0;
    SchedList_DropBoth(this);
}

// set the fixed-timestep accumulator/interval (non-zero only).
void CSchedule::SetStepIntervals(f32 accumulator, f32 interval) {
    if (!accumulator) {
        return;
    }
    if (!interval) {
        return;
    }
    field_0x90 = accumulator;
    field_0x94 = interval;
}

// name of the bound resource node.
const char* CSchedule::FindName() {
    return SchedRes_FindValueByKey(mResource, mEntries);
}

// register a child in the first free child slot.
void CSchedule::AttachChild(CScheduleChild* child) {
    for (int i = 0; i < 4; i++) {
        if (mChildren[i] == NULL) {
            mChildren[i] = child;
            return;
        }
    }
}

// unregister a child.
void CSchedule::DetachChild(CScheduleChild* child) {
    for (int i = 0; i < 4; i++) {
        if (mChildren[i] == child) {
            mChildren[i] = NULL;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// CScheduleItem methods
// ---------------------------------------------------------------------------

// initialize a pool item (all slots closed).
void CScheduleItem::ClearSlots() {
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

// release every slot and clear the item.
void CScheduleItem::ReleaseSlots() {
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

// bind an entry blob slice to the item.
int CScheduleItem::InitFromData(u8* base, const ScheduleEntry* data, CSchedule* owner) {
    mLifetime = data->mLifetime;
    u16 offset = data->mOffset;
    u8* entryData = (offset != 0) ? base + offset : NULL;
    mEntryData = entryData;
    mOwner = owner;
    if (entryData == NULL) {
        return 0;
    }
    return 1;
}

// per-frame item step used by CSchedule::StepEntries.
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


// load the entry blob into slots (once).
void CScheduleItem::LoadSlots(ScheduleEntry* entries, CSchedule* sched) {
    s16 slotVal;
    s16 count = 0;
    CItemEntry* entry = (CItemEntry*)mEntryData;
    while (entry->mType != 0x4000) {
        if (entry->mSlotIndex >= 0) {
            if (entry->mSlotIndex < 32) {
                slotVal = mSlots[entry->mSlotIndex];
            } else {
                slotVal = -1;
            }
        } else {
            slotVal = -1;
        }
        s16 handle = SchedFx_ClaimConstruct(entries, entry, sched, slotVal, count & 0xFF);
        mSlots[(u32)count] = handle;
        if (mSlots[(u32)count] >= 0) {
            if (entry->mSlotIndex >= 0) {
                CEffectObj* obj = SchedFx_FetchByHandle(slotVal);
                if (obj != NULL) {
                    obj = SchedFx_FetchByHandle(slotVal);
                    obj->mObjFlags.mBit13 = 1;
                }
            }
            count++;
        }
        entry = (CItemEntry*)((u8*)entry + 0x16);
    }
    mCount = (u8)count;
}

// Is the handle still the parent of an object in one of the slots?
inline bool CScheduleItem::IsReferenced(const s16& handle) const {
    for (int j = 0; j < mCount; j++) {
        CEffectObj* other = SchedFx_FetchByHandle(mSlots[j]);
        if (other != NULL && handle == other->mField20) {
            return true;
        }
    }
    return false;
}

// advance all slots; drop finished objects.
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

// emit/update all slot objects (two passes).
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

// feed distance feedback into renderable slot objects.
void CScheduleItem::FeedDistance(f32 delta, CSchedule* sched) {
    if (mCount == 0) {
        return;
    }
    CEffectObj* obj;
    for (int i = 0; i < 32; i++) {
        obj = SchedFx_FetchByHandle(mSlots[i]);
        if (obj != NULL && obj->mNodeHead.mCount > 0) {
            SchedElem_ClaimNode(sched, obj->EffObj_GetPriority(), obj, delta);
        }
    }
}
