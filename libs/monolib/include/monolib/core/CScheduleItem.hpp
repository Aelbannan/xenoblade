#pragma once

#include <types.h>
#include "monolib/effect/EffectNode.hpp"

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

// Effect-object state word at +0x1c (PPC bitfields allocate from the MSB).
struct EffObjFlags {
    u16 mAlive:1;     // 0x8000
    u16 mActive:1;    // 0x4000
    u16 mBit13:1;     // 0x2000
    u16 mSigned:1;    // 0x1000 arg7 >= 0
    u16 mEmitType:1;  // 0x0800 emitter type 0x10..0x14 (direct-priority path)
    u16 mBit10:1;     // 0x0400
    u16 mSelect:2;    // 0x0300 blob +0x08
    u16 mBlob0E:1;    // 0x0080 blob +0x0e
    u16 mBlob0F:1;    // 0x0040 blob +0x0f
    u16 mTypeSet:1;   // 0x0020 type 4..7 / 0xc
    u16 mLow:5;
};

// Effect object (pool at lbl_eu_80661728, stride 0x22C), looked up via
// SchedFx_FetchByHandle(handle).
struct CEffectObj {
    u8 _pad00[0x14];
    f32 mFrameDelta; // 0x14: name-guess: frame fraction passed to the node-chain step
    u8 _pad18[4];    // 0x18
    EffObjFlags mObjFlags; // 0x1C
    s16 mPoolSlot;  // 0x1E pool index of the claimed effect slot (negative = free)
    s16 mField20;   // 0x20: parent slot handle
    EffectNode mNodeHead; // 0x24: embedded node-chain head; field_0x0a is at 0x2E
    u8 _pad40[0x22C - 0x40]; // 0x40..0x22C
};

