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

// CSchedule::mFlags. The names are guesses.
struct CScheduleFlags {
    u16 mRunning : 1;    // 0x8000 cleared when nothing is left to play
    u16 mVisible : 1;    // 0x4000 off: the effect is drawn with alpha 0
    u16 mHasTrans : 1;   // 0x2000
    u16 mHasRot : 1;     // 0x1000
    u16 mHasScale : 1;   // 0x0800
    u16 mAutoDelete : 1; // 0x0400 the list deletes the schedule at its end
    u16 mMainList : 1;   // 0x0200 was to go to the main list, see SchedList_RouteAddReq; never read
    u16 mPaused : 1;     // 0x0100
    u16 mOnTop : 1;      // 0x0080 drawn in the last pass, over the scene
    u16 mStopped : 1;    // 0x0040 a curve of the effect has asked for its end: no more nodes, and those there end
    u16 : 6;
};

// Schedule table of the effect resource: one entry per item, ended by a start of
// 0xFFFF. The offsets count from the start of the table; the first one also leads to
// the data every item of the schedule shares.
struct ScheduleEntry {
    EffResU16 mStartFrame; // 0x00: the item stands still until then
    EffResU16 mOffset;     // 0x02: item data (0 = none)

    template <typename T> T* getData(u32 offset) { return (T*)((u8*)this + offset); }
};

// Interface of the objects that belong to a CSchedule; ~CSchedule calls OnScheduleDelete(this) on
// each of them. cf::CREvtEffect and cf::CREvtModelObj have it as a private base.
struct CScheduleChild {
    virtual ~CScheduleChild() {}
    virtual void OnScheduleDelete(CSchedule* pSchedule) = 0;
};

// name-guess: the colour channel shown as grey, see DbgSetTevSwapMode and EffectNodeList::setSwapMode
enum ColorChannel { COLOR_CHANNEL_ALL, COLOR_CHANNEL_RED, COLOR_CHANNEL_GREEN, COLOR_CHANNEL_BLUE };

// A running effect: the items of one schedule of an effect resource.
struct CSchedule {
    CScheduleFlags mFlags;   // 0x00
    ScheduleEntry* mEntries; // 0x04
    u8* mData;               // 0x08 data every item of the schedule shares
    CResEntry* mResource;    // 0x0c: resource the entries come from
    CScn* mScene;            // 0x10
    IEffectAct* mAct;        // 0x14 what the effect is attached to (null: use mPos)
    IEffectAct* mTargetAct;  // 0x18 the other end, or null
    ml::CVec3 mPos;          // 0x1c
    ml::CVec3 mRot;          // 0x28 Euler angles
    ml::CVec3 mScale;        // 0x34
    ml::CCol4 mColor;        // 0x40 multiplied with the colours of the effect
    f32 mSpeed;              // 0x50
    f32 mTime;               // 0x54
    u8 mPriority;            // 0x58 draw order, low ones first; PRIORITY_BY_DISTANCE = far ones first
    u8 mChannel;             // 0x59 effect channel (1-based; 0 = none)
    u32 mColorChannel;       // 0x5c ColorChannel
    ml::CMat34 mMatrix;      // 0x60 from mPos and mRot
    f32 mSkipTime;           // 0x90 time the next update plays at once
    f32 mSkipStep;           // 0x94 in steps of this length
    s16 mHandles[32];        // 0x98 of the items, -1 = none
    u8 mEntryCount;          // 0xd8
    s8 mActiveCount;         // 0xd9 items active in the last step
    CScheduleChild* mChildren[4]; // 0xdc told when the schedule is deleted

    enum { PRIORITY_BY_DISTANCE = 0x40 };

    CSchedule();
    virtual ~CSchedule();
    int Init(ScheduleEntry* entries, u8* data, CResEntry* resource, unsigned int autoDelete, unsigned int mainList,
             CScn* scene);
    int RebuildHandles();
    u32 getColorChannel() const; // in EffectNode.cpp
    bool HasScale() const { return mFlags.mHasScale; }
    const ml::CVec3* getScale() const { return &mScale; }
    bool isStopped() const { return mFlags.mStopped; }
    void ReleaseHandles();
    void Update(f32 dt);
    void StepEntries(f32 delta);
    void AddToDrawList(); // name-guess
    // Moves the nodes of all items.
    void UpdateNodes(); // name-guess
    // Takes the schedule out of the lists and deletes it.
    void Retire();
    // Starts `time` frames into the effect (ignored when either is 0).
    void setSkip(f32 time, f32 step);
    // Name of the effect in the resource.
    const char* FindName();
    // Register / unregister a child in the four child slots.
    void AttachChild(CScheduleChild* child);
    void DetachChild(CScheduleChild* child);
};
