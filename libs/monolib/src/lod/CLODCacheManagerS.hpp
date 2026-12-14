#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>

class CScn;
struct LodDrawObj;
struct LodTexSel;
struct LodRotObj;
struct LodDrawParam;
struct LodPickObj;

namespace LOD {
struct LodDrawHeader;

/**
 * LOD cache record.  Retail stride is 0xC bytes.  Shared with the
 * distance-table lookup functions (lerpDistEntry / catmullRomBin /
 * fetchSampleXY / findCutBinIdx).
 */
class CLODCacheManagerS {
public:
    u16 field_0x0;   // 0x00 near distance
    u16 field_0x2;   // 0x02 far distance
    u16 field_0x4;   // 0x04 record id (dispatch-table index)
    u16 field_0x6;   // 0x06 entry count
    u32 field_0x8;   // 0x08 table index

    static void initLodTables(u8* buf);
    s32 findCutBinIdx();
    f32 lerpDistEntry();
    f32 catmullRomBin();
};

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
 * catmull-rom interpolator.  Four float sample slots (0x00/0x04/0x08) and an
 * unsigned far cutoff (0x0C).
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
    u8  pad_0A[2];
    f32 field_0xC;   // 0x0C
    u8  pad_10[0x1C - 0x10];
    f32 field_0x1C;  // 0x1C
    static void selectCubicLookup();
    static void selectLinearLookup();
    static void getCacheEntry(UnkClass_8046368C* self, f32 f1);
    static void getCacheCount(UnkClass_8046368C* self, f32 f1);
    void dispatchLodPair(s32 index);
    static void setLodRotation(LodRotObj* self, f32 angle);
    static f32 getLodCacheObject(s32 index);
    static void setupLodFrame(const Mtx* input, u8* records78, u8* records84, u8* texBase70, u8* clrBase74, u8* matsAC, u8* records7C, u32 val8C, u32 val88);
    static void dispatchLodDraw(LodDrawParam* p);
    static void bindLodCache(u32 index, u32 value);
    static s32 dispatchLodPick(const LodPickObj* obj);
    static s32 isRangeActive(const LodDrawHeader* obj);
};

struct UnkClass_804645CC {
    static void drawLodRecordExt();
    static void drawLodRecord();
    void updateLodState();
    void refreshLodView();
    void setLodFadeAlpha();
    static void resetLodFlags();
    static void applyLodRecState(s32 value);
    void scaleLodFadeAlpha();
    void setLodColorFactor();
    static void setupLodTexFog(CScn* item, LodDrawObj* obj);
    static void buildLodTexObj(LodTexSel* sel, GXTexMapID map, f32 lodBias);
    static void setLodDepthScale(s16 value);
    static void setupLodTev(void* rec);
};

// Live LOD record dispatch function pointer (set by selectCubicLookup/69C).
typedef f32 (*LODRecordFn)(CLODCacheManagerS* rec);

} // namespace LOD
