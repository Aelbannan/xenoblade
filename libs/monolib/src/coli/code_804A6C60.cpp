// Translation unit: monolib/src/coli/code_804A6C60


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


// The two RTTI type-name strings ("CColiObjCall"/"CColiResCall", .rodata
// 0x80524408/0x80524418) are emitted by the compiler together with the
// vtables below, so they are no longer declared here.

// Forward declarations for the in-TU catalog functions referenced by the
// dispatch tables below (definitions appear later in the file; all are
// extern "C" so the emitted reloc names are the retail symbol names).
void ColiBuildXformTranslate(f32* out, const VEC3* pos, const struct CColiXformExtra804A70F8* off);

void ColiBuildXformRotateOff(f32* out, const struct CColiXformSrc* src, const struct CColiXformExtra804A70F8* extra);

void ColiBuildXformRotScaleOff(f32* out, const struct CColiXformSrc* src, const struct CColiXformExtra804A70F8* extra);

void ColiBuildAxisFrameMixed(CColiObject* out, CColiObject* src, CColiObject* other);

void ColiBuildXformRotate(f32* out, const struct CColiXformSrc* src);

void ColiBuildXformRotScale(f32* out, const struct CColiXformSrc* src);

void ColiBuildAxisFrameDiagonal(CColiObject* self, const CColiObject* other);

// LOD draw-record view used by ColiLodBuildRecordMatrix (retail stride 0x68; only the
// fields the matrix builder reads are declared).
struct CColiLodRecA6C60 {
    u16 field_0x0;       // 0x00 flags (bit 1 = concat self after dispatch)
    u8  field_0x2;       // 0x02 dispatch-table index
    u8  field_0x3;       // 0x03
    u16 field_0x4;       // 0x04
    u16 field_0x6;       // 0x06 LOD pair-table index
    u8  _08[0x14 - 0x08];  // 0x08..0x13
    f32 field_0x14[3];   // 0x14
    f32 field_0x20[3];   // 0x20
    Mtx field_0x2c;      // 0x2c..0x5b
};

// Per-record LOD matrix dispatch table (target ColiLodBuildRecordMatrix): the entry
// index is the record's field_0x2 byte; called with (out-matrix, buffer,
// record).
typedef void (*LodA6C60Fn)(f32*, f32*, CColiLodRecA6C60*);

extern "C" u32 sColiXformDispatch[0x8] = { (u32)&ColiBuildXformTranslate, (u32)&ColiBuildXformRotateOff, (u32)&ColiBuildXformRotScaleOff, (u32)&ColiBuildAxisFrameMixed, (u32)&ColiBuildXformRotate, (u32)&ColiBuildXformRotScale, (u32)&ColiBuildAxisFrameDiagonal, 0x00000000 };

// LOD cache record (retail stride 0xC), defined in CLODCacheManagerS.cpp;
// the member lookup is called via `bl` from ColiLodBuildRecordMatrix.
namespace LOD {
struct CLODCacheManagerS {
    u16 field_0x0;   // 0x00 near distance
    u16 field_0x2;   // 0x02 far distance
    u16 field_0x4;   // 0x04 record id (dispatch-table index)
    u16 field_0x6;   // 0x06 entry count
    u32 field_0x8;   // 0x08 table index
    f32 catmullRomBin();
    s32 findCutBinIdx();
};
}  // namespace LOD

// LOD cache-record lookup for the +4 index: entry table → pair table →
// record table, then tail-call the member distance-bin lookup (retail
// `b findCutBinIdx`).
// 0x1c-strided LOD record (cf. LODMemMan.cpp); +0x04 is the pair-table index.
struct LODRec1C {
    u32 field_0x0; // 0x00 flags
    u32 field_0x4; // 0x04 pair-table index
};

// (ColiBuildXformTranslate defined below, after CColiXformExtra804A70F8)

// --- ColiBuildXformRotateOff defined below (after the CColiXformSrc structs) ---

// Euler transform source for the axis-matrix builders (ColiBuildXformRotScale /
// ColiBuildXformRotScaleOff): translation at +0x00, Euler rotation angles (radians,
// x/y/z) at +0x0c and scale at +0x18. The final matrix is composed as
// rotX * rotY * rotZ * scale via PSMTXConcat premultiplication.
struct CColiXformSrc {
    VEC3 field_0x00;   // +0x00 translation
    VEC3 field_0x0c;   // +0x0c Euler angles (x, y, z)
    VEC3 field_0x18;   // +0x18 scale
};

// Extra object for ColiBuildXformRotScaleOff: the +0x08 vector is added to the source
// translation to form the final matrix translation column.
struct CColiXformExtra804A70F8 {
    u8 _00[0x08];        // +0x00 .. +0x07
    VEC3 field_0x08;     // +0x08 translation offset
};

// LOD record-matrix builder: zero the 9-float work buffer, then overwrite
// slots 3..8 with the record's +0x14/+0x20 vectors, sweep the record's LOD
// pair list to write each cache record's distance value into
// buf[rec->field_0x4], dispatch through the per-record table at
// sColiXformDispatch with (matrix, buf, record), and - when record bit 1 is
// set - premultiply mtx by the record's +0x2c matrix.
extern "C" void ColiLodBuildRecordMatrix(f32* mtx, CColiLodRecA6C60* obj) {
    u16 idx = obj->field_0x6;
    u32 entry = sLodPairOffsets[idx];
    u16* pair = &sLodPairTable[entry];
    u16 count = *pair;
    f32 buf[9] = {0};
    s32 i = 0;
    buf[3] = obj->field_0x14[0];
    buf[4] = obj->field_0x14[1];
    buf[5] = obj->field_0x14[2];
    buf[6] = obj->field_0x20[0];
    buf[7] = obj->field_0x20[1];
    buf[8] = obj->field_0x20[2];
    while (i < count) {
    LOD::CLODCacheManagerS* rec =
            &((LOD::CLODCacheManagerS*)sLodCacheRecords)[(u32)pair[1]];
        buf[rec->field_0x4] = rec->catmullRomBin();
        pair++;
        i++;
    }
    ((LodA6C60Fn)sColiXformDispatch[obj->field_0x2])(mtx, buf, obj);
    if (obj->field_0x0 & 0x2) {
        PSMTXConcat(obj->field_0x2c, (const f32 (*)[4])mtx,
                    (f32 (*)[4])mtx);
    }
}

s32 ColiLodLookupRecordBin(void* record) {
    u32 idx = ((LODRec1C*)record)->field_0x4;
    u32 n = sLodPairOffsets[idx];
    u16 h = sLodPairTable[n + 1];
    LOD::CLODCacheManagerS* rec =
        &((LOD::CLODCacheManagerS*)sLodCacheRecords)[h];
    return rec->findCutBinIdx();
}

// Identity-rotation matrix with translation pos + off: the three diagonal
// entries are the SDA2 1.0f constant, every off-diagonal entry the SDA2
// 0.0f constant, and the translation column the componentwise sum.
void ColiBuildXformTranslate(f32* out, const VEC3* pos,
                              const CColiXformExtra804A70F8* off) {
    f32 tz = pos->z + off->field_0x08.z;
    f32 ty = pos->y + off->field_0x08.y;
    f32 tx = pos->x + off->field_0x08.x;
    out[0] = 1.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    out[3] = tx;
    out[4] = 0.0f;
    out[5] = 1.0f;
    out[6] = 0.0f;
    out[7] = ty;
    out[8] = 0.0f;
    out[9] = 0.0f;
    out[10] = 1.0f;
    out[11] = tz;
}

// Euler rotation composition (Rz * Ry * Rx) with a translation column: each
// non-zero angle is applied by premultiplying the running matrix with the
// corresponding rotation matrix (PSMTXConcat), except the first non-zero angle
// which is written directly into out. When every angle is zero the rotation
// part is the identity. The final translation column is the sum of the source
// translation and the extra object's +0x08 vector.
void ColiBuildXformRotateOff(f32* out, const CColiXformSrc* src,
                   const CColiXformExtra804A70F8* extra) {
    int count = 0;
    if (src->field_0x0c.x != 0.0f) {
        f32 ax = src->field_0x0c.x;
        f32 s = nw4r::math::SinFIdx(40.743664f * ax);
        f32 c = nw4r::math::CosFIdx(40.743664f * ax);
        f32 ns = -s;
        out[0] = 1.0f;
        out[1] = 0.0f;
        out[2] = 0.0f;
        out[3] = 0.0f;
        out[4] = 0.0f;
        out[5] = c;
        out[6] = ns;
        out[7] = 0.0f;
        out[8] = 0.0f;
        out[9] = s;
        out[10] = c;
        out[11] = 0.0f;
        count++;
    }
    if (src->field_0x0c.y != 0.0f) {
        f32 ay = src->field_0x0c.y;
        f32 s = nw4r::math::SinFIdx(40.743664f * ay);
        f32 c = nw4r::math::CosFIdx(40.743664f * ay);
        f32 ns = -s;
        if (count != 0) {
            Mtx m;
            m[0][0] = c;
            m[0][1] = 0.0f;
            m[0][2] = s;
            m[0][3] = 0.0f;
            m[1][0] = 0.0f;
            m[1][1] = 1.0f;
            m[1][2] = 0.0f;
            m[1][3] = 0.0f;
            m[2][0] = ns;
            m[2][1] = 0.0f;
            m[2][2] = c;
            m[2][3] = 0.0f;
            PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
        } else {
            out[0] = c;
            out[1] = 0.0f;
            out[2] = s;
            out[3] = 0.0f;
            out[4] = 0.0f;
            out[5] = 1.0f;
            out[6] = 0.0f;
            out[7] = 0.0f;
            out[8] = ns;
            out[9] = 0.0f;
            out[10] = c;
            out[11] = 0.0f;
        }
        count++;
    }
    if (src->field_0x0c.z != 0.0f) {
        f32 az = src->field_0x0c.z;
        f32 s = nw4r::math::SinFIdx(40.743664f * az);
        f32 c = nw4r::math::CosFIdx(40.743664f * az);
        f32 ns = -s;
        if (count != 0) {
            Mtx m;
            m[0][0] = c;
            m[0][1] = ns;
            m[0][2] = 0.0f;
            m[0][3] = 0.0f;
            m[1][0] = s;
            m[1][1] = c;
            m[1][2] = 0.0f;
            m[1][3] = 0.0f;
            m[2][0] = 0.0f;
            m[2][1] = 0.0f;
            m[2][2] = 1.0f;
            m[2][3] = 0.0f;
            PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
        } else {
            out[0] = c;
            out[1] = ns;
            out[2] = 0.0f;
            out[3] = 0.0f;
            out[4] = s;
            out[5] = c;
            out[6] = 0.0f;
            out[7] = 0.0f;
            out[8] = 0.0f;
            out[9] = 0.0f;
            out[10] = 1.0f;
            out[11] = 0.0f;
        }
        count++;
    }
    if (count == 0) {
        PSMTXIdentity((f32 (*)[4])out);
    }
    out[3] = src->field_0x00.x + extra->field_0x08.x;
    out[7] = src->field_0x00.y + extra->field_0x08.y;
    out[11] = src->field_0x00.z + extra->field_0x08.z;
}

// Same rotation-scale matrix build as ColiBuildXformRotScale, followed by the
// translation column: out[3/7/11] = src->field_0x00 + extra->field_0x08.
void ColiBuildXformRotScaleOff(f32* out, const CColiXformSrc* src,
                   const CColiXformExtra804A70F8* extra) {
    f32 k = 0.0f;
    f32 x = src->field_0x18.x;
    f32 y = src->field_0x18.y;
    f32 z = src->field_0x18.z;
    out[0] = x;
    out[1] = k;
    out[2] = k;
    out[3] = k;
    out[4] = k;
    out[5] = y;
    out[6] = k;
    out[7] = k;
    out[8] = k;
    out[9] = k;
    out[10] = z;
    out[11] = k;

    if (src->field_0x0c.z != 0.0f) {
        f32 az = src->field_0x0c.z;
        f32 s = nw4r::math::SinFIdx(40.743664f * az);
        f32 c = nw4r::math::CosFIdx(40.743664f * az);
        Mtx m;
        m[0][0] = c;
        m[0][1] = -s;
        m[0][2] = 0.0f;
        m[0][3] = 0.0f;
        m[1][0] = s;
        m[1][1] = c;
        m[1][2] = 0.0f;
        m[1][3] = 0.0f;
        m[2][0] = 0.0f;
        m[2][1] = 0.0f;
        m[2][2] = 1.0f;
        m[2][3] = 0.0f;
        PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
    }
    if (src->field_0x0c.y != 0.0f) {
        f32 ay = src->field_0x0c.y;
        f32 s = nw4r::math::SinFIdx(40.743664f * ay);
        f32 c = nw4r::math::CosFIdx(40.743664f * ay);
        Mtx m;
        m[0][0] = c;
        m[0][1] = 0.0f;
        m[0][2] = s;
        m[0][3] = 0.0f;
        m[1][0] = 0.0f;
        m[1][1] = 1.0f;
        m[1][2] = 0.0f;
        m[1][3] = 0.0f;
        m[2][0] = -s;
        m[2][1] = 0.0f;
        m[2][2] = c;
        m[2][3] = 0.0f;
        PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
    }
    if (src->field_0x0c.x != 0.0f) {
        f32 ax = src->field_0x0c.x;
        f32 s = nw4r::math::SinFIdx(40.743664f * ax);
        f32 c = nw4r::math::CosFIdx(40.743664f * ax);
        Mtx m;
        m[0][0] = 1.0f;
        m[0][1] = 0.0f;
        m[0][2] = 0.0f;
        m[0][3] = 0.0f;
        m[1][0] = 0.0f;
        m[1][1] = c;
        m[1][2] = -s;
        m[1][3] = 0.0f;
        m[2][0] = 0.0f;
        m[2][1] = s;
        m[2][2] = c;
        m[2][3] = 0.0f;
        PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
    }

    out[3] = src->field_0x00.x + extra->field_0x08.x;
    out[7] = src->field_0x00.y + extra->field_0x08.y;
    out[11] = src->field_0x00.z + extra->field_0x08.z;
}

// Axis frame build (sibling of ColiBuildAxisFrameDiagonal): the 3x4 matrix diagonal
// comes from src->field_0x00[2] (a direction vector), the zero constant
// fills the rest, and three axis slots get src's corner plus a mixed pair
// of other's axis vectors. The four corner rows are written as whole VEC3
// copies so MWCC keeps all twelve stores (retail overwrites three with the
// axis slots instead of dropping the earlier k fills).
void ColiBuildAxisFrameMixed(CColiObject* out, CColiObject* src, CColiObject* other) {
    f32 x, y, z;
    z = src->field_0x00[2].z;
    y = src->field_0x00[2].y;
    x = src->field_0x00[2].x;
    out->field_0x00[0].x = x;
    out->field_0x00[0].y = 0.0f;
    out->field_0x00[0].z = 0.0f;
    out->field_0x00[1].x = 0.0f;
    out->field_0x00[1].y = 0.0f;
    out->field_0x00[1].z = y;
    out->field_0x00[2].x = 0.0f;
    out->field_0x00[2].y = 0.0f;
    out->field_0x00[2].z = 0.0f;
    out->field_0x00[3].x = 0.0f;
    out->field_0x00[3].y = z;
    out->field_0x00[3].z = 0.0f;
    out->field_0x00[1].x = src->field_0x00[0].x + other->field_0x00[0].z;
    out->field_0x00[2].y = src->field_0x00[0].y + other->field_0x00[1].x;
    out->field_0x00[3].z = src->field_0x00[0].z + other->field_0x00[1].y;
}

// Euler rotation composition (Rx * Ry * Rz)
// by premultiplying the running matrix with the corresponding rotation matrix
// (PSMTXConcat), except the first non-zero angle which is written directly
// into out (retail's direct-write vs concat split). When every angle is zero
// the result is the identity matrix.
void ColiBuildXformRotate(f32* out, const CColiXformSrc* src) {
    int count = 0;
    if (src->field_0x0c.z != 0.0f) {
        f32 az = src->field_0x0c.z;
        f32 s = nw4r::math::SinFIdx(40.743664f * az);
        f32 c = nw4r::math::CosFIdx(40.743664f * az);
        f32 ns = -s;
        out[0] = c;
        out[1] = ns;
        out[2] = 0.0f;
        out[3] = 0.0f;
        out[4] = s;
        out[5] = c;
        out[6] = 0.0f;
        out[7] = 0.0f;
        out[8] = 0.0f;
        out[9] = 0.0f;
        out[10] = 1.0f;
        out[11] = 0.0f;
        count++;
    }
    if (src->field_0x0c.y != 0.0f) {
        f32 ay = src->field_0x0c.y;
        f32 s = nw4r::math::SinFIdx(40.743664f * ay);
        f32 c = nw4r::math::CosFIdx(40.743664f * ay);
        f32 ns = -s;
        if (count != 0) {
            Mtx m;
            m[0][0] = c;
            m[0][1] = 0.0f;
            m[0][2] = s;
            m[0][3] = 0.0f;
            m[1][0] = 0.0f;
            m[1][1] = 1.0f;
            m[1][2] = 0.0f;
            m[1][3] = 0.0f;
            m[2][0] = ns;
            m[2][1] = 0.0f;
            m[2][2] = c;
            m[2][3] = 0.0f;
            PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
        } else {
            out[0] = c;
            out[1] = 0.0f;
            out[2] = s;
            out[3] = 0.0f;
            out[4] = 0.0f;
            out[5] = 1.0f;
            out[6] = 0.0f;
            out[7] = 0.0f;
            out[8] = ns;
            out[9] = 0.0f;
            out[10] = c;
            out[11] = 0.0f;
        }
        count++;
    }
    if (src->field_0x0c.x != 0.0f) {
        f32 ax = src->field_0x0c.x;
        f32 s = nw4r::math::SinFIdx(40.743664f * ax);
        f32 c = nw4r::math::CosFIdx(40.743664f * ax);
        f32 ns = -s;
        if (count != 0) {
            Mtx m;
            m[0][0] = 1.0f;
            m[0][1] = 0.0f;
            m[0][2] = 0.0f;
            m[0][3] = 0.0f;
            m[1][0] = 0.0f;
            m[1][1] = c;
            m[1][2] = ns;
            m[1][3] = 0.0f;
            m[2][0] = 0.0f;
            m[2][1] = s;
            m[2][2] = c;
            m[2][3] = 0.0f;
            PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
        } else {
            out[0] = 1.0f;
            out[1] = 0.0f;
            out[2] = 0.0f;
            out[3] = 0.0f;
            out[4] = 0.0f;
            out[5] = c;
            out[6] = ns;
            out[7] = 0.0f;
            out[8] = 0.0f;
            out[9] = s;
            out[10] = c;
            out[11] = 0.0f;
        }
        count++;
    }
    if (count == 0) {
        PSMTXIdentity((f32 (*)[4])out);
    }
}

// Build the rotation-scale matrix for src into out: a diagonal scale matrix
// from src->field_0x18, then premultiply by the Z / Y / X rotation matrices
// whenever the corresponding Euler angle is non-zero.
void ColiBuildXformRotScale(f32* out, const CColiXformSrc* src) {
    f32 k = 0.0f;
    f32 x = src->field_0x18.x;
    f32 y = src->field_0x18.y;
    f32 z = src->field_0x18.z;
    out[0] = x;
    out[0] = x;
    out[1] = k;
    out[2] = k;
    out[3] = k;
    out[4] = k;
    out[5] = y;
    out[6] = k;
    out[7] = k;
    out[8] = k;
    out[9] = k;
    out[10] = z;
    out[11] = k;

    if (src->field_0x0c.z != 0.0f) {
        f32 az = src->field_0x0c.z;
        f32 s = nw4r::math::SinFIdx(40.743664f * az);
        f32 c = nw4r::math::CosFIdx(40.743664f * az);
        Mtx m;
        m[0][0] = c;
        m[0][1] = -s;
        m[0][2] = 0.0f;
        m[0][3] = 0.0f;
        m[1][0] = s;
        m[1][1] = c;
        m[1][2] = 0.0f;
        m[1][3] = 0.0f;
        m[2][0] = 0.0f;
        m[2][1] = 0.0f;
        m[2][2] = 1.0f;
        m[2][3] = 0.0f;
        PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
    }
    if (src->field_0x0c.y != 0.0f) {
        f32 ay = src->field_0x0c.y;
        f32 s = nw4r::math::SinFIdx(40.743664f * ay);
        f32 c = nw4r::math::CosFIdx(40.743664f * ay);
        Mtx m;
        m[0][0] = c;
        m[0][1] = 0.0f;
        m[0][2] = s;
        m[0][3] = 0.0f;
        m[1][0] = 0.0f;
        m[1][1] = 1.0f;
        m[1][2] = 0.0f;
        m[1][3] = 0.0f;
        m[2][0] = -s;
        m[2][1] = 0.0f;
        m[2][2] = c;
        m[2][3] = 0.0f;
        PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
    }
    if (src->field_0x0c.x != 0.0f) {
        f32 ax = src->field_0x0c.x;
        f32 s = nw4r::math::SinFIdx(40.743664f * ax);
        f32 c = nw4r::math::CosFIdx(40.743664f * ax);
        Mtx m;
        m[0][0] = 1.0f;
        m[0][1] = 0.0f;
        m[0][2] = 0.0f;
        m[0][3] = 0.0f;
        m[1][0] = 0.0f;
        m[1][1] = c;
        m[1][2] = -s;
        m[1][3] = 0.0f;
        m[2][0] = 0.0f;
        m[2][1] = s;
        m[2][2] = c;
        m[2][3] = 0.0f;
        PSMTXConcat(m, (const f32 (*)[4])out, (f32 (*)[4])out);
    }
}

// name-guess: ColiBuildAxisFrameDiagonal -- diagonal 3x4 scale-matrix fill:
// other->field_0x00[2] (a direction vector) placed on the main diagonal,
// zero constant elsewhere. x/y/z locals drive FPR colors f3/f2/f1 matching
// retail; the sdata2 zero is read inline.
// NOTE: retail schedules the pooled-zero lfs after the three vector loads;
// our MWCC pins it at block entry under both -schedule states (on: hoisted
// ahead of the loads; off: sunk past the first store with f0 reuse), so the
// 4-insn rotation below is the closest reachable shape (wall class #11).
void ColiBuildAxisFrameDiagonal(CColiObject* self, const CColiObject* other) {
    f32 x, y, z;
    z = other->field_0x00[2].z;
    y = other->field_0x00[2].y;
    x = other->field_0x00[2].x;
    self->field_0x00[0].x = x;
    self->field_0x00[0].y = 0.0f;
    self->field_0x00[0].z = 0.0f;
    self->field_0x00[1].x = 0.0f;
    self->field_0x00[1].y = 0.0f;
    self->field_0x00[1].z = y;
    self->field_0x00[2].x = 0.0f;
    self->field_0x00[2].y = 0.0f;
    self->field_0x00[2].z = 0.0f;
    self->field_0x00[3].x = 0.0f;
    self->field_0x00[3].y = z;
    self->field_0x00[3].z = 0.0f;
}
