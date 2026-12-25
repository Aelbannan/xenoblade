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
#include "monolib/core/CEffectPool.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/CERot.hpp"

CSchedule::CSchedule() {
    mEntries = nullptr;
    mData = nullptr;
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
        mData = nullptr;
        mResource = nullptr;
        mScene = nullptr;
        mEntryCount = 0;
    }
}

int CSchedule::Init(ScheduleEntry* entries, u8* data, CResEntry* resource, unsigned int autoDelete, unsigned int flag,
                    CScn* scene) {
    if (entries == nullptr) return 0;
    if (data == nullptr) return 0;

    mEntries = entries;
    mData = data;

    CScheduleFlags flags = {0};
    flags.mRunning = 1;
    flags.mVisible = 1;
    flags.mAutoDelete = autoDelete;
    flags.b9 = flag;
    mFlags = flags;
    mResource = resource;
    mScene = scene;
    mAct = nullptr;
    mTargetAct = nullptr;

    mSpeed = 1.0f;
    mTime = 0.0f;
    mPos.set(0.0f, 0.0f, 0.0f);
    mRot.set(0.0f, 0.0f, 0.0f);
    mScale.set(1.0f, 1.0f, 1.0f);
    mColor.a = 1.0f;
    mColor.b = 1.0f;
    mColor.g = 1.0f;
    mColor.r = 1.0f;

    mMatrix = ml::CMat34::identity;

    mSkipTime = 0.0f;
    mSkipStep = 1.0f;

    mPriority = PRIORITY_BY_DISTANCE;
    mChannel = 0;
    mColorChannel = COLOR_CHANNEL_ALL;

    for (int i = 0; i < 32; i++) {
        mHandles[i] = -1;
    }
    memset(mChildren, 0, sizeof(mChildren));

    mEntryCount = 0;
    mActiveCount = 0;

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
    if (mFlags.mPaused) {
        return;
    }

    f32 step = dt * mSpeed * mScene->getFrameDelta();

    u32 hasTranslation = (0.0f != mPos.x) || (0.0f != mPos.y) || (0.0f != mPos.z);
    mFlags.mHasTrans = hasTranslation;

    u32 hasRotation = (0.0f != mRot.x) || (0.0f != mRot.y) || (0.0f != mRot.z);
    mFlags.mHasRot = hasRotation;

    u32 hasScale = (mScale.x != 1.0f) || (mScale.y != 1.0f) || (mScale.z != 1.0f);
    mFlags.mHasScale = hasScale;

    if (mFlags.mHasTrans || mFlags.mHasRot || mFlags.mHasScale) {
        CERotEulerXYZ(&mMatrix, mRot);
        mMatrix.m[0][3] += mPos.x;
        mMatrix.m[1][3] += mPos.y;
        mMatrix.m[2][3] += mPos.z;
    } else {
        mMatrix = ml::CMat34::identity;
    }

    if (mEntryCount == 0) {
        mSkipTime = 0.0f;
        mSkipStep = 1.0f;
        return;
    }

    if (mSkipTime) {
        int j;
        s32 i;
        s32 numer;
        s32 denom = (s32)mSkipStep;
        numer = (s32)(step + mSkipTime);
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
                    if (item != nullptr) {
                        item->ReleaseObjects();
                    }
                }
            }
        }
        mSkipTime = 0.0f;
        mSkipStep = 1.0f;
    }

    StepEntries(step);
}

// The schedule ends when no item is active any more.
void CSchedule::StepEntries(f32 delta) {
    if (mEntryCount == 0) {
        return;
    }
    mActiveCount = 0;
    for (int i = 0; i < 32; i++) {
        CScheduleItem* item = SchedItem_FetchByHandle(mHandles[i]);
        if (item != nullptr) {
            if (item->TickLifetime(mTime, delta, mEntries, this) != 0) {
                mActiveCount++;
            }
        }
    }
    if (mActiveCount <= 0) {
        mFlags.mRunning = 0;
        ReleaseHandles();
    }
    mTime += delta;
}

void CSchedule::ReleaseAllItems() {
    if (mEntryCount == 0) {
        return;
    }
    for (int i = 0; i < 32; i++) {
        CScheduleItem* item = SchedItem_FetchByHandle(mHandles[i]);
        if (item != nullptr) {
            item->ReleaseObjects();
        }
    }
}

void CSchedule::FeedTargetDist() {
    if (mEntryCount == 0) {
        return;
    }
    f32 dist;
    if (mAct != nullptr) {
        const ml::CVec3* pos = mAct->getPos();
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
        if (item != nullptr) {
            item->FeedDistance(dist, this);
        }
    }
}

void CSchedule::Retire() {
    mFlags.mRunning = 0;
    SchedList_DropBoth(this);
}

void CSchedule::setSkip(f32 time, f32 step) {
    if (!time) {
        return;
    }
    if (!step) {
        return;
    }
    mSkipTime = time;
    mSkipStep = step;
}

const char* CSchedule::FindName() {
    return mResource->findName(mEntries);
}

void CSchedule::AttachChild(CScheduleChild* child) {
    for (int i = 0; i < 4; i++) {
        if (mChildren[i] == nullptr) {
            mChildren[i] = child;
            return;
        }
    }
}

void CSchedule::DetachChild(CScheduleChild* child) {
    for (int i = 0; i < 4; i++) {
        if (mChildren[i] == child) {
            mChildren[i] = nullptr;
            return;
        }
    }
}
