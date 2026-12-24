// Translation unit: monolib/src/coli/code_804A6C60


#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp> // CColiProc/CColiObjCall/CColiWork hierarchy
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/lod/LODMemMan.hpp>
#include <monolib/math/CMat34.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>


// Matrix builders referenced by sColiXformDispatch (defined below).
void ColiBuildXformTranslate(ml::CMat34* mtx, LodTransform* src, LodNode* node);
void ColiBuildXformRotateOff(ml::CMat34* mtx, LodTransform* src, LodNode* node);
void ColiBuildXformRotScaleOff(ml::CMat34* mtx, LodTransform* src, LodNode* node);
void ColiBuildXformScaleOff(ml::CMat34* mtx, LodTransform* src, LodNode* node);
void ColiBuildXformRotate(ml::CMat34* mtx, LodTransform* src, LodNode* node);
void ColiBuildXformRotScale(ml::CMat34* mtx, LodTransform* src, LodNode* node);
void ColiBuildXformScale(ml::CMat34* mtx, LodTransform* src, LodNode* node);

// Builds the matrix of a node from its transform, by LodNode::mXformType.
typedef void (*LodXformFn)(ml::CMat34* mtx, LodTransform* src, LodNode* node);

LodXformFn sColiXformDispatch[8] = {
    &ColiBuildXformTranslate,
    &ColiBuildXformRotateOff,
    &ColiBuildXformRotScaleOff,
    &ColiBuildXformScaleOff,
    &ColiBuildXformRotate,
    &ColiBuildXformRotScale,
    &ColiBuildXformScale,
};

// Matrix of a node at the current frame: starts from its rest values and
// replaces those that have a curve.
void ColiLodBuildRecordMatrix(ml::CMat34* mtx, LodNode* node) {
    u16 idx = node->mCurveList;
    u32 entry = sLodCurveListOffsets[idx];
    u16* pair = &sLodCurveLists[entry];
    u16 count = *pair;
    f32 buf[9] = {0};
    s32 i = 0;
    buf[3] = node->mRot.x;
    buf[4] = node->mRot.y;
    buf[5] = node->mRot.z;
    buf[6] = node->mScale.x;
    buf[7] = node->mScale.y;
    buf[8] = node->mScale.z;
    while (i < count) {
        LOD::LODCurve* rec =
            &sLodCurves[(u32)pair[1]];
        buf[rec->mKind] = LOD::LODCurve::evalHermite(rec);
        pair++;
        i++;
    }
    sColiXformDispatch[node->mXformType](mtx, (LodTransform*)buf, node);
    if (node->mFlags & 0x2) {
        PSMTXConcat(node->mMtx, mtx->mtx, mtx->mtx);
    }
}

// Value of the visibility curve of a moving element's collision.
s32 ColiLodLookupRecordBin(const LODColiRecord* record) {
    u32 idx = record->mCurveList;
    u32 n = sLodCurveListOffsets[idx];
    u16 h = sLodCurveLists[n + 1];
    LOD::LODCurve* rec =
        &sLodCurves[h];
    return rec->isVisible();
}

// Pure translation: identity rotation, translation column.
void ColiBuildXformTranslate(ml::CMat34* mtx, LodTransform* src, LodNode* node) {
    mtx->set(1.0f, 0.0f, 0.0f, src->mPos.x + node->mPos.x,
             0.0f, 1.0f, 0.0f, src->mPos.y + node->mPos.y,
             0.0f, 0.0f, 1.0f, src->mPos.z + node->mPos.z);
}

// Euler rotation (X, then Y, then Z concatenated on) plus translation: the
// first non-zero angle sets the matrix (CMat34::setRot*), each later one is
// concatenated on (CMat34::addRot*); with every angle zero the rotation part
// is the identity. The translation column is mPos + node offset.
void ColiBuildXformRotateOff(ml::CMat34* mtx, LodTransform* src, LodNode* node) {
    int count = 0;
    if (src->mRot.x) {
        mtx->setRotX(src->mRot.x);
        count++;
    }
    if (src->mRot.y) {
        if (count != 0) {
            mtx->addRotY(src->mRot.y);
        } else {
            mtx->setRotY(src->mRot.y);
        }
        count++;
    }
    if (src->mRot.z) {
        if (count != 0) {
            mtx->addRotZ(src->mRot.z);
        } else {
            mtx->setRotZ(src->mRot.z);
        }
    } else if (count == 0) {
        mtx->setUnit();
    }
    mtx->m[0][3] = src->mPos.x + node->mPos.x;
    mtx->m[1][3] = src->mPos.y + node->mPos.y;
    mtx->m[2][3] = src->mPos.z + node->mPos.z;
}

// ColiBuildXformRotScale followed by the translation column mPos + node
// offset.
void ColiBuildXformRotScaleOff(ml::CMat34* mtx, LodTransform* src, LodNode* node) {
    mtx->setScale(src->mScale.x, src->mScale.y, src->mScale.z);
    if (src->mRot.z) {
        mtx->addRotZ(src->mRot.z);
    }
    if (src->mRot.y) {
        mtx->addRotY(src->mRot.y);
    }
    if (src->mRot.x) {
        mtx->addRotX(src->mRot.x);
    }
    mtx->m[0][3] = src->mPos.x + node->mPos.x;
    mtx->m[1][3] = src->mPos.y + node->mPos.y;
    mtx->m[2][3] = src->mPos.z + node->mPos.z;
}

// Scale matrix plus the translation column mPos + node offset.
void ColiBuildXformScaleOff(ml::CMat34* mtx, LodTransform* src, LodNode* node) {
    mtx->setScale(src->mScale.x, src->mScale.y, src->mScale.z);
    mtx->m[0][3] = src->mPos.x + node->mPos.x;
    mtx->m[1][3] = src->mPos.y + node->mPos.y;
    mtx->m[2][3] = src->mPos.z + node->mPos.z;
}

// Euler rotation (Z, then Y, then X concatenated on): the first non-zero
// angle sets the matrix (CMat34::setRot*), each later one is concatenated on
// (CMat34::addRot*). With every angle zero the result is the identity.
void ColiBuildXformRotate(ml::CMat34* mtx, LodTransform* src, LodNode* node) {
    int count = 0;
    if (src->mRot.z) {
        mtx->setRotZ(src->mRot.z);
        count++;
    }
    if (src->mRot.y) {
        if (count != 0) {
            mtx->addRotY(src->mRot.y);
        } else {
            mtx->setRotY(src->mRot.y);
        }
        count++;
    }
    if (src->mRot.x) {
        if (count != 0) {
            mtx->addRotX(src->mRot.x);
        } else {
            mtx->setRotX(src->mRot.x);
        }
    } else if (count == 0) {
        mtx->setUnit();
    }
}

// Scale matrix, then the Z / Y / X rotations
// concatenated on for every non-zero Euler angle.
void ColiBuildXformRotScale(ml::CMat34* mtx, LodTransform* src, LodNode* node) {
    mtx->setScale(src->mScale.x, src->mScale.y, src->mScale.z);
    if (src->mRot.z) {
        mtx->addRotZ(src->mRot.z);
    }
    if (src->mRot.y) {
        mtx->addRotY(src->mRot.y);
    }
    if (src->mRot.x) {
        mtx->addRotX(src->mRot.x);
    }
}

// Scale matrix.
void ColiBuildXformScale(ml::CMat34* mtx, LodTransform* src, LodNode* node) {
    mtx->setScale(src->mScale.x, src->mScale.y, src->mScale.z);
}
