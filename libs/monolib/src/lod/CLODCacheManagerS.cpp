// LOD cache-record distance manager (monolib/src/lod/CLODCacheManagerS).
//
// Private downstream fork decompilation.  Retail symbols are the (shortened)
// "...Fv" names; real ABI arguments are passed explicitly (Metrowerks passes
// extra registers even on Fv names -- see docs/MWCC_CASES.md "Fv ABI
// note", and the sibling TU UnkClass_8046368C.cpp uses the same convention).

#include <harness_catalog.h>
#include <revolution/MTX.h>

#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"

// ---------------------------------------------------------------------------
// Shared sbss / sdata2 data (retail symbol names).
// ---------------------------------------------------------------------------

// [.sbss] 0x80665738-0x8066576C (52B) - definitions (address order mirrors the
// retail symbol layout: 7x4B pointers, f32, u16+pad (8B span), fnptr+pad (8B
// span), tail global).
LOD::CLODCacheManagerS* sLodCacheRecords;  // cache records, stride 0xC
LOD::LODDistEntry* sLodDistTable;   // distance table, stride 8
LOD::LODLevelEntry* sLodLevelTable;   // level table, stride 0x10
LOD::LODShortEntry* sLodShortTable;   // short table, stride 8
LOD::LODCacheIndex* sLodCacheIndexTable;   // distance-key index table, stride 4
u32* sLodPairOffsets;    // index -> pair-table offset
u16* sLodPairTable;   // pair table, stride 2
f32 sLodThresholdDist;     // LOD threshold distance
u16 sLodEntryKeyThreshold;     // per-entry distance key threshold (8B retail span)
LOD::LODRecordFn sLodRecordLookupFn __attribute__((aligned(8)));  // active record lookup fn (8B retail span)
__declspec(align(8)) u32 sLodCacheTailFlag;  // retail tail global (aligns .sbss 8)
extern void (*sLodRecordDispatchTable[])(Mtx, f32);  // .data dispatch

using namespace LOD;

// ===========================================================================
// us-80467504  initLodTables  (bind LOD tables into the sbss bases)
// ===========================================================================
void CLODCacheManagerS::initLodTables(u8* buf)
{
    // The LOD cache file opens with {offset, count} references to its tables;
    // each table base is the file base plus the table's offset.
    const LODCacheHeader* hdr = reinterpret_cast<const LODCacheHeader*>(buf);
    sLodCacheRecords = reinterpret_cast<CLODCacheManagerS*>(buf + hdr->records.offset);
    sLodDistTable = reinterpret_cast<LODDistEntry*>(buf + hdr->dist.offset);
    sLodPairOffsets = reinterpret_cast<u32*>(buf + hdr->pairOffsets.offset);
    sLodPairTable = reinterpret_cast<u16*>(buf + hdr->pairs.offset);
    sLodLevelTable = reinterpret_cast<LODLevelEntry*>(buf + hdr->levels.offset);
    sLodCacheIndexTable = reinterpret_cast<LODCacheIndex*>(buf + hdr->cacheIndex.offset);
    sLodShortTable = reinterpret_cast<LODShortEntry*>(buf + hdr->shorts.offset);
}

// ===========================================================================
// us-8046765c  selectCubicLookup  (select the record-lookup function)
// ===========================================================================
void UnkClass_8046368C::selectCubicLookup()
{
    sLodRecordLookupFn = CLODCacheManagerS::catmullRomBin;
}

// ===========================================================================
// us-8046766c  selectLinearLookup  (select the other record-lookup function)
// ===========================================================================
void UnkClass_8046368C::selectLinearLookup()
{
    sLodRecordLookupFn = CLODCacheManagerS::lerpDistEntry;
}

// ===========================================================================
// us-8046771c  addMtxTransX  (add the value to the X translation)
// ===========================================================================
void UnkClass_8046368C::addMtxTransX(Mtx mtx, f32 value)
{
    mtx[0][3] += value;
}

// ===========================================================================
// us-8046772c  addMtxTransY  (add the value to the Y translation)
// ===========================================================================
void UnkClass_8046368C::addMtxTransY(Mtx mtx, f32 value)
{
    mtx[1][3] += value;
}

// ===========================================================================
// us-8046767c  dispatchLodPair  (dispatch one record-pair via bound lookup fn)
// ===========================================================================
void UnkClass_8046368C::dispatchLodPair(Mtx mtx, s32 index)
{
    u16* pair = sLodPairTable;       // pair table (u16 stride)
    u32 entry = sLodPairOffsets[index];      // offset into the pair table
    u16* cursor = &pair[entry];
    u16 n = pair[entry];                     // record count for this pair

    PSMTXIdentity(mtx);

    for (s32 i = 0; i < n; i++) {
        u16 kind = cursor[1];                // kind tag of this cache record
        CLODCacheManagerS* rec =
            &sLodCacheRecords[kind];
        f32 value = sLodRecordLookupFn(rec);    // distance lookup
        u16 id = rec->field_0x4;             // dispatch-table index
        sLodRecordDispatchTable[id](mtx, value);     // .data dispatch table
        cursor++;
    }
}

// ===========================================================================
// us-804670e8  lerpDistEntry  (linear distance lookup)
//
// Return the base level distance when it precedes the sweep, the last bin
// distance when it follows, otherwise linearly interpolate the two bins
// that straddle the current LOD threshold key.
// ===========================================================================
f32 CLODCacheManagerS::lerpDistEntry(CLODCacheManagerS* rec)
{
    // Retail model: builtin casts (MWCC 0x4330 idiom, lone fsubs), two
    // scratch slots, CTR pointer loop (for-shape); minimal float temps so
    // MWCC's scratch-FPR birth order matches retail (magic f1, 1.0 f2).
    if (sLodThresholdDist <= (f32)rec->field_0x0) {
        return sLodDistTable[rec->field_0x8].near;
    }
    if (sLodThresholdDist >= (f32)rec->field_0x2) {
        LODDistEntry* en = &sLodDistTable[rec->field_0x8 + rec->field_0x6];
        return en[-1].near;
    }
    u16 key = sLodEntryKeyThreshold;
    s32 cnt = (s32)rec->field_0x6;
    LODDistEntry* e = &sLodDistTable[rec->field_0x8 + 1];
    for (s32 j = 1; j < cnt; j++) {
        u16 A = e->far;
        if (key < A) {
            u16 B = e[-1].far;
            s32 span = (s32)A - (s32)B;
            f32 unit = 1.0f;
            f32 spanF = (f32)span;
            f32 t = (sLodThresholdDist - (f32)B) / spanF;
            f32 leftP = e[-1].near * (unit - t);
            return leftP + e->near * t;
        }
        e++;
    }
    return 0.0f;
}
// (line-neutral pads: keep lerpDistEntry region at 36 lines)
// (pad 2)
// (pad 3)
// (pad 4)
// (pad 5)
// (pad 6: restores the 36-line region so downstream line numbers hold)


// us-8046720c  catmullRomBin  (cubic catmull-rom distance lookup)
//
// Same sweep as lerpDistEntry, but the straddling pair is interpolated with a
// catmull-rom cubic over four consecutive level samples.  The integer fields
// are plain f32 casts, so MWCC emits the 0x4330-prefix conversion sequence
// directly in the order the values are first used.

f32 CLODCacheManagerS::catmullRomBin(CLODCacheManagerS* rec)
{
    if (sLodThresholdDist <= (f32)rec->field_0x0) {
        return sLodLevelTable[rec->field_0x8].f00;
    }

    if (sLodThresholdDist >= (f32)rec->field_0x2) {
        return sLodLevelTable[rec->field_0x8 + rec->field_0x6 - 1].f00;
    }

    u16 key = sLodEntryKeyThreshold;
    LODLevelEntry* e = &sLodLevelTable[rec->field_0x8 + 1];
    s32 n = rec->field_0x6 - 1;
    if (n > 0) {
        do {
            u16 cutA = e->far;
            if (key < cutA) {
            u16 cutB = e[-1].far;
            s32 span = (s32)cutA - (s32)cutB;
            f32 t = (sLodThresholdDist - (f32)cutB) / (f32)span;
            // Catmull-Rom cubic over four consecutive level samples.
            // DC*t2 is shared between the v and c3 terms (retail CSE).
            f32 t2 = t * t;
            f32 t3 = t * t2;
            f32 twoT3 = 2.0f * t3;
            f32 dcT2 = 3.0f * t2;
            f32 u = t + (t3 - 2.0f * t2);
            f32 v = 1.0f + (twoT3 - dcT2);
            f32 c3 = -2.0f * t3 + dcT2;
            f32 w = t3 - t2;
            return e[-1].f04 * u +
                   e[-1].f00 * v +
                   e->f00 * c3 +
                   e->f08 * w;
            }
            e++;
        } while (--n != 0);
    }
    return 0.0f;
}

// ===========================================================================
// us-8046736c  fetchSampleXY  (2D distance -> integer sample lookup)
//
// Looks up a cache record by the pair table, then over each straddling bin
// rounds `offset + (1-t)*prev + t*cur` to an integer and emits the bin's
// 2D word pair (outX/outY) when it equals the current sample, else the
// previous bin's pair.
//
// Plain builtin u16/s32 -> f32 casts throughout: MWCC emits the 0x43300000
// stack-scratch / fsubs-of-2^52-magic sequence per conversion, reusing two
// scratch slots (sp+0x08 signed, sp+0x10 unsigned) across the whole function
// (same shape as lerpDistEntry).
// ===========================================================================
void CLODCacheManagerS::fetchSampleXY(int* outA, int* outB, u32 index)
{
    u16 kind = sLodPairTable[sLodPairOffsets[index] + 1];
    CLODCacheManagerS* rec = sLodCacheRecords + kind;

    if (sLodThresholdDist <= (f32)rec->field_0x0) {
        *outA = sLodShortTable[rec->field_0x8].outX;
        *outB = sLodShortTable[rec->field_0x8].outY;
        return;
    }

    if (sLodThresholdDist >= (f32)rec->field_0x2) {
        *outA = sLodShortTable[rec->field_0x8 + rec->field_0x6 - 1].outX;
        *outB = sLodShortTable[rec->field_0x8 + rec->field_0x6 - 1].outY;
        return;
    }

    LODShortEntry* e = &sLodShortTable[rec->field_0x8 + 1];
    u16 key = sLodEntryKeyThreshold;
    s32 n = rec->field_0x6 - 1;
    if (n > 0) {
        do {
            u16 A = e->far;
            if (key < A) {
                u16 B = (e - 1)->far;
                s32 span = (s32)A - (s32)B;
                f32 t = (sLodThresholdDist - (f32)B) / (f32)span;
                // Rounded lerp of the straddling sample pair plus offset.
                s16 curVal = e->val;
                f32 v = 0.5f +
                        (e - 1)->val * (1.0f - t) + e->val * t;
                if ((s32)v == curVal) {
                    *outA = e->outX;
                    *outB = e->outY;
                } else {
                    *outA = (e - 1)->outX;
                    *outB = (e - 1)->outY;
                }
                return;
            }
            e++;
        } while (--n != 0);
    }
    *outA = 0;
    *outB = 0;
}
// ===========================================================================
// us-80467560  findCutBinIdx  (distance-bin lookup: which index cuts?)
//
// Returns nonzero when the index element preceding the first bin whose far
// cutoff exceeds the per-entry key lies inside the given near/far sweep.
// Byte-identical FULL_MATCH target (fixed u16->f32 float-conv codegen).
// ===========================================================================
s32 CLODCacheManagerS::findCutBinIdx()
{
    // Sweep up to the near distance: report the first element's near state.
    if (sLodThresholdDist <= (f32)(u32)field_0x0) {
        return sLodCacheIndexTable[field_0x8].field_0x0 != 0;
    }

    // Sweep past the far distance: report the last element's near state.
    if (sLodThresholdDist >= (f32)(u32)field_0x2) {
        return sLodCacheIndexTable[field_0x8 + field_0x6 - 1].field_0x0 != 0;
    }

    // Inside the sweep: walk forward until a bin's far cutoff exceeds the key.
    u16 key = sLodEntryKeyThreshold;
    s32 cnt = (s32)field_0x6;
    LODCacheIndex* e = &sLodCacheIndexTable[field_0x8 + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < e->far) {
            return (e - 1)->field_0x0 != 0;
        }
        e++;
    }
    return 0;
}

#include "libs/monolib/src/lod/code_80468434.hpp"

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.data] 0x8056D700-0x8056D71C (28B): record dispatch table (0x10) and the
// per-kind draw dispatch table (0xC).  8046374C/8046375C are this TU's; the
// rest live in the sibling LOD TUs.
void (*sLodRecordDispatchTable[4])(Mtx, f32) = {
    &LOD::UnkClass_8046368C::addMtxTransX,
    &LOD::UnkClass_8046368C::addMtxTransY,
    &LOD::UnkClass_8046368C::setLodRotation,
    NULL,
};
LOD::LodDrawFn LodDrawDispatchTable[3] = {
    (LOD::LodDrawFn)&LOD::UnkClass_804645CC::drawLodRecordExt,
    (LOD::LodDrawFn)&LOD::UnkClass_80468434::dispatchLodRecord,
    (LOD::LodDrawFn)&LOD::UnkClass_804645CC::drawLodRecord,
};
