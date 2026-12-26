// Translation unit: monolib/src/coli/CColiObject

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/CColiObject.hpp>
#include <monolib/coli/CColiProc.hpp>
#include <monolib/coli/ColiShape.hpp>
#include <monolib/coli/ColiQueryState.hpp>
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>

using namespace ml::coli;

// Triangle of a mesh.
struct CColiTriangle {
    f32 planeDist;        // 0x00
    u16 vertices[3];      // 0x04
    u16 edgeNormals;      // 0x0a index of three
    u16 pad_0C;
    u16 pad_0E;
    u16 normal;           // 0x10
    u16 pad_12;
};

// Node of a mesh's triangle tree: splits along an axis, or lists triangles.
struct CColiTreeNode {
    enum { LEAF = 3 };

    union {
        u32 trianglesOff;     // 0x00 leaf: u16 ids, from the start of the spec file
        struct {
            u16 upper;        // 0x00 child covering split to split + size, 0 = none
            u16 lower;        // 0x02 child covering split - size to split
        };
    };
    f32 split;                // 0x04
    f32 size;                 // 0x08
    u16 axis;                 // 0x0c or LEAF
    u16 count;                // 0x0e leaf: triangles
};

// Name given to contacts with a node's own body.
const char* sColiBaseName[2] = { "base", nullptr };

// Triangles already tested in the current walk: a triangle can be in several leaves
// of the tree.
u32 sColiVisitedTriangles[0x100 / 4] ALIGN(32);

// Tables of the spec file being tested, and its current shape.
ml::CVec3* sColiVertices;
ml::CVec3* sColiPartnerVertices;
ml::CVec3* sColiNormals;
ml::CVec3* sColiEdgeNormals;
CColiTriangle* sColiTriangles;
CColiTriangle* sColiMeshTriangles;   // those of the current mesh
ml::CVec3* sColiExtraVertices;
CColiTreeNode* sColiTreeNodes;
const CColiProcTarget* sColiSpec;
CColiMeshEntry* sColiMeshEntry;
u32 sColiShapeColumn[2];

// One row of five for each ColiObjectKind; the columns are sphere, cylinder,
// capsule, box and mesh.
CColiObject::TestFn sColiTestTable[35] = {
    &CColiObject::sphereHitsSphere, &CColiObject::sphereHitsCylinder, &CColiObject::sphereHitsCapsule, &CColiObject::sphereHitsBox, &CColiObject::sphereHitsMesh,
    &CColiObject::columnHitsSphere, &CColiObject::columnHitsCylinder, &CColiObject::columnHitsCapsule, &CColiObject::sphereHitsBox, &CColiObject::sphereHitsMesh,
    &CColiObject::segmentHitsSphere, &CColiObject::segmentHitsCylinder, &CColiObject::segmentHitsCapsule, &CColiObject::segmentHitsBox, &CColiObject::segmentHitsMesh,
    &CColiObject::isPointInSphere, &CColiObject::isPointInCylinder, &CColiObject::isPointInCapsule, &CColiObject::isPointInBox, &CColiObject::hitsNothing,
    &CColiObject::sphereTouchesSphere, &CColiObject::sphereTouchesCylinder, &CColiObject::sphereTouchesCapsule, &CColiObject::sphereTouchesBox, &CColiObject::hitsNothing,
    &CColiObject::coneTouchesSphere, &CColiObject::coneTouchesCylinder, &CColiObject::coneTouchesCapsule, &CColiObject::coneTouchesBox, &CColiObject::hitsNothing,
    &CColiObject::pathTouchesSphere, &CColiObject::pathTouchesCylinder, &CColiObject::pathTouchesCapsule, &CColiObject::pathTouchesBox, &CColiObject::hitsNothing,
};

// Contact direction of two shapes with the same centre: any level one.
static inline void setRandomDirection(ml::CVec3* n) {
    n->set((f32)(rand() % 200 - 100), 0.0f, (f32)(rand() % 200 - 100));
    if (n->x || n->z) {
        n->normalizeSub();
    } else {
        n->set(0.0f, 0.0f, 1.0f);
    }
}

// Is a sphere of radius r at p within reach?
inline bool CColiObject::sphereTouchesPoint(const VEC3* p, f32 r) {
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, mPosA, p);
    f32 rs = r + mRadius;
    if (rs * rs >= diff.lenSq()) return true;
    return false;
}

// Is a sphere of radius r at p over the object's centre, or within its reach and
// inside the sector around mConeYaw?
inline bool CColiObject::coneTouchesPoint(const VEC3* p, f32 r) {
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, p, mPosA);
    f32 dist2 = diff.lenSq();
    if (r * r >= dist2) return true;
    f32 rs = r + mRadius;
    if (rs * rs >= dist2) {
        f32 ang = ColiYaw(diff) - mConeYaw;
        while (ml::pi <= ang) ang -= ml::tau;
        while (ang < -ml::pi) ang += ml::tau;
        if (-mHeight <= ang && ang <= mHeight) return true;
    }
    return false;
}

static inline void setVisited(int id) { sColiVisitedTriangles[id >> 5] |= 1 << (id & 31); }

void ColiClosestPoints(VEC3* pOutA, VEC3* pOutB, VEC3* pA, VEC3* pB, VEC3* pC, VEC3* pD);
int ColiSegmentHitsCylinder(VEC3* a, VEC3* b, VEC3* c, VEC3* d, VEC3* hit, f32 radius);

CColiObject::CColiObject(const VEC3* point, CColiProc* proc) {
    mPosA = *(const ml::CVec3*)point;
    mKind = COLI_OBJECT_POINT_TEST;
    mFlags = 0;
    setProc(proc);
    mUserId = 0;
}

CColiObject::CColiObject(const VEC3* centre, f32 radius, CColiProc* proc) {
    mPosA = *(const ml::CVec3*)centre;
    mRadius = radius;
    mKind = COLI_OBJECT_SPHERE;
    mFlags = 0;
    mFaceHitCount = 0;
    mEdgeHitCount = 0;
    setProc(proc);
    mUserId = 0;
}

// Retail clears the flags after setting COLI_OBJECT_TALL, so no column is ever tall.
CColiObject::CColiObject(const VEC3* foot, f32 radius, f32 height, CColiProc* proc) {
    mKind = COLI_OBJECT_COLUMN;
    mPosA = *(const ml::CVec3*)foot;
    mPosB = *(const ml::CVec3*)foot;
    mPosA.y += radius;
    mRadius = radius;
    mHeight = height;
    if (mHeight > 2.0f * mRadius) {
        mFlags |= COLI_OBJECT_TALL;
        mUpperY = mPosB.y + mHeight - mRadius;
    }
    mFlags = 0;
    mFaceHitCount = 0;
    mEdgeHitCount = 0;
    setProc(proc);
    mUserId = 0;
}

CColiObject::CColiObject(const VEC3* start, const VEC3* end, CColiProc* proc) {
    mKind = COLI_OBJECT_SEGMENT;
    mPosA = *(const ml::CVec3*)start;
    mPosB = *(const ml::CVec3*)end;
    nw4r::math::VEC3Sub(mDir, mPosB, mPosA);
    mLength = PSVECMag(mDir);
    mDir *= 1.0f / mLength;
    mFlags = 0;
    mFaceHitCount = 0;
    mEdgeHitCount = 0;
    setProc(proc);
    mUserId = 0;
}

CColiObject::CColiObject(const VEC3* centre, f32 radius) {
    mPosA = *(const ml::CVec3*)centre;
    mRadius = radius;
    mKind = COLI_OBJECT_SPHERE_TEST;
    mFlags = 0;
    mFaceHitCount = 0;
    mEdgeHitCount = 0;
    mpProc = nullptr;
    mUserId = 0;
}

CColiObject::CColiObject(const VEC3* centre, f32 radius, f32 coneAngle, f32 coneYaw) {
    mPosA = *(const ml::CVec3*)centre;
    mRadius = radius;
    mHeight = 0.5f * coneAngle;
    mConeYaw = coneYaw;
    mKind = COLI_OBJECT_CONE_TEST;
    mFlags = 0;
}

CColiObject::CColiObject(const VEC3* start, const VEC3* end, f32 radius) {
    mKind = COLI_OBJECT_PATH_TEST;
    mPosA = *(const ml::CVec3*)start;
    mPosB = *(const ml::CVec3*)end;
    mRadius = radius;
    nw4r::math::VEC3Sub(mDir, mPosB, mPosA);
    mDir.y = 0.0f;
    mLength = ml::CVec3::dot(mDir, mDir);
    if (mLength) {
        mLength = 1.0f / mLength;
    }
    mFlags = 0;
}

// Every spec file with a vertex table has all the mesh tables.
void CColiObject::setMeshTables(const CColiProcTarget* spec) {
    if (spec->verticesOff != 0) {
        sColiVertices = spec->getData<ml::CVec3>(spec->verticesOff);
        sColiPartnerVertices = spec->getData<ml::CVec3>(spec->partnerVerticesOff);
        sColiTriangles = spec->getData<CColiTriangle>(spec->trianglesOff);
        sColiNormals = spec->getData<ml::CVec3>(spec->normalsOff);
        sColiEdgeNormals = spec->getData<ml::CVec3>(spec->edgeNormalsOff);
        sColiExtraVertices = spec->getData<ml::CVec3>(spec->extraVerticesOff);
        sColiTreeNodes = spec->getData<CColiTreeNode>(spec->treeOff);
    }
    sColiSpec = spec;
}

void CColiObject::beginShape(u32 v, CColiEntry* entry) {
    u16 flag = entry->flags;
    this->mpProc->mName = sColiSpec->getData<char>(entry->dataOff);
    if (flag & COLI_ENTRY_MOVING) {
        mFlags |= COLI_OBJECT_MOVING_SHAPE;
    } else {
        mFlags &= ~COLI_OBJECT_MOVING_SHAPE;
    }
    sColiMeshEntry = (CColiMeshEntry*)entry->payload;
    sColiShapeColumn[0] = v;
}

void CColiObject::setShapeColumn(u32 val) { sColiShapeColumn[0] = val; }

void CColiObject::translate(const VEC3* v) {
    nw4r::math::VEC3Add(mPosA, mPosA, v);
    nw4r::math::VEC3Add(mPosB, mPosB, v);
}

int CColiObject::testShape(u8* shape) {
    mShape = shape;
    u32 idx = mKind + sColiShapeColumn[0];
    return (this->*sColiTestTable[idx])();
}

int CColiObject::sphereHitsSphere() {
    CColiSphereShape* partner = mSphere;
    VEC3 diff;
    f32 r = partner->GetRadius();
    nw4r::math::VEC3Sub(&diff, mPosA, partner->pos);
    f32 rsum = mRadius + r;
    f32 dist2 = nw4r::math::VEC3LenSq(&diff);
    if (rsum * rsum >= dist2) {
        f32 pen = rsum;
        if (dist2) {
            f32 dist = nw4r::math::FSqrt(dist2);
            pen = rsum - dist;
            f32 inv = 1.0f / dist;
            CColiProc* proc = mpProc;
            nw4r::math::VEC3Scale(proc->normal, &diff, inv);
        } else {
            setRandomDirection(&mpProc->normal);
        }
        nw4r::math::VEC3Scale(mpProc->pos, mpProc->normal, mSphere->GetRadius());
        nw4r::math::VEC3Add(mpProc->pos, mpProc->pos, mSphere->pos);
        nw4r::math::VEC3Scale(mpProc->off, mpProc->normal, pen);
        mpProc->Update(mUserId);
        return 1;
    }
    return 0;
}

// The cylinder is upright: the contact is on its side, on an end, or on an end's rim.
int CColiObject::sphereHitsCylinder() {
    CColiCylinderShape* partner = mCylinder;
    VEC3 diff;
    nw4r::math::VEC3Sub(&diff, mPosA, partner->pos);
    if (diff.y <= partner->size.top + mRadius && diff.y >= partner->size.bottom - mRadius) {
        f32 dist2 = diff.x * diff.x + diff.z * diff.z;
        f32 pen = mRadius + partner->size.radius;
        if (pen * pen >= dist2) {
            CColiProc* proc = mpProc;
            ml::CVec3* n = &proc->normal;
            if (diff.y <= partner->size.top && diff.y >= partner->size.bottom) {
                // Beside it.
                if (dist2) {
                    f32 dist = nw4r::math::FSqrt(dist2);
                    pen -= dist;
                    f32 inv = 1.0f / dist;
                    n->x = diff.x * inv;
                    n->z = diff.z * inv;
                } else {
                    setRandomDirection(n);
                }
                n->y = 0.0f;
                proc->pos.x = n->x * partner->size.radius + partner->pos.x;
                proc->pos.z = n->z * partner->size.radius + partner->pos.z;
                proc->pos.y = mPosA.y;
            } else if (mRadius * mRadius >= dist2) {
                // Over an end.
                n->x = 0.0f;
                n->z = 0.0f;
                if (diff.y > 0.0f) {
                    pen = partner->size.top + mRadius - diff.y;
                    n->y = 1.0f;
                    proc->pos.y = partner->pos.y + partner->size.top;
                } else {
                    pen = diff.y + (-partner->size.bottom + mRadius);
                    n->y = -1.0f;
                    proc->pos.y = partner->pos.y + partner->size.bottom;
                }
                proc->pos.x = mPosA.x;
                proc->pos.z = mPosA.z;
            } else {
                // Beyond the rim: the normal points from the rim to the centre.
                f32 dist = nw4r::math::FSqrt(dist2);
                f32 inv = 1.0f / dist;
                proc->pos.x = partner->size.radius * (diff.x * inv) + partner->pos.x;
                proc->pos.z = partner->size.radius * (diff.z * inv) + partner->pos.z;
                if (diff.y > 0.0f) {
                    proc->pos.y = partner->pos.y + partner->size.top;
                } else {
                    proc->pos.y = partner->pos.y + partner->size.bottom;
                }
                nw4r::math::VEC3Sub(&diff, mPosA, proc->pos);
                f32 rimDist2 = nw4r::math::VEC3LenSq(&diff);
                pen = mRadius;
                if (pen * pen >= rimDist2) {
                    if (rimDist2) {
                        f32 rimDist = nw4r::math::FSqrt(rimDist2);
                        f32 rimInv = 1.0f / rimDist;
                        nw4r::math::VEC3Scale(*n, &diff, rimInv);
                        pen = mRadius - rimDist;
                    } else {
                        setRandomDirection(n);
                    }
                } else {
                    return 0;
                }
            }
            nw4r::math::VEC3Scale(mpProc->off, *n, pen);
            mpProc->Update(mUserId);
            return 1;
        }
    }
    return 0;
}

int CColiObject::sphereHitsCapsule() {
    CColiCapsuleShape* partner = mCapsule;
    const nw4r::math::VEC3* start = mCapsule->posA;
    ml::CVec3 diff;
    ml::CVec3 v;
    nw4r::math::VEC3Sub(diff, mPosA, start);
    f32 t = ml::CVec3::dot(partner->dir, diff) / partner->GetLenSq();
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    nw4r::math::VEC3Scale(v, partner->dir, t);
    v.add(*(const ml::CVec3*)start);
    nw4r::math::VEC3Sub(diff, mPosA, v);
    f32 rsum = mRadius + mCapsule->GetRadius();
    f32 dist2 = diff.lenSq();
    if (rsum * rsum >= dist2) {
        f32 pen = rsum;
        if (dist2) {
            f32 dist = nw4r::math::FSqrt(dist2);
            pen = rsum - dist;
            f32 inv = 1.0f / dist;
            CColiProc* proc = mpProc;
            nw4r::math::VEC3Scale(proc->normal, diff, inv);
        } else {
            CColiProc* proc = mpProc;
            ml::CVec3* n = &proc->normal;
            setRandomDirection(n);
        }
        nw4r::math::VEC3Scale(mpProc->pos, mpProc->normal, mCapsule->GetRadius());
        nw4r::math::VEC3Add(mpProc->pos, mpProc->pos, v);
        nw4r::math::VEC3Scale(mpProc->off, mpProc->normal, pen);
        if (mFlags & COLI_OBJECT_MOVING_SHAPE) {
            mFlags |= COLI_OBJECT_ON_MOVING_SHAPE;
        }
        CColiProc* pc = mpProc;
        pc->Update(mUserId);
        return 1;
    }
    return 0;
}

int CColiObject::sphereHitsBox() {
    VEC3 v;
    v.x = mRadius;
    v.y = 0.0f;
    v.z = 0.0f;
    nw4r::math::VEC3TransformNormal(&v, &mBox->toLocal, &v);
    f32 len = PSVECMag(v);
    CColiBoxShape* xf = mBox;
    int result = hitBox(xf->extents, xf->world, xf->toLocal, len);
    if (result != 0) {
        return result;
    }
    if (mFlags & COLI_OBJECT_TALL) {
        // A tall column: try its upper end too.
        f32 save = mPosA.y;
        mPosA.y = mUpperY;
        len = PSVECMag(v);
        xf = mBox;
        result = hitBox(xf->extents, xf->world, xf->toLocal, len);
        mPosA.y = save;
    } else {
        result = 0;
    }
    return result;
}

// Collects the triangles the sphere touches, then averages them into one contact and
// pushes the sphere out of each in turn.
int CColiObject::sphereHitsMesh() {

    VEC3 v;
    v.x = mRadius;
    v.y = 0.0f;
    v.z = 0.0f;
    nw4r::math::VEC3TransformNormal(&v, mMesh->toLocal, &v);
    mLength = PSVECMag(v);
    mLocalRadiusSq = mLength * mLength;
    mMesh->toLocal.mul(mLocalA, mPosA);

    CColiMeshEntry* ctrl = sColiMeshEntry;
    u32* visited = sColiVisitedTriangles;
    memset(visited, 0, ((ctrl->triangleCount >> 5) + 1) * 4);
    sColiMeshTriangles = sColiTriangles + ctrl->firstTriangle;
    mTriangleHits = 0;
    mFirstFaceHit = mFaceHitCount;
    mFirstEdgeHit = mEdgeHitCount;

    hitTree(&sColiTreeNodes[ctrl->rootNode]);
    if (mTriangleHits != 0) {
        if (!(mFlags & COLI_OBJECT_COLLECT)) {
            ml::CVec3 diff;
            ml::CVec3 dir;
            f32 cnt = 0.0f;
            mpProc->pos.set(0.0f, 0.0f, 0.0f);
            mpProc->normal.set(0.0f, 0.0f, 0.0f);
            mpProc->off.set(0.0f, 0.0f, 0.0f);
            ml::CVec3 accN(0.0f, 0.0f, 0.0f);
            f32 rr = mRadius * mRadius;
            ml::CVec3 pos(mPosA);

            // Contacts inside a triangle. A flat one only lifts the sphere.
            for (int i = mFirstFaceHit; i < mFaceHitCount; i++) {
                CColiProc* proc = mpProc;
                nw4r::math::VEC3Add(proc->pos, proc->pos, &mFacePoints[i]);
                proc = mpProc;
                nw4r::math::VEC3Add(proc->normal, proc->normal, &mFaceNormals[i]);
                nw4r::math::VEC3Sub(diff, pos, &mFacePoints[i]);
                f32 d2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                if (d2 <= rr) {
                    f32 dist = nw4r::math::FSqrt(d2);
                    if (0.5f < mFaceNormals[i].y) {
                        f32 inv = 1.0f / dist;
                        f32 k = diff.y * inv * (mRadius - dist);
                        pos.y += k;
                        accN.y += k;
                    } else {
                        nw4r::math::VEC3Scale(diff, &mFaceNormals[i], mRadius - dist);
                        nw4r::math::VEC3Add(accN, accN, diff);
                        // Retail adds the whole correction so far, not this contact's part.
                        nw4r::math::VEC3Add(pos, pos, accN);
                    }
                }
                cnt += 1.0f;
            }
            if (cnt) {
                mpProc->off = accN;
            }

            // Contacts on an edge: push away from the point.
            accN.set(0.0f, 0.0f, 0.0f);
            for (int j = mFirstEdgeHit; j < mEdgeHitCount; j++) {
                CColiProc* proc = mpProc;
                nw4r::math::VEC3Add(proc->pos, proc->pos, &mEdgePoints[j]);
                nw4r::math::VEC3Sub(dir, mPosA, &mEdgePoints[j]);
                f32 d2 = nw4r::math::VEC3LenSq(dir);
                if (d2) {
                    nw4r::math::VEC3Scale(dir, dir, 1.0f / nw4r::math::FSqrt(d2));
                } else {
                    setRandomDirection(&dir);
                }
                nw4r::math::VEC3Add(mpProc->normal, mpProc->normal, dir);
                nw4r::math::VEC3Sub(dir, pos, &mEdgePoints[j]);
                d2 = nw4r::math::VEC3LenSq(dir);
                if (d2 <= rr) {
                    f32 len = d2;
                    if (d2) {
                        len = nw4r::math::FSqrt(d2);
                        f32 inv = 1.0f / len;
                        nw4r::math::VEC3Scale(dir, dir, inv);
                    } else {
                        setRandomDirection(&dir);
                    }
                    nw4r::math::VEC3Scale(dir, dir, mRadius - len);
                    if (pos.y <= mEdgePoints[j].y) dir.y = 0.0f;
                    nw4r::math::VEC3Add(pos, pos, dir);
                    nw4r::math::VEC3Add(accN, accN, dir);
                }
                cnt += 1.0f;
            }

            cnt = 1.0f / cnt;
            nw4r::math::VEC3Scale(mpProc->pos, mpProc->pos, cnt);
            nw4r::math::VEC3Scale(mpProc->normal, mpProc->normal, cnt);
            nw4r::math::VEC3Add(mpProc->off, mpProc->off, accN);
            mpProc->Update(mUserId);
            mFlags |= COLI_OBJECT_ON_MOVING_SHAPE;
        }
        return 2;
    }
    return 0;
}

// The sphere is beside the column, over its flat end, or beyond the end's rim.
int CColiObject::columnHitsSphere() {
    CColiSphereShape* cyl = mSphere;
    VEC3 diff;
    nw4r::math::VEC3Sub(&diff, cyl->pos, mPosB);
    f32 r = cyl->radius;
    if (diff.y <= mHeight + r && diff.y >= -r) {
        f32 dist2 = diff.x * diff.x + diff.z * diff.z;
        f32 pen = mRadius + r;
        if (pen * pen >= dist2) {
            ml::CVec3* n = &mpProc->normal;
            nw4r::math::VEC3* point = mpProc->pos;
            if (diff.y <= mHeight && diff.y >= 0.0f) {
                // Beside it.
                if (dist2) {
                    f32 dist = nw4r::math::FSqrt(dist2);
                    pen -= dist;
                    f32 inv = 1.0f / dist;
                    n->x = -diff.x * inv;
                    n->z = -diff.z * inv;
                } else {
                    setRandomDirection(n);
                }
                point->x = n->x * mSphere->GetRadius() + cyl->pos.x;
                point->z = n->z * mSphere->GetRadius() + cyl->pos.z;
                point->y = cyl->pos.y;
                n->y = 0.0f;
            } else if (mRadius * mRadius >= dist2) {
                // Over or under it. A moving shape pushes straight up or down, any other also a
                // little sideways, so that the column slides off.
                point->x = cyl->pos.x;
                point->z = cyl->pos.z;
                if (mFlags & COLI_OBJECT_MOVING_SHAPE) {
                    if (diff.y > 0.5f * mHeight) {
                        pen = mHeight + mSphere->GetRadius() - diff.y;
                        n->set(0.0f, -1.0f, 0.0f);
                        point->y = cyl->pos.y - mSphere->GetRadius();
                    } else {
                        if (mSphere->GetRadius() * mSphere->GetRadius() <= dist2) {
                            if (dist2) {
                                f32 dist = nw4r::math::FSqrt(dist2);
                                f32 inv = 1.0f / dist;
                                n->x = -diff.x * inv;
                                n->z = -diff.z * inv;
                            } else {
                                setRandomDirection(n);
                            }
                            n->y = 1.0f;
                            n->normalizeSub();
                        } else {
                            n->set(0.0f, 1.0f, 0.0f);
                        }
                        pen = diff.y + mSphere->GetRadius();
                        point->y = cyl->pos.y + mSphere->GetRadius();
                        mFlags |= COLI_OBJECT_ON_MOVING_SHAPE;
                    }
                } else {
                    if (dist2) {
                        f32 dist = nw4r::math::FSqrt(dist2);
                        f32 inv = 1.0f / dist;
                        f32 s = 0.2f * (inv * mRadius);
                        n->x = -diff.x * s;
                        n->z = -diff.z * s;
                    } else {
                        setRandomDirection(n);
                        f32 s = 0.2f * mRadius;
                        n->x *= s;
                        n->z *= s;
                    }
                    if (diff.y > 0.5f * mHeight) {
                        n->y = -(mHeight + mSphere->GetRadius() - diff.y);
                        point->y = cyl->pos.y - mSphere->GetRadius();
                    } else {
                        n->y = diff.y + mSphere->GetRadius();
                        point->y = cyl->pos.y + mSphere->GetRadius();
                    }
                    pen = PSVECMag(*n);
                    f32 inv = 1.0f / pen;
                    nw4r::math::VEC3Scale(*n, *n, inv);
                }
            } else {
                // Beyond the rim.
                if (dist2) {
                    f32 dist = nw4r::math::FSqrt(dist2);
                    f32 inv = 1.0f / dist;
                    f32 t = inv * mRadius;
                    diff.x *= t;
                    diff.z *= t;
                } else {
                    setRandomDirection((ml::CVec3*)&diff);
                    diff.x *= mRadius;
                    diff.z *= mRadius;
                }
                if (diff.y > 0.5f * mHeight) {
                    diff.y = mPosB.y + mHeight;
                } else {
                    diff.y = mPosB.y;
                }
                diff.x += mPosB.x;
                diff.z += mPosB.z;
                nw4r::math::VEC3Sub(&diff, cyl->pos, &diff);
                dist2 = nw4r::math::VEC3LenSq(&diff);
                pen = mSphere->GetRadius();
                if (pen * pen >= dist2) {
                    if (dist2) {
                        f32 dist = nw4r::math::FSqrt(dist2);
                        f32 inv = 1.0f / dist;
                        nw4r::math::VEC3Scale(*n, &diff, -inv);
                        pen = mSphere->GetRadius() - dist;
                    } else {
                        setRandomDirection(n);
                    }
                    nw4r::math::VEC3Scale(&diff, *n, mSphere->GetRadius());
                    nw4r::math::VEC3Add(point, &diff, cyl->pos);
                    if (mFlags & COLI_OBJECT_MOVING_SHAPE) mFlags |= COLI_OBJECT_ON_MOVING_SHAPE;
                } else {
                    return 0;
                }
            }
            nw4r::math::VEC3Scale(mpProc->off, *n, pen);
            mpProc->Update(mUserId);
            return 1;
        }
    }
    return 0;
}

int CColiObject::columnHitsCylinder() {
    return hitCylinder(mCylinder->pos, &mCylinder->size);
}

// A low column counts as a sphere.
int CColiObject::columnHitsCapsule() {
    if (2.1f * mRadius >= mHeight) {
        return sphereHitsCapsule();
    }
    // The column's axis between its two end spheres.
    ml::CVec3 a;
    a.x = mPosB.x;
    a.y = mPosB.y;
    a.z = mPosB.z;
    ml::CVec3 b(a);
    a.y += mRadius;
    b.y += mHeight - mRadius;
    VEC3 outA;
    VEC3 outB;
    ml::CVec3 diff;
    ColiClosestPoints(&outA, &outB, mCapsule->posB, mCapsule->posA, a, b);
    nw4r::math::VEC3Sub(diff, &outB, &outA);
    f32 pen = mRadius + mCapsule->GetRadius();
    f32 dist2 = diff.lenSq();
    if (pen * pen >= dist2) {
        ml::CVec3* n = &mpProc->normal;
        if (dist2) {
            f32 dist = nw4r::math::FSqrt(dist2);
            pen -= dist;
            f32 inv = 1.0f / dist;
            nw4r::math::VEC3Scale(*n, diff, inv);
        } else {
            setRandomDirection(n);
        }
        nw4r::math::VEC3Scale(mpProc->off, *n, pen);
        nw4r::math::VEC3Scale(mpProc->pos, *n, mCapsule->GetRadius());
        nw4r::math::VEC3Add(mpProc->pos, mpProc->pos, &outA);
        if (mFlags & COLI_OBJECT_MOVING_SHAPE) {
            mFlags |= COLI_OBJECT_ON_MOVING_SHAPE;
        }
        mpProc->Update(mUserId);
        return 1;
    }
    return 0;
}

int CColiObject::segmentHitsSphere() {
    CColiSphereShape* partner = mSphere;
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, mPosA, partner->pos);
    f32 dot = ml::CVec3::dot(diff, mDir);
    f32 r = partner->GetRadius();
    f32 c = ml::CVec3::dot(diff, diff) - r * r;
    // Outside and heading away.
    if (c >= 0.0f && dot >= 0.0f) return false;
    f32 d = dot * dot - c;
    if (d <= 0.0f) return false;
    f32 sq = nw4r::math::FSqrt(d);
    f32 t = -dot - sq;
    if (t < 0.0f || mLength < t) return false;

    nw4r::math::VEC3Scale(diff, mDir, t);
    nw4r::math::VEC3Add(mpProc->pos, diff, mPosA);
    CColiSphereShape* sphere = mSphere;
    nw4r::math::VEC3Sub(mpProc->normal, mpProc->pos, sphere->pos);
    ml::CVec3* n = &mpProc->normal;
    n->normalizeSub();
    CColiProc* proc = mpProc;
    proc->Update(mUserId);
    return true;
}

int CColiObject::segmentHitsCylinder() {
    CColiCylinderShape* c = mCylinder;
    ml::CVec3 clipA;
    ml::CVec3 clipB;
    clipA.x = c->pos.x;
    clipA.y = c->pos.y;
    clipA.z = c->pos.z;
    clipB.x = clipA.x;
    clipB.y = clipA.y;
    clipB.z = clipA.z;
    clipA.y += c->size.top;
    clipB.y += c->size.bottom;
    if (ColiSegmentHitsCylinder(mPosA, mPosB, clipA, clipB, mpProc->pos, c->size.radius)) {
        CColiProc* proc = mpProc;
        if (clipA.y == proc->pos.y) {
            proc->normal.x = 0.0f;
            proc->normal.y = 1.0f;
            proc->normal.z = 0.0f;
        } else if (clipB.y == proc->pos.y) {
            proc->normal.x = 0.0f;
            proc->normal.y = -1.0f;
            proc->normal.z = 0.0f;
        } else {
            f32 dx = proc->pos.x - clipB.x;
            f32 dz = proc->pos.z - clipB.z;
            f32 dist2 = dx * dx + dz * dz;
            if (dist2) {
                f32 dist = nw4r::math::FSqrt(dist2);
                f32 inv = 1.0f / dist;
                CColiProc* contact = mpProc;
                contact->normal.x = dx * inv;
                contact->normal.y = 0.0f;
                contact->normal.z = dz * inv;
            } else {
                ml::CVec3* n = &proc->normal;
                setRandomDirection(n);
            }
        }
        proc = mpProc;
        proc->Update(mUserId);
        return 1;
    }
    return 0;
}

// Hits the side of the capsule, or one of its two end spheres.
int CColiObject::segmentHitsCapsule() {
    CColiCapsuleShape* o = mCapsule;
    ml::CVec3 B;
    ml::CVec3 A;
    ml::CVec3 C;
    nw4r::math::VEC3Sub(B, o->posB, o->posA);
    nw4r::math::VEC3Sub(A, mPosA, o->posA);
    nw4r::math::VEC3Sub(C, mPosB, mPosA);
    f32 AB = ml::CVec3::dot(A, B);
    f32 CB = ml::CVec3::dot(C, B);
    f32 BB = ml::CVec3::dot(B, B);
    if (AB < 0.0f && AB + CB < 0.0f) return 0;
    if (AB > BB && AB + CB > BB) return 0;
    f32 CC = ml::CVec3::dot(C, C);
    f32 AC = ml::CVec3::dot(A, C);
    f32 AA = ml::CVec3::dot(A, A);

    f32 rad = mCapsule->GetRadius();
    // Distance to the infinite cylinder; parallel lines are ignored.
    f32 denom = BB * CC - CB * CB;
    f32 rr = AA - rad * rad;
    f32 discBase = BB * rr - AB * AB;
    if (ml::math::abs(denom) < 0.00001f) return 0;
    f32 halfB = BB * AC - CB * AB;
    f32 disc = halfB * halfB - denom * discBase;
    if (disc < 0.0f) return 0;
    f32 sq = nw4r::math::FSqrt(disc);
    f32 t = (-halfB - sq) / denom;
    f32 proj = t * CB + AB;
    if (proj < 0.0f) {
        // Sphere at the start of the capsule.
        ml::CVec3 v;
        nw4r::math::VEC3Sub(v, mPosA, mCapsule->posA);
        f32 vn = ml::CVec3::dot(v, mDir);
        f32 outside = ml::CVec3::dot(v, v) - mCapsule->GetRadius() *
                                     mCapsule->GetRadius();
        // Inside, or outside and approaching.
        if (outside < 0.0f || vn < 0.0f) {
            f32 d2 = vn * vn - outside;
            if (d2 > 0.0f) {
                f32 root = nw4r::math::FSqrt(d2);
                f32 k = -vn - root;
                if (k < 0.0f || mLength < k) return 0;
                nw4r::math::VEC3Scale(v, mDir, k);
                nw4r::math::VEC3Add(mpProc->pos, v, mPosA);
                CColiCapsuleShape* capsule = mCapsule;
                nw4r::math::VEC3Sub(mpProc->normal, mpProc->pos, capsule->posA);
                mpProc->normal.normalizeSub();
                mpProc->Update(mUserId);
                return 1;
            }
        }
    } else if (proj > BB) {
        // Sphere at its end.
        ml::CVec3 v;
        nw4r::math::VEC3Sub(v, mPosA, mCapsule->posB);
        f32 vn = ml::CVec3::dot(v, mDir);
        f32 outside = ml::CVec3::dot(v, v) - mCapsule->GetRadius() *
                                     mCapsule->GetRadius();
        // Inside, or outside and approaching.
        if (outside < 0.0f || vn < 0.0f) {
            f32 d2 = vn * vn - outside;
            if (d2 > 0.0f) {
                f32 root = nw4r::math::FSqrt(d2);
                f32 k = -vn - root;
                if (k < 0.0f || mLength < k) return 0;
                nw4r::math::VEC3Scale(v, mDir, k);
                nw4r::math::VEC3Add(mpProc->pos, v, mPosA);
                CColiCapsuleShape* capsule = mCapsule;
                nw4r::math::VEC3Sub(mpProc->normal, mpProc->pos, capsule->posB);
                mpProc->normal.normalizeSub();
                mpProc->Update(mUserId);
                return 1;
            }
        }
    } else if (t >= 0.0f && t <= 1.0f) {
        // The side: the normal points away from the nearest point of the axis.
        ml::CVec3 d;
        ml::CVec3 q;
        nw4r::math::VEC3Scale(mpProc->pos, C, t);
        nw4r::math::VEC3Add(mpProc->pos, mpProc->pos, mPosA);
        o = mCapsule;
        nw4r::math::VEC3Sub(d, mpProc->pos, o->posA);
        f32 s = ml::CVec3::dot(o->dir, d) / o->GetLenSq();
        if (s < 0.0f) s = 0.0f;
        if (s > 1.0f) s = 1.0f;
        nw4r::math::VEC3Scale(q, o->dir, s);
        CColiCapsuleShape* p = mCapsule;
        nw4r::math::VEC3Add(q, q, p->posA);
        CColiProc* proc = mpProc;
        nw4r::math::VEC3Sub(proc->normal, proc->pos, q);
        mpProc->normal.normalizeSub();
        mpProc->Update(mUserId);
        return 1;
    }
    return 0;
}

int CColiObject::segmentHitsBox() {
    CColiBoxShape* partner = mBox;
    return castBox(partner->extents, partner->world, partner->toLocal);
}

int CColiObject::segmentHitsMesh() {
    mMesh->toLocal.mul(mLocalA, mPosA);
    mMesh->toLocal.mul(mLocalB, mPosB);

    for (int i = 0; i < 3; i++) {
        if (mLocalA.v[i] > mLocalB.v[i]) {
            mLocalMax.v[i] = mLocalA.v[i];
            mLocalMin.v[i] = mLocalB.v[i];
        } else {
            mLocalMax.v[i] = mLocalB.v[i];
            mLocalMin.v[i] = mLocalA.v[i];
        }
    }

    CColiMeshEntry* ctrl = sColiMeshEntry;
    u32* visited = sColiVisitedTriangles;
    memset(visited, 0, ((ctrl->triangleCount >> 5) + 1) * 4);
    sColiMeshTriangles = sColiTriangles + ctrl->firstTriangle;
    mTriangleHits = 0;
    nw4r::math::VEC3Sub(mDir, mLocalB, mLocalA);

    castTree(&sColiTreeNodes[ctrl->rootNode]);
    return mTriangleHits != 0 ? 2 : 0;
}

int CColiObject::isPointInSphere() {
    CColiSphereShape* o = mSphere;
    VEC3 diff;
    nw4r::math::VEC3Sub(&diff, mPosA, o->pos);
    return o->radius * o->radius >= nw4r::math::VEC3LenSq(&diff);
}

int CColiObject::isPointInCylinder() {
    CColiCylinderShape* other = mCylinder;
    VEC3 diff;
    nw4r::math::VEC3Sub(&diff, mPosA, other->pos);
    if (diff.y <= other->size.top && diff.y >= other->size.bottom) {
        f32 dist = diff.x * diff.x + diff.z * diff.z;
        if (other->size.radius * other->size.radius >= dist) {
            return true;
        }
    }
    return false;
}

int CColiObject::isPointInCapsule() {
    CColiCapsuleShape* o = mCapsule;
    ml::CVec3 d;
    ml::CVec3 v;
    nw4r::math::VEC3Sub(d, mPosA, o->posA);
    f32 t = ml::CVec3::dot(o->dir, d) / o->GetLenSq();
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    nw4r::math::VEC3Scale(v, o->dir, t);
    CColiCapsuleShape* p = mCapsule;
    nw4r::math::VEC3Add(v, v, p->posA);
    nw4r::math::VEC3Sub(d, mPosA, v);
    f32 r = p->GetRadius();
    if (r * r >= d.lenSq()) return true;
    return false;
}

int CColiObject::isPointInBox() {
    CColiBoxShape* obj = mBox;
    VEC3 out;
    PSMTXMultVec(obj->toLocal.mtx, mPosA, out);
    obj = mBox;
    if (obj->extents.x < out.x || -obj->extents.x > out.x) return false;
    if (obj->extents.y < out.y || -obj->extents.y > out.y) return false;
    if (obj->extents.z < out.z || -obj->extents.z > out.z) return false;
    return true;
}

int CColiObject::sphereTouchesSphere() {
    CColiSphereShape* o = mSphere;
    return sphereTouchesPoint(o->pos, o->GetRadius());
}

// Tests against the point of the axis at the object's height.
int CColiObject::sphereTouchesCylinder() {
    CColiCylinderShape* obj = mCylinder;
    ml::CVec3 v(obj->pos);
    if (v.y + obj->size.top <= mPosA.y) {
        v.y = v.y + obj->size.top;
    } else {
        f32 lo = v.y + obj->size.bottom;
        if (lo >= mPosA.y) {
            v.y = lo;
        } else {
            v.y = mPosA.y;
        }
    }
    obj = mCylinder;
    return sphereTouchesPoint(v, obj->size.radius);
}

// Tests against the two ends only.
int CColiObject::sphereTouchesCapsule() {
    CColiCapsuleShape* obj = mCapsule;
    if (sphereTouchesPoint(obj->posA, obj->GetRadius())) return true;
    return sphereTouchesPoint(obj->posB, obj->GetRadius());
}

// Tests against the box's bounding sphere.
int CColiObject::sphereTouchesBox() {
    CColiBoxShape* obj = mBox;
    VEC3 v(obj->world._03, obj->world._13, obj->world._23);
    return sphereTouchesPoint(&v, obj->GetRadius());
}

int CColiObject::coneTouchesSphere() {
    CColiSphereShape* other = mSphere;
    return coneTouchesPoint(other->pos, other->GetRadius());
}

int CColiObject::coneTouchesCylinder() {
    CColiCylinderShape* obj = mCylinder;
    ml::CVec3 v(obj->pos);
    if (v.y + obj->size.top <= mPosA.y) {
        v.y = v.y + obj->size.top;
    } else {
        f32 lo = v.y + obj->size.bottom;
        if (lo >= mPosA.y) {
            v.y = lo;
        } else {
            v.y = mPosA.y;
        }
    }
    obj = mCylinder;
    return coneTouchesPoint(v, obj->size.radius);
}

int CColiObject::coneTouchesCapsule() {
    CColiCapsuleShape* obj = mCapsule;
    if (coneTouchesPoint(obj->posA, obj->GetRadius())) return true;
    return coneTouchesPoint(mCapsule->posB, mCapsule->GetRadius());
}

int CColiObject::coneTouchesBox() {
    CColiBoxShape* obj = mBox;
    VEC3 v(obj->world._03, obj->world._13, obj->world._23);
    return coneTouchesPoint(&v, obj->GetRadius());
}

int CColiObject::pathTouchesSphere() {
    CColiSphereShape* partner = mSphere;
    f32 radius = partner->radius;
    const VEC3* seg = partner->pos;
    return pathTouchesPoint(seg, radius);
}

int CColiObject::pathTouchesCylinder() {
    CColiCylinderShape* obj = mCylinder;
    VEC3 v;
    v.x = obj->pos.x;
    v.y = obj->pos.y;
    v.z = obj->pos.z;
    if (v.y + obj->size.top <= mPosA.y) {
        v.y = v.y + obj->size.top;
    } else {
        f32 hi = v.y + obj->size.bottom;
        if (hi >= mPosA.y) {
            v.y = hi;
        } else {
            v.y = mPosA.y;
        }
    }
    return pathTouchesPoint(&v, mCylinder->size.radius);
}

int CColiObject::pathTouchesCapsule() {
    CColiCapsuleShape* obj = mCapsule;
    if (pathTouchesPoint(obj->posA, obj->radius) != 0) {
        return 1;
    }
    obj = mCapsule;
    return pathTouchesPoint(obj->posB, obj->radius);
}

int CColiObject::pathTouchesBox() {
    CColiBoxShape* obj = mBox;
    VEC3 v(obj->world._03, obj->world._13, obj->world._23);
    return pathTouchesPoint(&v, obj->radius);
}

int CColiObject::hitsNothing() { return 0; }

inline void CColiObject::hitTriangles(int count, const u16* ids) {
    int i;
    for (i = 0; i < count; i++, ids++) {
        if (!(sColiVisitedTriangles[*ids >> 5] & (1 << (*ids & 31)))) {
            setVisited(*ids);
            hitTriangle(*ids);
        }
    }
}

inline void CColiObject::hitTree(CColiTreeNode* obj) {
    if (obj->axis == CColiTreeNode::LEAF) {
        hitTriangles(obj->count, (const u16*)((const u8*)sColiSpec + obj->trianglesOff));
        return;
    }
    if (mLocalA.v[obj->axis] >=
            obj->split - mRadius &&
        mLocalA.v[obj->axis] <=
            obj->split + obj->size + mRadius &&
        obj->upper != 0) {
        hitTree(&sColiTreeNodes[obj->upper]);
    }
    if (mLocalA.v[obj->axis] <=
            obj->split + mRadius &&
        mLocalA.v[obj->axis] >=
            obj->split - obj->size - mRadius &&
        obj->lower != 0) {
        hitTree(&sColiTreeNodes[obj->lower]);
    }
}

inline void CColiObject::castTriangles(int count, const u16* ids) {
    int i;
    for (i = 0; i < count; i++, ids++) {
        if (!(sColiVisitedTriangles[*ids >> 5] & (1 << (*ids & 31)))) {
            setVisited(*ids);
            castTriangle(*ids);
        }
    }
}

inline void CColiObject::castTree(CColiTreeNode* obj) {
    if (obj->axis == CColiTreeNode::LEAF) {
        castTriangles(obj->count, (const u16*)((const u8*)sColiSpec + obj->trianglesOff));
        return;
    }
    if (mLocalMin.v[obj->axis] <= obj->split + obj->size &&
        mLocalMax.v[obj->axis] >= obj->split && obj->upper != 0) {
        castTree(&sColiTreeNodes[obj->upper]);
    }
    if (mLocalMin.v[obj->axis] <= obj->split &&
        mLocalMax.v[obj->axis] >= obj->split - obj->size &&
        obj->lower != 0) {
        castTree(&sColiTreeNodes[obj->lower]);
    }
}

void CColiObject::hitTriangle(u16 id) {
    CColiTriangle* rec = &sColiMeshTriangles[id];
    const ml::CVec3* dir = &sColiNormals[rec->normal];
    f32 d = ml::CVec3::dot(*dir, mLocalA) - rec->planeDist;
    if (ml::math::abs(d) < mLength) {
        ml::CVec3 o[3];
        ml::CVec3 toSelf;
        ml::CVec3 P(mLocalA.x - dir->x * d, mLocalA.y - dir->y * d, mLocalA.z - dir->z * d);
        const nw4r::math::VEC3* pts[4];
        int i;
        for (i = 0; i < 3; i++) {
            pts[i] = sColiVertices[rec->vertices[i]];
            nw4r::math::VEC3Sub((nw4r::math::VEC3*)&o[i], P, pts[i]);
        }
        int inside;
        const ml::CVec3* edges = sColiEdgeNormals + rec->edgeNormals * 3;
        for (inside = 0; inside < 3; inside++) {
            if (ml::CVec3::dot(o[inside], edges[inside]) <= -0.00001f) break;
        }
        if (inside != 3) {
            // Outside: is a point of the edges in reach?
            pts[3] = pts[0];
            for (i = 0; i < 3; i++) {
                nw4r::math::VEC3Sub(P, pts[i + 1], pts[i]);
                f32 len2 = ml::CVec3::dot(P, P);
                f32 t = ml::CVec3::dot(P, o[i]) / len2;
                if (0.0f > t) t = 0.0f;
                if (1.0f < t) t = 1.0f;
                nw4r::math::VEC3Scale(P, P, t);
                nw4r::math::VEC3Add(P, pts[i], P);
                nw4r::math::VEC3Sub(toSelf, mLocalA, P);
                if (ml::CVec3::dot(toSelf, toSelf) < mLocalRadiusSq) {
                    if (mEdgeHitCount < 0x10) {
                        PSMTXMultVec(mMesh->world.mtx, P, mEdgePoints[mEdgeHitCount]);
                        mEdgeHitCount++;
                        mTriangleHits++;
                    }
                    return;
                }
            }
        } else if (mFaceHitCount < 0x10) {
            PSMTXMultVec(mMesh->world.mtx, P, mFacePoints[mFaceHitCount]);
            nw4r::math::VEC3TransformNormal(&mFaceNormals[mFaceHitCount], mMesh->world, *dir);
            ((ml::CVec3*)&mFaceNormals[mFaceHitCount])->normalizeSub();
            mFaceHitCount++;
            mTriangleHits++;
        }
    }
}

void CColiObject::castTriangle(u16 id) {
    CColiTriangle* rec = &sColiMeshTriangles[id];
    const ml::CVec3* normal = &sColiNormals[rec->normal];
    f32 denom = ml::CVec3::dot(*normal, mDir);
    if (!denom)
        return;
    f32 t = (rec->planeDist - ml::CVec3::dot(*normal, mLocalA)) / denom;
    if (!(t >= 0.0f))
        return;
    if (!(t <= 1.0f))
        return;

    ml::CVec3 hit(mLocalA.x + mDir.x * t, mLocalA.y + mDir.y * t, mLocalA.z + mDir.z * t);
    const ml::CVec3* edges = sColiEdgeNormals + rec->edgeNormals * 3;
    for (int i = 0; i < 3; i++) {
        ml::CVec3 diff;
        const ml::CVec3& vertex = sColiVertices[rec->vertices[i]];
        nw4r::math::VEC3Sub(diff, hit, vertex);
        if (ml::CVec3::dot(diff, edges[i]) <= ml::epsilon)
            return;
    }
    PSMTXMultVec(mMesh->world.mtx, hit, mpProc->pos);
    nw4r::math::VEC3TransformNormal(mpProc->normal, mMesh->world, *normal);
    ml::CVec3* n = &mpProc->normal;
    n->normalizeSub();
    CColiProc* proc = mpProc;
    proc->Update(mUserId);
    mTriangleHits++;
}

// Contact of a sphere at mPosA with a box; localRadius is its radius in the box's space.
int CColiObject::hitBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal, f32 localRadius) {
    ml::CVec3 local;
    f32 clamped[3];
    ml::CVec3 out;
    PSMTXMultVec(toLocal, mPosA, local);

    int count = 0;
    for (int i = 0; i < 3; i++) {
        if (extents.v[i] < local.v[i]) {
            clamped[i] = extents.v[i];
        } else if (-extents.v[i] > local.v[i]) {
            clamped[i] = -extents.v[i];
        } else {
            clamped[i] = local.v[i];
            count++;
        }
    }

    if (count == 3) {
        // The centre is inside: leave through the nearest face.
        f32 sign = 1.0f;
        f32 best = 100000.0f;
        int axis = 0;
        for (int i = 0; i < 3; i++) {
            f32 val;
            f32 s;
            if (local.v[i] < 0.0f) {
                val = extents.v[i] + local.v[i];
                s = -1.0f;
            } else {
                val = extents.v[i] - local.v[i];
                s = 1.0f;
            }
            if (best > val) {
                best = val;
                axis = i;
                sign = s;
            }
        }
        out.x = 0.0f;
        out.y = 0.0f;
        out.z = 0.0f;
        out.v[axis] = sign * (localRadius + best);
    } else {
        // Push away from the nearest point of the box.
        nw4r::math::VEC3Sub(out, local, (const VEC3*)clamped);
        f32 d2 = nw4r::math::VEC3LenSq(out);
        if (localRadius * localRadius < d2) return 0;
        if (d2) {
            f32 dist = nw4r::math::FSqrt(d2);
            f32 inv = 1.0f / dist;
            localRadius -= dist;
            nw4r::math::VEC3Scale(out, out, inv);
        } else {
            setRandomDirection(&out);
        }
        nw4r::math::VEC3Scale(out, out, localRadius);
    }

    ml::CVec3* off = &mpProc->off;
    nw4r::math::VEC3TransformNormal(*off, &world, out);
    PSVECNormalize(*off, mpProc->normal);
    nw4r::math::VEC3Scale(out, mpProc->normal, mRadius);
    nw4r::math::VEC3Sub(out, out, *off);
    nw4r::math::VEC3Sub(mpProc->pos, mPosA, out);

    if (mFlags & COLI_OBJECT_MOVING_SHAPE) {
        mFlags |= COLI_OBJECT_ON_MOVING_SHAPE;
    } else if (!off->x && !off->z) {
        off->x = 0.2f * mRadius;
    }
    mpProc->Update(mUserId);
    return 1;
}

// Contact of the column with an upright cylinder; size is its radius, top and bottom
// relative to the centre.
int CColiObject::hitCylinder(const VEC3* centre, const CColiCylinderSize* size) {
    if (mPosB.y <= (centre->y + size->top)) {
        if ((mPosB.y + mHeight) >= (centre->y + size->bottom)) {
            ml::CVec3 v;
            v.x = mPosB.x - centre->x;
            v.z = mPosB.z - centre->z;
            f32 distSqXZ = v.x * v.x + v.z * v.z;
            f32 sumR = mRadius + size->radius;
            if (sumR * sumR >= distSqXZ) {

                f32 depth = (centre->y + size->top) - mPosB.y;
                u32 flags = mFlags;
                f32 d = (centre->y + size->bottom) - (mPosB.y + mHeight);
                f32 gapHi;
                f32 gapLo;
                ml::CVec3* n;
                CColiProc* proc = mpProc;
                n = &proc->normal;
                gapLo = ml::math::abs(depth);
                gapHi = ml::math::abs(d);
                if ((flags & COLI_OBJECT_MOVING_SHAPE) && size->radius * size->radius >= distSqXZ) {
                    mFlags = flags | COLI_OBJECT_ON_MOVING_SHAPE;
                    if (gapLo < gapHi) {
                        proc->pos.set(mPosA.x, (centre->y + size->top), mPosA.z);
                    } else {
                        depth = d;
                        proc->pos.set(mPosA.x, (centre->y + size->bottom), mPosA.z);
                    }
                    n->set(0.0f, 1.0f, 0.0f);
                } else {
                    bool nonzero = distSqXZ != 0.0f;
                    if (distSqXZ) {
                        f32 dist = nw4r::math::FSqrt(distSqXZ);
                        depth = sumR - dist;
                        f32 inv = 1.0f / dist;
                        n->x = v.x * inv;
                        n->z = v.z * inv;
                    } else {
                        depth = sumR;
                        setRandomDirection(n);
                    }
                    if (gapLo < gapHi) {
                        n->y = 1.0f;
                    } else {
                        gapLo = gapHi;
                        n->y = -1.0f;
                    }
                    if (gapLo < depth && nonzero) {
                        n->x *= 0.2f * mRadius;
                        n->z *= 0.2f * mRadius;
                        n->y *= gapLo;
                        f32 mag = PSVECMag((const Vec*)n);
                        depth = mag;
                        f32 inv = 1.0f / mag;
                        nw4r::math::VEC3Scale(*n, *n, inv);
                    } else {
                        n->y = 0.0f;
                    }
                    proc->pos.y = mPosA.y;
                    proc->pos.x = n->x * size->radius + centre->x;
                    proc->pos.z = n->z * size->radius + centre->z;
                }
                nw4r::math::VEC3Scale(mpProc->off, *n, depth);
                mpProc->Update(mUserId);
                return 1;
            }
        }
    }
    return 0;
}

int CColiObject::castBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal) {
    ml::CVec3 localA;
    ml::CVec3 localB;
    PSMTXMultVec(toLocal, mPosA, localA);
    PSMTXMultVec(toLocal, mPosB, localB);
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, localB, localA);
    f32 mag = PSVECMag(diff);
    nw4r::math::VEC3Scale(diff, diff, 1.0f / mag);
    f32 vals[3];
    int any = 0;
    for (int k = 0; k < 3; k++) {
        if (ml::math::abs(diff.v[k]) < 0.001f) {
            vals[k] = 0.0f;
        } else {
            vals[k] = 1.0f / diff.v[k];
            any = 1;
        }
    }
    if (any == 0) return 0;

    f32 tExit = 1000000.0f;
    f32 tEnter = -1000000.0f;
    f32 faceSign;
    int face;
    int hit = false;
    for (int i = 0; i < 3; i++) {
        if (0.0f != vals[i]) {
            f32 tNegative = vals[i] * (-extents.v[i] - localA.v[i]);
            f32 tPositive = vals[i] * (extents.v[i] - localA.v[i]);
            if (tNegative > tPositive) {
                if (tPositive >= 0.0f && tPositive > tEnter) {
                    tEnter = tPositive;
                    faceSign = 1.0f;
                    face = i;
                    hit = true;
                }
                if (tNegative < tExit) tExit = tNegative;
            } else {
                if (tNegative >= 0.0f && tNegative > tEnter) {
                    tEnter = tNegative;
                    faceSign = -1.0f;
                    face = i;
                    hit = true;
                }
                if (tPositive < tExit) tExit = tPositive;
            }
            if (tEnter > tExit) return 0;
        } else if (localA.v[i] < -extents.v[i] || localA.v[i] > extents.v[i]) {
            return 0;
        }
    }
    if (tEnter < 0.0f || mag < tEnter) return 0;
    if (!hit) return 0;

    ml::CVec3 cp;
    cp.x = localA.x;
    cp.y = localA.y;
    cp.z = localA.z;
    nw4r::math::VEC3Scale(cp, diff, tEnter);
    nw4r::math::VEC3Add(cp, cp, localA);
    PSMTXMultVec(world, cp, mpProc->pos);

    cp.x = 0.0f;
    cp.y = 0.0f;
    cp.z = 0.0f;
    cp.v[face] = faceSign;
    nw4r::math::VEC3TransformNormal(mpProc->normal, &world, cp);

    ml::CVec3* n = &mpProc->normal;
    n->normalizeSub();
    CColiProc* proc = mpProc;
    proc->Update(mUserId);
    return 1;
}

int CColiObject::columnHitsBaseColumn(const VEC3* base, f32 radius, f32 height) {
    CColiProc* proc = mpProc;
    proc->setName(sColiBaseName[0]);
    mFlags &= ~COLI_OBJECT_MOVING_SHAPE;
    CColiCylinderSize size;
    size.radius = radius;
    size.top = height;
    size.bottom = 0.0f;
    return hitCylinder(base, &size);
}

int CColiObject::columnInsideBaseColumn(const VEC3* base, f32 radius, f32 height) {
    // A column that was inside before the move is caught further out.
    f32 reach = 0.0f;
    mpProc->setName(sColiBaseName[0]);
    if (mFlags & COLI_OBJECT_USE_PREV_POS) {
        if (mPrevPos.y <= base->y + height && mPrevPos.y >= base->y) {
            f32 dx = mPrevPos.x - base->x;
            f32 dz = mPrevPos.z - base->z;
            if (radius * radius >= dx * dx + dz * dz) {
                reach = 20.0f;
            }
        }
    }
    if (mPosB.y <= base->y + height && mPosB.y + mHeight >= base->y) {
        VEC3 d;
        d.x = mPosB.x - base->x;
        d.z = mPosB.z - base->z;
        f32 dist2 = d.x * d.x + d.z * d.z;
        f32 pen = radius - mRadius;
        if (pen <= 0.0f) return 0;
        if (pen * pen >= dist2) return 0;
        if ((reach + (mRadius + radius)) * (reach + (mRadius + radius)) >= dist2) {
            CColiProc* proc = mpProc;
            f32 dist = nw4r::math::FSqrt(dist2);
            f32 depth = dist - pen;
            f32 inv = 1.0f / dist;
            ml::CVec3* n = &proc->normal;
            n->x = d.x * inv;
            n->z = d.z * inv;
            n->y = 0.0f;
            proc->pos.y = base->y;
            proc->pos.x = base->x + n->x * radius;
            proc->pos.z = base->z + n->z * radius;
            nw4r::math::VEC3Scale(mpProc->off, proc->normal, -depth);
            mpProc->Update(mUserId);
            return 1;
        }
    }
    return 0;
}

int CColiObject::sphereHitsBaseColumn(const VEC3* base, f32 radius, f32 height) {
    mpProc->setName(sColiBaseName[0]);
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, mPosA, base);
    if (diff.y <= height + mRadius && diff.y >= -mRadius) {
        f32 dist2 = diff.x * diff.x + diff.z * diff.z;
        f32 pen = mRadius + radius;
        if (pen * pen >= dist2) {
            CColiProc* proc = mpProc;
            ml::CVec3* n = &proc->normal;
            if (diff.y <= height && diff.y >= 0.0f) {
                // Beside it.
                if (dist2) {
                    f32 dist = nw4r::math::FSqrt(dist2);
                    pen -= dist;
                    f32 inv = 1.0f / dist;
                    n->x = diff.x * inv;
                    n->z = diff.z * inv;
                } else {
                    setRandomDirection(n);
                }
                n->y = 0.0f;
                proc->pos.x = n->x * radius + base->x;
                proc->pos.z = n->z * radius + base->z;
                proc->pos.y = mPosA.y;
            } else if (mRadius * mRadius >= dist2) {
                // Over an end.
                n->x = 0.0f;
                n->z = 0.0f;
                if (diff.y > 0.5f * height) {
                    pen = height + mRadius - diff.y;
                    n->y = 1.0f;
                    proc->pos.y = base->y + height;
                } else {
                    pen = mRadius + diff.y;
                    n->y = -1.0f;
                    proc->pos.y = base->y;
                }
                proc->pos.x = mPosA.x;
                proc->pos.z = mPosA.z;
            } else {
                // Beyond the rim.
                f32 dist = nw4r::math::FSqrt(dist2);
                f32 inv = 1.0f / dist;
                proc->pos.x = radius * (diff.x * inv) + base->x;
                proc->pos.z = radius * (diff.z * inv) + base->z;
                if (diff.y > 0.5f * height) {
                    proc->pos.y = base->y + height;
                } else {
                    proc->pos.y = base->y;
                }
                nw4r::math::VEC3Sub(diff, mPosA, proc->pos);
                dist2 = diff.lenSq();
                pen = mRadius;
                if (pen * pen >= dist2) {
                    if (dist2) {
                        f32 rimDist = nw4r::math::FSqrt(dist2);
                        f32 rimInv = 1.0f / rimDist;
                        nw4r::math::VEC3Scale(*n, diff, rimInv);
                        pen = mRadius - rimDist;
                    } else {
                        setRandomDirection(n);
                    }
                } else {
                    return 0;
                }
            }
            nw4r::math::VEC3Scale(mpProc->off, *n, pen);
            mpProc->Update(mUserId);
            return 1;
        }
    }
    return 0;
}

int CColiObject::segmentHitsBaseColumn(const VEC3* base, f32 radius, f32 height) {
    CColiProc* proc = mpProc;
    proc->setName(sColiBaseName[0]);
    ml::CVec3 low;
    ml::CVec3 top;
    low.x = base->x;
    low.y = base->y;
    low.z = base->z;
    top.x = base->x;
    top.y = base->y;
    top.z = base->z;
    top.y += height;
    if (ColiSegmentHitsCylinder(mPosA, mPosB, low, top, mpProc->pos, radius)) {
        proc = mpProc;
        if (low.y == proc->pos.y) {
            proc->normal.x = 0.0f;
            proc->normal.y = 1.0f;
            proc->normal.z = 0.0f;
        } else if (top.y == proc->pos.y) {
            proc->normal.x = 0.0f;
            proc->normal.y = -1.0f;
            proc->normal.z = 0.0f;
        } else {
            f32 dx = proc->pos.x - top.x;
            f32 dz = proc->pos.z - top.z;
            f32 dist2 = dx * dx + dz * dz;
            if (dist2) {
                f32 dist = nw4r::math::FSqrt(dist2);
                f32 inv = 1.0f / dist;
                CColiProc* contact = mpProc;
                contact->normal.x = dx * inv;
                contact->normal.y = 0.0f;
                contact->normal.z = dz * inv;
            } else {
                ml::CVec3* n = &proc->normal;
                setRandomDirection(n);
            }
        }
        proc = mpProc;
        proc->Update(mUserId);
        return 1;
    }
    return 0;
}

int CColiObject::segmentHitsBaseColumnWall(const VEC3* base, f32 radius, f32 height) {
    ml::CVec3 diff;
    bool insideA = false;
    bool insideB = false;
    nw4r::math::VEC3Sub(diff, mPosA, base);
    if (diff.y <= height && diff.y >= 0.0f && diff.x * diff.x + diff.z * diff.z <= radius * radius) {
        insideA = true;
    }
    nw4r::math::VEC3Sub(diff, mPosB, base);
    if (diff.y <= height && diff.y >= 0.0f && diff.x * diff.x + diff.z * diff.z <= radius * radius) {
        insideB = true;
    }
    if (insideA == insideB) return 0;

    CColiProc* proc = mpProc;
    proc->setName(sColiBaseName[0]);
    ml::CVec3 low;
    ml::CVec3 top;
    low.x = base->x;
    low.y = base->y;
    low.z = base->z;
    top.x = base->x;
    top.y = base->y;
    top.z = base->z;
    VEC3* outer;
    VEC3* inner;
    if (insideA) {
        outer = mPosB;
        inner = mPosA;
    } else {
        outer = mPosA;
        inner = mPosB;
    }
    top.y += height;
    if (ColiSegmentHitsCylinder(outer, inner, low, top, mpProc->pos, radius)) {
        proc = mpProc;
        if (low.y == proc->pos.y) {
            proc->normal.x = 0.0f;
            proc->normal.y = -1.0f;
            proc->normal.z = 0.0f;
        } else if (top.y == proc->pos.y) {
            proc->normal.x = 0.0f;
            proc->normal.y = 1.0f;
            proc->normal.z = 0.0f;
        } else {
            f32 dx = top.x - proc->pos.x;
            f32 dz = top.z - proc->pos.z;
            f32 dist2 = dx * dx + dz * dz;
            if (dist2) {
                f32 dist = nw4r::math::FSqrt(dist2);
                f32 inv = 1.0f / dist;
                CColiProc* contact = mpProc;
                contact->normal.x = dx * inv;
                contact->normal.y = 0.0f;
                contact->normal.z = dz * inv;
            } else {
                ml::CVec3* n = &proc->normal;
                setRandomDirection(n);
            }
        }
        proc = mpProc;
        proc->Update(mUserId);
        return 1;
    }
    return 0;
}

int CColiObject::columnHitsBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal) {
    CColiProc* proc = mpProc;
    proc->setName(sColiBaseName[0]);
    mFlags &= ~COLI_OBJECT_MOVING_SHAPE;
    return hitBox(extents, world, toLocal, mRadius);
}

int CColiObject::columnInsideBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal) {
    f32 bound = 0.0f;
    mpProc->setName(sColiBaseName[0]);
    ml::CVec3 out;
    if (mFlags & COLI_OBJECT_USE_PREV_POS) {
        PSMTXMultVec(toLocal, mPrevPos, out);
        int c = 0;
        if (extents.x >= out.x && -extents.x <= out.x) c++;
        if (extents.y >= out.y && -extents.y <= out.y) c++;
        if (extents.z >= out.z && -extents.z <= out.z) c++;
        if (c == 3) bound = 20.0f;
    }
    PSMTXMultVec(toLocal, mPosA, out);
    ml::CVec3 res;
    const f32* ep = extents.v;
    f32* op = &out.x;
    f32* rp = &res.x;
    int insideAxes = 0;
    int touchingAxes = 0;
    for (int i = 0; i < 3; i++) {
        if (*ep < mRadius) return 0;
        f32 d = *ep - mRadius;
        if (d >= *op && -d <= *op) insideAxes++;
        if (d < *op) {
            *rp = d;
        } else {
            if (-d > *op) {
                *rp = -d;
            } else {
                *rp = *op;
            }
        }
        f32 g = mRadius + *ep + bound;
        if (g >= *op && -g <= *op) touchingAxes++;
        ep++;
        op++;
        rp++;
    }
    if (insideAxes == 3 || touchingAxes != 3) {
        return 0;
    }
    {
        ml::CVec3 worldPos;
        PSMTXMultVec(world, res, worldPos);
        nw4r::math::VEC3Sub(mpProc->off, worldPos, mPosA);
        CColiProc* contact = mpProc;
        contact->Update(mUserId);
        return 1;
    }
}

int CColiObject::sphereHitsBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal) {
    CColiProc* proc = mpProc;
    proc->setName(sColiBaseName[0]);
    mFlags &= ~COLI_OBJECT_MOVING_SHAPE;
    return hitBox(extents, world, toLocal, mRadius);
}

int CColiObject::segmentHitsBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal) {
    CColiProc* proc = mpProc;
    proc->setName(sColiBaseName[0]);
    mFlags &= ~COLI_OBJECT_MOVING_SHAPE;
    return castBox(extents, world, toLocal);
}

int CColiObject::segmentHitsBaseBoxWall(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal) {
    u32 insideFrom = true;
    u32 insideTo = true;
    ml::CVec3 from;
    ml::CVec3 to;
    PSMTXMultVec(toLocal, mPosB, from);
    if (extents.x < from.x || -extents.x > from.x) {
        insideFrom = false;
    } else if (extents.y < from.y || -extents.y > from.y) {
        insideFrom = false;
    } else if (extents.z < from.z || -extents.z > from.z) {
        insideFrom = false;
    }
    PSMTXMultVec(toLocal, mPosA, to);
    if (extents.x < to.x || -extents.x > to.x) {
        insideTo = false;
    } else if (extents.y < to.y || -extents.y > to.y) {
        insideTo = false;
    } else if (extents.z < to.z || -extents.z > to.z) {
        insideTo = false;
    }
    if (insideFrom == insideTo) return 0;

    if (insideFrom) {
        // Go from the outside point to the inside one.
        ml::CVec3 t = to;
        to = from;
        from = t;
    }
    mpProc->setName(sColiBaseName[0]);
    ml::CVec3 dir;
    nw4r::math::VEC3Sub(dir, to, from);
    f32 len = PSVECMag(dir);
    nw4r::math::VEC3Scale(dir, dir, 1.0f / len);

    f32 inv[3];
    int moving = false;
    for (int i = 0; i < 3; i++) {
        if (ml::math::abs(dir.v[i]) < 0.001f) {
            inv[i] = 0.0f;
        } else {
            moving = true;
            inv[i] = 1.0f / dir.v[i];
        }
    }
    if (!moving) return 0;

    f32 tExit = 1000000.0f;
    f32 tEnter = -1000000.0f;
    f32 faceSign;
    int face;
    int hit = false;
    for (int i = 0; i < 3; i++) {
        if (0.0f != inv[i]) {
            f32 tNegative = inv[i] * (-extents.v[i] - from.v[i]);
            f32 tPositive = inv[i] * (extents.v[i] - from.v[i]);
            if (tNegative > tPositive) {
                if (tPositive >= 0.0f && tPositive > tEnter) {
                    tEnter = tPositive;
                    faceSign = 1.0f;
                    face = i;
                    hit = true;
                }
                if (tNegative < tExit) tExit = tNegative;
            } else {
                if (tNegative >= 0.0f && tNegative > tEnter) {
                    tEnter = tNegative;
                    faceSign = -1.0f;
                    face = i;
                    hit = true;
                }
                if (tPositive < tExit) tExit = tPositive;
            }
            if (tEnter > tExit) return 0;
        } else if (from.v[i] < -extents.v[i] || from.v[i] > extents.v[i]) {
            return 0;
        }
    }
    if (tEnter < 0.0f || len < tEnter) return 0;
    if (!hit) return 0;

    ml::CVec3 pos(from);
    nw4r::math::VEC3Scale(pos, dir, tEnter);
    nw4r::math::VEC3Add(pos, pos, from);
    PSMTXMultVec(world, pos, mpProc->pos);
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    pos.v[face] = -faceSign;
    nw4r::math::VEC3TransformNormal(mpProc->normal, &world, pos);
    mpProc->normal.normalizeSub();
    mpProc->Update(mUserId);
    return 1;
}

// Distance seen from above; t is where on the path the point is nearest.
int CColiObject::pathTouchesPoint(const VEC3* point, f32 radius) {
    ml::CVec3 diff;
    f32 rSq = radius * radius;
    nw4r::math::VEC3Sub(diff, mPosA, point);
    if (rSq >= diff.lenSq()) return 1;
    nw4r::math::VEC3Sub(diff, mPosB, point);
    if (rSq >= diff.lenSq()) return 1;
    f32 t = mDir.z * (point->z - mPosA.z) /
                        mLength +
                    mDir.x * (point->x - mPosA.x);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    ml::CVec3 v(mDir.x * t, 0.0f, mDir.z * t);
    f32 r = radius + mRadius;
    nw4r::math::VEC3Add(v, v, mPosA);
    nw4r::math::VEC3Sub(v, v, point);
    if (r * r >= v.lenSq()) return 1;
    return 0;
}

bool CColiObject::isPointInBaseColumn(const VEC3* base, f32 radius, f32 height) {
    VEC3 diff;
    nw4r::math::VEC3Sub(&diff, mPosA, base);
    if (diff.y <= height && diff.y >= 0.0f && diff.x * diff.x + diff.z * diff.z <= radius * radius) {
        return true;
    }
    return false;
}

bool CColiObject::isPointInBaseBox(const VEC3* extents, const Mtx toLocal, const VEC3* boxMax, const VEC3* boxMin) {
    Vec out;
    if (boxMax->x >= mPosA.x && boxMin->x <= mPosA.x &&
        boxMax->z >= mPosA.z && boxMin->z <= mPosA.z &&
        boxMax->y >= mPosA.y && boxMin->y <= mPosA.y) {
        PSMTXMultVec(toLocal, mPosA, &out);
        if (extents->x < out.x || -extents->x > out.x) return false;
        if (extents->y < out.y || -extents->y > out.y) return false;
        if (extents->z < out.z || -extents->z > out.z) return false;
        return true;
    }
    return false;
}

// Macros, not nw4r::ut functions: retail computes the inner maximum twice.
#define COLI_MAX(a, b) ((a) < (b) ? (b) : (a))
#define COLI_MIN(a, b) ((a) > (b) ? (b) : (a))

// Nearest points of the segments pA-pB (*pOutA) and pC-pD (*pOutB).
void ColiClosestPoints(VEC3* pOutA, VEC3* pOutB, VEC3* pA,
                              VEC3* pB, VEC3* pC, VEC3* pD) {
    ml::CVec3 ab;
    ml::CVec3 cd;
    ml::CVec3 offset;
    ml::CVec3 step;
    nw4r::math::VEC3Sub(ab, pB, pA);
    nw4r::math::VEC3Sub(cd, pD, pC);
    nw4r::math::VEC3Sub(offset, pC, pA);
    f32 flip = -1.0f;
    step = cd * flip;

    f32 b = ml::CVec3::dot(ab, ab);
    f32 a = ml::CVec3::dot(cd, cd);
    f32 c = ml::CVec3::dot(ab, step);
    f32 d = ml::CVec3::dot(ab, offset);
    f32 e = ml::CVec3::dot(step, offset);

    f32 denom = b * a - c * c;
    f32 t = (b * e - d * c) / denom;
    f32 u = (d - c * t) / b;

    if ((u < 0.0f || u > 1.0f) && (t < 0.0f || t > 1.0f)) {
        // Both beyond an end: clamp one, project, clamp and project back.
        f32 uc = COLI_MIN(COLI_MAX(u, 0.0f), 1.0f);
        nw4r::math::VEC3Scale(step, ab, uc);
        nw4r::math::VEC3Add(pOutA, pA, step);
        nw4r::math::VEC3Sub(offset, pOutA, pC);
        f32 s = ml::CVec3::dot(cd, offset) / a;
        if (s < 0.0f || s > 1.0f) {
            f32 sc = COLI_MIN(COLI_MAX(s, 0.0f), 1.0f);
            nw4r::math::VEC3Scale(step, cd, sc);
            nw4r::math::VEC3Add(pOutB, pC, step);
            nw4r::math::VEC3Sub(offset, pOutB, pA);
            f32 uBack = ml::CVec3::dot(ab, offset) / b;
            f32 uBackClamped = COLI_MIN(COLI_MAX(uBack, 0.0f), 1.0f);
            nw4r::math::VEC3Scale(step, ab, uBackClamped);
            nw4r::math::VEC3Add(pOutA, pA, step);
            nw4r::math::VEC3Sub(offset, pOutA, pC);
            f32 sBack = ml::CVec3::dot(cd, offset) / a;
            f32 sBackClamped = COLI_MIN(COLI_MAX(sBack, 0.0f), 1.0f);
            nw4r::math::VEC3Scale(step, cd, sBackClamped);
            nw4r::math::VEC3Add(pOutB, pC, step);
        } else {
            nw4r::math::VEC3Scale(step, cd, s);
            nw4r::math::VEC3Add(pOutB, pC, step);
        }
    } else if (u < 0.0f || u > 1.0f) {
        f32 uc = COLI_MIN(COLI_MAX(u, 0.0f), 1.0f);
        nw4r::math::VEC3Scale(step, ab, uc);
        nw4r::math::VEC3Add(pOutA, pA, step);
        nw4r::math::VEC3Sub(offset, pOutA, pC);
        f32 s = ml::CVec3::dot(cd, offset) / a;
        f32 sc = COLI_MIN(COLI_MAX(s, 0.0f), 1.0f);
        nw4r::math::VEC3Scale(step, cd, sc);
        nw4r::math::VEC3Add(pOutB, pC, step);
    } else if (t < 0.0f || t > 1.0f) {
        f32 tc = COLI_MIN(COLI_MAX(t, 0.0f), 1.0f);
        nw4r::math::VEC3Scale(step, cd, tc);
        nw4r::math::VEC3Add(pOutB, pC, step);
        nw4r::math::VEC3Sub(offset, pOutB, pA);
        f32 uBack = ml::CVec3::dot(ab, offset) / b;
        f32 uBackClamped = COLI_MIN(COLI_MAX(uBack, 0.0f), 1.0f);
        nw4r::math::VEC3Scale(step, ab, uBackClamped);
        nw4r::math::VEC3Add(pOutA, pA, step);
    } else {
        nw4r::math::VEC3Scale(step, ab, u);
        nw4r::math::VEC3Add(pOutA, pA, step);
        nw4r::math::VEC3Scale(step, cd, t);
        nw4r::math::VEC3Add(pOutB, pC, step);
    }
}

// Does the segment a-b hit the cylinder around c-d? *hit is where it enters.
int ColiSegmentHitsCylinder(VEC3* a, VEC3* b, VEC3* c, VEC3* d, VEC3* hit, f32 radius) {
    ml::CVec3 B;
    ml::CVec3 A;
    ml::CVec3 C;
    nw4r::math::VEC3Sub(B, d, c);
    nw4r::math::VEC3Sub(A, a, c);
    nw4r::math::VEC3Sub(C, b, a);
    f32 AB = ml::CVec3::dot(A, B);
    f32 CB = ml::CVec3::dot(C, B);
    f32 BB = ml::CVec3::dot(B, B);
    // Beyond one of the ends.
    if (AB < 0.0f && AB + CB < 0.0f) return 0;
    if (AB > BB && AB + CB > BB) return 0;
    f32 CC = ml::CVec3::dot(C, C);
    f32 AC = ml::CVec3::dot(A, C);
    f32 AA = ml::CVec3::dot(A, A);

    // Distance to the infinite cylinder.
    f32 denom = BB * CC - CB * CB;
    f32 rr = AA - radius * radius;
    f32 discBase = BB * rr - AB * AB;
    if (ml::math::abs(denom) < 0.00001f) {
        // Parallel: enters through an end, if at all.
        if (discBase > 0.0f) return 0;
        f32 t = 0.0f;
        if (AB < 0.0f) {
            t = -AC / CC;
        } else if (AB > BB) {
            t = (CB - AC) / CC;
        }
        nw4r::math::VEC3Scale(hit, C, t);
        nw4r::math::VEC3Add(hit, hit, a);
        return 1;
    }
    f32 halfB = BB * AC - CB * AB;
    f32 disc = halfB * halfB - denom * discBase;
    if (disc < 0.0f) return 0;
    f32 sq = nw4r::math::FSqrt(disc);
    f32 t = (-halfB - sq) / denom;
    f32 proj = t * CB + AB;
    if (proj < 0.0f) {
        // Enters through the end at c.
        if (CB <= 0.0f) return 0;
        f32 tAtC = -AB / CB;
        if (tAtC * (2.0f * AC + tAtC * CC) + rr <= 0.0f) {
            nw4r::math::VEC3Scale(hit, C, tAtC);
            nw4r::math::VEC3Add(hit, hit, a);
            return 1;
        }
    } else if (proj > BB) {
        // Enters through the end at d.
        if (CB >= 0.0f) return 0;
        f32 tAtD = (BB - AB) / CB;
        if (tAtD * (2.0f * (AC - CB) + tAtD * CC) + (rr + BB - 2.0f * AB) <= 0.0f) {
            nw4r::math::VEC3Scale(hit, C, tAtD);
            nw4r::math::VEC3Add(hit, hit, a);
            return 1;
        }
    } else if (t >= 0.0f && t <= 1.0f) {
        nw4r::math::VEC3Scale(hit, C, t);
        nw4r::math::VEC3Add(hit, hit, a);
        return 1;
    }
    return 0;
}
