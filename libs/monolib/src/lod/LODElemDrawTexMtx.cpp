// Texture matrix animation: builds a matrix from a list of curves. Taken for a file of its own:
// retail aligns the data on both sides of it.

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_triangular.h>
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "monolib/lod/LODMemMan.hpp"

using namespace LOD;

LODCurveFn sLodEvalCurve;  // linear or Hermite, by the file version

// Applies the value of a curve to the matrix, by LODCurve::mKind.
void (*sLodTexMtxCurveTable[4])(Mtx, f32) = {
    &LODElemDraw::addMtxTransX,
    &LODElemDraw::addMtxTransY,
    &LODElemDraw::setMtxRotation,
    nullptr,
};

void LODElemDraw::selectHermiteCurves()
{
    sLodEvalCurve = LODCurve::evalHermite;
}

void LODElemDraw::selectLinearCurves()
{
    sLodEvalCurve = LODCurve::evalLinear;
}

void LODElemDraw::buildTexMtx(Mtx mtx, s32 index)
{
    u16* lists = sLodCurveLists;
    u32 start = sLodCurveListOffsets[index];
    u16* cursor = &lists[start];
    u16 n = lists[start];

    PSMTXIdentity(mtx);

    for (s32 i = 0; i < n; i++) {
        u16 curve = cursor[1];
        LODCurve* rec =
            &sLodCurves[curve];
        f32 value = sLodEvalCurve(rec);
        u16 kind = rec->mKind;
        sLodTexMtxCurveTable[kind](mtx, value);
        cursor++;
    }
}

void LODElemDraw::addMtxTransX(Mtx mtx, f32 value)
{
    mtx[0][3] += value;
}

void LODElemDraw::addMtxTransY(Mtx mtx, f32 value)
{
    mtx[1][3] += value;
}

void LOD::LODElemDraw::setMtxRotation(Mtx mtx, f32 angle) {
    f32 s = nw4r::math::SinRad(angle);
    f32 c = nw4r::math::CosRad(angle);
    mtx[0][0] = c;
    mtx[0][1] = -s;
    mtx[1][0] = s;
    mtx[1][1] = c;
}

f32 LOD::LODElemDraw::getCurveValue(s32 index) {
    u32 start = sLodCurveListOffsets[index];
    u16 curve = sLodCurveLists[start + 1];
    return LOD::LODCurve::evalHermite(&sLodCurves[curve]);
}
