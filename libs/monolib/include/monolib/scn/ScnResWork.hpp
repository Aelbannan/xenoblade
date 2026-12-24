#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/coli/CColiMoverState.hpp"

// Result table and crossing state of the scene collision queries, shared by
// scn/code_804BD8E8.cpp and its owner scn/code_804BE62C.cpp.

// One hit of the last query (32 of them at sColiHitList). The collision manager
// fills them in coli/code_804B59C8.cpp.
struct ScnResourceEntry {
    ml::CVec3 pos;      // 0x00 - hit position
    ml::CVec3 normal;   // 0x0C - hit normal
    CColiFace* tri;     // 0x18 - triangle that was hit
    f32 (*mtx)[4];      // 0x1C - matrix of its volume (NULL: none)
    int volumeId;       // 0x20 - 1 + index of its volume (0: none)
};

// Direction the crossings are tested against (0x18 bytes in .bss; the second half is
// never touched).
struct ScnResAnchor {
    ml::CVec3 dir;         // 0x00
    ml::CVec3 field_0x0C;  // 0x0C
};

// [.bss]
extern ScnResourceEntry sColiHitList[32];
extern ScnResAnchor ScnResAnchorArray;
extern ml::CVec3 ScnResHistoryRecords[32];

// name-guess: hit `index` of the last query.
inline const ScnResourceEntry& getColiHit(s32 index) { return sColiHitList[index]; }

// [.sbss]
extern const ml::CVec3* sScnResRefPosPtr;  // current reference position
extern s32 sScnIndexCount;
extern s32 sScnRmObjCounter;
extern u8 ScnResGroundCrossFlag;
extern u8 ScnResCrossNotifyFlag;
extern u8 ScnResFlatCrossFlag;
extern u8 ScnResValidateCrossingEnabled;
extern f32 ScnResHeightThreshold;
extern f32 ScnResMoveThreshold;
extern s32 sColiHitCount;
extern u32 sColiHitMask;      // per-entry enable bitmask
