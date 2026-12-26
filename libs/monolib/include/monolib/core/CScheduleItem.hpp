#pragma once

#include <types.h>
#include "monolib/effect/EffectNode.hpp"
#include "monolib/effect/EffResType.hpp"

struct CEffectObj; // effect object (monolib/effect/CEffectObj.hpp)

struct CSchedule;
struct ScheduleEntry;

// Effect object of an item. The offsets count from the schedule table.
struct CItemEntry {
    s16 mStartFrame;           // 0x00: first spawn frame (0x4000 = end of the list)
    s16 mEndFrame;             // 0x02
    EffResU16 mEmitterOffset;  // 0x04: EffEmitterOffsets
    EffResU16 mNodeOffset;     // 0x06: EffNodeOffsets
    u8 mFollow;                // 0x08: EffObjFlags::mFollow
    u8 pad_09;                 // 0x09
    s16 mParentIndex;          // 0x0A: entry whose nodes this effect spawns from (negative = none)
    u8 pad_0C;                 // 0x0C
    u8 mPriority;              // 0x0D
    u8 mOnTop;                // 0x0E
    u8 mNoFog;                 // 0x0F: not drawn into the fog
    EffResU16 mRangeOffset;    // 0x10: EffRangeTable
    EffResU16 mFadeOffset;     // 0x12: EffFadeTable
    u8 pad_14[2];              // 0x14
};

// Item of a schedule: up to 32 effect objects that start together.
// Kept in a pool, see SchedItem_FetchByHandle.
struct CScheduleItem {
    CItemEntry* mEntryData; // 0x00: one entry per effect object (NULL when free)
    // name-guess
    enum Flag {
        FLAG_LOADED = 0x80  // LoadSlots was called
    };

    u8 mFlags;        // 0x04: Flag
    u8 pad_05;        // 0x05
    u16 mStartFrame;  // 0x06: time of the schedule from which the item is stepped
    s16 mSlots[32];   // 0x08: effect object handles
    u8 mCount;        // 0x48: number of active slots
    u8 pad_49[3];     // 0x49
    CSchedule* mOwner;  // 0x4C: owning CSchedule
    s16 mPoolIndex;   // 0x50: index in the pool (-1 = free)
    u8 pad_52[6];     // 0x52
    void LoadSlots(ScheduleEntry* entries, CSchedule* sched);
    void StepSlots(f32 delta);
    // True when a live slot object has the given handle as its parent.
    inline bool IsReferenced(const s16& handle) const;
    // Returns 0 when no effect object is left.
    int Step(f32 time, f32 delta, ScheduleEntry* entries, CSchedule* sched);
    void AddToDrawList(f32 delta, CSchedule* sched); // name-guess
    void clear();
    void release();
    int InitFromData(ScheduleEntry* entries, const ScheduleEntry* data, CSchedule* owner);
    void UpdateNodes(); // name-guess
};                  // size 0x58
