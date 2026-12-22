#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include "monolib/math/CVec3.hpp"

// Data owned by libs/monolib/src/coli/code_804B59C8.cpp.  The TU defines five
// adjacent .bss globals: the 0x2000-byte mover workspace sColiWorkArea, the
// 320-bit seen table sColiSeenBitTable, the query manager sColiQueryState,
// the 16-entry registered-index list sScnResourceCategoryList and the
// dtor-registration block.  MWCC addresses the later ones off the
// sColiWorkArea anchor because they are defined in the same TU.
struct CColiMover;

// Volume-stream callback parked in CColiMgr::callbackFn by the OBB query pass
// (CColiMoverState::obbVolumePass); MaruShadowStreamVerts is the retail client.
typedef void (*ColiStreamCb)(void* entries, const float* head, u32 count, f32 offs);

// Collision query box: min corner (sColiQueryVec), then max corner and
// half-extents followed by the tail word of the retail 0x1C bss block.
// Both defined in code_804BC9EC.cpp.
struct ColiQueryVec {
    f32 x;
    f32 y;
    f32 z;
};

struct ColiQueryBounds {
    ColiQueryVec max;   // 0x00
    ColiQueryVec ext;   // 0x0C
    u32 field_0x18;     // 0x18
};

extern ColiQueryVec sColiQueryVec;
extern ColiQueryBounds sColiQueryBounds;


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
    CColiMover* curMover;                 // 0xE0 - current mover hook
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
extern "C" u16 sScnResourceCategoryList[0x10];

// .sdata: seen-bit / zeroing-window bases (start of sColiWorkArea) and the
// scene-collision cull margins (50.0f / 20.0f) read by CScnColiHandle::render.
extern u32* spColiSeenBits;
extern u8* spColiZeroWindow;
extern f32 sScnCullMarginA;
extern f32 sScnCullMarginB;
