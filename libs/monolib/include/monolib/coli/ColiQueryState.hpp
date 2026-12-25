#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>
#include <nw4r/math/math_types.h>
#include "monolib/math/CVec3.hpp"

// Work data of the collision queries (coli/CColiMoverState.cpp).

struct CColiFace;

// Receives every polygon a box query cuts out (ScnColi_QueryBox).
typedef void (*ColiStreamCb)(const ml::CVec3* verts, const ml::CVec3* normal, int count);

// Bounds of the current tree query (CColiTriTree.cpp). A box query leaves its max corner
// in sColiQueryVec and its min corner in sColiQueryVec2.
extern ml::CVec3 sColiQueryVec;
extern ml::CVec3 sColiQueryVec2;
extern ml::CVec3 sColiQueryExt;

// Fast-cast format of the packed s16 normals, set around the queries. Same form as the
// SDK's OSSetGQR6/7, which its header stops at.
static inline void OSSetGQR5(register u32 type, register u32 scale) {
    register u32 val = ((scale << 8 | type) << 16) | ((scale << 8) | type);

    ASM (mtspr 0x395, val )
}

// State of the running query. While a volume or mover is tested, the ray and the radius
// are in its space.
struct CColiQueryState {
    ml::CVec3 rayOrigin;           // 0x00 - start of the segment, centre of the sphere
    ml::CVec3 rayDir;              // 0x0C - start to end
    ml::CVec3 refPos;              // 0x18 - the nearest hit is the one nearest to this
    ml::CVec3 aabbMax;             // 0x24 - bounds of the query, for the movers
    ml::CVec3 aabbMin;             // 0x30
    ml::CVec3 obbPlaneNormals[6];  // 0x3C - planes of the query box, facing in
    f32 obbPlaneOffsets[6];        // 0x84
    int vertCount;                 // 0x9C - corners of the cut-out polygon
    ColiStreamCb streamCb;         // 0xA0 - receives the polygons
    ml::CVec3 edgeNormals[3];      // 0xA4 - of the face being tested
    ml::CVec3 faceNormal;          // 0xC8
    f32 hitT;                      // 0xD4 - hit along the ray, or distance from the plane
    f32 maxDistSq;                 // 0xD8 - hits farther than this are ignored
    f32 nearestDist;               // 0xDC - of the hit that is kept
    CColiFace* curFace;            // 0xE0
    u32 field_0xE4;
    Mtx* volumeMtx;                // 0xE8 - volume to world
    f32 (*volumeInv)[4];           // 0xEC - world to volume
    Mtx volumeRot;                 // 0xF0 - rotation part of volumeMtx
    f32 radius;                    // 0x120
    f32 radiusSq;                  // 0x124
    u32 excludeFilterFlags;        // 0x128 - a face whose category has one of these is skipped
    u32 includeFilterFlags;        // 0x12C - if set, a face needs one of these
    u32 volumeId;                  // 0x130 - 1 + index of the mover (0: none)
    u8 useStaticFaces;             // 0x134 - 0: only volumes and movers
    u16 volumeCount;               // 0x136 - entries of sColiVolumeList
};

extern u8 sColiWorkArea[0x2000];       // scratch memory, also used by the map and LOD code
extern u32 sColiDisabledVolumes[10];   // one bit per volume id: set, the volume is ignored
extern CColiQueryState sColiQueryState;
extern u16 sColiVolumeList[0x10];      // volumes the tree walk collected

u32* Coli_GetWorkArea();
u32* Coli_GetDisabledVolumes();

// One bit per face and per sight quad the running query has visited (in sColiWorkArea).
extern u32* spColiVisitedFaces;
extern u32* spColiVisitedQuads;

// CScnColiHandle::render leaves out what is farther from the camera than its radius plus this.
extern f32 sScnCullMarginA;
extern f32 sScnCullMarginB;

// Tests of the query bounds against a box, given by its max and min corner.
bool ColiTestSphereBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin);
bool ColiTestSegmentBox(ml::CVec3& boxMax, ml::CVec3& boxMin);
bool ColiTestRayBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin);
bool ColiTestVerticalBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin);
bool ColiTestBoxBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin);

// Heading of a horizontal offset (0 along +z), in radians.
inline f32 ColiYaw(const ml::CVec3& v) {
    return nw4r::math::Atan2Rad(v.x, v.z);
}
