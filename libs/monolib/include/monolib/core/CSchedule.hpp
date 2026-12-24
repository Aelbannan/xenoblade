#pragma once

#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include <types.h>
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "monolib/effect/EffResType.hpp"

class CScn;
struct CSchedule;
struct CScheduleChild;
struct ScheduleEntry;
struct CResEntry;

// CSchedule::field_0x00 state bits.
struct CScheduleFlags {
    u16 b15 : 1; // 0x8000: running (cleared when the schedule retires)
    u16 b14 : 1; // 0x4000
    u16 b13 : 1; // 0x2000: has translation
    u16 b12 : 1; // 0x1000: has rotation
    u16 b11 : 1; // 0x0800: has scale
    u16 b10 : 1; // 0x0400: destroy request (Init flags_a)
    u16 b9 : 1;  // 0x0200: Init flags_b
    u16 b8 : 1;  // 0x0100: paused
    u16 b7 : 1;  // 0x0080: hidden (effect render passes split on it)
    u16 b6 : 1;  // 0x0040: set by CSchedAnimItem::ResolveElem on a 0xFF channel byte
    u16 : 6;
};

// Schedule table of the effect resource: one entry per item, ended by a lifetime of
// 0xFFFF. The offsets count from the start of the table; the first one also leads to
// the data every item of the schedule shares.
struct ScheduleEntry {
    EffResU16 mLifetime; // 0x00: frames (0 = unlimited)
    EffResU16 mOffset;   // 0x02: item data (0 = none)
};

// Interface of the objects that belong to a CSchedule; ~CSchedule calls OnScheduleDelete(this) on
// each of them. cf::CREvtEffect and cf::CREvtModelObj have it as a private base.
struct CScheduleChild {
    virtual ~CScheduleChild() {}
    virtual void OnScheduleDelete(CSchedule* pSchedule) = 0;
};

// A running effect: the items of one schedule of an effect resource.
struct CSchedule {
    CScheduleFlags field_0x00; // 0x00: packed flags built from init params
    ScheduleEntry* mEntries; // 0x04: pointer to ScheduleEntry array
    u8* field_0x08;          // 0x08
    CResEntry* mResource;    // 0x0c: resource the entries come from
    CScn* mScene;            // 0x10 owning scene
    IEffectAct* field_0x14;  // 0x14 effect-act position source (null: use field_0x1c)
    IEffectAct* field_0x18;  // 0x18 secondary effect-act tag (cleared with field_0x14)
    ml::CVec3 mPos;          // 0x1c translation (CfObjectEff setMoveTargetVec)
    ml::CVec3 mRot;          // 0x28 Euler rotation (CfObjectEff setRotVec)
    ml::CVec3 mScale;        // 0x34 scale (CfObjectEff setObjScale)
    ml::CCol4 mColor;        // 0x40 RGBA tint (setChildV40__)
    float field_0x50;        // 0x50
    float field_0x54;        // 0x54
    u8 field_0x58;           // 0x58
    u8 mChannel;             // 0x59 effect channel (1-based; 0 = none)
    u32 field_0x5c;          // 0x5c
    ml::CMat34 mMatrix;      // 0x60: transform matrix (identity by default)
    float field_0x90;        // 0x90
    float field_0x94;        // 0x94
    s16 mHandles[32];        // 0x98: resolved handles (initialized to -1)
    u8 mEntryCount;          // 0xd8: entry count
    s8 field_0xd9;           // 0xd9: active-item count for the last step
    CScheduleChild* mChildren[4]; // 0xdc: child objects with virtual destructors

    CSchedule();
    virtual ~CSchedule();
    int Init(ScheduleEntry* entries, u8* data, CResEntry* resource, unsigned int flags_a, unsigned int flags_b, CScn* scene);
    int RebuildHandles();
    u32 GetField5C() const; // out of line in code_804CC2B8
    bool HasScale() const { return field_0x00.b11; }
    const ml::CVec3* getScale() const { return &mScale; }
    bool isRestarting() const { return field_0x00.b6; }
    void ReleaseHandles();
    void Update(f32 dt);
    void StepEntries(f32 delta);
    void FeedTargetDist();
    // Release the effect objects of every resolved item.
    void ReleaseAllItems();
    // Clear the running bit and drop the schedule from both schedule lists.
    void Retire();
    // Set the fixed-timestep accumulator/interval (ignored when either is 0).
    void SetStepIntervals(f32 accumulator, f32 interval);
    // Name of the resource node bound to this schedule's entry table.
    const char* FindName();
    // Register / unregister a child in the four child slots.
    void AttachChild(CScheduleChild* child);
    void DetachChild(CScheduleChild* child);
};
