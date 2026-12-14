#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>

// Data owned by libs/monolib/src/coli/code_804B59C8.cpp.  The retail symbol
// sColiWorkArea covers 0x2180 bytes: the 0x2000-byte mover workspace, the
// seen-bit table at +0x2000, the query manager at +0x2028 and the 16-entry
// registered-index list at +0x2160.  The first two views alias the same bytes
// (the bit table overlaps the manager), so they are expressed as members of
// one union.  // name-guess: POD workspace behind the exported sColiWorkArea
// symbol; no RTTI or type name survives in the retail binary.
struct CColiMover;

struct CColiMgr {
    nw4r::math::_VEC3 rayOrigin;          // 0x00 - ray offset / plane offset
    nw4r::math::_VEC3 rayDir;             // 0x0C - ray direction
    nw4r::math::_VEC3 refPos;             // 0x18 - reference position
    nw4r::math::_VEC3 aabbMax;            // 0x24 - AABB max corner
    nw4r::math::_VEC3 aabbMin;            // 0x30 - AABB min corner
    nw4r::math::_VEC3 obbPlaneNormals[6]; // 0x3C - six OBB plane normals
    f32 obbPlaneOffsets[6];               // 0x84 - six OBB plane offsets
    int vecCount;                         // 0x9C - vector count for the array walk
    void* callbackFn;                     // 0xA0 - manager callback slot (invoked via Coli_InvokeMgrCb_6954)
    nw4r::math::_VEC3 samplePoints[3];    // 0xA4 - per-vertex sampled points
    nw4r::math::_VEC3 sampledNormal;      // 0xC8 - sampled normal
    f32 rayT;                             // 0xD4 - ray t (signed plane diff in the plane variants)
    f32 distThreshold;                    // 0xD8 - distance threshold
    f32 lastRegisteredDist;               // 0xDC - last registered distance
    CColiMover* curMover;                 // 0xE0 - current mover hook
    u8 field_0xE4[0xE8 - 0xE4];            // 0xE4 - padding
    Mtx* srcMtxPtr;                       // 0xE8 - matrix source pointer
    u32 secondMtxPtr;                     // 0xEC - second matrix pointer (PSMTXConcat operand, stored as u32)
    Mtx embeddedMtx;                      // 0xF0 - embedded matrix
    f32 acceptanceRadius;                 // 0x120 - acceptance radius
    f32 acceptanceRadiusSq;               // 0x124 - squared acceptance radius
    u32 excludeFilterFlags;               // 0x128 - registration filter flags (category bit set -> skip)
    u32 includeFilterFlags;               // 0x12C - second registration filter flags (category bit clear -> skip)
    u32 volumeIndexPlus1;                 // 0x130 - 1-based volume index (arg6 + 1 in regColiVolume)
    u8 linkedMatrixFlag;                  // 0x134 - linked-object matrix flag (set in initColiMover)
    u16 registeredIdxCount;               // 0x136 - registered-index count
};

struct CColiListMgr {
    u8 field_0x00[0x136];
    u16 count;
    u16 list[0x10];
};

struct CColiWorkArea {
    union {
        struct {
            u8 field_0x0000[0x2000];
            u32 bitTable[0x60]; // 0x2000; retail walkers index up to +0x7F
        } b;
        struct {
            u8 field_0x0000[0x2028];
            CColiListMgr listMgr; // 0x2028
        } l;
    };
};

extern "C" CColiWorkArea sColiWorkArea;
