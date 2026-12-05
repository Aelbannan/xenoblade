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
// Write the segment (in - d, in + d) as the embedded AABB corner pair.
// -inline noauto: retail calls this via `bl` (separate TU in the original
// source), so callers must not inline the body.
extern "C" void ColiMakeAabbRadius(CColiObject* self, const VEC3* in, f32 d) {
    self->field_0x00[0].x = in->x + d;
    self->field_0x00[0].y = in->y + d;
    self->field_0x00[0].z = in->z + d;
    self->field_0x00[1].x = in->x - d;
    self->field_0x00[1].y = in->y - d;
    self->field_0x00[1].z = in->z - d;
}

void ColiMakeAabbAsym(CColiObject* self, const VEC3* in, f32 a, f32 b, f32 c) {
    // Asymmetric AABB corner pair around in (half-extents a/b/c mixed axes).
    self->field_0x00[0].x = in->x + a;
    self->field_0x00[0].y = in->y + b;
    self->field_0x00[0].z = in->z + a;
    self->field_0x00[1].x = in->x - a;
    self->field_0x00[1].y = in->y + c;
    self->field_0x00[1].z = in->z - a;
}

// AABB corner pair from two objects: field_0x00[0] gets the component-wise
// maximum of the two points, field_0x00[1] the minimum. Written as a
// 3-component walk; MWCC unrolls it and rebases the output pointer after
// the second component (retail addi r4, r3, 8).
extern "C" void ColiMakeAabbMinMax(CColiObject* out, const CColiObject* a, const CColiObject* b) {
    f32* d = &out->field_0x00[0].x;
    const f32* pa = &a->field_0x00[0].x;
    const f32* pb = &b->field_0x00[0].x;
    for (int i = 0; i < 3; i++) {
        if (pa[i] > pb[i]) {
            d[i] = pa[i];
            d[i + 3] = pb[i];
        } else {
            d[i] = pb[i];
            d[i + 3] = pa[i];
        }
    }
}

// Duplicate the source 12 bytes into both AABB corners (+0x00 and +0x0C):
// retail copies with lwz/stw (integer words), stores the +0x0C row first.
extern "C" void ColiCopyPointPair(CColiObject* dst, const void* src) {
    const u32* s = (const u32*)src;
    u32* d = (u32*)dst;
    d[3] = s[0];
    d[4] = s[1];
    d[5] = s[2];
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
}

// AABB-containment test: true when b's box (min corner at field_0x00[1],
// max corner at field_0x00[2]) lies inside a's box (min at field_0x00[1],
// max at field_0x00[0]). Component pairs are compared in x, z, y order to
// mirror the retail branch sequence. -inline noauto: retail calls this via
// `bl` (separate TU in the original source).
extern "C" bool ColiTestAabbContains(const CColiObject* a, const CColiObject* b) {
    if (b->field_0x00[1].x >= a->field_0x00[1].x &&
        b->field_0x00[2].x <= a->field_0x00[0].x &&
        b->field_0x00[1].z >= a->field_0x00[1].z &&
        b->field_0x00[2].z <= a->field_0x00[0].z &&
        b->field_0x00[1].y >= a->field_0x00[1].y &&
        b->field_0x00[2].y <= a->field_0x00[0].y) {
        return true;
    }
    return false;
}

// Move the embedded AABB corner pair (two 3-float rows) along v: components
// above the sdata2 threshold extend the max corner (row 0), the rest drag the
// min corner (row 1). The z block rebases the base pointer (self += 2 floats)
// so the two stores use 0/0xc displacements (retail's addi r3, r3, 8 shape).
void ColiMoveAabbThreshold(f32* self, const f32* v) {
    // 3-axis walk; the unrolled loop rebases self after the second axis
    // (retail addi r3, r3, 8). The threshold global is referenced directly -
    // MWCC CSEs it into f1 ahead of the v elements (retail colours).
    for (int i = 0; i < 3; i++) {
        if (v[i] > 0.0f) {
            self[i] += v[i];
        } else {
            self[i + 3] += v[i];
        }
    }
}
