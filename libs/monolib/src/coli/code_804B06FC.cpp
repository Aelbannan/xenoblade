// Translation unit: monolib/src/coli/code_804B06FC


#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp> // CColiProc/CColiObjCall/CColiWork hierarchy
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>


// SDA2 threshold/override constants (retail @sda21 relocs): 8066AE80 gates
// the per-axis AABB move in ColiMoveAabbThreshold, 8066AE88 overwrites v.y in
// ColiAccumScaledVec when the flag byte is set. 8066AE40 scales the +0x60
// scalar in ColiInitScaledSpec; 8066AE8C/8066AE90 fill the axis block in
// Write the box (in - d, in + d).
// -inline noauto: retail calls this via `bl` (separate TU in the original
// source), so callers must not inline the body.
void CColiAabb::SetRadius(const VEC3* in, f32 d) {
    mMax.x = in->x + d;
    mMax.y = in->y + d;
    mMax.z = in->z + d;
    mMin.x = in->x - d;
    mMin.y = in->y - d;
    mMin.z = in->z - d;
}

void CColiAabb::SetAsym(const VEC3* in, f32 a, f32 b, f32 c) {
    // Asymmetric AABB corner pair around in (half-extents a/b/c mixed axes).
    mMax.x = in->x + a;
    mMax.y = in->y + b;
    mMax.z = in->z + a;
    mMin.x = in->x - a;
    mMin.y = in->y + c;
    mMin.z = in->z - a;
}

// AABB corner pair from two points: mMax gets the component-wise
// maximum of the two points, mMin the minimum. Written as a
// 3-component walk; MWCC unrolls it and rebases the output pointer after
// the second component. Retail rebases into r4 (addi r4, r3, 8) and leaves r3
// alone, because r3 is still live as the returned this.
CColiAabb* CColiAabb::SetMinMax(const VEC3* a, const VEC3* b) {
    // The box is walked as its six floats (max row, then min row 3 floats on).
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

// Duplicate the source 12 bytes into both AABB corners (+0x00 and +0x0C):
// retail copies with lwz/stw (integer words), stores the +0x0C row first.
void CColiAabb::SetPoint(const VEC3* p) {
    const u32* s = (const u32*)p;
    u32* d = (u32*)this;
    d[3] = s[0];
    d[4] = s[1];
    d[5] = s[2];
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}

// AABB overlap test: true when the node's box overlaps the query box on
// every axis. Component pairs are compared in x, z, y order to
// mirror the retail branch sequence. -inline noauto: retail calls this via
// `bl` (separate TU in the original source).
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

// Move the embedded AABB corner pair (two 3-float rows) along v: components
// above the sdata2 threshold extend the max corner (row 0), the rest drag the
// min corner (row 1). The z block rebases the base pointer (aabb += 2 floats)
// so the two stores use 0/0xc displacements (retail's addi r3, r3, 8 shape).
void ColiMoveAabbThreshold(f32* aabb, const f32* v) {
    // 3-axis walk; the unrolled loop rebases aabb after the second axis
    // (retail addi r3, r3, 8). The threshold global is referenced directly -
    // MWCC CSEs it into f1 ahead of the v elements (retail colours).
    for (int i = 0; i < 3; i++) {
        if (v[i] > 0.0f) {
            aabb[i] += v[i];
        } else {
            aabb[i + 3] += v[i];
        }
    }
}
