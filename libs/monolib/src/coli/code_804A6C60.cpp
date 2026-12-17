// Translation unit: monolib/src/coli/code_804A6C60


#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp> // CColiProc/CColiObjCall/CColiWork hierarchy
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/math/CMat34.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>


// Transform source handed to the matrix builders: the 9-float work buffer
// ColiLodBuildRecordMatrix fills (translation, Euler angles in radians,
// scale).
struct CColiXformSrc {
    VEC3 field_0x00;   // +0x00 translation
    VEC3 field_0x0c;   // +0x0c Euler angles (x, y, z)
    VEC3 field_0x18;   // +0x18 scale
};

// The draw record seen by the *Off builders: its +0x08 vector is added to
// the source translation to form the matrix translation column.
struct CColiXformExtra804A70F8 {
    u8 _00[0x08];        // +0x00 .. +0x07
    VEC3 field_0x08;     // +0x08 translation offset
};

// Matrix builders referenced by sColiXformDispatch (defined below).
void ColiBuildXformTranslate(ml::CMat34* mtx, VEC3* pos, CColiXformExtra804A70F8* extra);
void ColiBuildXformRotateOff(ml::CMat34* mtx, CColiXformSrc* src, CColiXformExtra804A70F8* extra);
void ColiBuildXformRotScaleOff(ml::CMat34* mtx, CColiXformSrc* src, CColiXformExtra804A70F8* extra);
void ColiBuildXformScaleOff(ml::CMat34* mtx, CColiXformSrc* src, CColiXformExtra804A70F8* extra);
void ColiBuildXformRotate(ml::CMat34* mtx, CColiXformSrc* src);
void ColiBuildXformRotScale(ml::CMat34* mtx, CColiXformSrc* src);
void ColiBuildXformScale(ml::CMat34* mtx, CColiXformSrc* src);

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

extern "C" u32 sColiXformDispatch[0x8] = { (u32)&ColiBuildXformTranslate, (u32)&ColiBuildXformRotateOff, (u32)&ColiBuildXformRotScaleOff, (u32)&ColiBuildXformScaleOff, (u32)&ColiBuildXformRotate, (u32)&ColiBuildXformRotScale, (u32)&ColiBuildXformScale, 0x00000000 };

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

// Pure translation: identity rotation, translation column pos + extra offset.
void ColiBuildXformTranslate(ml::CMat34* mtx, VEC3* pos,
                             CColiXformExtra804A70F8* extra) {
    mtx->set(1.0f, 0.0f, 0.0f, pos->x + extra->field_0x08.x,
             0.0f, 1.0f, 0.0f, pos->y + extra->field_0x08.y,
             0.0f, 0.0f, 1.0f, pos->z + extra->field_0x08.z);
}

// Euler rotation (X, then Y, then Z concatenated on) plus translation: the
// first non-zero angle sets the matrix (CMat34::setRot*), each later one is
// concatenated on (CMat34::addRot*); with every angle zero the rotation part
// is the identity. The translation column is src + extra offset.
void ColiBuildXformRotateOff(ml::CMat34* mtx, CColiXformSrc* src,
                             CColiXformExtra804A70F8* extra) {
    int count = 0;
    if (src->field_0x0c.x) {
        mtx->setRotX(src->field_0x0c.x);
        count++;
    }
    if (src->field_0x0c.y) {
        if (count != 0) {
            mtx->addRotY(src->field_0x0c.y);
        } else {
            mtx->setRotY(src->field_0x0c.y);
        }
        count++;
    }
    if (src->field_0x0c.z) {
        if (count != 0) {
            mtx->addRotZ(src->field_0x0c.z);
        } else {
            mtx->setRotZ(src->field_0x0c.z);
        }
    } else if (count == 0) {
        mtx->setUnit();
    }
    mtx->m[0][3] = src->field_0x00.x + extra->field_0x08.x;
    mtx->m[1][3] = src->field_0x00.y + extra->field_0x08.y;
    mtx->m[2][3] = src->field_0x00.z + extra->field_0x08.z;
}

// ColiBuildXformRotScale followed by the translation column src + extra
// offset.
void ColiBuildXformRotScaleOff(ml::CMat34* mtx, CColiXformSrc* src,
                               CColiXformExtra804A70F8* extra) {
    mtx->setScale(src->field_0x18.x, src->field_0x18.y, src->field_0x18.z);
    if (src->field_0x0c.z) {
        mtx->addRotZ(src->field_0x0c.z);
    }
    if (src->field_0x0c.y) {
        mtx->addRotY(src->field_0x0c.y);
    }
    if (src->field_0x0c.x) {
        mtx->addRotX(src->field_0x0c.x);
    }
    mtx->m[0][3] = src->field_0x00.x + extra->field_0x08.x;
    mtx->m[1][3] = src->field_0x00.y + extra->field_0x08.y;
    mtx->m[2][3] = src->field_0x00.z + extra->field_0x08.z;
}

// Scale matrix plus the translation column src + extra offset.
void ColiBuildXformScaleOff(ml::CMat34* mtx, CColiXformSrc* src,
                             CColiXformExtra804A70F8* extra) {
    mtx->setScale(src->field_0x18.x, src->field_0x18.y, src->field_0x18.z);
    mtx->m[0][3] = src->field_0x00.x + extra->field_0x08.x;
    mtx->m[1][3] = src->field_0x00.y + extra->field_0x08.y;
    mtx->m[2][3] = src->field_0x00.z + extra->field_0x08.z;
}

// Euler rotation (Z, then Y, then X concatenated on): the first non-zero
// angle sets the matrix (CMat34::setRot*), each later one is concatenated on
// (CMat34::addRot*). With every angle zero the result is the identity.
void ColiBuildXformRotate(ml::CMat34* mtx, CColiXformSrc* src) {
    int count = 0;
    if (src->field_0x0c.z) {
        mtx->setRotZ(src->field_0x0c.z);
        count++;
    }
    if (src->field_0x0c.y) {
        if (count != 0) {
            mtx->addRotY(src->field_0x0c.y);
        } else {
            mtx->setRotY(src->field_0x0c.y);
        }
        count++;
    }
    if (src->field_0x0c.x) {
        if (count != 0) {
            mtx->addRotX(src->field_0x0c.x);
        } else {
            mtx->setRotX(src->field_0x0c.x);
        }
    } else if (count == 0) {
        mtx->setUnit();
    }
}

// Scale matrix from src->field_0x18, then the Z / Y / X rotations
// concatenated on for every non-zero Euler angle.
void ColiBuildXformRotScale(ml::CMat34* mtx, CColiXformSrc* src) {
    mtx->setScale(src->field_0x18.x, src->field_0x18.y, src->field_0x18.z);
    if (src->field_0x0c.z) {
        mtx->addRotZ(src->field_0x0c.z);
    }
    if (src->field_0x0c.y) {
        mtx->addRotY(src->field_0x0c.y);
    }
    if (src->field_0x0c.x) {
        mtx->addRotX(src->field_0x0c.x);
    }
}

// Scale matrix from src->field_0x18.
void ColiBuildXformScale(ml::CMat34* mtx, CColiXformSrc* src) {
    mtx->setScale(src->field_0x18.x, src->field_0x18.y, src->field_0x18.z);
}
