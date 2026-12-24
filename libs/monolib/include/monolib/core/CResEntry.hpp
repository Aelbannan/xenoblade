#pragma once

#include <types.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <revolution/TPL.h>

// Lookup-table object shared by SchedRes_LookupKeyIndexed / SchedRes_ResetAnimViaTable / SchedRes_FindValueByKey
// (SchedRes_EntryByIndex and SchedTexLoadCached read the same object's textures).
struct ScheduleEntry;
struct CResLookupEntry {
    const char* mValue; // 0x00: node name (SchedResChunk::mName)
    void* mKey;   // 0x04: schedule table (SchedResChunk::mBody)
};

// One chunk of a schedule resource's chunk chain. Chunks and their payloads lie on
// 32-byte boundaries (the payload can be a ResFile). Inferred: retail compiles
// SchedRes_BindEntry, the only reader of these fields, without the IR optimizer,
// as it does for functions that use an aligned member.
struct SchedResChunk {
    u32 mSize ALIGN(32); // 0x00 byte distance to the next chunk
    u16 mType;       // 0x04 chunk kind (0 = end of chain)
    u8 _06[2];       // 0x06
    char mName[0x18]; // 0x08 node name (lookup value)
    u8 mBody[1];     // 0x20 payload (lookup key / ResFile / res table)

    SchedResChunk* next() { return (SchedResChunk*)((u8*)this + mSize); }
};

// Schedule resource data: table counts, then the chunk chain at 0x20.
struct SchedResData {
    u8 _00[6];
    u8 mNodeCount;        // 0x06 number of type-3 node chunks
    u8 mTableCount;       // 0x07 number of type-4 ResFile chunks
    u8 _08[0x18];
    SchedResChunk mChain; // 0x20
};

// One 0x18-byte schedule-resource entry: the bound resource data (key at
// 0x04) plus the lookup tables built from its chunk chain by
// SchedRes_BindEntry: {value,key} node pairs at 0x08, model ResFiles at 0x0C and
// the textures at 0x10.
struct CResEntry {
    u8 mField00;                     // 0x00
    u8 mHeapFlag : 1;                // 0x01 bit 7: bound while the MEM1 heap was active
    u8 : 7;
    u8 mCount;                       // 0x02 number of {value,key} entries
    u8 mTableCount;                  // 0x03 number of model ResFiles
    SchedResData* mKey;              // 0x04 resource data (also the lookup key)
    CResLookupEntry* mEntries;       // 0x08 {value,key} entries, 8-byte stride
    nw4r::g3d::ResFileData** mTable; // 0x0C index -> model ResFile
    TPLPalette* mTextures;           // 0x10 textures: a TPL file as loaded, the pointers
                                     // inside are still offsets from its start
    u32 mField14;                    // 0x14
};

// Clears every field.
void SchedRes_ZeroEntry(CResEntry* pEntry);

// Binds `res` to the entry; returns 0 when it holds nothing to look up.
int SchedRes_BindEntry(CResEntry* entry, SchedResData* res, u32 flagBit);

// Frees the lookup arrays and the resource block, then clears the entry.
void SchedRes_ReleaseEntry(CResEntry* entry);

// The schedule table of node `index`, NULL when it is out of range.
ScheduleEntry* SchedRes_LookupKeyIndexed(CResEntry* lookup, u32 index);
