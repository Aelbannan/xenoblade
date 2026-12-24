// LOD record pairs: selects the lookup function for the cache records and builds a
// pair's texture matrix from the looked-up values.
//
// Retail's .sdata2 and .sbss both start again on an 8-byte boundary on each side of this
// data (0x8066A5E8 and 0x8066A5F0, 0x80665760 and 0x80665768), so the functions are a
// source file of their own.

#include <harness_catalog.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_triangular.h>
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "monolib/lod/LODMemMan.hpp"

using namespace LOD;

LODRecordFn sLodRecordLookupFn;  // active record lookup function

// Applies one looked-up value to the matrix, by the record's kind.
void (*sLodRecordDispatchTable[4])(Mtx, f32) = {
    &UnkClass_8046368C::addMtxTransX,
    &UnkClass_8046368C::addMtxTransY,
    &UnkClass_8046368C::setLodRotation,
    NULL,
};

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

// ===========================================================================
// us-8046773c  func_8046376C  (rotation table entry, angle in f1)
// ===========================================================================
void LOD::UnkClass_8046368C::setLodRotation(Mtx mtx, f32 angle) {
    f32 s = nw4r::math::SinFIdx(40.743664f * angle);
    f32 c = nw4r::math::CosFIdx(40.743664f * angle);
    mtx[0][0] = c;
    mtx[0][1] = -s;
    mtx[1][0] = s;
    mtx[1][1] = c;
}

// ===========================================================================
// us-804677b8  func_804637E8  (index lookup + tail call)
// ===========================================================================
f32 LOD::UnkClass_8046368C::getLodCacheObject(s32 index) {
    u32 entry = sLodPairOffsets[index];
    u16 kind = sLodPairTable[entry + 1];
    return LOD::CLODCacheManagerS::catmullRomBin(&sLodCacheRecords[kind]);
}
