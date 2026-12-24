// Texture matrix animation: builds a matrix from a list of curves.
//
// Retail's .sdata2 and .sbss both start again on an 8-byte boundary on each side
// of this data, so the functions are a source file of their own.

#include <harness_catalog.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_triangular.h>
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "monolib/lod/LODMemMan.hpp"

using namespace LOD;

LODRecordFn sLodRecordLookupFn;  // linear or Hermite, by the file version

// Applies one looked-up value to the matrix, by the record's kind.
void (*sLodRecordDispatchTable[4])(Mtx, f32) = {
    &UnkClass_8046368C::addMtxTransX,
    &UnkClass_8046368C::addMtxTransY,
    &UnkClass_8046368C::setLodRotation,
    NULL,
};

void UnkClass_8046368C::selectCubicLookup()
{
    sLodRecordLookupFn = LODCurve::evalHermite;
}

void UnkClass_8046368C::selectLinearLookup()
{
    sLodRecordLookupFn = LODCurve::evalLinear;
}

void UnkClass_8046368C::dispatchLodPair(Mtx mtx, s32 index)
{
    u16* pair = sLodCurveLists;
    u32 entry = sLodCurveListOffsets[index];
    u16* cursor = &pair[entry];
    u16 n = pair[entry];

    PSMTXIdentity(mtx);

    for (s32 i = 0; i < n; i++) {
        u16 kind = cursor[1];
        LODCurve* rec =
            &sLodCurves[kind];
        f32 value = sLodRecordLookupFn(rec);
        u16 id = rec->mKind;
        sLodRecordDispatchTable[id](mtx, value);
        cursor++;
    }
}

void UnkClass_8046368C::addMtxTransX(Mtx mtx, f32 value)
{
    mtx[0][3] += value;
}

void UnkClass_8046368C::addMtxTransY(Mtx mtx, f32 value)
{
    mtx[1][3] += value;
}

void LOD::UnkClass_8046368C::setLodRotation(Mtx mtx, f32 angle) {
    f32 s = nw4r::math::SinFIdx(40.743664f * angle);
    f32 c = nw4r::math::CosFIdx(40.743664f * angle);
    mtx[0][0] = c;
    mtx[0][1] = -s;
    mtx[1][0] = s;
    mtx[1][1] = c;
}

f32 LOD::UnkClass_8046368C::getLodCacheObject(s32 index) {
    u32 entry = sLodCurveListOffsets[index];
    u16 kind = sLodCurveLists[entry + 1];
    return LOD::LODCurve::evalHermite(&sLodCurves[kind]);
}
