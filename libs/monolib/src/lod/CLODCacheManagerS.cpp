// Animation curves of the map LOD files.

#include <types.h>
#include <revolution/MTX.h>

#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"

LOD::LODCurve* sLodCurves;
LOD::LODLinearKey* sLodLinearKeys;
LOD::LODHermiteKey* sLodHermiteKeys;
LOD::LODTexKey* sLodTexKeys;
LOD::LODVisibleKey* sLodVisibleKeys;
u32* sLodCurveListOffsets;
u16* sLodCurveLists;
f32 sLodFrame;     // the frame the curves are read at
u16 sLodFrameInt;  // its integer part

using namespace LOD;

void LODCurve::setTables(LODCacheHeader* data)
{
    sLodCurves = data->getData<LODCurve>(data->curves);
    sLodLinearKeys = data->getData<LODLinearKey>(data->linearKeys);
    sLodCurveListOffsets = data->getData<u32>(data->listOffsets);
    sLodCurveLists = data->getData<u16>(data->lists);
    sLodHermiteKeys = data->getData<LODHermiteKey>(data->hermiteKeys);
    sLodVisibleKeys = data->getData<LODVisibleKey>(data->visibleKeys);
    sLodTexKeys = data->getData<LODTexKey>(data->texKeys);
}

f32 LODCurve::evalLinear(const LODCurve* rec)
{
    if (sLodFrame <= (f32)rec->mFirstFrame) {
        return sLodLinearKeys[rec->mFirstKey].mValue;
    }
    if (sLodFrame >= (f32)rec->mLastFrame) {
        return sLodLinearKeys[rec->mFirstKey + rec->mKeyCount - 1].mValue;
    }

    u16 key = sLodFrameInt;
    s32 cnt = rec->mKeyCount;
    const LODLinearKey* next = &sLodLinearKeys[rec->mFirstKey + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < next->mFrame) {
            const LODLinearKey* prev = next - 1;
            f32 range = next->mFrame - prev->mFrame;
            f32 offset = sLodFrame - prev->mFrame;
            f32 t = offset / range;
            return next->mValue * t + prev->mValue * (1.0f - t);
        }
        next++;
    }
    return 0.0f;
}

f32 LODCurve::evalHermite(const LODCurve* rec)
{
    if (sLodFrame <= (f32)rec->mFirstFrame) {
        return sLodHermiteKeys[rec->mFirstKey].mValue;
    }
    if (sLodFrame >= (f32)rec->mLastFrame) {
        return sLodHermiteKeys[rec->mFirstKey + rec->mKeyCount - 1].mValue;
    }

    u16 key = sLodFrameInt;
    s32 cnt = rec->mKeyCount;
    const LODHermiteKey* next = &sLodHermiteKeys[rec->mFirstKey + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < next->mFrame) {
            const LODHermiteKey* prev = next - 1;
            f32 range = next->mFrame - prev->mFrame;
            f32 offset = sLodFrame - prev->mFrame;
            f32 t = offset / range;
            f32 tSq = t * t;
            f32 tCube = t * tSq;
            f32 h00 = 2.0f * tCube - 3.0f * tSq + 1.0f;
            f32 h10 = tCube - 2.0f * tSq + t;
            f32 h01 = -2.0f * tCube + 3.0f * tSq;
            f32 h11 = tCube - tSq;
            return prev->mValue * h00 + prev->mTangentOut * h10 + next->mValue * h01 + next->mTangentIn * h11;
        }
        next++;
    }
    return 0.0f;
}

// The texture of the nearer key. Before the first and after the last key the search
// still runs, and sets both to 0.
void LODCurve::getTexKey(int* outTex, int* outPltt, u32 list)
{
    u16 curve = sLodCurveLists[sLodCurveListOffsets[list] + 1];
    const LODCurve* rec = &sLodCurves[curve];

    if (sLodFrame <= (f32)rec->mFirstFrame) {
        *outTex = sLodTexKeys[rec->mFirstKey].mTexIndex;
        *outPltt = sLodTexKeys[rec->mFirstKey].mPlttIndex;
    } else if (sLodFrame >= (f32)rec->mLastFrame) {
        *outTex = sLodTexKeys[rec->mFirstKey + rec->mKeyCount - 1].mTexIndex;
        *outPltt = sLodTexKeys[rec->mFirstKey + rec->mKeyCount - 1].mPlttIndex;
    }

    u16 key = sLodFrameInt;
    s32 cnt = rec->mKeyCount;
    const LODTexKey* next = &sLodTexKeys[rec->mFirstKey + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < next->mFrame) {
            const LODTexKey* prev = next - 1;
            f32 range = next->mFrame - prev->mFrame;
            f32 offset = sLodFrame - prev->mFrame;
            f32 t = offset / range;
            f32 value = next->mValue * t + prev->mValue * (1.0f - t);
            if ((s32)(value + 0.5f) == next->mValue) {
                *outTex = next->mTexIndex;
                *outPltt = next->mPlttIndex;
            } else {
                *outTex = prev->mTexIndex;
                *outPltt = prev->mPlttIndex;
            }
            return;
        }
        next++;
    }
    *outTex = 0;
    *outPltt = 0;
}

bool LODCurve::isVisible() const
{
    if (sLodFrame <= (f32)(u32)mFirstFrame) {
        return sLodVisibleKeys[mFirstKey].mVisible != 0;
    }

    if (sLodFrame >= (f32)(u32)mLastFrame) {
        return sLodVisibleKeys[mFirstKey + mKeyCount - 1].mVisible != 0;
    }

    u16 key = sLodFrameInt;
    s32 cnt = (s32)mKeyCount;
    LODVisibleKey* e = &sLodVisibleKeys[mFirstKey + 1];
    for (s32 j = 1; j < cnt; j++) {
        if (key < e->mFrame) {
            return (e - 1)->mVisible != 0;
        }
        e++;
    }
    return false;
}
