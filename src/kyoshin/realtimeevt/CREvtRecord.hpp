#pragma once

#include <types.h>

// Sequence buffers address everything by byte offset from a base object.
template <typename T> inline T* EvtSeqOffsetPtr(void* base, u32 offset) {
    return reinterpret_cast<T*>(static_cast<u8*>(base) + offset);
}

// Header shared by every record of a realtime-event sequence buffer
// (cf::CTaskREvtSequence::field_0xC4): a type word (-1 ends the record list)
// and the record's byte size, which is also the stride to the next record.
// Each per-kind table is a run of same-sized records, so At(n) on a table's first
// record gives its n-th entry.
struct CREvtRecord {
    s32 mType;   // 0x00: record kind (-1 = end of list)
    u32 mSize;   // 0x04: byte size / stride to the next record

    CREvtRecord* At(u32 n) { return EvtSeqOffsetPtr<CREvtRecord>(this, mSize * n); }
    CREvtRecord* GetNext() { return EvtSeqOffsetPtr<CREvtRecord>(this, mSize); }
};

// Camera and light records. Nothing reads their contents; SetupObjLists downcasts the table
// entries before it passes them to the constructors.
struct CREvtCameraParam : CREvtRecord {};
struct CREvtLightParam : CREvtRecord {};

// Per-object bind entries of a sequence step: mDataIdx selects the object's
// resource in the step's data table (-1 = none).
struct EvtSeqCamBind {     // cameras
    u32 mDataIdx;
    u32 mFlags;            // nonzero: the camera follows the event (CREvtCamera::mFollowsEvent)
};
struct EvtSeqModelBind {   // models
    u32 mDataIdx;
    u32 mFlags;            // bit0: visible
};
struct EvtSeqEffectBind {  // effects
    u32 mDataIdx;
    s32 mPriority;         // < 0: keep the effect's own priority
    s32 mNameId;           // < 0: none; else the parent model's CREvtModelParam::mNameId
};
struct EvtSeqLightBind {   // lights
    u32 mDataIdx;
};
