#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/coli/CColiMoverState.hpp"

// Hits and push state of the scene collision queries, shared by scn/code_804BD8E8.cpp
// and its owner scn/code_804BE62C.cpp. The names of the push state are guesses (name-guess).

// One hit of the last query (32 of them at sColiHitList). The collision manager
// fills them in coli/code_804B59C8.cpp.
struct ScnColiHit {
    ml::CVec3 pos;      // 0x00 - hit position
    ml::CVec3 normal;   // 0x0C - hit normal
    CColiFace* tri;     // 0x18 - triangle that was hit
    f32 (*mtx)[4];      // 0x1C - matrix of its volume (NULL: none)
    int volumeId;       // 0x20 - 1 + index of its volume (0: none)
};

// Direction the crossings are tested against (0x18 bytes in .bss; the second half is
// never touched).
struct ScnColiMove {
    ml::CVec3 dir;         // 0x00
    ml::CVec3 field_0x0C;  // 0x0C
};

// [.bss]
extern ScnColiHit sColiHitList[32];
extern ScnColiMove sScnColiMove;
extern ml::CVec3 sScnColiPushDirs[32];

// name-guess: hit `index` of the last query.
inline const ScnColiHit& getColiHit(s32 index) { return sColiHitList[index]; }

// [.sbss]
extern const ml::CVec3* sScnColiCenter;  // current reference position
extern s32 sScnColiPushCount;
extern s32 sScnColiFloorHitCount;
extern u8 sScnColiHasHitWall;
extern u8 sScnColiWasPushed;
extern u8 sScnColiIsEdgeBelow;
extern u8 sScnColiEdgeBlocking;
extern f32 sScnColiWalkableY;
extern f32 sScnColiRadius;
extern s32 sColiHitCount;
extern u32 sColiEdgeHitMask;  // one bit per hit: a sphere touching an edge, not the inside, of its face
extern u32 sColiUnusedCount;  // every query clears it, nothing reads it
