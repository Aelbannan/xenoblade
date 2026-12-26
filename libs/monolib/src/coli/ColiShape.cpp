#include "nw4r_g3d.mch"
#include <types.h>
#include <string.h>
#include "monolib/coli/CTaskColiManager.hpp"
#include <monolib/coli/CColiProc.hpp>
#include "monolib/coli/ColiShape.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/MTX.h>
#include <nw4r/math.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>
#include <nw4r/db/db_assert.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// A shape whose bone the model lacks follows the model itself.
void ColiBindNode(CColiHead* head, const char* name, CScnItemModelNw4r* model, const u8* data) {
    head->flags = 0;
    int num = (int)nw4r::g3d::ResMdl(model->mResMdl).GetResNodeNumEntries();
    for (int i = 0; i < num; i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->mResMdl).GetResNode(i);
        if (strcmp(name, node.GetName()) == 0) {
            head->nodeId = (s16)node.GetMtxID();
            return;
        }
    }
    head->nodeId = 0;
    head->flags |= COLI_HEAD_NO_NODE;
}

// Missing bones become matrices 0 and 1.
void ColiBindNodePair(CColiCapsuleShape* capsule, const char* name, CScnItemModelNw4r* model, const u8* data) {
    const CColiCapsulePair* pair = (const CColiCapsulePair*)data;
    const char* name2 = g_coliSpecTable->getData<char>(pair->nameOffset);
    int num = (int)nw4r::g3d::ResMdl(model->mResMdl).GetResNodeNumEntries();
    u32 flags = 0;
    capsule->flags = (u16)flags;
    for (int i = 0; i < num; i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->mResMdl).GetResNode(i);
        if (!(flags & 1)) {
            if (strcmp(name, node.GetName()) == 0) {
                capsule->nodeId = (s16)node.GetMtxID();
                flags |= 1;
                if (flags == 3) return;
            }
        }
        if (!(flags & 2)) {
            if (strcmp(name2, node.GetName()) == 0) {
                capsule->nodeId2 = (s16)node.GetMtxID();
                flags |= 2;
                if (flags == 3) return;
            }
        }
    }
    if (!(flags & 1)) capsule->nodeId = 0;
    if (!(flags & 2)) capsule->nodeId2 = 1;
}

// The node's own body follows this bone.
void ColiBindBody(CColiHead* head, const char* name, CScnItemModelNw4r* model, const u8* data) {
    const CColiCylinderSeed* v = (const CColiCylinderSeed*)data;
    int num = (int)nw4r::g3d::ResMdl(model->mResMdl).GetResNodeNumEntries();
    for (int i = 0; i < num; i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->mResMdl).GetResNode(i);
        if (strcmp(name, node.GetName()) == 0) {
            g_coliBodyNode = (s16)node.GetMtxID();
            g_coliBodySize->x = v->size.radius;
            g_coliBodySize->y = v->size.top - v->size.bottom;
            return;
        }
    }
}

// name-guess: the matrix a shape follows.
static inline void getNodeMtx(const nw4r::math::MTX34*& mtx, const CColiHead* head, CScnItemModelNw4r* model) {
    if (head->flags & COLI_HEAD_NO_NODE) {
        mtx = model->mScnMdl->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        mtx = &model->mScnMdl->GetWldMtxArray()[head->nodeId];
    }
}

void ColiUpdateSphere(CColiSphereShape* sphere, CScnItemModelNw4r* model, const u8* data) {
    const CColiCenteredSphereSeed* seed = (const CColiCenteredSphereSeed*)data;
    const nw4r::math::MTX34* src;
    getNodeMtx(src, sphere, model);

    sphere->pos.set(src->_03, src->_13, src->_23);

    nw4r::math::VEC3 n(seed->radius, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);

    sphere->radius = nw4r::math::VEC3Len(&n);
    sphere->flags |= COLI_HEAD_UPDATED;
    ColiExpandSphere(sphere);
}

void ColiUpdateSphereOffset(CColiSphereShape* sphere, CScnItemModelNw4r* model, const u8* data) {
    const CColiSphereSeed* seed = (const CColiSphereSeed*)data;
    const nw4r::math::MTX34* src;
    getNodeMtx(src, sphere, model);
    Vec outv;
    PSMTXMultVec(*src, &seed->pos, &outv);
    sphere->pos.set(outv.x, outv.y, outv.z);

    nw4r::math::VEC3 n(seed->radius, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);

    sphere->radius = nw4r::math::VEC3Len(&n);
    sphere->flags |= COLI_HEAD_UPDATED;
    ColiExpandSphere(sphere);
}

void ColiUpdateCylinder(CColiCylinderShape* cylinder, CScnItemModelNw4r* model, const u8* data) {
    const CColiCylinderSize* seed = (const CColiCylinderSize*)data;
    const nw4r::math::MTX34* src;
    getNodeMtx(src, cylinder, model);

    cylinder->pos.set(src->_03, src->_13, src->_23);

    nw4r::math::VEC3 n(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);

    f32 mag = nw4r::math::VEC3Len(&n);
    cylinder->size.bottom = seed->bottom * mag;
    cylinder->size.top = seed->top * mag;
    cylinder->size.radius = seed->radius * mag;
    cylinder->flags |= COLI_HEAD_UPDATED;
    ColiExpandCylinder(cylinder);
}

void ColiUpdateCylinderOffset(CColiCylinderShape* cylinder, CScnItemModelNw4r* model, const u8* data) {
    const CColiCylinderSeed* seed = (const CColiCylinderSeed*)data;
    const nw4r::math::MTX34* src;
    getNodeMtx(src, cylinder, model);
    Vec outv;
    PSMTXMultVec(*src, &seed->pos, &outv);
    cylinder->pos.set(outv.x, outv.y, outv.z);

    nw4r::math::VEC3 n(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);
    f32 mag = nw4r::math::VEC3Len(&n);

    cylinder->size.bottom = seed->size.bottom * mag;
    cylinder->size.top = seed->size.top * mag;
    cylinder->size.radius = seed->size.radius * mag;
    cylinder->flags |= COLI_HEAD_UPDATED;
    ColiExpandCylinder(cylinder);
}

// The matrix scales a capsule of length 1 and diameter 1 along y.
void ColiUpdateCapsuleMtx(CColiCapsuleShape* capsule, CScnItemModelNw4r* model, const u8* data) {
    const nw4r::math::MTX34* seed = (const nw4r::math::MTX34*)data;
    const nw4r::math::MTX34* src;
    getNodeMtx(src, capsule, model);

    nw4r::math::MTX34 mtx;
    PSMTXConcat(*src, *seed, mtx);

    nw4r::math::VEC3 v(0.0f, 0.5f, 0.0f);

    nw4r::math::VEC3TransformNormal(&v, &mtx, &v);

    capsule->posA.set(mtx._03 + v.x, mtx._13 + v.y, mtx._23 + v.z);
    capsule->posB.set(mtx._03 - v.x, mtx._13 - v.y, mtx._23 - v.z);
    nw4r::math::VEC3Sub(capsule->dir, capsule->posB, capsule->posA);
    capsule->lenSq = ml::CVec3::dot(capsule->dir, capsule->dir);

    v.x = 1.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    nw4r::math::VEC3TransformNormal(&v, &mtx, &v);
    capsule->radius = 0.5f * nw4r::math::VEC3Len(&v);
    capsule->flags |= COLI_HEAD_UPDATED;
    ColiExpandCapsule(capsule);
}

void ColiUpdateCapsulePair(CColiCapsuleShape* capsule, CScnItemModelNw4r* model, const u8* data) {
    const CColiCapsulePair* seed = (const CColiCapsulePair*)data;
    const f32 radius = seed->radius;
    const nw4r::math::MTX34* srcA = &model->mScnMdl->GetWldMtxArray()[capsule->nodeId];
    const nw4r::math::MTX34* srcB = &model->mScnMdl->GetWldMtxArray()[capsule->nodeId2];

    capsule->posA.set(srcA->_03, srcA->_13, srcA->_23);
    capsule->posB.set(srcB->_03, srcB->_13, srcB->_23);
    nw4r::math::VEC3Sub(capsule->dir, capsule->posB, capsule->posA);
    capsule->lenSq = ml::CVec3::dot(capsule->dir, capsule->dir);

    nw4r::math::VEC3 n;
    n.x = radius;
    n.y = 0.0f;
    n.z = 0.0f;
    nw4r::math::VEC3TransformNormal(&n, srcA, &n);
    capsule->radius = nw4r::math::VEC3Len(&n);
    capsule->flags |= COLI_HEAD_UPDATED;
    ColiExpandCapsule(capsule);
}

void ColiUpdateBox(CColiBoxShape* shape, CScnItemModelNw4r* model, const u8* data) {
    const CColiBoxSeed* seed = (const CColiBoxSeed*)data;
    const nw4r::math::MTX34* src;
    getNodeMtx(src, shape, model);

    PSMTXConcat(*src, seed->mtx, shape->world);
    PSMTXInverse(shape->world, shape->toLocal);

    nw4r::math::VEC3 n;

    shape->extents.set(seed->extents.x, seed->extents.y, seed->extents.z);
    nw4r::math::VEC3TransformNormal(&n, &shape->world, shape->extents);

    shape->radius = nw4r::math::VEC3Len(&n);
    shape->flags |= COLI_HEAD_UPDATED;
    ColiExpandBox(shape);
}

void ColiUpdateMesh(CColiMeshShape* mesh, CScnItemModelNw4r* model, const u8* data) {
    const CColiMeshEntry* seed = (const CColiMeshEntry*)data;
    const nw4r::math::MTX34* src;
    getNodeMtx(src, mesh, model);

    ml::CMat34 world;
    PSMTXCopy(*src, world.mtx);
    mesh->world = world;
    PSMTXInverse(*src, mesh->toLocal.mtx);

    nw4r::math::VEC3 n(seed->radius, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, mesh->world, &n);
    mesh->radius = nw4r::math::VEC3Len(&n);
    mesh->flags |= COLI_HEAD_UPDATED;
    ColiExpandMesh(mesh);
}

// Sets the body to a cylinder standing on the lower end.
void ColiUpdateBody(CColiHead* head, CScnItemModelNw4r* model, const u8* data) {
    const CColiCylinderSeed* seed = (const CColiCylinderSeed*)data;
    const s16 idx = g_coliBodyNode;
    const nw4r::math::MTX34* src = &model->mScnMdl->GetWldMtxArray()[idx];

    PSMTXMultVec(*src, &seed->pos, *g_coliBodyPos);

    nw4r::math::VEC3 n(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);
    f32 mag = nw4r::math::VEC3Len(&n);

    ml::CVec3* size = g_coliBodySize;
    size->x = seed->size.radius * mag;
    size->y = seed->size.top * mag;
    size->z = seed->size.bottom * mag;
    g_coliBodyPos->y += g_coliBodySize->z;
    g_coliBodySize->y -= g_coliBodySize->z;

    if (g_coliBounds->mMax.x < g_coliBodyPos->x + g_coliBodySize->x)
        g_coliBounds->mMax.x = g_coliBodyPos->x + g_coliBodySize->x;
    if (g_coliBounds->mMin.x > g_coliBodyPos->x - g_coliBodySize->x)
        g_coliBounds->mMin.x = g_coliBodyPos->x - g_coliBodySize->x;
    if (g_coliBounds->mMax.z < g_coliBodyPos->z + g_coliBodySize->x)
        g_coliBounds->mMax.z = g_coliBodyPos->z + g_coliBodySize->x;
    if (g_coliBounds->mMin.z > g_coliBodyPos->z - g_coliBodySize->x)
        g_coliBounds->mMin.z = g_coliBodyPos->z - g_coliBodySize->x;
    if (g_coliBounds->mMax.y < g_coliBodyPos->y + g_coliBodySize->y)
        g_coliBounds->mMax.y = g_coliBodyPos->y + g_coliBodySize->y;
    if (g_coliBounds->mMin.y > g_coliBodyPos->y)
        g_coliBounds->mMin.y = g_coliBodyPos->y;
}

static inline void ColiGrowMax(int i, const f32& center, f32 radius) {
    if (g_coliBounds->mMax.v[i] < center + radius) g_coliBounds->mMax.v[i] = center + radius;
}

static inline void ColiGrowMin(int i, const f32& center, f32 radius) {
    if (g_coliBounds->mMin.v[i] > center - radius) g_coliBounds->mMin.v[i] = center - radius;
}

void ColiExpandSphere(CColiSphereShape* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->pos.v[i], p->radius);
        ColiGrowMin(i, p->pos.v[i], p->radius);
    }
}

// Takes the top for the lower end too; `bottom` is not looked at.
void ColiExpandCylinder(CColiCylinderShape* p) {
    if (g_coliBounds->mMax.x < p->pos.x + p->size.radius) {
        g_coliBounds->mMax.x = p->pos.x + p->size.radius;
    }
    if (g_coliBounds->mMin.x > p->pos.x - p->size.radius) {
        g_coliBounds->mMin.x = p->pos.x - p->size.radius;
    }
    if (g_coliBounds->mMax.z < p->pos.z + p->size.radius) {
        g_coliBounds->mMax.z = p->pos.z + p->size.radius;
    }
    if (g_coliBounds->mMin.z > p->pos.z - p->size.radius) {
        g_coliBounds->mMin.z = p->pos.z - p->size.radius;
    }
    if (g_coliBounds->mMax.y < p->pos.y + p->size.top) {
        g_coliBounds->mMax.y = p->pos.y + p->size.top;
    }
    if (g_coliBounds->mMin.y > p->pos.y - p->size.top) {
        g_coliBounds->mMin.y = p->pos.y - p->size.top;
    }
}

void ColiExpandCapsule(CColiCapsuleShape* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->posA.v[i], p->radius);
        ColiGrowMin(i, p->posA.v[i], p->radius);
        ColiGrowMax(i, p->posB.v[i], p->radius);
        ColiGrowMin(i, p->posB.v[i], p->radius);
    }
}

void ColiExpandBox(CColiBoxShape* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->world.m[i][3], p->radius);
        ColiGrowMin(i, p->world.m[i][3], p->radius);
    }
}

void ColiExpandMesh(CColiMeshShape* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->world.m[i][3], p->radius);
        ColiGrowMin(i, p->world.m[i][3], p->radius);
    }
}

void ColiExpandBody() {
    if (g_coliBounds->mMax.x < g_coliBodyPos->x + g_coliBodySize->x) {
        g_coliBounds->mMax.x = g_coliBodySize->x + g_coliBodyPos->x;
    }
    if (g_coliBounds->mMin.x > g_coliBodyPos->x - g_coliBodySize->x) {
        g_coliBounds->mMin.x = g_coliBodyPos->x - g_coliBodySize->x;
    }
    if (g_coliBounds->mMax.z < g_coliBodyPos->z + g_coliBodySize->x) {
        g_coliBounds->mMax.z = g_coliBodySize->x + g_coliBodyPos->z;
    }
    if (g_coliBounds->mMin.z > g_coliBodyPos->z - g_coliBodySize->x) {
        g_coliBounds->mMin.z = g_coliBodyPos->z - g_coliBodySize->x;
    }
    if (g_coliBounds->mMax.y < g_coliBodyPos->y + g_coliBodySize->y) {
        g_coliBounds->mMax.y = g_coliBodySize->y + g_coliBodyPos->y;
    }
    if (g_coliBounds->mMin.y > g_coliBodyPos->y) {
        g_coliBounds->mMin.y = g_coliBodyPos->y;
    }
}

void CColiHead::stepBoneMtx(CColiMtxOut* dst, CScnItemModelNw4r* model) {
    dst->old = dst->cur;
    dst->cur.world = model->mScnMdl->GetWldMtxArray()[nodeId];
    PSMTXInverse(dst->cur.world, dst->cur.inverse);
}

void CColiHead::initBoneMtx(CColiMtxOut* dst, CScnItemModelNw4r* model) {
    dst->cur.world = model->mScnMdl->GetWldMtxArray()[nodeId];
    PSMTXInverse(dst->cur.world, dst->cur.inverse);
    dst->old = dst->cur;
}

s16 ColiSpecPayloadSize[10] = { 4, 0x10, 0xC, 0x18, 0x30, 8, 0x3C, 0x14, 0x18, 0 };
s16 ColiSpecRecordSize[10] = { 0x14, 0x14, 0x1C, 0x1C, 0x34, 0x34, 0x74, 0x68, 0, 0 };
s16 ColiSpecShapeColumn[10] = { 0, 0, 1, 1, 2, 2, 3, 4, 0, 0 };

CColiBindFn ColiSpecBindHandlers[9] = {
    &ColiBindNode, &ColiBindNode, &ColiBindNode,
    &ColiBindNode, &ColiBindNode, (CColiBindFn)&ColiBindNodePair,
    &ColiBindNode, &ColiBindNode, (CColiBindFn)&ColiBindBody,
};
CColiUpdateFn ColiSpecUpdateHandlers[9] = {
    (CColiUpdateFn)&ColiUpdateSphere, (CColiUpdateFn)&ColiUpdateSphereOffset, (CColiUpdateFn)&ColiUpdateCylinder,
    (CColiUpdateFn)&ColiUpdateCylinderOffset, (CColiUpdateFn)&ColiUpdateCapsuleMtx, (CColiUpdateFn)&ColiUpdateCapsulePair,
    (CColiUpdateFn)&ColiUpdateBox, (CColiUpdateFn)&ColiUpdateMesh, (CColiUpdateFn)&ColiUpdateBody,
};
CColiExpandFn ColiSpecExpandHandlers[9] = {
    (CColiExpandFn)&ColiExpandSphere, (CColiExpandFn)&ColiExpandSphere, (CColiExpandFn)&ColiExpandCylinder,
    (CColiExpandFn)&ColiExpandCylinder, (CColiExpandFn)&ColiExpandCapsule, (CColiExpandFn)&ColiExpandCapsule,
    (CColiExpandFn)&ColiExpandBox, (CColiExpandFn)&ColiExpandMesh, (CColiExpandFn)&ColiExpandBody,
};
