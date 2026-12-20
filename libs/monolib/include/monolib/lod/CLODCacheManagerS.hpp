#pragma once

#include <types.h>

// Canonical C-linkage declarations of the LOD tables owned by
// monolib/src/lod/CLODCacheManagerS.cpp.  The pointee layouts live with the
// owner; callers only need the opaque types and the retail symbol names.
namespace LOD {
/**
 * LOD cache record.  Retail stride is 0xC bytes.  Shared with the
 * distance-table lookup functions (lerpDistEntry / catmullRomBin /
 * fetchSampleXY / findCutBinIdx).
 */
struct CLODCacheManagerS {
    u16 field_0x0;   // 0x00 near distance
    u16 field_0x2;   // 0x02 far distance
    u16 field_0x4;   // 0x04 record id (dispatch-table index)
    u16 field_0x6;   // 0x06 entry count
    u32 field_0x8;   // 0x08 table index

    static void initLodTables(u8* buf);
    s32 findCutBinIdx();
    // Record lookups; stored as plain function pointers in sLodRecordLookupFn.
    static f32 lerpDistEntry(CLODCacheManagerS* rec);
    static f32 catmullRomBin(CLODCacheManagerS* rec);
    static void fetchSampleXY(int* outA, int* outB, u32 index);
};
struct LODDistEntry;
struct LODLevelEntry;
struct LODShortEntry;
struct LODCacheIndex;
}

extern "C" LOD::CLODCacheManagerS* sLodCacheRecords;  // cache records, stride 0xC
extern "C" LOD::LODDistEntry* sLodDistTable;          // distance table, stride 8
extern "C" u32* sLodPairOffsets;                      // index -> pair-table offset
extern "C" u16* sLodPairTable;                        // pair table, stride 2
extern "C" LOD::LODLevelEntry* sLodLevelTable;        // level table, stride 0x10
extern "C" LOD::LODShortEntry* sLodShortTable;        // short table, stride 8
extern "C" LOD::LODCacheIndex* sLodCacheIndexTable;   // distance-key index table
