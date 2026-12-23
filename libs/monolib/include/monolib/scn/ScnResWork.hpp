#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

// Result table and crossing state of the scene collision queries, shared by
// scn/code_804BD8E8.cpp and its owner scn/code_804BE62C.cpp.

// Triangle descriptor referenced by the resource-entry header words.
struct ScnTriInfo {
    u8 field_0x00[0x04];
    u16 idxA;         // 0x04
    u16 field_0x06;
    u16 idxB;         // 0x08
    u8 field_0x0A[2];
    u8 idxC;          // 0x0C
    u8 idxD;          // 0x0D
    u8 idxE;          // 0x0E
    u8 field_0x0F;
    u16 vtxIdx;       // 0x10 - index (x6 bytes) into the s16 vertex buffer
    u16 field_0x12;     // 0x12 - table-select word read by EDFC/EE54/EEAC
};

// 0x24-byte resource entry (32 of them at sColiHitList).
struct ScnResourceEntry {
    ml::CVec3 head;              // 0x00 - hit position
    ml::CVec3 mid;               // 0x0C - hit normal
    ScnTriInfo* tri;             // 0x18 - triangle info
    f32 (*mtx)[4];               // 0x1C - transform (may be null)
    int value;                   // 0x20
};

// 12-byte position record kept in the crossing history table.
struct Rec12 {
    f32 x;
    f32 y;
    f32 z;
};

// Overlay spanning the resource table, anchor vector and history table so
// the walk below can use a single base register like retail does.
struct ScnWork {
    ScnResourceEntry entries[32];  // 0x000 (sColiHitList)
    f32 anchor[3];          // 0x480 (ScnResAnchorArray)
    u8 pad[0x498 - 0x48C];  // 0x48C
    Rec12 recs[32];         // 0x498 (ScnResHistoryRecords)
};

// [.bss]
extern u8 sColiHitList[];
extern u8 ScnResAnchorArray[];

// [.sbss]
extern u32 sScnResRefPosPtr;  // pointer to the current reference position
extern s32 sScnIndexCount;
extern s32 sScnRmObjCounter;
extern u8 ScnResGroundCrossFlag;
extern u8 ScnResCrossNotifyFlag;
extern u8 ScnResFlatCrossFlag;
extern u8 ScnResValidateCrossingEnabled;
extern f32 ScnResHeightThreshold;
extern f32 ScnResMoveThreshold;
extern u32 sColiHitCount;
extern u32 sColiHitMask;      // per-entry enable bitmask
