#pragma once

#include <types.h>

#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/CSchedAnimItem.hpp"
#include <revolution/gx/GXTypes.h>
#include <revolution/TPL.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

namespace ml {
struct CCol4;
}

// Schedule item pool (sScheduleItemPool, 0x10 bytes in .bss).
struct CScheduleItemPool {
    CScheduleItem* base; // 0x0: item array (stride 0x58)
    s32 count;           // 0x4
    s32 freeCount;       // 0x8
    s32 lastHandle;      // 0xC

    // Places `num` items at the arena cursor `mem` (rounded up to 32) and resets each;
    // returns the cursor past them.
    u32 init(u32 mem, s32 num) {
        u32 aligned = (mem + 0x1f) & ~0x1f;
        base = (CScheduleItem*)aligned;
        count = num;
        freeCount = 0;
        lastHandle = 0;
        for (s32 i = 0; i < num; i++) {
            base[i].ClearSlots();
        }
        return aligned + num * sizeof(CScheduleItem);
    }

    // Claim the first free item of the ring, starting at the most recently
    // released handle: clear its slots, stamp its pool index and move the
    // cursor past it. NULL when the pool is full or every slot is taken.
    CScheduleItem* claim() {
        if (freeCount < count) {
            s32 idx = lastHandle;
            do {
                if (base[idx].mPoolIndex < 0) {
                    base[idx].ClearSlots();
                    base[idx].mPoolIndex = idx;
                    lastHandle = (idx + 1) % count;
                    freeCount++;
                    return &base[idx];
                }
                idx = (idx + 1) % count;
            } while (idx != lastHandle);
        }
        return NULL;
    }
};

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" CScheduleItemPool sScheduleItemPool;
// (schedReleaseItemSlots is now CScheduleItem::ReleaseSlots; stale decl retired.)

// Effect-node pool allocator defined in this TU. The effect startup code in
// code_804C8718.cpp includes this header instead of redeclaring it locally.
u32 SchedNode_AllocPool(u32 mem, s32 count);

// Scratch colour returned by CSchedAnimColor::TintColor ([.sbss], defined in
// code_804DEDA8.cpp with the effect work areas).
extern GXColor sSchedScratch;

// Per-node render record (0x34 bytes; spEffectNodeWork holds one per effect
// node): the node's position matrix and its RGBA colour, read by the
// quad-render functions (EffFxRenderSceneQuad / EffFxRenderChainStrip).
struct RenderNode {
    ml::CMat34 mtx; // 0x00..0x2f
    GXColor col;    // 0x30
};
RenderNode* SchedNode_FetchSlotPtr(s32 arg);

// Schedule resource / item / effect-object pools (code_804DEDA8.cpp).
struct CResEntry;
struct CItemEntry;
struct ScheduleEntry;
struct EffSrc3; // effect spawn source (defined in effect/code_804CC2B8.cpp)
class CScn;
class IEffectAct;
void SchedElem_ClaimNode(CSchedule* sched, s32 prio, CEffectObj* obj, f32 delta);
u32 SchedFx_AllocPool(u32 mem, s32 count);
s32 SchedFx_ClaimConstruct(ScheduleEntry* entries, CItemEntry* entry, CSchedule* sched, s32 slot, u8 index);
u32 SchedItem_AllocPool(u32 mem, s32 count);
s32 SchedNode_ClaimActivate(const EffSrc3* src);
// Effect-node activator run on every claimed pool node (effect/code_804CC2B8.cpp).
struct EffectScene;
void EffFxInitSceneFromSrc(EffectScene* out, const EffSrc3* src);
u32 SchedRes_AllocEntries(u32 mem, u32 count);
void SchedRes_AllocElemTables(u32 count);
// Release the arrays SchedRes_AllocElemTables allocated (dtk placeholder name __dt__804DF744).
void SchedRes_FreeElemTables();
TPLHeader* SchedRes_EntryByIndex(CResEntry* lookup, int index);
s32 SchedRes_FindEntryValue(CResEntry** outEntry, ScheduleEntry** outValue, void* key, u32 index);
s32 SchedRes_FindOrClaim(void* key);
const char* SchedRes_FindValueByKey(CResEntry* lookup, ScheduleEntry* key);
s32 SchedRes_ReleaseEntries(void* key);
IEffectAct* SchedRes_ResetAnimViaTable(CResEntry* lookup, CScn* scene, int index);
void SchedTexLoadCached(CResEntry* res, s32 index, GXTexMapID texMap, GXTexWrapMode wrapMode);
