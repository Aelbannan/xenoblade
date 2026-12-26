#pragma once

#include <types.h>

// Sequence buffers address everything by byte offset from a base object.
template <typename T> inline T* EvtSeqOffsetPtr(void* base, u32 offset) {
    return reinterpret_cast<T*>(static_cast<u8*>(base) + offset);
}

// Header shared by every record of a realtime-event sequence buffer
// (cf::CTaskREvtSequence::mData): a type word (-1 ends the record list)
// and the record's byte size, which is also the stride to the next record.
// Each per-kind table is a run of same-sized records: see EVT_SEQ_RECORD.
struct CREvtRecord {
    s32 mType;   // 0x00: record kind (-1 = end of list)
    u32 mSize;   // 0x04: byte size / stride to the next record

    CREvtRecord* GetNext() { return EvtSeqOffsetPtr<CREvtRecord>(this, mSize); }
};

// n-th entry of a table, given its first record. A macro (name-guess) and not a member: every use evaluates
// `table` twice, which cf::CREvtModel::isLoadDue shows and which all other uses allow.
#define EVT_SEQ_RECORD(T, table, n) reinterpret_cast<T*>(reinterpret_cast<u8*>(table) + (table)->mSize * (n))

// Camera and light records. Nothing reads their contents; CTaskREvtSequence::CreateObjects downcasts the table
// entries before it passes them to the constructors.
struct CREvtCameraParam : CREvtRecord {};
struct CREvtLightParam : CREvtRecord {};

// Per-object bind entries of a sequence step: mDataIdx selects the object's
// resource in the step's data table (-1 = none).
struct EvtSeqCamBind {     // cameras
    u32 mDataIdx;
    u32 mFlags;            // nonzero: the step after this one goes on without a cut (CREvtCamera::mIsSameShot)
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
