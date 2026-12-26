#pragma once

#include <types.h>
#include "monolib/core/CSchedule.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>
#include <revolution/TPL.h>
#include <revolution/gx/GXTypes.h>

class CScn;
class IEffectAct;

// One schedule of a resource.
struct CResLookupEntry {
    const char* mName;        // 0x00 SchedResChunk::mName
    ScheduleEntry* mSchedule; // 0x04 SchedResChunk::mSchedule
};

// One chunk of a schedule resource's chunk chain. Chunks and their payloads lie on
// 32-byte boundaries (the payload can be a ResFile). Inferred from CResEntry::bind, the
// only reader of these fields.
struct SchedResChunk {
    // name-guess; a chunk of type 5 behind a model is skipped
    enum Type { TYPE_END = 0, TYPE_TEXTURES = 1, TYPE_SCHEDULE = 3, TYPE_MODEL = 4 };

    u32 mSize ALIGN(32); // 0x00 byte distance to the next chunk
    u16 mType;       // 0x04 Type
    u8 pad_06[2];    // 0x06
    char mName[0x18]; // 0x08 name of the schedule
    union {           // 0x20 payload, by mType; its size is that of the chunk
        TPLPalette mTextures;          // TYPE_TEXTURES
        ScheduleEntry mSchedule;       // TYPE_SCHEDULE
        nw4r::g3d::ResFileData mModel; // TYPE_MODEL
    };

    SchedResChunk* next() { return (SchedResChunk*)((u8*)this + mSize); }
};

// Schedule resource data: table counts, then the chunk chain at 0x20.
struct SchedResData {
    u8 _00[6];
    u8 mNodeCount;        // 0x06 number of TYPE_SCHEDULE chunks
    u8 mTableCount;       // 0x07 number of TYPE_MODEL chunks
    u8 _08[0x18];
    SchedResChunk mChain; // 0x20
};

// A loaded schedule resource: its data and the tables bind() builds from the chunk chain.
struct CResEntry {
    u8 mField00;                     // 0x00
    u8 mAlternate : 1;               // 0x01 bit 7: EffRootFlags::mAlternate at the time
    u8 : 7;
    u8 mCount;                       // 0x02 number of entries
    u8 mTableCount;                  // 0x03 number of model ResFiles
    SchedResData* mKey;              // 0x04 resource data (also the lookup key)
    CResLookupEntry* mEntries;       // 0x08 the schedules and their names
    nw4r::g3d::ResFileData** mTable; // 0x0C index -> model ResFile
    TPLPalette* mTextures;           // 0x10 textures: a TPL file as loaded, the pointers
                                     // inside are still offsets from its start
    u32 pad_14;                      // 0x14

    // Clears every field.
    void clear();
    // Binds `res`; returns 0 when it holds nothing to look up.
    int bind(SchedResData* res, u32 alternate);
    // Frees the lookup tables, and the resource if it is not the caller's, then clears the entry.
    void release();
    // Schedule `index`, NULL when it is out of range.
    ScheduleEntry* getSchedule(u32 index);
    // Name of the schedule that starts at `key`.
    const char* findName(ScheduleEntry* key);
    // A new model of the resource in `scene`.
    IEffectAct* createModel(CScn* scene, int index);
    TPLHeader* getTexture(int index);
    // Loads texture `index` into `texMap`, unless it is there already.
    void loadTexture(s32 index, GXTexMapID texMap, GXTexWrapMode wrapMode);

private:
    inline void free();
};
