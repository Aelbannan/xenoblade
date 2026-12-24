// CSchedule, a running effect.

#include "monolib/core/CSchedule.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include <string.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/core/CResEntry.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/ScheduleList.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/code_804DB938.hpp"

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

// Releases the handles in use.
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

CSchedule::~CSchedule() {
    if (mEntries != nullptr) {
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

int CSchedule::RebuildHandles() {
    mEntryCount = 0;
    ScheduleEntry* entry = mEntries;
    s16 count = 0;
    while (entry->mLifetime != 0xFFFF) {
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
        step = (f32)(numer % denom);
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

// The schedule ends when no item is active any more.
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

void CSchedule::Retire() {
    field_0x00.b15 = 0;
    SchedList_DropBoth(this);
}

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

const char* CSchedule::FindName() {
    return mResource->findName(mEntries);
}

void CSchedule::AttachChild(CScheduleChild* child) {
    for (int i = 0; i < 4; i++) {
        if (mChildren[i] == NULL) {
            mChildren[i] = child;
            return;
        }
    }
}

void CSchedule::DetachChild(CScheduleChild* child) {
    for (int i = 0; i < 4; i++) {
        if (mChildren[i] == child) {
            mChildren[i] = NULL;
            return;
        }
    }
}
