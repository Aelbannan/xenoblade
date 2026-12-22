#include "nw4r_g3d.mch"
#include <harness_catalog.h>
#include <string.h>
#include "monolib/coli/CTaskColiManager.hpp"
#include <monolib/coli/CColiProc.hpp> // CColiResCall (the mover object this TU updates)
#include "monolib/coli/code_804B2FF0.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/MTX.h>
#include <nw4r/math.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>
#include <nw4r/db/db_assert.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// sColiWalkState (CColiManCall) is defined in CTaskColiManager.cpp.

// ---------------------------------------------------------------------------
// Coli_FindNodeByName: scan the model's node table for the node named `name` and
// store its matrix id as the collision node's bone index. On failure, clear
// the index and set flag bit 1 so the matrix-source selectors fall back to
// the root matrix.
// ---------------------------------------------------------------------------
void Coli_FindNodeByName(CColiHead* head, const char* name, CScnItemModelNw4r* model, const u8* data) {
    head->flags = 0;
    int num = (int)nw4r::g3d::ResMdl(model->field_0x146C).GetResNodeNumEntries();
    for (int i = 0; i < num; i++) {
        nw4r::g3d::ResNode node =
            nw4r::g3d::ResMdl(model->field_0x146C).GetResNode(i);
        if (strcmp(name, node.GetName()) == 0) {
            head->index = (s16)node.GetMtxID();
            return;
        }
    }
    head->index = 0;
    head->flags |= 2;
}

// ---------------------------------------------------------------------------
// ColiFindNodePair: scan the model's node table for up to two node names - the
// caller's `name` and a second name taken from the shared name table - and
// record each match's matrix id into capsule->index / capsule->index2. Both found
// (flags == 3) exits early; unmatched indices fall back to 0 / 1.
// ---------------------------------------------------------------------------
void ColiFindNodePair(CColiCapsuleNode* capsule, const char* name, CScnItemModelNw4r* model, const u8* data) {
    const CNameRef* ref = (const CNameRef*)data;
    const char* name2 = g_coliSpecTable + ref->offset;
    int num = (int)nw4r::g3d::ResMdl(model->field_0x146C).GetResNodeNumEntries();
    u32 flags = 0;
    capsule->flags = (u16)flags;
    for (int i = 0; i < num; i++) {
        nw4r::g3d::ResNode node =
            nw4r::g3d::ResMdl(model->field_0x146C).GetResNode(i);
        if (!(flags & 1)) {
            if (strcmp(name, node.GetName()) == 0) {
                capsule->index = (s16)node.GetMtxID();
                flags |= 1;
                if (flags == 3) return;
            }
        }
        if (!(flags & 2)) {
            if (strcmp(name2, node.GetName()) == 0) {
                capsule->index2 = (s16)node.GetMtxID();
                flags |= 2;
                if (flags == 3) return;
            }
        }
    }
    if (!(flags & 1)) capsule->index = 0;
    if (!(flags & 2)) capsule->index2 = 1;
}

// ---------------------------------------------------------------------------
// Coli_FindNodeRecord: node-lookup sibling of Coli_FindNodeByName - records the matched
// node's matrix id into the shared master-node index and folds a source
// vector's x/y/z into the shared half-extent (ay = y - z).
// ---------------------------------------------------------------------------
void Coli_FindNodeRecord(CColiHead* head, const char* name, CScnItemModelNw4r* model, const u8* data) {
    const CColiPosVec* v = (const CColiPosVec*)data;
    int num = (int)nw4r::g3d::ResMdl(model->field_0x146C).GetResNodeNumEntries();
    for (int i = 0; i < num; i++) {
        nw4r::g3d::ResNode node =
            nw4r::g3d::ResMdl(model->field_0x146C).GetResNode(i);
        if (strcmp(name, node.GetName()) == 0) {
            g_coliNodeIndex = (s16)node.GetMtxID();
            g_coliHalfExtent->x = v->v.x;
            g_coliHalfExtent->y = v->v.y - v->v.z;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// ColiSetSphereMtx: copy the source matrix's translation column into the
// sphere's position, derive the sphere radius from the transformed
// (x, 0, 0) normal, and expand the global AABB around the new position.
// ---------------------------------------------------------------------------
void ColiSetSphereMtx(CColiSphereOb* sphere, CScnItemModelNw4r* model, const u8* data) {
    const Vec* other = (const Vec*)data;
    const nw4r::math::MTX34* src;
    if (sphere->flags & 2) {
        src = model->field_0x147C->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        src = &model->field_0x147C->GetWldMtxArray()[sphere->index];
    }

    sphere->pos.set(src->_03, src->_13, src->_23);

    nw4r::math::VEC3 n(other->x, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);

    // Direct field uses: the first read is store-forwarded (frsp) from the
    // call result; later reads (across aliasing stores) reload from memory.
    sphere->radius = nw4r::math::VEC3Len(&n);
    sphere->flags |= 1;
    ColiExpandSphere(sphere);
}

// ---------------------------------------------------------------------------
// ColiXformSphere: transform a sphere collision object's center into parent
// space, derive its radius from the transformed (z,0,0) normal, and expand
// the global AABB.
// ---------------------------------------------------------------------------
void ColiXformSphere(CColiSphereOb* sphere, CScnItemModelNw4r* model, const u8* data) {
    const CColiSphereSeed* other = (const CColiSphereSeed*)data;
    const nw4r::math::MTX34* src;
    if (sphere->flags & 2) {
        src = model->field_0x147C->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        src = &model->field_0x147C->GetWldMtxArray()[sphere->index];
    }

    Vec outv;
    PSMTXMultVec(*src, &other->pos, &outv);
    sphere->pos.set(outv.x, outv.y, outv.z);

    nw4r::math::VEC3 n(other->radius, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);

    // Radius stored straight from the magnitude; the first bounds check's
    // radius local is store-forwarded (frsp).
    sphere->radius = nw4r::math::VEC3Len(&n);
    sphere->flags |= 1;
    ColiExpandSphere(sphere);
}

// ---------------------------------------------------------------------------
// ColiSetEllipsoid: read the transform's translation into an ellipsoid object,
// scale an (x/y/z) extent by the (1,0,0)-transformed normal magnitude, and
// expand the global AABB with horizontal (XZ) and vertical (Y) radii.
// ---------------------------------------------------------------------------
void ColiSetEllipsoid(CColiEllipsoidOb* ellipsoid, CScnItemModelNw4r* model, const u8* data) {
    const Vec* other = (const Vec*)data;
    const nw4r::math::MTX34* src;
    if (ellipsoid->flags & 2) {
        src = model->field_0x147C->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        src = &model->field_0x147C->GetWldMtxArray()[ellipsoid->index];
    }

    ellipsoid->pos.set(src->_03, src->_13, src->_23);

    nw4r::math::VEC3 n(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);

    f32 mag = nw4r::math::VEC3Len(&n);
    // Single-precision throughout: retail multiplies the extents straight
    // into the returned magnitude (fmuls chain, no frsp).
    ellipsoid->extentZ = other->z * mag;
    ellipsoid->radiusY = other->y * mag;
    ellipsoid->radiusXZ = other->x * mag;
    ellipsoid->flags |= 1;
    Coli_ExpandEllipsoid(ellipsoid);
}

// ---------------------------------------------------------------------------
// ColiXformEllipsoid: transform a position into ellipsoid space, scale an offset
// into XZ/Y radii, and expand the global AABB (same layout as ColiSetEllipsoid).
// ---------------------------------------------------------------------------
void ColiXformEllipsoid(CColiEllipsoidOb* ellipsoid, CScnItemModelNw4r* model, const u8* data) {
    const CColiPosVec* other = (const CColiPosVec*)data;
    const nw4r::math::MTX34* src;
    if (ellipsoid->flags & 2) {
        src = model->field_0x147C->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        src = &model->field_0x147C->GetWldMtxArray()[ellipsoid->index];
    }

    Vec outv;
    PSMTXMultVec(*src, &other->pos, &outv);
    ellipsoid->pos.set(outv.x, outv.y, outv.z);

    nw4r::math::VEC3 n(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);
    f32 mag = nw4r::math::VEC3Len(&n);

    ellipsoid->extentZ = other->v.z * mag;
    ellipsoid->radiusY = other->v.y * mag;
    ellipsoid->radiusXZ = other->v.x * mag;
    ellipsoid->flags |= 1;
    Coli_ExpandEllipsoid(ellipsoid);
}

// ---------------------------------------------------------------------------
// ColiUpdateCapsule: update a capsule collision node. Concat the source (root or
// bone) matrix with the rigid reference, transform the (0,1,0) axis by the
// result to get the endpoints A = T + v / B = T - v, derive the segment
// direction + squared length via the nw4r PS helpers, scale the transformed
// (1,0,0) axis magnitude into the radius, then expand the global AABB around
// both endpoints swept by the radius.
// ---------------------------------------------------------------------------
void ColiUpdateCapsule(CColiCapsuleNode* capsule, CScnItemModelNw4r* model, const u8* data) {
    const CColiRigid* other = (const CColiRigid*)data;
    const nw4r::math::MTX34* src;
    if (capsule->flags & 2) {
        src = model->field_0x147C->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        src = &model->field_0x147C->GetWldMtxArray()[capsule->index];
    }

    nw4r::math::MTX34 tmp;
    PSMTXConcat(*src, other->mtx, tmp);

    nw4r::math::VEC3 v(0.0f, 0.5f, 0.0f);

    nw4r::math::VEC3TransformNormal(&v, &tmp, &v);

    capsule->posA.set(tmp._03 + v.x, tmp._13 + v.y, tmp._23 + v.z);
    capsule->posB.set(tmp._03 - v.x, tmp._13 - v.y, tmp._23 - v.z);
    nw4r::math::VEC3Sub(capsule->dir, capsule->posB, capsule->posA);
    capsule->lenSq = ml::CVec3::dot(capsule->dir, capsule->dir);

    v.x = 1.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    nw4r::math::VEC3TransformNormal(&v, &tmp, &v);
    capsule->radius = 0.5f * nw4r::math::VEC3Len(&v);
    capsule->flags |= 1;
    ColiExpandCapsule(capsule);
}

// ---------------------------------------------------------------------------
// ColiSetCapsulePos: build a capsule from two bone matrices and expand the global
// AABB by both endpoints swept by the (transformed) radius magnitude.
// ---------------------------------------------------------------------------
void ColiSetCapsulePos(CColiCapsuleNode* capsule, CScnItemModelNw4r* model, const u8* data) {
    const Vec* other = (const Vec*)data;
    const f32 ox = other->x;
    const nw4r::math::MTX34* srcA =
        &model->field_0x147C->GetWldMtxArray()[capsule->index];
    const nw4r::math::MTX34* srcB =
        &model->field_0x147C->GetWldMtxArray()[capsule->index2];

    capsule->posA.set(srcA->_03, srcA->_13, srcA->_23);
    capsule->posB.set(srcB->_03, srcB->_13, srcB->_23);
    nw4r::math::VEC3Sub(capsule->dir, capsule->posB, capsule->posA);
    capsule->lenSq = ml::CVec3::dot(capsule->dir, capsule->dir);

    nw4r::math::VEC3 n;
    n.x = ox;
    n.y = 0.0f;
    n.z = 0.0f;
    nw4r::math::VEC3TransformNormal(&n, srcA, &n);
    capsule->radius = nw4r::math::VEC3Len(&n);
    capsule->flags |= 1;
    ColiExpandCapsule(capsule);
}

// ---------------------------------------------------------------------------
// ColiXformRigid: transform a rigid reference node into the shape's space, invert,
// then expand the global AABB using the transformed position and magnitude.
// ---------------------------------------------------------------------------
void ColiXformRigid(CColiXformShape* shape, CScnItemModelNw4r* model, const u8* data) {
    const CColiRigid* other = (const CColiRigid*)data;
    const nw4r::math::MTX34* src;
    if (shape->flags & 2) {
        src = model->field_0x147C->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        src = &model->field_0x147C->GetWldMtxArray()[shape->index];
    }

    PSMTXConcat(*src, other->mtx, shape->mtxW);
    PSMTXInverse(shape->mtxW, shape->invW);

    nw4r::math::VEC3 n;

    shape->vec.set(other->pos[0], other->pos[1], other->pos[2]);
    nw4r::math::VEC3TransformNormal(&n, &shape->mtxW, shape->vec);

    // First bounds check store-forwards the live magnitude (frsp); later
    // checks re-read shape->radius after the possible-aliasing AABB stores.
    shape->radius = nw4r::math::VEC3Len(&n);
    shape->flags |= 1;
    Coli_ExpandPoint(shape);
}

void ColiUpdateMtxNode(CColiMtxNode* mtxNode, CScnItemModelNw4r* model, const u8* data) {
    const CColiSphereOb* other = (const CColiSphereOb*)data;
    // Select the matrix source: the flagged root (identity/bind) matrix, or
    // the per-node bone table entry addressed by the signed bone index.
    const nw4r::math::MTX34* src;
    if (mtxNode->flags & 2) {
        src = model->field_0x147C->GetMtxPtr(nw4r::g3d::ScnObj::MTX_WORLD);
    } else {
        src = &model->field_0x147C->GetWldMtxArray()[mtxNode->index];
    }

    // Copy the source matrix word-by-word into the node (retail keeps the
    // temp on the stack), then derive inverse world from the same source.
    nw4r::math::MTX34 tmp;
    PSMTXCopy(*src, tmp);
    mtxNode->mtxW = tmp;
    PSMTXInverse(*src, mtxNode->invW);

    // Build a (radius, 0, 0) normal in world space and record its magnitude
    // as the node's scalar radius.
    nw4r::math::VEC3 n(other->radius, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, &mtxNode->mtxW, &n);
    mtxNode->radius = nw4r::math::VEC3Len(&n);
    mtxNode->flags |= 1;
    ColiExpandPoint(mtxNode);
}

// ---------------------------------------------------------------------------
// ColiXformFixed: transform a position by the fixed bone matrix, derive an
// ellipsoid-ish half-extent into the shared Qx/Hx globals, and fold them
// into the global AABB.
// ---------------------------------------------------------------------------
void ColiXformFixed(CColiHead* head, CScnItemModelNw4r* model, const u8* data) {
    const CColiPosVec* other = (const CColiPosVec*)data;
    const s16 idx = g_coliNodeIndex;
    const nw4r::math::MTX34* src = &model->field_0x147C->GetWldMtxArray()[idx];

    PSMTXMultVec(*src, &other->pos, *g_coliXformPos);

    nw4r::math::VEC3 n(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3TransformNormal(&n, src, &n);
    f32 mag = nw4r::math::VEC3Len(&n);

    ml::CVec3* hx = g_coliHalfExtent;
    hx->x = other->v.x * mag;
    hx->y = other->v.y * mag;
    hx->z = other->v.z * mag;
    g_coliXformPos->y += g_coliHalfExtent->z;
    g_coliHalfExtent->y -= g_coliHalfExtent->z;

    if (g_coliBounds->max[0] < g_coliXformPos->x + g_coliHalfExtent->x)
        g_coliBounds->max[0] = g_coliXformPos->x + g_coliHalfExtent->x;
    if (g_coliBounds->min[0] > g_coliXformPos->x - g_coliHalfExtent->x)
        g_coliBounds->min[0] = g_coliXformPos->x - g_coliHalfExtent->x;
    if (g_coliBounds->max[2] < g_coliXformPos->z + g_coliHalfExtent->x)
        g_coliBounds->max[2] = g_coliXformPos->z + g_coliHalfExtent->x;
    if (g_coliBounds->min[2] > g_coliXformPos->z - g_coliHalfExtent->x)
        g_coliBounds->min[2] = g_coliXformPos->z - g_coliHalfExtent->x;
    if (g_coliBounds->max[1] < g_coliXformPos->y + g_coliHalfExtent->y)
        g_coliBounds->max[1] = g_coliXformPos->y + g_coliHalfExtent->y;
    if (g_coliBounds->min[1] > g_coliXformPos->y)
        g_coliBounds->min[1] = g_coliXformPos->y;
}

// Grow one side of the bounds box, on axis i, to take in a center and radius.
static inline void ColiGrowMax(int i, const f32& center, f32 radius) {
    if (g_coliBounds->max[i] < center + radius) g_coliBounds->max[i] = center + radius;
}

static inline void ColiGrowMin(int i, const f32& center, f32 radius) {
    if (g_coliBounds->min[i] > center - radius) g_coliBounds->min[i] = center - radius;
}

void ColiExpandSphere(CColiSphereOb* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->pos.v[i], p->radius);
        ColiGrowMin(i, p->pos.v[i], p->radius);
    }
}

void Coli_ExpandEllipsoid(CColiEllipsoidOb* p) {
    if (g_coliBounds->max[0] < p->pos.x + p->radiusXZ) {
        g_coliBounds->max[0] = p->pos.x + p->radiusXZ;
    }
    if (g_coliBounds->min[0] > p->pos.x - p->radiusXZ) {
        g_coliBounds->min[0] = p->pos.x - p->radiusXZ;
    }
    if (g_coliBounds->max[2] < p->pos.z + p->radiusXZ) {
        g_coliBounds->max[2] = p->pos.z + p->radiusXZ;
    }
    if (g_coliBounds->min[2] > p->pos.z - p->radiusXZ) {
        g_coliBounds->min[2] = p->pos.z - p->radiusXZ;
    }
    if (g_coliBounds->max[1] < p->pos.y + p->radiusY) {
        g_coliBounds->max[1] = p->pos.y + p->radiusY;
    }
    if (g_coliBounds->min[1] > p->pos.y - p->radiusY) {
        g_coliBounds->min[1] = p->pos.y - p->radiusY;
    }
}

void ColiExpandCapsule(CColiCapsuleNode* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->posA.v[i], p->radius);
        ColiGrowMin(i, p->posA.v[i], p->radius);
        ColiGrowMax(i, p->posB.v[i], p->radius);
        ColiGrowMin(i, p->posB.v[i], p->radius);
    }
}

void Coli_ExpandPoint(CColiXformShape* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->mtxW.m[i][3], p->radius);
        ColiGrowMin(i, p->mtxW.m[i][3], p->radius);
    }
}

void ColiExpandPoint(CColiMtxNode* p) {
    for (int i = 0; i < 3; i++) {
        ColiGrowMax(i, p->mtxW.m[i][3], p->radius);
        ColiGrowMin(i, p->mtxW.m[i][3], p->radius);
    }
}

void Coli_ExpandGlobalBox() {
    if (g_coliBounds->max[0] < g_coliXformPos->x + g_coliHalfExtent->x) {
        g_coliBounds->max[0] = g_coliHalfExtent->x + g_coliXformPos->x;
    }
    if (g_coliBounds->min[0] > g_coliXformPos->x - g_coliHalfExtent->x) {
        g_coliBounds->min[0] = g_coliXformPos->x - g_coliHalfExtent->x;
    }
    if (g_coliBounds->max[2] < g_coliXformPos->z + g_coliHalfExtent->x) {
        g_coliBounds->max[2] = g_coliHalfExtent->x + g_coliXformPos->z;
    }
    if (g_coliBounds->min[2] > g_coliXformPos->z - g_coliHalfExtent->x) {
        g_coliBounds->min[2] = g_coliXformPos->z - g_coliHalfExtent->x;
    }
    if (g_coliBounds->max[1] < g_coliXformPos->y + g_coliHalfExtent->y) {
        g_coliBounds->max[1] = g_coliHalfExtent->y + g_coliXformPos->y;
    }
    if (g_coliBounds->min[1] > g_coliXformPos->y) {
        g_coliBounds->min[1] = g_coliXformPos->y;
    }
}

// ---------------------------------------------------------------------------
// CColiHead::ShiftMtxHist: shift the previous matrix pair up into the history slots,
// then copy the bone matrix into m0 and derive its inverse into m1.
// ---------------------------------------------------------------------------
void CColiHead::ShiftMtxHist(CColiMtxOut* dst, CScnItemModelNw4r* model) {
    dst->old = dst->cur;
    const CObjMtx* src = (const CObjMtx*)&model->field_0x147C->GetWldMtxArray()[index];
    dst->cur.m0 = *src;
    PSMTXInverse(dst->cur.m0.m, dst->cur.m1.m);
}

// ---------------------------------------------------------------------------
// CColiHead::CopyBoneMtx: copy the bone matrix from the manager table into m0,
// derive its inverse into m1, then duplicate both up by one pair into the
// history slots.
// ---------------------------------------------------------------------------
void CColiHead::CopyBoneMtx(CColiMtxOut* dst, CScnItemModelNw4r* model) {
    const s16 idx = index;
    const CObjMtx* src = (const CObjMtx*)&model->field_0x147C->GetWldMtxArray()[idx];
    dst->cur.m0 = *src;
    PSMTXInverse(dst->cur.m0.m, dst->cur.m1.m);
    dst->old = dst->cur;
}

// ===== Dissolved retail data =====
// .data 0x8056F3C0..0x8056F3FC: per-type spec walk tables (step size, payload
// size, dispatch class), indexed by entry type by the CColiProc unit.
s16 ColiSpecEntryStep[10] = { 4, 0x10, 0xC, 0x18, 0x30, 8, 0x3C, 0x14, 0x18, 0 };
s16 ColiSpecEntrySize[10] = { 0x14, 0x14, 0x1C, 0x1C, 0x34, 0x34, 0x74, 0x68, 0, 0 };
s16 ColiSpecDispatchClass[10] = { 0, 0, 1, 1, 2, 2, 3, 4, 0, 0 };

// .data 0x8056F3FC..0x8056F468: shape-dispatch tables. Each handler takes its
// own record/payload types, so the entries adapt them to the family type.
CColiDataFn ColiSpecDataHandlers[9] = {
    &Coli_FindNodeByName, &Coli_FindNodeByName, &Coli_FindNodeByName,
    &Coli_FindNodeByName, &Coli_FindNodeByName, (CColiDataFn)&ColiFindNodePair,
    &Coli_FindNodeByName, &Coli_FindNodeByName, &Coli_FindNodeRecord,
};
CColiMtxFn ColiSpecMtxHandlers[9] = {
    (CColiMtxFn)&ColiSetSphereMtx, (CColiMtxFn)&ColiXformSphere, (CColiMtxFn)&ColiSetEllipsoid,
    (CColiMtxFn)&ColiXformEllipsoid, (CColiMtxFn)&ColiUpdateCapsule, (CColiMtxFn)&ColiSetCapsulePos,
    (CColiMtxFn)&ColiXformRigid, (CColiMtxFn)&ColiUpdateMtxNode, &ColiXformFixed,
};
CColiExpandFn ColiSpecExpandHandlers[9] = {
    (CColiExpandFn)&ColiExpandSphere, (CColiExpandFn)&ColiExpandSphere, (CColiExpandFn)&Coli_ExpandEllipsoid,
    (CColiExpandFn)&Coli_ExpandEllipsoid, (CColiExpandFn)&ColiExpandCapsule, (CColiExpandFn)&ColiExpandCapsule,
    (CColiExpandFn)&Coli_ExpandPoint, (CColiExpandFn)&ColiExpandPoint, (CColiExpandFn)&Coli_ExpandGlobalBox,
};
// .sbss 0x80665944..0x80665958: bounds/Hx/Qx holders and master-node index;
// the _pad object reproduces the retail 8-byte slot.
CColiBounds* g_coliBounds;
ml::CVec3* g_coliXformPos;
ml::CVec3* g_coliHalfExtent;
s16 g_coliNodeIndex;
u8 lbl_eu_80665950_pad[2];
