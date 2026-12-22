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
// us-804670e8  lerpDistEntry  (linear distance lookup)
//
// Return the base level distance when it precedes the sweep, the last bin
// distance when it follows, otherwise linearly interpolate the two bins
// that straddle the current LOD threshold key.
// ===========================================================================
f32 CLODCacheManagerS::lerpDistEntry(const CLODCacheManagerS* rec)
{
    if (sLodThresholdDist <= (f32)rec->field_0x0) {
        return sLodDistTable[rec->field_0x8].near;
    }
    if (sLodThresholdDist >= (f32)rec->field_0x2) {
        return sLodDistTable[rec->field_0x8 + rec->field_0x6 - 1].near;
    }

    u16 key = sLodEntryKeyThreshold;
    s32 cnt = rec->field_0x6;
    const LODDistEntry* next = &sLodDistTable[rec->field_0x8 + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < next->far) {
            const LODDistEntry* prev = next - 1;
            f32 range = next->far - prev->far;
            f32 offset = sLodThresholdDist - prev->far;
            f32 t = offset / range;
            return next->near * t + prev->near * (1.0f - t);
        }
        next++;
    }
    return 0.0f;
}

// ===========================================================================
// us-8046720c  catmullRomBin  (cubic Hermite distance lookup)
//
// Same sweep as lerpDistEntry, but the straddling pair is interpolated with a
// cubic Hermite curve: f00 is the value, f04 the outgoing tangent and f08 the
// incoming tangent of each level sample.
// ===========================================================================
f32 CLODCacheManagerS::catmullRomBin(const CLODCacheManagerS* rec)
{
    if (sLodThresholdDist <= (f32)rec->field_0x0) {
        return sLodLevelTable[rec->field_0x8].f00;
    }
    if (sLodThresholdDist >= (f32)rec->field_0x2) {
        return sLodLevelTable[rec->field_0x8 + rec->field_0x6 - 1].f00;
    }

    u16 key = sLodEntryKeyThreshold;
    s32 cnt = rec->field_0x6;
    const LODLevelEntry* next = &sLodLevelTable[rec->field_0x8 + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < next->far) {
            const LODLevelEntry* prev = next - 1;
            f32 range = next->far - prev->far;
            f32 offset = sLodThresholdDist - prev->far;
            f32 t = offset / range;
            f32 t2 = t * t;
            f32 t3 = t * t2;
            f32 h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
            f32 h10 = t3 - 2.0f * t2 + t;
            f32 h01 = -2.0f * t3 + 3.0f * t2;
            f32 h11 = t3 - t2;
            return prev->f00 * h00 + prev->f04 * h10 + next->f00 * h01 + next->f08 * h11;
        }
        next++;
    }
    return 0.0f;
}

// ===========================================================================
// us-8046736c  fetchSampleXY  (2D distance -> integer sample lookup)
//
// Looks up a cache record by the pair table, linearly interpolates the
// straddling samples and rounds the result.  Emits the next bin's word pair
// (outX/outY) when the rounded value equals its sample, else the previous
// bin's pair.
//
// Retail does not return after the two range clamps: both fall through to the
// bin search below.
// ===========================================================================
void CLODCacheManagerS::fetchSampleXY(int* outA, int* outB, u32 index)
{
    u16 kind = sLodPairTable[sLodPairOffsets[index] + 1];
    const CLODCacheManagerS* rec = &sLodCacheRecords[kind];

    if (sLodThresholdDist <= (f32)rec->field_0x0) {
        *outA = sLodShortTable[rec->field_0x8].outX;
        *outB = sLodShortTable[rec->field_0x8].outY;
    } else if (sLodThresholdDist >= (f32)rec->field_0x2) {
        *outA = sLodShortTable[rec->field_0x8 + rec->field_0x6 - 1].outX;
        *outB = sLodShortTable[rec->field_0x8 + rec->field_0x6 - 1].outY;
    }

    u16 key = sLodEntryKeyThreshold;
    s32 cnt = rec->field_0x6;
    const LODShortEntry* next = &sLodShortTable[rec->field_0x8 + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < next->far) {
            const LODShortEntry* prev = next - 1;
            f32 range = next->far - prev->far;
            f32 offset = sLodThresholdDist - prev->far;
            f32 t = offset / range;
            f32 value = next->val * t + prev->val * (1.0f - t);
            if ((s32)(value + 0.5f) == next->val) {
                *outA = next->outX;
                *outB = next->outY;
            } else {
                *outA = prev->outX;
                *outB = prev->outY;
            }
            return;
        }
        next++;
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
s32 CLODCacheManagerS::findCutBinIdx() const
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
