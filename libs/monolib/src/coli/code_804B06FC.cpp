// Translation unit: monolib/src/coli/code_804B06FC

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp>
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>

void CColiAabb::SetRadius(const VEC3* centre, f32 radius) {
    mMax.x = centre->x + radius;
    mMax.y = centre->y + radius;
    mMax.z = centre->z + radius;
    mMin.x = centre->x - radius;
    mMin.y = centre->y - radius;
    mMin.z = centre->z - radius;
}

void CColiAabb::SetAsym(const VEC3* pos, f32 radius, f32 top, f32 bottom) {
    mMax.x = pos->x + radius;
    mMax.y = pos->y + top;
    mMax.z = pos->z + radius;
    mMin.x = pos->x - radius;
    mMin.y = pos->y + bottom;
    mMin.z = pos->z - radius;
}

// Box around two points. The box is walked as its six floats, max before min.
CColiAabb* CColiAabb::SetMinMax(const VEC3* a, const VEC3* b) {
    f32* d = (f32*)this;
    const f32* pa = (const f32*)a;
    const f32* pb = (const f32*)b;
    for (int i = 0; i < 3; i++) {
        if (pa[i] > pb[i]) {
            d[i] = pa[i];
            d[i + 3] = pb[i];
        } else {
            d[i] = pb[i];
            d[i + 3] = pa[i];
        }
    }
    return this;
}

void CColiAabb::SetPoint(const VEC3* p) {
    mMin = *(const ml::CVec3*)p;
    mMax = *(const ml::CVec3*)p;
}

bool CColiAabb::Overlaps(const CColiNode* node) const {
    if (node->mBox.mMax.x >= mMin.x &&
        node->mBox.mMin.x <= mMax.x &&
        node->mBox.mMax.z >= mMin.z &&
        node->mBox.mMin.z <= mMax.z &&
        node->mBox.mMax.y >= mMin.y &&
        node->mBox.mMin.y <= mMax.y) {
        return true;
    }
    return false;
}

// Extend a box (a CColiAabb as six floats) along v.
void ColiMoveAabbThreshold(f32* aabb, const f32* v) {
    for (int i = 0; i < 3; i++) {
        if (v[i] > 0.0f) {
            aabb[i] += v[i];
        } else {
            aabb[i + 3] += v[i];
        }
    }
}
