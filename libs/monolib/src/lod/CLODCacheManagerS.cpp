// Animation curves of the map LOD files.

#include <harness_catalog.h>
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

void LODCurve::initLodTables(u8* buf)
{
    const LODCacheHeader* hdr = reinterpret_cast<const LODCacheHeader*>(buf);
    sLodCurves = reinterpret_cast<LODCurve*>(buf + hdr->curves.offset);
    sLodLinearKeys = reinterpret_cast<LODLinearKey*>(buf + hdr->linearKeys.offset);
    sLodCurveListOffsets = reinterpret_cast<u32*>(buf + hdr->listOffsets.offset);
    sLodCurveLists = reinterpret_cast<u16*>(buf + hdr->lists.offset);
    sLodHermiteKeys = reinterpret_cast<LODHermiteKey*>(buf + hdr->hermiteKeys.offset);
    sLodVisibleKeys = reinterpret_cast<LODVisibleKey*>(buf + hdr->visibleKeys.offset);
    sLodTexKeys = reinterpret_cast<LODTexKey*>(buf + hdr->texKeys.offset);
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
            f32 t2 = t * t;
            f32 t3 = t * t2;
            f32 h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
            f32 h10 = t3 - 2.0f * t2 + t;
            f32 h01 = -2.0f * t3 + 3.0f * t2;
            f32 h11 = t3 - t2;
            return prev->mValue * h00 + prev->mTangentOut * h10 + next->mValue * h01 + next->mTangentIn * h11;
        }
        next++;
    }
    return 0.0f;
}

// The texture of the nearer key. Before the first and after the last key the search
// still runs, and sets both to 0.
void LODCurve::getTexKey(int* outA, int* outB, u32 index)
{
    u16 kind = sLodCurveLists[sLodCurveListOffsets[index] + 1];
    const LODCurve* rec = &sLodCurves[kind];

    if (sLodFrame <= (f32)rec->mFirstFrame) {
        *outA = sLodTexKeys[rec->mFirstKey].mTexIndex;
        *outB = sLodTexKeys[rec->mFirstKey].mPlttIndex;
    } else if (sLodFrame >= (f32)rec->mLastFrame) {
        *outA = sLodTexKeys[rec->mFirstKey + rec->mKeyCount - 1].mTexIndex;
        *outB = sLodTexKeys[rec->mFirstKey + rec->mKeyCount - 1].mPlttIndex;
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
                *outA = next->mTexIndex;
                *outB = next->mPlttIndex;
            } else {
                *outA = prev->mTexIndex;
                *outB = prev->mPlttIndex;
            }
            return;
        }
        next++;
    }
    *outA = 0;
    *outB = 0;
}

s32 LODCurve::isVisible() const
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
    return 0;
}
