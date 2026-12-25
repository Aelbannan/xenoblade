// Queries against the collision data of the map: see CColiMoverState.hpp.

#include <harness_catalog.h>
#include <math.h>
#include <cstring>
#include <revolution/os/OSFastCast.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/vec.h>
#include <nw4r/math/math_types.h>
#include <nw4r/math/math_triangular.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/coli/code_804B59C8.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include "monolib/scn/ScnColiHits.hpp"

__declspec(align(8)) u8 sColiWorkArea[0x2000];
u32 sColiDisabledVolumes[10];
CColiQueryState sColiQueryState;
u16 sColiVolumeList[0x10];

u32* Coli_GetWorkArea() { return spColiVisitedFaces; }

u32* Coli_GetDisabledVolumes(){ return sColiDisabledVolumes; }

CColiTriTree::~CColiTriTree() { reset(); }

CColiMoverState::~CColiMoverState() { initColiMover(); }

void CColiMoverState::ignoreFace(CColiFace* face) {}

// Sphere against a face, from both sides.
void CColiMoverState::testFaceSphere(CColiFace* face) {
    u16 idx = face->normalIdx;
    s16* normal = mNormals[idx];
    sColiQueryState.faceNormal.x = __OSs16tof32(&normal[0]);
    sColiQueryState.faceNormal.y = __OSs16tof32(&normal[1]);
    sColiQueryState.faceNormal.z = __OSs16tof32(&normal[2]);
    f32 diff = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayOrigin)
             - face->planeDist;
    sColiQueryState.hitT = diff;
    f32 absDiff = ml::math::abs(diff);
    if (!(absDiff < sColiQueryState.radius)) return;
    sColiQueryState.curFace = face;
    finishSphereHit();
}

// Segment against a face.
void CColiMoverState::testFaceSegment(CColiFace* face) {
    u16 idx = face->normalIdx;
    s16* normal = mNormals[idx];
    sColiQueryState.faceNormal.x = __OSs16tof32(&normal[0]);
    sColiQueryState.faceNormal.y = __OSs16tof32(&normal[1]);
    sColiQueryState.faceNormal.z = __OSs16tof32(&normal[2]);
    f32 dot2 = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayDir);
    if (!dot2) return;
    f32 dot = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayOrigin);
    sColiQueryState.hitT = (face->planeDist - dot) / dot2;
    if (!(sColiQueryState.hitT >= 0.0f)) return;
    if (!(sColiQueryState.hitT <= 1.0f)) return;
    sColiQueryState.curFace = face;
    finishSegmentHit();
}

// Endless ray against a face.
void CColiMoverState::testFaceRay(CColiFace* face) {
    u16 idx = face->normalIdx;
    s16* normal = mNormals[idx];
    sColiQueryState.faceNormal.x = __OSs16tof32(&normal[0]);
    sColiQueryState.faceNormal.y = __OSs16tof32(&normal[1]);
    sColiQueryState.faceNormal.z = __OSs16tof32(&normal[2]);
    f32 dot2 = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayDir);
    if (!dot2) return;
    f32 dot = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayOrigin);
    f32 t = (face->planeDist - dot) / dot2;
    sColiQueryState.hitT = t;
    if (!(t > 0.0f)) return;
    sColiQueryState.curFace = face;
    finishSegmentHit();
}

// Segment against a face whose normal mRejectCb lets through.
void CColiMoverState::testFaceSegmentGated(CColiFace* face) {
    u16 idx = face->normalIdx;
    s16* normal = mNormals[idx];
    sColiQueryState.faceNormal.x = __OSs16tof32(&normal[0]);
    sColiQueryState.faceNormal.y = __OSs16tof32(&normal[1]);
    sColiQueryState.faceNormal.z = __OSs16tof32(&normal[2]);
    if ((this->*mRejectCb)(sColiQueryState.faceNormal.y) != 0) return;
    f32 dot2 = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayDir);
    if (!dot2) return;
    f32 dot = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayOrigin);
    sColiQueryState.hitT = (face->planeDist - dot) / dot2;
    if (!(sColiQueryState.hitT >= 0.0f)) return;
    if (!(sColiQueryState.hitT <= 1.0f)) return;
    sColiQueryState.curFace = face;
    finishSegmentHit();
}

// Sphere against a face, its centre in front of it.
void CColiMoverState::testFaceSphereFront(CColiFace* face) {
    u16 idx = face->normalIdx;
    s16* normal = mNormals[idx];
    sColiQueryState.faceNormal.x = __OSs16tof32(&normal[0]);
    sColiQueryState.faceNormal.y = __OSs16tof32(&normal[1]);
    sColiQueryState.faceNormal.z = __OSs16tof32(&normal[2]);
    f32 dot = ml::CVec3::dot(sColiQueryState.faceNormal, sColiQueryState.rayOrigin);
    f32 diff = dot - face->planeDist;
    sColiQueryState.hitT = diff;
    if (!(0.0f <= diff)) return;
    if (!(diff < sColiQueryState.radius)) return;
    sColiQueryState.curFace = face;
    finishSphereHit();
}

// Box against a face: cuts the triangle off at the six planes of the box
// (Sutherland-Hodgman) and passes on the polygon that is left.
void CColiMoverState::clipTri6Plane(CColiFace* tri) {
    u16 idx = tri->normalIdx;
    s16* nrm = this->mNormals[idx];
    sColiQueryState.faceNormal.x = __OSs16tof32(&nrm[0]);
    sColiQueryState.faceNormal.y = __OSs16tof32(&nrm[1]);
    sColiQueryState.faceNormal.z = __OSs16tof32(&nrm[2]);
    ml::CVec3 poly[9];
    ml::CVec3 out[9];
    f32 dist[9];
    ml::CVec3 edge;
    const ml::CVec3* v0 = &this->mVerts[tri->vertIdx[0]];
    const ml::CVec3* v1 = &this->mVerts[tri->vertIdx[1]];
    const ml::CVec3* v2 = &this->mVerts[tri->vertIdx[2]];
    poly[0] = *v0;
    poly[1] = *v1;
    poly[2] = *v2;
    int count = 3;
    ml::CVec3* cur = poly;
    ml::CVec3* nxt = out;
    for (int i = 0; i < 6; i++) {
        u32 below = 0;
        u32 all = 0;
        for (int j = 0; j < count; j++) {
            dist[j] = ml::CVec3::dot(sColiQueryState.obbPlaneNormals[i], cur[j]) - sColiQueryState.obbPlaneOffsets[i];
            all |= 1u << j;
            if (dist[j] < 0.0f) below |= 1u << j;
        }
        if (all == below) return;
        if (below != 0) {
            int k = 0;
            for (int j = 0; j < count; j++) {
                int j2 = j + 1;
                if (j2 >= count) j2 = 0;
                if (below & (1u << j)) {
                    if (!(below & (1u << j2))) {
                        nw4r::math::VEC3Sub(edge, cur[j2], cur[j]);
                        f32 denom = ml::CVec3::dot(sColiQueryState.obbPlaneNormals[i], edge);
                        if (denom) {
                            f32 t = -dist[j] / denom;
                            nw4r::math::VEC3Scale(nxt[k], edge, t);
                            nw4r::math::VEC3Add(nxt[k], nxt[k], cur[j]);
                            k++;
                        }
                    }
                } else {
                    nxt[k] = cur[j];
                    k++;
                    if (below & (1u << j2)) {
                        nw4r::math::VEC3Sub(edge, cur[j2], cur[j]);
                        f32 denom = ml::CVec3::dot(sColiQueryState.obbPlaneNormals[i], edge);
                        if (denom) {
                            f32 t = -dist[j] / denom;
                            nw4r::math::VEC3Scale(nxt[k], edge, t);
                            nw4r::math::VEC3Add(nxt[k], nxt[k], cur[j]);
                            k++;
                        }
                    }
                }
            }
            ml::CVec3* swp = nxt;
            nxt = cur;
            cur = swp;
            count = k;
        }
    }
    sColiQueryState.vertCount = count;
    (this->*mHitCb)(cur, &sColiQueryState.faceNormal);
    sColiHitCount++;
}

void CColiMoverState::ignoreVolumeRef(CColiVolumeRef* ref) {}

// The collectVolume functions put a volume the query bounds touch, and that is not
// disabled, in sColiVolumeList. They differ only in the test of the bounds.
void CColiMoverState::collectVolumeSphere(CColiVolumeRef* ref) {
    if (ref->type != 0) return;
    CColiVolume* volume = &mVolumes[ref->index];
    u32 flags = volume->idFlags;
    if (sColiDisabledVolumes[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestSphereBox(volume->aabbMax, volume->aabbMin)) return;
    CColiQueryState* state = &sColiQueryState;
    u16 idx = ref->index;
    if (state->volumeCount < 0x10) {
        sColiVolumeList[state->volumeCount] = idx;
        state->volumeCount++;
    }
}

void CColiMoverState::collectVolumeSphereFront(CColiVolumeRef* ref) {
    if (ref->type != 0) return;
    CColiVolume* volume = &mVolumes[ref->index];
    u32 flags = volume->idFlags;
    if (sColiDisabledVolumes[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestSphereBox(volume->aabbMax, volume->aabbMin)) return;
    CColiQueryState* state = &sColiQueryState;
    u16 idx = ref->index;
    if (state->volumeCount < 0x10) {
        sColiVolumeList[state->volumeCount] = idx;
        state->volumeCount++;
    }
}

void CColiMoverState::collectVolumeSegment(CColiVolumeRef* ref) {
    if (ref->type != 0) return;
    CColiVolume* volume = &mVolumes[ref->index];
    u32 flags = volume->idFlags;
    if (sColiDisabledVolumes[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestSegmentBox(volume->aabbMax, volume->aabbMin)) return;
    CColiQueryState* state = &sColiQueryState;
    u16 idx = ref->index;
    if (state->volumeCount < 0x10) {
        sColiVolumeList[state->volumeCount] = idx;
        state->volumeCount++;
    }
}

void CColiMoverState::collectVolumeRay(CColiVolumeRef* ref) {
    if (ref->type != 0) return;
    CColiVolume* volume = &mVolumes[ref->index];
    u32 flags = volume->idFlags;
    if (sColiDisabledVolumes[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestRayBox(volume->aabbMax, volume->aabbMin)) return;
    CColiQueryState* state = &sColiQueryState;
    u16 idx = ref->index;
    if (state->volumeCount < 0x10) {
        sColiVolumeList[state->volumeCount] = idx;
        state->volumeCount++;
    }
}

void CColiMoverState::collectVolumeVertical(CColiVolumeRef* ref) {
    if (ref->type != 0) return;
    u16 volumeIdx = ref->index;
    CColiVolume* volume = &mVolumes[volumeIdx];
    u16 flags = volume->idFlags;
    u32 mask = 1u << (flags & 0x1F);
    if (sColiDisabledVolumes[(flags >> 5) & 0x7F] & mask) return;
    if (!ColiTestVerticalBox(volume->aabbMax, volume->aabbMin)) return;
    CColiQueryState* state = &sColiQueryState;
    u16 idx = ref->index;
    if (state->volumeCount < 0x10) {
        sColiVolumeList[state->volumeCount] = idx;
        state->volumeCount++;
    }
}

void CColiMoverState::collectVolumeBox(CColiVolumeRef* ref) {
    if (ref->type != 0) return;
    u16 volumeIdx = ref->index;
    CColiVolume* volume = &mVolumes[volumeIdx];
    u16 flags = volume->idFlags;
    if (sColiDisabledVolumes[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestBoxBox(volume->aabbMax, volume->aabbMin)) return;
    CColiQueryState* state = &sColiQueryState;
    u16 idx = ref->index;
    if (state->volumeCount < 0x10) {
        sColiVolumeList[state->volumeCount] = idx;
        state->volumeCount++;
    }
}

// (name-guess)
static inline void setHit(ScnColiHit& hit, const ml::CVec3* pos, const ml::CVec3* normal) {
    hit.pos = *pos;
    hit.normal = *normal;
    hit.tri = sColiQueryState.curFace;
    hit.mtx = sColiQueryState.volumeInv;
    hit.volumeId = sColiQueryState.volumeId;
}

void CColiMoverState::ignoreHit(ml::CVec3* pos, ml::CVec3* normal) {}

// Append a hit to the list.
void CColiMoverState::addHit(ml::CVec3* pos, ml::CVec3* normal) {
    s32 count = sColiHitCount;
    if (count >= 0x20) return;
    setHit(sColiHitList[count], pos, normal);
    sColiHitCount = count + 1;
}

void CColiMoverState::addHitFront(ml::CVec3* pos, ml::CVec3* normal) {
    s32 count = sColiHitCount;
    if (count >= 0x20) return;
    setHit(sColiHitList[count], pos, normal);
    sColiHitCount = count + 1;
}

// Keep only the hit nearest to refPos.
void CColiMoverState::keepNearestHit(ml::CVec3* pos, ml::CVec3* normal) {
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, sColiQueryState.refPos, *pos);
    f32 distSq = ml::CVec3::dot(diff, diff);
    if (sColiQueryState.maxDistSq < distSq) {
        return;
    }
    if (sColiHitCount != 0) {
        if (sColiQueryState.nearestDist > distSq) {
            setHit(sColiHitList[0], pos, normal);
            sColiQueryState.nearestDist = distSq;
        }
    } else {
        setHit(sColiHitList[0], pos, normal);
        sColiQueryState.nearestDist = distSq;
    }
    sColiHitCount = 1;
}

// Keep only the hit nearest to refPos in height.
void CColiMoverState::keepNearestHitY(ml::CVec3* pos, ml::CVec3* normal) {
    if (sColiHitCount != 0) {
        f32 dist = ml::math::abs(sColiQueryState.refPos.y - pos->y);
        if (sColiQueryState.nearestDist > dist) {
            setHit(sColiHitList[0], pos, normal);
            sColiQueryState.nearestDist = dist;
        }
    } else {
        setHit(sColiHitList[0], pos, normal);
        sColiQueryState.nearestDist = ml::math::abs(sColiQueryState.refPos.y - pos->y);
    }
    sColiHitCount = 1;
}

// Pass a polygon to the caller's callback.
void CColiMoverState::streamPolygon(ml::CVec3* verts, ml::CVec3* normal) {
    sColiQueryState.streamCb(verts, normal, sColiQueryState.vertCount);
}

// Take a hit of a volume or mover back to the world.
void CColiMoverState::hitToWorld(ml::CVec3* pos, ml::CVec3* normal) {
    ml::CVec3 worldPos;
    ml::CVec3 worldNormal;
    PSMTXMultVec(*sColiQueryState.volumeMtx, *pos, worldPos);
    PSMTXMultVec(sColiQueryState.volumeRot, *normal, worldNormal);
    f32 zero = 0.0f;
    f32 len2 = worldNormal.x * worldNormal.x + worldNormal.y * worldNormal.y;
    len2 = worldNormal.z * worldNormal.z + len2;
    if (zero == len2) {
        worldNormal = ml::CVec3::zero;
    } else {
        PSVECNormalize(worldNormal, worldNormal);
    }
    (this->*mWorldHitCb)(&worldPos, &worldNormal);
}

// The same for a volume that is scaled unevenly: the normal is computed anew from two
// vectors in the plane of the face, on the side of the old normal.
void CColiMoverState::hitToWorldScaled(ml::CVec3* pos, ml::CVec3* normal) {
    ml::CVec3 worldPos;
    ml::CVec3 worldNormal;
    ml::CVec3 p0;
    ml::CVec3 p1;
    PSMTXMultVec(*sColiQueryState.volumeMtx, *pos, worldPos);
    nw4r::math::VEC3Add(p0, *pos, sColiQueryState.edgeNormals[0]);
    nw4r::math::VEC3Add(p1, *pos, sColiQueryState.edgeNormals[1]);
    PSMTXMultVec(*sColiQueryState.volumeMtx, p0, p0);
    PSMTXMultVec(*sColiQueryState.volumeMtx, p1, p1);
    PSMTXMultVec(sColiQueryState.volumeRot, *normal, worldNormal);
    nw4r::math::VEC3Sub(p0, p0, worldPos);
    nw4r::math::VEC3Sub(p1, p1, worldPos);
    PSVECCrossProduct(p0, p1, p0);
    if (ml::CVec3::dot(p0, worldNormal) < 0.0f) {
        f32 sign = -1.0f;
        worldNormal = p0 * sign;
    } else {
        worldNormal = p0;
    }
    worldNormal.normalizeSub();
    (this->*mWorldHitCb)(&worldPos, &worldNormal);
}

// hitToWorld, when mRejectCb lets the normal through.
void CColiMoverState::hitToWorldGated(ml::CVec3* pos, ml::CVec3* normal) {
    ml::CVec3 worldNormal;
    PSMTXMultVec(sColiQueryState.volumeRot, *normal, worldNormal);
    worldNormal.normalizeSub();
    if ((this->*mRejectCb)(worldNormal.y) == 0) {
        ml::CVec3 worldPos;
        PSMTXMultVec(*sColiQueryState.volumeMtx, *pos, worldPos);
        (this->*mWorldHitCb)(&worldPos, &worldNormal);
    }
}

// hitToWorldScaled, when mRejectCb lets the normal through.
void CColiMoverState::hitToWorldScaledGated(ml::CVec3* pos, ml::CVec3* normal) {
    ml::CVec3 worldPos;
    ml::CVec3 worldNormal;
    ml::CVec3 p0;
    ml::CVec3 p1;
    PSMTXMultVec(*sColiQueryState.volumeMtx, *pos, worldPos);
    nw4r::math::VEC3Add(p0, *pos, sColiQueryState.edgeNormals[0]);
    nw4r::math::VEC3Add(p1, *pos, sColiQueryState.edgeNormals[1]);
    PSMTXMultVec(*sColiQueryState.volumeMtx, p0, p0);
    PSMTXMultVec(*sColiQueryState.volumeMtx, p1, p1);
    PSMTXMultVec(sColiQueryState.volumeRot, *normal, worldNormal);
    nw4r::math::VEC3Sub(p0, p0, worldPos);
    nw4r::math::VEC3Sub(p1, p1, worldPos);
    PSVECCrossProduct(p0, p1, p0);
    if (ml::CVec3::dot(p0, worldNormal) < 0.0f) {
        f32 sign = -1.0f;
        worldNormal = p0 * sign;
    } else {
        worldNormal = p0;
    }
    worldNormal.normalizeSub();
    if ((this->*mRejectCb)(worldNormal.y) == 0) {
        (this->*mWorldHitCb)(&worldPos, &worldNormal);
    }
}

// Take a polygon of a volume or mover back to the world.
void CColiMoverState::polygonToWorld(ml::CVec3* verts, ml::CVec3* normal) {
    ml::CVec3 worldNormal;
    PSMTXMultVec(sColiQueryState.volumeRot, *normal, worldNormal);
    worldNormal.normalizeSub();
    for (int i = 0; i < sColiQueryState.vertCount; i++) {
        PSMTXMultVec(*sColiQueryState.volumeMtx, (const Vec*)&verts[i], (Vec*)&verts[i]);
    }
    (this->*mWorldHitCb)(verts, &worldNormal);
}

u32 CColiMoverState::isWallNormal(f32 normalY) {
    u32 reject = 0;
    if (normalY <= mRejectMaxY && normalY >= mRejectMinY) reject = 1;
    return reject;
}

u32 CColiMoverState::isNotFloorNormal(f32 normalY) { return normalY <= mRejectMaxY; }

// The segment crosses the plane of the face: a hit when the point is inside the three
// edges.
void CColiMoverState::finishSegmentHit() {
    ml::CVec3 pos;
    ml::CVec3 d;
    pos.set(sColiQueryState.rayOrigin.x + sColiQueryState.rayDir.x * sColiQueryState.hitT,
            sColiQueryState.rayOrigin.y + sColiQueryState.rayDir.y * sColiQueryState.hitT,
            sColiQueryState.rayOrigin.z + sColiQueryState.rayDir.z * sColiQueryState.hitT);
    s16 (*table)[3][3] = mEdgeNormals;
    s16 (*normals)[3] = table[sColiQueryState.curFace->edgeIdx];
    for (int i = 0; i < 3; i++) {
        const ml::CVec3* vert = &mVerts[sColiQueryState.curFace->vertIdx[i]];
        nw4r::math::VEC3Sub(d, pos, *vert);
        OSs16tof32(&normals[i][0], &sColiQueryState.edgeNormals[i].x);
        OSs16tof32(&normals[i][1], &sColiQueryState.edgeNormals[i].y);
        OSs16tof32(&normals[i][2], &sColiQueryState.edgeNormals[i].z);
        if (ml::CVec3::dot(d, sColiQueryState.edgeNormals[i]) <= -0.0001f) return;
    }
    (this->*mHitCb)(&pos, &sColiQueryState.faceNormal);
}

// The sphere reaches the plane of the face: the hit is the foot of its centre when that is
// inside the three edges, else the nearest point of an edge within the radius.
void CColiMoverState::finishSphereHit() {
    ml::CVec3 d[3];
    ml::CVec3 pos;
    const nw4r::math::VEC3* verts[4];
    pos.set(sColiQueryState.rayOrigin.x - sColiQueryState.faceNormal.x * sColiQueryState.hitT,
            sColiQueryState.rayOrigin.y - sColiQueryState.faceNormal.y * sColiQueryState.hitT,
            sColiQueryState.rayOrigin.z - sColiQueryState.faceNormal.z * sColiQueryState.hitT);
    int i;
    for (i = 0; i < 3; i++) {
        verts[i] = mVerts[sColiQueryState.curFace->vertIdx[i]];
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&d[i], pos, verts[i]);
    }
    s16 (*table)[3][3] = mEdgeNormals;
    s16 (*normals)[3] = table[sColiQueryState.curFace->edgeIdx];
    for (i = 0; i < 3; i++) {
        OSs16tof32(&normals[i][0], &sColiQueryState.edgeNormals[i].x);
        OSs16tof32(&normals[i][1], &sColiQueryState.edgeNormals[i].y);
        OSs16tof32(&normals[i][2], &sColiQueryState.edgeNormals[i].z);
        if (ml::CVec3::dot(d[i], sColiQueryState.edgeNormals[i]) <= -1e-05f) break;
    }
    if (i != 3) {
        verts[3] = verts[0];
        for (int j = 0; j < 3; j++) {
            const nw4r::math::VEC3** edge = &verts[j];
            nw4r::math::VEC3Sub(pos, edge[1], edge[0]);
            f32 len = ml::CVec3::dot(pos, pos);
            f32 t = ml::CVec3::dot(pos, d[j]) / len;
            if (0.0f > t) t = 0.0f;
            if (1.0f < t) t = 1.0f;
            nw4r::math::VEC3Scale(pos, pos, t);
            nw4r::math::VEC3Add(pos, verts[j], pos);
            ml::CVec3 diff;
            nw4r::math::VEC3Sub(diff, sColiQueryState.rayOrigin, pos);
            if (ml::CVec3::dot(diff, diff) < sColiQueryState.radiusSq) {
                sColiEdgeHitMask |= 1u << sColiHitCount;
                (this->*mHitCb)(&pos, &sColiQueryState.faceNormal);
                return;
            }
        }
    } else {
        (this->*mHitCb)(&pos, &sColiQueryState.faceNormal);
    }
}

// Quad that blocks the sight (chunk 0x11).
struct CColiQuad {
    f32 planeDist;   // 0x00
    u16 vertIdx[4];  // 0x04
    u16 edgeIdx;     // 0x0C
    u16 normalIdx;   // 0x0E
};

// Normals of the four edges of a quad: the first two edges meet at its second corner, the
// others at its last one.
struct CColiQuadEdges {
    nw4r::math::VEC3 v[4];
};

void CColiMoverState::setRayTables(ColiRayChunk* chunk) {
    u8* data = (u8*)chunk;
    mQuadVerts = (nw4r::math::VEC3*)(data + chunk->vertsOffset);
    mQuadNormals = (ml::CVec3*)(data + chunk->normalsOffset);
    mQuadEdges = (CColiQuadEdges*)(data + chunk->edgesOffset);
    mQuads = (CColiQuad*)(data + chunk->quadsOffset);
    mQuadCount = chunk->quadCount;
    setBvh((ColiBvhNode*)(data + chunk->bvhNodesOffset), (u16*)(data + chunk->bvhIndicesOffset));
}

// Create the movers at their start matrices.
void CColiMoverState::setMovers(CColiMoverDef* defs, int count) {
    mMoverDefs = defs;
    mMoverCount = count;
    if (count == 0) return;
    if (mMovers != 0) {
        mtl::MemManager::deallocate(mMovers);
        mMovers = 0;
    }
    mMovers = (CColiMover*)mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM1(), count * sizeof(CColiMover), 0x20);
    for (int i = 0; i < count; i++, defs++) {
        mMovers[i].mtx.m[0][0] = defs->m[0];
        mMovers[i].mtx.m[0][1] = defs->m[1];
        mMovers[i].mtx.m[0][2] = defs->m[2];
        mMovers[i].mtx.m[0][3] = defs->m[3];
        mMovers[i].mtx.m[1][0] = defs->m[4];
        mMovers[i].mtx.m[1][1] = defs->m[5];
        mMovers[i].mtx.m[1][2] = defs->m[6];
        mMovers[i].mtx.m[1][3] = defs->m[7];
        mMovers[i].mtx.m[2][0] = defs->m[8];
        mMovers[i].mtx.m[2][1] = defs->m[9];
        mMovers[i].mtx.m[2][2] = defs->m[10];
        mMovers[i].mtx.m[2][3] = defs->m[11];
        PSMTXInverse(mMovers[i].mtx.m, mMovers[i].inv.m);
        mMovers[i].savedMtx = mMovers[i].mtx;
        mMovers[i].savedInv = mMovers[i].inv;
        mMovers[i].field_0x04 = 0.0f;
        mMovers[i].aabbMax.set(defs->m[3] + defs->radius, defs->m[7] + defs->radius,
                                        defs->m[11] + defs->radius);
        mMovers[i].aabbMin.set(defs->m[3] - defs->radius, defs->m[7] - defs->radius,
                                        defs->m[11] - defs->radius);
        mMovers[i].flags = 0;
    }
}

void CColiMoverState::initColiMover() {
    mFile = 0;
    mVerts = 0;
    mNormals = 0;
    mEdgeNormals = 0;
    mCategoryFlags = 0;
    mStaticFaces = 0;
    mFaces = 0;
    mMeshes = 0;
    mVolumeRefs = 0;
    mVolumes = 0;
    mMoverDefs = 0;
    mFaceCount = 0;
    mVolumeRefCount = 0;
    mMoverCount = 0;
    mFaceCb = &CColiMoverState::ignoreFace;
    mVolumeRefCb = &CColiMoverState::ignoreVolumeRef;
    mHitCb = &CColiMoverState::ignoreHit;
    mQuads = 0;
    reset();
    PSMTXIdentity(sColiQueryState.volumeRot);
    sColiQueryState.useStaticFaces = 1;
    memset(sColiDisabledVolumes, 0, sizeof(sColiDisabledVolumes));
    if (mMovers != 0) {
        mtl::MemManager::deallocate(mMovers);
        mMovers = 0;
    }
}

void CColiMoverState::dispatchFaces(u16* list, u16 count) {
    (this->*mFaceListCb)(list, count);
}

// Test the faces of a leaf that were not visited yet and have no excluded flag.
void CColiMoverState::visitFaces(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        if (spColiVisitedFaces[*list >> 5] & (1u << (*list & 0x1F))) continue;
        spColiVisitedFaces[*list >> 5] |= 1u << (*list & 0x1F);
        CColiFace* face = &mFaces[*list];
        if (sColiQueryState.excludeFilterFlags & mCategoryFlags[face->category]) continue;
        (this->*mFaceCb)(face);
    }
}

// The same, for faces that also have one of the included flags.
void CColiMoverState::visitFacesIncluded(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        u16 idx = *list;
        if (spColiVisitedFaces[idx >> 5] & (1u << (idx & 0x1F))) continue;
        spColiVisitedFaces[idx >> 5] |= 1u << (idx & 0x1F);
        CColiFace* face = &mFaces[*list];
        u32 flags = mCategoryFlags[face->category];
        if (sColiQueryState.excludeFilterFlags & flags) continue;
        if ((sColiQueryState.includeFilterFlags & flags) == 0) continue;
        (this->*mFaceCb)(face);
    }
}

void CColiMoverState::ignoreFaces(u16* list, int count) {}

// Collect the volumes of a leaf. Their visited bits follow those of the faces.
void CColiMoverState::visitVolumeRefs(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        int n = *list + mFaceCount;
        if ((spColiVisitedFaces[n >> 5] & (1u << (n & 0x1F))) == 0) {
            spColiVisitedFaces[n >> 5] |= (1u << (n & 0x1F));
            (this->*mVolumeRefCb)(&mVolumeRefs[*list]);
        }
    }
}

// Segment against the sight quads of a leaf.
bool CColiMoverState::testQuads(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        if (spColiVisitedQuads[*list >> 5] & (1u << (*list & 0x1F))) continue;
        spColiVisitedQuads[*list >> 5] |= 1u << (*list & 0x1F);
        CColiQuad* quad = &mQuads[*list];
        const ml::CVec3& normal = mQuadNormals[quad->normalIdx];
        f32 denom = ml::CVec3::dot(normal, sColiQueryState.rayDir);
        if (!denom) continue;
        f32 t = (quad->planeDist - ml::CVec3::dot(normal, sColiQueryState.rayOrigin)) / denom;
        if (!(t >= 0.0f)) continue;
        if (!(t <= 1.0f)) continue;
        ml::CVec3 hit;
        hit.set(sColiQueryState.rayOrigin.x + sColiQueryState.rayDir.x * t,
                sColiQueryState.rayOrigin.y + sColiQueryState.rayDir.y * t,
                sColiQueryState.rayOrigin.z + sColiQueryState.rayDir.z * t);
        CColiQuadEdges* edges = &mQuadEdges[quad->edgeIdx];
        ml::CVec3 d;
        nw4r::math::VEC3Sub(d, hit, &mQuadVerts[quad->vertIdx[1]]);
        if (nw4r::math::VEC3Dot(d, &edges->v[0]) <= -1e-05f) continue;
        if (nw4r::math::VEC3Dot(d, &edges->v[1]) <= -1e-05f) continue;
        nw4r::math::VEC3Sub(d, hit, &mQuadVerts[quad->vertIdx[3]]);
        if (nw4r::math::VEC3Dot(d, &edges->v[2]) <= -1e-05f) continue;
        if (nw4r::math::VEC3Dot(d, &edges->v[3]) <= -1e-05f) continue;
        return true;
    }
    return false;
}

void CColiMoverState::enableVolume(int id) {
    if (id > 0x140) id = 0x140;
    int word = id >> 5;
    int bit = id & 0x1F;
    int mask = 1 << bit;
    int* bits = (int*)&sColiDisabledVolumes;
    bits[word] &= ~mask;
}

void CColiMoverState::disableVolume(int id) {
    if (id > 320) {
        id = 320;
    }
    u32* bits = sColiDisabledVolumes;
    bits[id >> 5] |= 1u << (id & 0x1F);
}

// Move a mover. Its bounds cover the way from the old place to the new one.
void CColiMoverState::setMoverMatrix(int index, const CColiMtx* mtx) {
    if (mMoverCount == 0) return;
    CColiMover* mover = &mMovers[index];
    CColiMoverDef* def = &mMoverDefs[index];
    mover->flags |= 2;
    mover->savedMtx = mover->mtx;
    mover->savedInv = mover->inv;
    mover->mtx = *mtx;
    PSMTXInverse(mover->mtx.m, mover->inv.m);
    if (mover->savedMtx.m[0][3] > mover->mtx.m[0][3]) {
        mover->aabbMax.x = mover->savedMtx.m[0][3] + def->radius;
        mover->aabbMin.x = mover->mtx.m[0][3] - def->radius;
    } else {
        mover->aabbMax.x = mover->mtx.m[0][3] + def->radius;
        mover->aabbMin.x = mover->savedMtx.m[0][3] - def->radius;
    }
    if (mover->savedMtx.m[1][3] > mover->mtx.m[1][3]) {
        mover->aabbMax.y = mover->savedMtx.m[1][3] + def->radius;
        mover->aabbMin.y = mover->mtx.m[1][3] - def->radius;
    } else {
        mover->aabbMax.y = mover->mtx.m[1][3] + def->radius;
        mover->aabbMin.y = mover->savedMtx.m[1][3] - def->radius;
    }
    if (mover->savedMtx.m[2][3] > mover->mtx.m[2][3]) {
        mover->aabbMax.z = mover->savedMtx.m[2][3] + def->radius;
        mover->aabbMin.z = mover->mtx.m[2][3] - def->radius;
    } else {
        mover->aabbMax.z = mover->mtx.m[2][3] + def->radius;
        mover->aabbMin.z = mover->savedMtx.m[2][3] - def->radius;
    }
}

void CColiMoverState::clearMoverMoved(int index) {
    if (mMoverCount == 0) {
        return;
    }
    CColiMover* mover = &mMovers[index];
    mover->flags &= ~2;
    mover->field_0x04 = 0.0f;
}

CColiMtx* CColiMoverState::getMoverMatrix(int index) {
    if (mMoverCount != 0) {
        return &mMovers[index].mtx;
    }
    return 0;
}

// Index of the mover with this id, 0 when there is none.
int CColiMoverState::findMover(int id) {
    if (mMoverCount != 0) {
        int count = mMoverCount;
        const CColiMoverDef* def = mMoverDefs;
        for (int i = 0; i < count; i++, def++) {
            if (def->id == id) return i;
        }
    }
    return 0;
}

// Planes of a box: the axes of the matrix, facing in. A null axis stays null.
void CColiMoverState::makeObbPlanes(const ml::CVec3 center, const ml::CMat34& mtx, f32 scaleY, f32 scaleX, f32 scaleZ) {
    ml::CVec3 axisY(0.0f, -1.0f, 0.0f);
    ml::CVec3 axisX(-1.0f, 0.0f, 0.0f);
    ml::CVec3 axisZ(0.0f, 0.0f, -1.0f);
    nw4r::math::VEC3TransformNormal(axisZ, mtx, axisZ);
    nw4r::math::VEC3TransformNormal(axisX, mtx, axisX);
    nw4r::math::VEC3TransformNormal(axisY, mtx, axisY);
    axisZ.normalizeSub();
    axisX.normalizeSub();
    axisY.normalizeSub();
    // Each plane passes through a box face: the centre pushed out along the
    // opposite normal by the half extent.
    ml::CVec3 p;
    sColiQueryState.obbPlaneNormals[0] = axisX;
    sColiQueryState.obbPlaneNormals[1] = -axisX;
    nw4r::math::VEC3Scale(p, sColiQueryState.obbPlaneNormals[0], scaleX);
    p += center;
    sColiQueryState.obbPlaneOffsets[1] = p.dot(sColiQueryState.obbPlaneNormals[1]);
    nw4r::math::VEC3Scale(p, sColiQueryState.obbPlaneNormals[1], scaleX);
    p += center;
    sColiQueryState.obbPlaneOffsets[0] = p.dot(sColiQueryState.obbPlaneNormals[0]);
    sColiQueryState.obbPlaneNormals[2] = axisY;
    sColiQueryState.obbPlaneNormals[3] = -axisY;
    nw4r::math::VEC3Scale(p, sColiQueryState.obbPlaneNormals[2], scaleY);
    p += center;
    sColiQueryState.obbPlaneOffsets[3] = p.dot(sColiQueryState.obbPlaneNormals[3]);
    nw4r::math::VEC3Scale(p, sColiQueryState.obbPlaneNormals[3], scaleY);
    p += center;
    sColiQueryState.obbPlaneOffsets[2] = p.dot(sColiQueryState.obbPlaneNormals[2]);
    sColiQueryState.obbPlaneNormals[4] = axisZ;
    sColiQueryState.obbPlaneNormals[5] = -axisZ;
    nw4r::math::VEC3Scale(p, sColiQueryState.obbPlaneNormals[4], scaleZ);
    p += center;
    sColiQueryState.obbPlaneOffsets[5] = p.dot(sColiQueryState.obbPlaneNormals[5]);
    nw4r::math::VEC3Scale(p, sColiQueryState.obbPlaneNormals[5], scaleZ);
    p += center;
    sColiQueryState.obbPlaneOffsets[4] = p.dot(sColiQueryState.obbPlaneNormals[4]);
}

u32 CColiMoverState::beginMover(CColiMover* mover, CColiMoverDef* def, u32 index) {
    u16 flags = def->id;
    u32* bits = (u32*)&sColiDisabledVolumes;
    if (bits[flags >> 5] & (1u << (flags & 0x1F))) return 0;
    if (mover->aabbMin.x > sColiQueryState.aabbMax.x) return 0;
    if (mover->aabbMax.x < sColiQueryState.aabbMin.x) return 0;
    if (mover->aabbMin.z > sColiQueryState.aabbMax.z) return 0;
    if (mover->aabbMax.z < sColiQueryState.aabbMin.z) return 0;
    if (mover->aabbMin.y > sColiQueryState.aabbMax.y) return 0;
    if (mover->aabbMax.y < sColiQueryState.aabbMin.y) return 0;
    CColiMesh* mesh = &mMeshes[def->meshIndex];
    DCZeroRange(spColiVisitedFaces, ((mesh->faceCount >> 5) + 1) * 4);
    sColiQueryState.volumeRot[0][0] = mover->mtx.m[0][0];
    sColiQueryState.volumeRot[0][1] = mover->mtx.m[0][1];
    sColiQueryState.volumeRot[0][2] = mover->mtx.m[0][2];
    sColiQueryState.volumeRot[1][0] = mover->mtx.m[1][0];
    sColiQueryState.volumeRot[1][1] = mover->mtx.m[1][1];
    sColiQueryState.volumeRot[1][2] = mover->mtx.m[1][2];
    sColiQueryState.volumeRot[2][0] = mover->mtx.m[2][0];
    sColiQueryState.volumeRot[2][1] = mover->mtx.m[2][1];
    sColiQueryState.volumeRot[2][2] = mover->mtx.m[2][2];
    mFaces = getFaces(&mMeshes[def->meshIndex]);
    sColiQueryState.volumeMtx = &mover->mtx.m;
    sColiQueryState.volumeInv = mover->inv.m;
    sColiQueryState.volumeId = index + 1;
    return 1;
}

// Choose the face categories of the query. (name-guess)
inline void CColiMoverState::setFilter(u32 exclude, u32 include) {
    sColiQueryState.excludeFilterFlags = exclude;
    sColiQueryState.includeFilterFlags = include;
    if (include != 0) {
        mFaceListCb = &CColiMoverState::visitFacesIncluded;
    } else {
        mFaceListCb = &CColiMoverState::visitFaces;
    }
}

// Forget the hits, the visited faces and the collected volumes. (name-guess)
inline void CColiMoverState::beginQuery() {
    DCZeroRange(spColiVisitedFaces, (((s32)(mFaceCount + mVolumeRefCount) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiEdgeHitMask = 0;
    sColiUnusedCount = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.volumeCount = 0;
    sColiQueryState.volumeInv = 0;
    sColiQueryState.volumeId = 0;
}

// Test the faces of a volume from here on. (name-guess)
inline void CColiMoverState::enterVolume(CColiVolume* volume, CColiMesh* mesh) {
    DCZeroRange(spColiVisitedFaces, ((mesh->faceCount >> 5) + 1) * 4);
    sColiQueryState.volumeRot[0][0] = volume->mtx[0][0];
    sColiQueryState.volumeRot[0][1] = volume->mtx[0][1];
    sColiQueryState.volumeRot[0][2] = volume->mtx[0][2];
    sColiQueryState.volumeRot[1][0] = volume->mtx[1][0];
    sColiQueryState.volumeRot[1][1] = volume->mtx[1][1];
    sColiQueryState.volumeRot[1][2] = volume->mtx[1][2];
    sColiQueryState.volumeRot[2][0] = volume->mtx[2][0];
    sColiQueryState.volumeRot[2][1] = volume->mtx[2][1];
    sColiQueryState.volumeRot[2][2] = volume->mtx[2][2];
    mFaces = getFaces(mesh);
    sColiQueryState.volumeMtx = &volume->mtx;
    sColiQueryState.volumeInv = volume->inv;
}

// Sphere, both sides of the faces.
void CColiMoverState::collideSphere(const ml::CVec3& center, u32 exclude, int include, f32 radius) {
    sColiQueryState.rayOrigin = center;
    sColiQueryState.radius = radius;
    sColiQueryState.radiusSq = radius * radius;
    sColiQueryState.refPos = center;
    mFaceCb = &CColiMoverState::testFaceSphere;
    mHitCb = &CColiMoverState::addHit;
    mVolumeRefCb = &CColiMoverState::collectVolumeSphere;
    setFilter(exclude, include);
    beginQuery();
    if (hasTriTree() != 0) {
        if (sColiQueryState.useStaticFaces != 0) {
            querySphere(center, mFaceChunk->rootIndex, radius);
        } else {
            CColiMoverState::FaceListCb saved = mFaceListCb;
            mFaceListCb = &CColiMoverState::ignoreFaces;
            querySphere(center, mFaceChunk->rootIndex, radius);
            mFaceListCb = saved;
        }
        if (sColiQueryState.volumeCount != 0 || mMoverCount != 0) {
            mWorldHitCb = &CColiMoverState::addHit;
            u16 count = sColiQueryState.volumeCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolume* volume = &mVolumes[sColiVolumeList[i]];
                    if ((volume->idFlags & 0x8000) != 0) {
                        mHitCb = &CColiMoverState::hitToWorldScaled;
                    } else {
                        mHitCb = &CColiMoverState::hitToWorld;
                    }
                    sColiQueryState.radius = radius * volume->invScale;
                    sColiQueryState.radiusSq = sColiQueryState.radius * sColiQueryState.radius;
                    PSMTXMultVec(volume->inv, center, sColiQueryState.rayOrigin);
                    CColiMesh* mesh = &mMeshes[volume->meshIndex];
                    enterVolume(volume, mesh);
                    querySphere(sColiQueryState.rayOrigin, mesh->rootIndex, sColiQueryState.radius);
                }
            }
            if (mMoverCount != 0) {
                mHitCb = &CColiMoverState::hitToWorld;
                sColiQueryState.aabbMax.set(center.x + radius, center.y + radius, center.z + radius);
                sColiQueryState.aabbMin.set(center.x - radius, center.y - radius, center.z - radius);
                CColiMover* mover = mMovers;
                CColiMoverDef* def = mMoverDefs;
                for (int i = 0; i < (s32)mMoverCount; i++, mover++, def++) {
                    if (beginMover(mover, def, i) != 0) {
                        sColiQueryState.radius = radius * def->invScale;
                        sColiQueryState.radiusSq = sColiQueryState.radius * sColiQueryState.radius;
                        PSMTXMultVec(mover->inv.m, center, sColiQueryState.rayOrigin);
                        CColiMesh* mesh = &mMeshes[def->meshIndex];
                        querySphere(sColiQueryState.rayOrigin, mesh->rootIndex, sColiQueryState.radius);
                    }
                }
            }
            mFaces = mStaticFaces;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// Segment: the nearest hit, or every one with allHits.
void CColiMoverState::collideSegment(const ml::CVec3& start, const ml::CVec3& end,
                   u32 exclude, u32 include, u32 allHits) {
    sColiQueryState.rayOrigin = start;
    sColiQueryState.rayDir = end - start;
    sColiQueryState.maxDistSq = 1e+08f;
    sColiQueryState.refPos = start;
    mFaceCb = &CColiMoverState::testFaceSegment;
    mVolumeRefCb = &CColiMoverState::collectVolumeSegment;
    if (allHits != 0) {
        mHitCb = &CColiMoverState::addHit;
    } else {
        mHitCb = &CColiMoverState::keepNearestHit;
    }
    setFilter(exclude, include);
    beginQuery();
    if (hasTriTree() != 0) {
        querySegment(start, end, mFaceChunk->rootIndex);
        if (sColiQueryState.volumeCount != 0 || mMoverCount != 0) {
            if (allHits != 0) {
                mWorldHitCb = &CColiMoverState::addHit;
            } else {
                mWorldHitCb = &CColiMoverState::keepNearestHit;
            }
            u16 count = sColiQueryState.volumeCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolume* volume = &mVolumes[sColiVolumeList[i]];
                    if ((volume->idFlags & 0x8000) != 0) {
                        mHitCb = &CColiMoverState::hitToWorldScaled;
                    } else {
                        mHitCb = &CColiMoverState::hitToWorld;
                    }
                    ml::CVec3 localEnd;
                    PSMTXMultVec(volume->inv, start, sColiQueryState.rayOrigin);
                    PSMTXMultVec(volume->inv, end, localEnd);
                    sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                    CColiMesh* mesh = &mMeshes[volume->meshIndex];
                    enterVolume(volume, mesh);
                    querySegment(sColiQueryState.rayOrigin, localEnd, mesh->rootIndex);
                }
            }
            if (mMoverCount != 0) {
                mHitCb = &CColiMoverState::hitToWorld;
                CColiQueryState* state = &sColiQueryState;
                if (start.x > end.x) {
                    state->aabbMax.x = start.x;
                    state->aabbMin.x = end.x;
                } else {
                    state->aabbMax.x = end.x;
                    state->aabbMin.x = start.x;
                }
                if (start.y > end.y) {
                    state->aabbMax.y = start.y;
                    state->aabbMin.y = end.y;
                } else {
                    state->aabbMax.y = end.y;
                    state->aabbMin.y = start.y;
                }
                if (start.z > end.z) {
                    state->aabbMax.z = start.z;
                    state->aabbMin.z = end.z;
                } else {
                    state->aabbMax.z = end.z;
                    state->aabbMin.z = start.z;
                }
                CColiMover* mover = mMovers;
                CColiMoverDef* def = mMoverDefs;
                for (int i = 0; i < (int)mMoverCount; i++, mover++, def++) {
                    if (beginMover(mover, def, i) != 0) {
                        ml::CVec3 localEnd;
                        PSMTXMultVec(mover->inv.m, start, sColiQueryState.rayOrigin);
                        PSMTXMultVec(mover->inv.m, end, localEnd);
                        sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                        querySegment(sColiQueryState.rayOrigin, localEnd, mMeshes[def->meshIndex].rootIndex);
                    }
                }
            }
            mFaces = mStaticFaces;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// The same for a ray that goes on behind `end`. The game never calls it, so the linker
// left it out; its callback constants are still in retail, between those of its
// neighbours.
void CColiMoverState::collideRay(const ml::CVec3& start, const ml::CVec3& end,
                   u32 exclude, u32 include, u32 allHits) {
    sColiQueryState.rayOrigin = start;
    sColiQueryState.rayDir = end - start;
    sColiQueryState.maxDistSq = 1e+08f;
    sColiQueryState.refPos = start;
    mFaceCb = &CColiMoverState::testFaceRay;
    mVolumeRefCb = &CColiMoverState::collectVolumeRay;
    if (allHits != 0) {
        mHitCb = &CColiMoverState::addHit;
    } else {
        mHitCb = &CColiMoverState::keepNearestHit;
    }
    setFilter(exclude, include);
    beginQuery();
    if (hasTriTree() != 0) {
        querySegment(start, end, mFaceChunk->rootIndex);
        if (sColiQueryState.volumeCount != 0 || mMoverCount != 0) {
            if (allHits != 0) {
                mWorldHitCb = &CColiMoverState::addHit;
            } else {
                mWorldHitCb = &CColiMoverState::keepNearestHit;
            }
            u16 count = sColiQueryState.volumeCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolume* volume = &mVolumes[sColiVolumeList[i]];
                    if ((volume->idFlags & 0x8000) != 0) {
                        mHitCb = &CColiMoverState::hitToWorldScaled;
                    } else {
                        mHitCb = &CColiMoverState::hitToWorld;
                    }
                    ml::CVec3 localEnd;
                    PSMTXMultVec(volume->inv, start, sColiQueryState.rayOrigin);
                    PSMTXMultVec(volume->inv, end, localEnd);
                    sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                    CColiMesh* mesh = &mMeshes[volume->meshIndex];
                    enterVolume(volume, mesh);
                    querySegment(sColiQueryState.rayOrigin, localEnd, mesh->rootIndex);
                }
            }
            if (mMoverCount != 0) {
                mHitCb = &CColiMoverState::hitToWorld;
                CColiQueryState* state = &sColiQueryState;
                if (start.x > end.x) {
                    state->aabbMax.x = start.x;
                    state->aabbMin.x = end.x;
                } else {
                    state->aabbMax.x = end.x;
                    state->aabbMin.x = start.x;
                }
                if (start.y > end.y) {
                    state->aabbMax.y = start.y;
                    state->aabbMin.y = end.y;
                } else {
                    state->aabbMax.y = end.y;
                    state->aabbMin.y = start.y;
                }
                if (start.z > end.z) {
                    state->aabbMax.z = start.z;
                    state->aabbMin.z = end.z;
                } else {
                    state->aabbMax.z = end.z;
                    state->aabbMin.z = start.z;
                }
                CColiMover* mover = mMovers;
                CColiMoverDef* def = mMoverDefs;
                for (int i = 0; i < (int)mMoverCount; i++, mover++, def++) {
                    if (beginMover(mover, def, i) != 0) {
                        ml::CVec3 localEnd;
                        PSMTXMultVec(mover->inv.m, start, sColiQueryState.rayOrigin);
                        PSMTXMultVec(mover->inv.m, end, localEnd);
                        sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                        querySegment(sColiQueryState.rayOrigin, localEnd, mMeshes[def->meshIndex].rootIndex);
                    }
                }
            }
            mFaces = mStaticFaces;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// Vertical segment; walls (|normal y| up to minNormalY) do not count.
void CColiMoverState::collideVertical(const ml::CVec3& pos, u32 exclude, u32 include,
                   u32 allHits, f32 rayLen, f32 minNormalY) {
    sColiQueryState.rayOrigin = pos;
    sColiQueryState.rayDir.x = sColiQueryState.rayDir.z = 0.0f;
    sColiQueryState.rayDir.y = rayLen;
    sColiQueryState.refPos = pos;
    mRejectMaxY = minNormalY;
    mRejectMinY = -minNormalY;
    mFaceCb = &CColiMoverState::testFaceSegmentGated;
    mVolumeRefCb = &CColiMoverState::collectVolumeVertical;
    mRejectCb = &CColiMoverState::isWallNormal;
    if (allHits != 0) {
        mHitCb = &CColiMoverState::addHit;
    } else {
        mHitCb = &CColiMoverState::keepNearestHitY;
    }
    setFilter(exclude, include);
    beginQuery();
    if (hasTriTree() != 0) {
        if (rayLen < 0.0f) {
            ml::CVec3 bottom(pos.x, pos.y + rayLen, pos.z);
            queryVertical(bottom, mFaceChunk->rootIndex, pos.y);
        } else {
            queryVertical(pos, mFaceChunk->rootIndex, rayLen + pos.y);
        }
        if (sColiQueryState.volumeCount != 0 || mMoverCount != 0) {
            mFaceCb = &CColiMoverState::testFaceSegment;
            if (allHits != 0) {
                mWorldHitCb = &CColiMoverState::addHit;
            } else {
                mWorldHitCb = &CColiMoverState::keepNearestHitY;
            }
            ml::CVec3 start(sColiQueryState.rayOrigin);
            ml::CVec3 end(sColiQueryState.rayOrigin.x, sColiQueryState.rayOrigin.y + rayLen,
                             sColiQueryState.rayOrigin.z);
            u16 count = sColiQueryState.volumeCount;
        if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolume* volume = &mVolumes[sColiVolumeList[i]];
                    if ((volume->idFlags & 0x8000) != 0) {
                        mHitCb = &CColiMoverState::hitToWorldScaledGated;
                    } else {
                        mHitCb = &CColiMoverState::hitToWorldGated;
                    }
                    PSMTXMultVec(volume->inv, start, sColiQueryState.rayOrigin);
                    ml::CVec3 localEnd;
                    PSMTXMultVec(volume->inv, end, localEnd);
                    sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                    CColiMesh* mesh = &mMeshes[volume->meshIndex];
                    enterVolume(volume, mesh);
                    querySegment(sColiQueryState.rayOrigin, localEnd, mesh->rootIndex);
                }
            }
            if (mMoverCount != 0) {
                mHitCb = &CColiMoverState::hitToWorldGated;
                if (rayLen < 0.0f) {
                    sColiQueryState.aabbMax.set(pos.x, pos.y, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y + rayLen, pos.z);
                } else {
                    sColiQueryState.aabbMax.set(pos.x, pos.y + rayLen, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y, pos.z);
                }
                CColiMover* mover = mMovers;
                CColiMoverDef* def = mMoverDefs;
                for (int i = 0; i < (s32)mMoverCount; i++, mover++, def++) {
                    if (beginMover(mover, def, i) != 0) {
                        ml::CVec3 localEnd;
                        PSMTXMultVec(mover->inv.m, start, sColiQueryState.rayOrigin);
                        PSMTXMultVec(mover->inv.m, end, localEnd);
                        sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                        querySegment(sColiQueryState.rayOrigin, localEnd, mMeshes[def->meshIndex].rootIndex);
                    }
                }
            }
            mFaces = mStaticFaces;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// The same for floors: ceilings do not count either, and of the volumes only the meshes
// flagged as floor. Keeps the hit nearest in height.
void CColiMoverState::collideVerticalFloor(const ml::CVec3& pos, u32 exclude, u32 include,
                   f32 rayLen, f32 minNormalY) {
    sColiQueryState.rayOrigin = pos;
    sColiQueryState.rayDir.x = sColiQueryState.rayDir.z = 0.0f;
    sColiQueryState.rayDir.y = rayLen;
    sColiQueryState.refPos = pos;
    mRejectMaxY = minNormalY;
    mRejectMinY = -minNormalY;
    mFaceCb = &CColiMoverState::testFaceSegmentGated;
    mVolumeRefCb = &CColiMoverState::collectVolumeVertical;
    mRejectCb = &CColiMoverState::isNotFloorNormal;
    mHitCb = &CColiMoverState::keepNearestHitY;
    setFilter(exclude, include);
    beginQuery();
    if (hasTriTree() != 0) {
        if (rayLen < 0.0f) {
            ml::CVec3 bottom(pos.x, pos.y + rayLen, pos.z);
            queryVertical(bottom, mFaceChunk->rootIndex, pos.y);
        } else {
            queryVertical(pos, mFaceChunk->rootIndex, rayLen + pos.y);
        }
        if (sColiQueryState.volumeCount != 0 || mMoverCount != 0) {
            mFaceCb = &CColiMoverState::testFaceSegment;
            mWorldHitCb = &CColiMoverState::keepNearestHitY;
            ml::CVec3 start(sColiQueryState.rayOrigin);
            ml::CVec3 end(sColiQueryState.rayOrigin.x, sColiQueryState.rayOrigin.y + rayLen,
                             sColiQueryState.rayOrigin.z);
            u16 count = sColiQueryState.volumeCount;
            if (count != 0 || mMoverCount != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolume* volume = &mVolumes[sColiVolumeList[i]];
                    CColiMesh* mesh = &mMeshes[volume->meshIndex];
                    if (!(mesh->flags & 1)) continue;
                    if ((volume->idFlags & 0x8000) != 0) {
                        mHitCb = &CColiMoverState::hitToWorldScaledGated;
                    } else {
                        mHitCb = &CColiMoverState::hitToWorldGated;
                    }
                    PSMTXMultVec(volume->inv, start, sColiQueryState.rayOrigin);
                    ml::CVec3 localEnd;
                    PSMTXMultVec(volume->inv, end, localEnd);
                    sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                    enterVolume(volume, mesh);
                    querySegment(sColiQueryState.rayOrigin, localEnd, mesh->rootIndex);
                }
            }
            if (mMoverCount != 0) {
                mHitCb = &CColiMoverState::hitToWorldGated;
                if (rayLen < 0.0f) {
                    sColiQueryState.aabbMax.set(pos.x, pos.y, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y + rayLen, pos.z);
                } else {
                    sColiQueryState.aabbMax.set(pos.x, pos.y + rayLen, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y, pos.z);
                }
                CColiMover* mover = mMovers;
                CColiMoverDef* def = mMoverDefs;
                for (int i = 0; i < (s32)mMoverCount; i++, mover++, def++) {
                    if (beginMover(mover, def, i) != 0) {
                        ml::CVec3 localEnd;
                        PSMTXMultVec(mover->inv.m, start, sColiQueryState.rayOrigin);
                        PSMTXMultVec(mover->inv.m, end, localEnd);
                        sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                        querySegment(sColiQueryState.rayOrigin, localEnd, mMeshes[def->meshIndex].rootIndex);
                    }
                }
            }
            mFaces = mStaticFaces;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// Sphere, faces with its centre in front of them.
void CColiMoverState::collideSphereFront(const ml::CVec3& center, u32 exclude, int include, f32 radius) {
    sColiQueryState.rayOrigin = center;
    sColiQueryState.radius = radius;
    sColiQueryState.radiusSq = radius * radius;
    sColiQueryState.refPos = center;
    sColiQueryState.maxDistSq = -10000.0f;
    mFaceCb = &CColiMoverState::testFaceSphereFront;
    mHitCb = &CColiMoverState::addHitFront;
    mVolumeRefCb = &CColiMoverState::collectVolumeSphereFront;
    setFilter(exclude, include);
    beginQuery();
    if (hasTriTree() != 0) {
        querySphere(center, mFaceChunk->rootIndex, radius);
        if (sColiQueryState.volumeCount != 0 || mMoverCount != 0) {
            mFaceCb = &CColiMoverState::testFaceSphereFront;
            mWorldHitCb = &CColiMoverState::addHitFront;
            u16 count = sColiQueryState.volumeCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolume* volume = &mVolumes[sColiVolumeList[i]];
                    if ((volume->idFlags & 0x8000) != 0) {
                        mHitCb = &CColiMoverState::hitToWorldScaled;
                    } else {
                        mHitCb = &CColiMoverState::hitToWorld;
                    }
                    sColiQueryState.radius = radius * volume->invScale;
                    sColiQueryState.radiusSq = sColiQueryState.radius * sColiQueryState.radius;
                    PSMTXMultVec(volume->inv, center, sColiQueryState.rayOrigin);
                    CColiMesh* mesh = &mMeshes[volume->meshIndex];
                    enterVolume(volume, mesh);
                    querySphere(sColiQueryState.rayOrigin, mesh->rootIndex, sColiQueryState.radius);
                }
            }
            if (mMoverCount != 0) {
                mHitCb = &CColiMoverState::hitToWorld;
                sColiQueryState.aabbMax.set(center.x + radius, center.y + radius, center.z + radius);
                sColiQueryState.aabbMin.set(center.x - radius, center.y - radius, center.z - radius);
                CColiMover* mover = mMovers;
                CColiMoverDef* def = mMoverDefs;
                for (int i = 0; i < (s32)mMoverCount; i++, mover++, def++) {
                    if (beginMover(mover, def, i) != 0) {
                        sColiQueryState.radius = radius * def->invScale;
                        sColiQueryState.radiusSq = sColiQueryState.radius * sColiQueryState.radius;
                        PSMTXMultVec(mover->inv.m, center, sColiQueryState.rayOrigin);
                        CColiMesh* mesh = &mMeshes[def->meshIndex];
                        querySphere(sColiQueryState.rayOrigin, mesh->rootIndex, sColiQueryState.radius);
                    }
                }
            }
            mFaces = mStaticFaces;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// Box: passes the part of every face inside it to `callback`. Without a callback it stops
// after the static faces or the first volume with a hit.
void CColiMoverState::collideBox(ColiStreamCb callback, const ml::CMat34& mtx, u32 exclude, u32 include,
                                    f32 sizeY, f32 sizeX, f32 sizeZ) {
    beginQuery();
    ml::CVec3 center(mtx.m[0][3], mtx.m[1][3], mtx.m[2][3]);
    makeObbPlanes(center, mtx, sizeY, sizeX, sizeZ);
    mFaceCb = &CColiMoverState::clipTri6Plane;
    mVolumeRefCb = &CColiMoverState::collectVolumeBox;
    setFilter(exclude, include);
    sColiQueryState.volumeMtx = NULL;
    sColiQueryState.streamCb = callback;
    if (callback != 0) {
        mHitCb = &CColiMoverState::streamPolygon;
    } else {
        mHitCb = &CColiMoverState::ignoreHit;
    }
    if (hasTriTree() == 0) return;
    queryBox(sColiQueryState.obbPlaneNormals, center, sizeY, sizeX, sizeZ, mFaceChunk->rootIndex);
    if (callback == 0 && sColiHitCount != 0) return;
    if (sColiQueryState.volumeCount == 0 && mMoverCount == 0) return;
    if (callback != 0) {
        mHitCb = &CColiMoverState::polygonToWorld;
        mWorldHitCb = &CColiMoverState::streamPolygon;
    }
    if (mMoverCount != 0) {
        sColiQueryState.aabbMax = sColiQueryVec;
        sColiQueryState.aabbMin = sColiQueryVec2;
        CColiMover* mover = mMovers;
        CColiMoverDef* def = mMoverDefs;
        for (int i = 0; i < (s32)mMoverCount; i++, mover++, def++) {
            if (beginMover(mover, def, i) != 0) {
                ml::CVec3 localCenter;
                ml::CMat34 localMtx;
                PSMTXMultVec(mover->inv.m, center, localCenter);
                PSMTXConcat(sColiQueryState.volumeInv, mtx.mtx, localMtx.mtx);
                makeObbPlanes(localCenter, localMtx, sizeY * def->invScale, sizeX * def->invScale,
                                    sizeZ * def->invScale);
                queryBox(sColiQueryState.obbPlaneNormals, localCenter, sizeY * def->invScale,
                                     sizeX * def->invScale, sizeZ * def->invScale,
                                     mMeshes[def->meshIndex].rootIndex);
                if (callback == 0 && sColiHitCount != 0) {
                    mFaces = mStaticFaces;
                    return;
                }
            }
        }
    }
    if (sColiQueryState.volumeCount != 0) {
        u16 count = sColiQueryState.volumeCount;
        for (int i = 0; i < count; i++) {
            CColiVolume* volume = &mVolumes[sColiVolumeList[i]];
            CColiMesh* mesh = &mMeshes[volume->meshIndex];
            enterVolume(volume, mesh);
            ml::CVec3 localCenter;
            ml::CMat34 localMtx;
            PSMTXMultVec(volume->inv, center, localCenter);
            PSMTXConcat(sColiQueryState.volumeInv, mtx.mtx, localMtx.mtx);
            makeObbPlanes(localCenter, localMtx, sizeY * volume->invScale, sizeX * volume->invScale,
                                sizeZ * volume->invScale);
            queryBox(sColiQueryState.obbPlaneNormals, localCenter, sizeY * volume->invScale,
                                 sizeX * volume->invScale, sizeZ * volume->invScale,
                                 mesh->rootIndex);
            if (callback == 0 && sColiHitCount != 0) {
                mFaces = mStaticFaces;
                return;
            }
        }
    }
    mFaces = mStaticFaces;
}

// Whether a sight quad lies between the two points.
bool CColiMoverState::isSightBlocked(const ml::CVec3& from, const ml::CVec3& to) {
    sColiQueryState.rayOrigin = from;
    sColiQueryState.rayDir = to - from;
    s32 count = mQuadCount;
    spColiVisitedQuads = (u32*)&sColiWorkArea[0x2000 - ((count >> 5) + 1) * 4];
    DCZeroRange(spColiVisitedQuads, ((count >> 5) + 1) * 4);
    return queryBvh(from, to);
}

// Carry a position along with the mover below it: probes the movers where they were before
// their last move, and moves `pos` with the one it hits. `motion` gets the way, `angle`
// the turn.
u32 CColiMoverState::getGroundMotion(ml::CVec3& pos, ml::CVec3& motion, f32* angle,
                  u32 exclude, u32 include, f32 rayLen, f32 minNormalY) {
    if (hasTriTree() != 0 && mMoverCount != 0) {
        sColiQueryState.refPos = pos;
        mRejectMaxY = minNormalY;
        mRejectMinY = -minNormalY;
        setFilter(exclude, include);
        sColiHitCount = 0;
        sColiEdgeHitMask = 0;
        sColiUnusedCount = 0;
        OSSetGQR5(OS_GQR_TYPE_S16, 14);
        mFaceCb = &CColiMoverState::testFaceSegment;
        mHitCb = &CColiMoverState::hitToWorldGated;
        mWorldHitCb = &CColiMoverState::keepNearestHitY;
        mRejectCb = &CColiMoverState::isWallNormal;
        ml::CVec3 start(pos);
        ml::CVec3 end(pos.x, pos.y + rayLen, pos.z);
        if (rayLen < 0.0f) {
            sColiQueryState.aabbMax.set(pos.x, pos.y, pos.z);
            sColiQueryState.aabbMin.set(pos.x, pos.y + rayLen, pos.z);
        } else {
            sColiQueryState.aabbMax.set(pos.x, pos.y + rayLen, pos.z);
            sColiQueryState.aabbMin.set(pos.x, pos.y, pos.z);
        }
        CColiMover* mover = mMovers;
        CColiMoverDef* def = mMoverDefs;
        for (int i = 0; i < (s32)mMoverCount; i++, mover++, def++) {
            if ((mover->flags & 2) != 0 && beginMover(mover, def, i) != 0) {
                ml::CVec3 localEnd;
                PSMTXMultVec(mover->savedInv.m, start, sColiQueryState.rayOrigin);
                PSMTXMultVec(mover->savedInv.m, end, localEnd);
                sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                sColiQueryState.volumeMtx = &mover->savedMtx.m;
                sColiQueryState.volumeInv = mover->savedInv.m;
                querySegment(sColiQueryState.rayOrigin, localEnd, mMeshes[def->meshIndex].rootIndex);
            }
        }
        mFaces = mStaticFaces;
        OSSetGQR5(OS_GQR_TYPE_S16, 0);
        if (sColiHitCount != 0) {
            int volume = sColiHitList[0].volumeId - 1;
            CColiMover* last = &mMovers[volume];
            ml::CVec3 local;
            PSMTXMultVec(last->savedInv.m, sColiHitList[0].pos, local);
            PSMTXMultVec(last->mtx.m, local, pos);
            motion = pos - sColiHitList[0].pos;
            if (angle != 0) {
                ml::CVec3 oldDir(0.0f, 0.0f, -1.0f);
                ml::CVec3 newDir(0.0f, 0.0f, -1.0f);
                PSMTXMultVec(last->savedMtx.m, oldDir, oldDir);
                PSMTXMultVec(last->mtx.m, newDir, newDir);
                oldDir.set(oldDir.x - last->savedMtx.m[0][3], oldDir.y - last->savedMtx.m[1][3],
                           oldDir.z - last->savedMtx.m[2][3]);
                newDir.set(newDir.x - last->mtx.m[0][3], newDir.y - last->mtx.m[1][3],
                           newDir.z - last->mtx.m[2][3]);
                if ((oldDir.x || oldDir.z) && (newDir.x || newDir.z)) {
                    f32 oldYaw = ColiYaw(oldDir);
                    *angle = ColiYaw(newDir) - oldYaw;
                } else {
                    *angle = 0.0f;
                }
            }
            return 1;
        }
    }
    return 0;
}

u32 CColiMoverState::hasRayTable() { return mQuads != 0; }

u32* spColiVisitedFaces = (u32*)sColiWorkArea;
u32* spColiVisitedQuads = (u32*)sColiWorkArea;
f32 sScnCullMarginA = 50.0f;
f32 sScnCullMarginB = 20.0f;

CColiMoverState sColiMoverState;
