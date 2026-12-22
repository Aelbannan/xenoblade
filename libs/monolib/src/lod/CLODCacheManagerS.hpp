#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include <monolib/lod/CLODCacheManagerS.hpp>

class CScn;
struct LodTexSel;
struct LodStateRec;
struct LodDrawParam;
struct LodPickObj;

// Draw object handed to setupLodTexFog (r4) and to the billboard renderers.
struct LodDrawObj {
    ml::CVec3 pos;
    u8 pad_0C[0x30 - 0x0C];
    f32 field_0x30;
    f32 field_0x34;
    u8 pad_38[0x3C - 0x38];
    s16 field_0x3C;
    u8 pad_3E[0x44 - 0x3E];
    u16 field_0x44;
    u8 pad_46[0x410 - 0x46];
    u32 field_0x410;
    u8 pad_414[0x69C - 0x414];
    u32 field_0x69C;
    u8 pad_6A0[0x928 - 0x6A0];
    u32 field_0x928;
};

namespace LOD {
// One table reference in the LOD cache file header: byte offset from the file
// base and the table's element count.
struct LODTableRef {
    u32 offset;
    u32 count;
};

// LOD cache file header (CLODCacheManagerS::initLodTables binds each table).
struct LODCacheHeader {
    LODTableRef records;      // 0x00 CLODCacheManagerS records
    LODTableRef dist;         // 0x08 LODDistEntry
    LODTableRef pairOffsets;  // 0x10 u32 pair offsets
    LODTableRef pairs;        // 0x18 u16 pair table
    LODTableRef levels;       // 0x20 LODLevelEntry
    LODTableRef shorts;       // 0x28 LODShortEntry
    LODTableRef cacheIndex;   // 0x30 LODCacheIndex
};

struct LodDrawHeader;


/**
 * LOD linear distance-table entry (sLodDistTable, stride 8).
 * near is a float distance (0x00); far is an unsigned cutoff (0x04).
 */
struct LODDistEntry {
    f32 near;   // 0x00
    u16 far;    // 0x04
};

/**
 * LOD level-table entry (sLodLevelTable, stride 0x10) used by the cubic
 * Hermite interpolator: value (0x00), outgoing tangent (0x04), incoming
 * tangent (0x08) and an unsigned far cutoff (0x0C).
 */
struct LODLevelEntry {
    f32 f00;    // 0x00
    f32 f04;    // 0x04
    f32 f08;    // 0x08
    u16 far;    // 0x0C
};

/**
 * LOD short-table entry (sLodShortTable, stride 8) backing the 2D
 * interpolator.  val is a signed sample, outX/outY are output words, and
 * far is an unsigned cutoff.
 */
struct LODShortEntry {
    s16 val;    // 0x00
    s16 outX;   // 0x02
    s16 outY;   // 0x04
    u16 far;    // 0x06
};

/**
 * LOD distance-key element (index table sLodCacheIndexTable, stride 4).
 * near is a signed distance (0x00), far an unsigned cutoff (0x02).
 */
struct LODCacheIndex {
    s16 field_0x0;   // 0x00 near distance
    u16 far;         // 0x02 far cutoff
};

/**
 * LOD terrain state manager.  Only the fields touched by the recovered
 * functions are declared; remainder is opaque.
 */
class UnkClass_8046368C {
public:
    u8  pad_00[8];
    u16 field_0x8;   // 0x08 lookup-table index
    static void selectCubicLookup();
    static void selectLinearLookup();
    // Record-pair matrix builders (sLodRecordDispatchTable entries): each
    // applies one looked-up value to the 2x4 texture matrix being built.
    static void addMtxTransX(Mtx mtx, f32 value);
    static void addMtxTransY(Mtx mtx, f32 value);
    static void dispatchLodPair(Mtx mtx, s32 index);
    static void setLodRotation(Mtx mtx, f32 angle);
    static f32 getLodCacheObject(s32 index);
    static void setupLodFrame(const Mtx* input, u8* records78, u8* records84, u8* texBase70, u8* clrBase74, u8* matsAC, u8* records7C, u32 val8C, u32 val88);
    static void dispatchLodDraw(LodDrawParam* p);
    static void bindLodCache(u32 index, u32 value);
    static s32 dispatchLodPick(const LodPickObj* obj);
    static s32 isRangeActive(const LodDrawHeader* obj);
};

struct UnkClass_804645CC {
    u16 field_0x00;
    u16 field_0x02;
    u16 field_0x04[4];
    f32 field_0x0C;
    f32 field_0x10;
    f32 field_0x14;
    f32 field_0x18;
    u16 field_0x1C;
    u16 field_0x1E;
    u16 field_0x20;
    u8  field_0x22;
    u8  field_0x23;
    u8  field_0x24;
    u8  pad_25[3];
    u16 field_0x28;
    u16 field_0x2A;

    static void drawLodRecordExt(UnkClass_804645CC* rec, LodDrawObj* obj);
    static void drawLodRecord(UnkClass_804645CC* rec, LodDrawObj* obj);
    void updateLodState();
    static void refreshLodView();
    static void resetLodFlags();
    static void applyLodRecState(s32 value);
    static void setupLodTexFog(CScn* item, LodDrawObj* obj);
    static void buildLodTexObj(LodTexSel* sel, GXTexMapID map, f32 lodBias);
    static void setLodDepthScale(s16 value);
    static void setupLodTev(LodStateRec* rec);
};

// Live LOD record dispatch function pointer (set by selectCubicLookup/69C).
typedef f32 (*LODRecordFn)(const CLODCacheManagerS* rec);

// Per-kind record draw entry point (LodDrawDispatchTable): (record, draw params).
typedef void (*LodDrawFn)(void*, void*);

} // namespace LOD

// [.data] per-kind record draw dispatch table (defined in CLODCacheManagerS.cpp).
extern LOD::LodDrawFn LodDrawDispatchTable[3];
