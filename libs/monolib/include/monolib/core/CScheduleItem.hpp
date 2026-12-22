#pragma once

#include <types.h>
#include "monolib/effect/EffectNode.hpp"

struct CEffectObj; // effect object (monolib/effect/CEffectObj.hpp)

// Forward declarations
struct CSchedule;
struct ScheduleEntry;
struct CScheduleEntryData;

// Pool-managed schedule item (0x58 bytes, pool at lbl_eu_80661718, stride 0x58).
// Allocated/looked up via handles through SchedItem_FetchByHandle.
struct CScheduleItem {
    u8* mEntryData;   // 0x00: pointer to entry blob (NULL when free)
    u8 mFlags;        // 0x04: bit 0x80 = entries loaded
    u8 _pad05;        // 0x05
    u16 mLifetime;    // 0x06: frame lifetime limit (0 = unlimited)
    s16 mSlots[32];   // 0x08: effect object handles
    u8 mCount;        // 0x48: number of active slots
    u8 _pad49[3];     // 0x49
    CSchedule* mOwner;  // 0x4C: owning CSchedule
    s16 mPoolIndex;   // 0x50: index in the pool (-1 = free)
    u8 _pad52[6];     // 0x52
    void LoadSlots(ScheduleEntry* entries, CSchedule* sched);
    void StepSlots(f32 delta);
    // True when a live slot object has the given handle as its parent.
    inline bool IsReferenced(const s16& handle) const;
    int TickLifetime(f32 time, f32 delta, ScheduleEntry* entries, CSchedule* sched);
    void FeedDistance(f32 delta, CSchedule* sched);
    void ClearSlots();
    void ReleaseSlots();
    int InitFromData(u8* base, const CScheduleEntryData* data, CSchedule* owner);
    void ReleaseObjects();
};                  // size 0x58

// Entry blob header: {lifetime, offset} pairs resolved by schedInitItemFromData.
struct CScheduleEntryData {
    u16 mLifetime; // 0x00
    u16 mOffset;   // 0x02: offset into entry blob (0 = none)
};

// One 0x16-byte entry inside an item entry blob. Terminator: mType == 0x4000.
struct CItemEntry {
    s16 mType;      // 0x00
    u8 _pad02[8];   // 0x02
    s16 mSlotIndex; // 0x0A: referenced slot index (negative = none)
    u8 _pad0C[0x0A]; // 0x0C
};                  // size 0x16

