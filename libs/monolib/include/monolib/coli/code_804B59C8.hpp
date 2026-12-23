#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>
#include <nw4r/math/math_types.h>
#include "monolib/math/CVec3.hpp"

// Data owned by libs/monolib/src/coli/code_804B59C8.cpp.  The TU defines five
// adjacent .bss globals: the 0x2000-byte mover workspace sColiWorkArea, the
// 320-bit seen table sColiSeenBitTable, the query manager sColiQueryState,
// the 16-entry registered-index list sScnResourceCategoryList and the
// dtor-registration block.  MWCC addresses the later ones off the
// sColiWorkArea anchor because they are defined in the same TU.
struct CColiFace;

// Volume-stream callback parked in CColiMgr::callbackFn by the OBB query pass
// (CColiMoverState::obbVolumePass); MaruShadowStreamVerts is the retail client.
typedef void (*ColiStreamCb)(const ml::CVec3* verts, const ml::CVec3* normal, int count);

// Shared query vectors (code_804BAE10.cpp; the box queries leave the box's max
// corner in sColiQueryVec and its min corner in sColiQueryVec2).
extern ml::CVec3 sColiQueryVec;
extern ml::CVec3 sColiQueryVec2;
extern ml::CVec3 sColiQueryExt;

// Fast-cast format of the packed s16 normals (GQR5), set around the volume passes.
// Same form as the SDK's OSSetGQR6/7; the SDK header itself stops at those two.
static inline void OSSetGQR5(register u32 type, register u32 scale) {
    register u32 val = ((scale << 8 | type) << 16) | ((scale << 8) | type);

    ASM (
        mtspr 0x395, val
    )
}

struct CColiMgr {
    ml::CVec3 rayOrigin;                  // 0x00 - ray offset / plane offset
    ml::CVec3 rayDir;                     // 0x0C - ray direction
    ml::CVec3 refPos;                     // 0x18 - reference position
    ml::CVec3 aabbMax;                    // 0x24 - AABB max corner
    ml::CVec3 aabbMin;                    // 0x30 - AABB min corner
    ml::CVec3 obbPlaneNormals[6];         // 0x3C - six OBB plane normals
    f32 obbPlaneOffsets[6];               // 0x84 - six OBB plane offsets
    int vecCount;                         // 0x9C - vector count for the array walk
    ColiStreamCb callbackFn;              // 0xA0 - manager callback slot (invoked via Coli_InvokeMgrCb_6954)
    ml::CVec3 samplePoints[3];            // 0xA4 - per-vertex sampled points
    ml::CVec3 sampledNormal;              // 0xC8 - sampled normal
    f32 rayT;                             // 0xD4 - ray t (signed plane diff in the plane variants)
    f32 distThreshold;                    // 0xD8 - distance threshold
    f32 lastRegisteredDist;               // 0xDC - last registered distance
    CColiFace* curFace;                 // 0xE0 - current mover hook
    u8 field_0xE4[0xE8 - 0xE4];            // 0xE4 - padding
    Mtx* srcMtxPtr;                       // 0xE8 - matrix source pointer
    f32 (*secondMtxPtr)[4];               // 0xEC - inverse matrix of the current volume (PSMTXConcat operand)
    Mtx embeddedMtx;                      // 0xF0 - embedded matrix
    f32 acceptanceRadius;                 // 0x120 - acceptance radius
    f32 acceptanceRadiusSq;               // 0x124 - squared acceptance radius
    u32 excludeFilterFlags;               // 0x128 - registration filter flags (category bit set -> skip)
    u32 includeFilterFlags;               // 0x12C - second registration filter flags (category bit clear -> skip)
    u32 volumeIndexPlus1;                 // 0x130 - 1-based volume index (arg6 + 1 in regColiVolume)
    u8 linkedMatrixFlag;                  // 0x134 - linked-object matrix flag (set in initColiMover)
    u16 registeredIdxCount;               // 0x136 - registered-index count
};

extern "C" u8 sColiWorkArea[0x2000];
extern "C" u32 sColiSeenBitTable[10];
extern "C" CColiMgr sColiQueryState;
// The seen-bit table (sColiSeenBitTable).
u32* Coli_GetWorkBase_5A70();
extern "C" u16 sScnResourceCategoryList[0x10];

// .sdata: seen-bit / zeroing-window bases (start of sColiWorkArea) and the
// scene-collision cull margins (50.0f / 20.0f) read by CScnColiHandle::render.
extern u32* spColiSeenBits;
extern u32* spColiZeroWindow;
extern f32 sScnCullMarginA;
extern f32 sScnCullMarginB;

// Segment, slab and box tests of the query volume (defined in code_804BAE10).
bool ColiTestQueryRadius(const ml::CVec3& a, const ml::CVec3& b);
bool ColiTestSegBoxEdge(ml::CVec3& a, ml::CVec3& b);
bool ColiTestSegSlab(const ml::CVec3& a, const ml::CVec3& b);
bool Coli_PointInSlab(const ml::CVec3& a, const ml::CVec3& b);
bool Coli_PointInBox(const ml::CVec3& a, const ml::CVec3& b);

// Heading of a horizontal offset (0 along +z), in radians.
inline f32 ColiYaw(const ml::CVec3& v) {
    return nw4r::math::Atan2Rad(v.x, v.z);
}
