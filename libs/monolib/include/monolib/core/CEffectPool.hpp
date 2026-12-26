#pragma once

#include <types.h>

#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/CSchedAnimItem.hpp"
#include <revolution/gx/GXTypes.h>
#include <revolution/TPL.h>
#include "monolib/math/CMat34.hpp"

struct CEffectObj;
struct CResEntry;
struct CSchedule;
struct EffectNode;
struct EffectNodeInit;
struct SchedResData;
struct ScheduleEntry;

// Fixed pool of effect-system objects, handed out as handles (the index of the object).
// T has clear(), release() and the handle mPoolIndex, negative while the object is free.
template <typename T>
struct CEffectPool {
    T* mBase;         // 0x0
    s32 mCount;       // 0x4
    s32 mActiveCount; // 0x8
    s32 mNext;        // 0xC: where the search for a free object starts

    // Places `num` objects at the arena cursor `mem` (rounded up to 32 bytes); returns the
    // cursor past them.
    u32 init(u32 mem, s32 num) {
        u32 aligned = (mem + 0x1f) & ~0x1f;
        mBase = (T*)aligned;
        mCount = num;
        mActiveCount = 0;
        mNext = 0;
        for (s32 i = 0; i < num; i++) {
            mBase[i].clear();
        }
        return aligned + num * sizeof(T);
    }

    // The next free object, cleared, or NULL when all of them are taken.
    T* claim() {
        if (mActiveCount < mCount) {
            s32 idx = mNext;
            do {
                if (mBase[idx].mPoolIndex < 0) {
                    mBase[idx].clear();
                    mBase[idx].mPoolIndex = idx;
                    mNext = (idx + 1) % mCount;
                    mActiveCount++;
                    return &mBase[idx];
                }
                idx = (idx + 1) % mCount;
            } while (idx != mNext);
        }
        return nullptr;
    }

    void release(s32 index) {
        if (index < 0) {
            return;
        }
        if (mCount > index) {
            mNext = index;
            mBase[index].release();
            if (mActiveCount > 0) {
                mActiveCount--;
            }
        }
    }

    bool isValid(s32 index) const { return index >= 0 && index < mCount; }
};

// Draw list, rebuilt every frame: one group per schedule, in drawing order, each with its
// effect objects sorted by priority.
struct CEffectDrawNode {
    CEffectDrawNode* mNext; // 0x00
    s32 mPriority;          // 0x04
    CEffectObj* mObj;       // 0x08
};

struct CEffectDrawGroup {
    CEffectDrawGroup* mNext; // 0x00
    CEffectDrawNode* mNodes; // 0x04
    f32 mDistance;           // 0x08: from the camera; the far groups of one layer come first
    CSchedule* mSchedule;    // 0x0C: NULL = unused
    u16 mScreenCount;        // 0x10: objects drawn in screen space (EffObjFlags::mScreenSpace)
};

// First group of the draw list.
extern CEffectDrawGroup* sEffectDrawList;

void EffDrawList_Alloc(u32 count);
void EffDrawList_Free();
// Empties the list and its arrays.
void EffDrawList_Clear();
// Empties the list only.
void EffDrawList_Reset();
void EffDrawList_Add(CSchedule* sched, s32 priority, CEffectObj* obj, f32 distance);

// Effect resources.
u32 SchedRes_AllocEntries(u32 mem, u32 count);
s32 SchedRes_FindOrClaim(SchedResData* key);
s32 SchedRes_ReleaseEntries(SchedResData* key);
// Finds schedule `index` of the resource `key`.
s32 SchedRes_FindEntryValue(CResEntry** outEntry, ScheduleEntry** outValue, SchedResData* key, u32 index);

// Schedule items.
u32 SchedItem_AllocPool(u32 mem, s32 count);
s16 SchedItem_ClaimFree(ScheduleEntry* entries, const ScheduleEntry* data, CSchedule* owner);
void SchedItem_ReleaseHandle(s16 handle);
CScheduleItem* SchedItem_FetchByHandle(s16 handle);

// Effect objects.
u32 SchedFx_AllocPool(u32 mem, s32 count);
s32 SchedFx_ClaimConstruct(ScheduleEntry* entries, CItemEntry* entry, CSchedule* sched, s32 slot, u8 index);
void SchedFx_ReleaseHandle(s16 handle);
CEffectObj* SchedFx_FetchByHandle(s16 handle);
u32 SchedFx_CountActive();
u32 SchedFx_CountTotal();

// What the draw functions of a node work on.
struct RenderNode {
    ml::CMat34 mtx; // 0x00
    GXColor col;    // 0x30
};

// Effect nodes.
u32 SchedNode_AllocPool(u32 mem, s32 count);
s32 SchedNode_ClaimActivate(const EffectNodeInit* src);
void SchedNode_ReleaseHandle(s16 handle);
EffectNode* SchedNode_FetchByIndex(s32 index);
u32 SchedNode_CountTotal();
RenderNode* SchedNode_FetchRenderNode(s32 index);

// Forgets which textures are loaded.
void SchedTex_ClearCache();

// Result of CSchedAnimColor::getTintedColor.
extern GXColor sSchedScratch;
