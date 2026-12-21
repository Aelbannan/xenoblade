#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"

// Forward declaration: LODMemMan is defined in LODMemMan.hpp, which includes
// this header.  Only pointer/reference access is needed here.
namespace LOD { class LODMemMan; }

namespace LOD {

/**
 * One 0xb4-byte LOD animation element.  24 elements live back-to-back at
 * owner offset 0x120.  The seven CVec3s are: v[0] velocity, v[1] position,
 * v[2] walk direction, v[3..6] spring/orientation vectors; mtxA/mtxB are the
 * per-frame orientation matrices.
 */
struct LODElement_8046A530 {
    ml::CVec3 v[7];     // 0x00..0x48
    Mtx mtxA;           // 0x54  orientation matrix A
    Mtx mtxB;           // 0x84  orientation matrix B
};

/**
 * Unknown LOD sub-object (0x1220 bytes), embedded in UnkClass_8046D144 at
 * offset 0xabc.
 *
 * Methods are listed in symbol order.
 */
class UnkClass_8046A530 {
public:
    /* 8046E500 */ UnkClass_8046A530();
    /* 8046E554 */ ~UnkClass_8046A530();
    // (8046CFB4: no member here; checkLodFlagState lives at 80470F84)
    /* 8046E594 */ void initLodState();
    /* 8046EAA8 */ void isLodActive(int flags, f32 scale);
    /* 8046EAAC */ void setVariation(int type);
    /* 8046EB24 */ void advanceLodAnim(int flags, f32 scale);
    /* 8046ECFC */ void updateLodWalk(u8* elem);
    /* 8046F07C */ void updateLodBatch0(u8* elem, f32 c);
    /* 8046FAB0 */ void updateLodBatch1(u8* elem, f32 c);
    /* 80470550 */ void updateLodBatch2(u8* elem, f32 c);
    /* 80470F84 */ void checkLodFlagState();
    /* 80470FA8 */ void getLodVisState();

private:
    u32 field_0x00;                 // 0x000  flag word (checkLodFlagState)
    u8 mPad_04[0x120 - 0x04];       // 0x004..0x11f
    LODElement_8046A530 mElems[24]; // 0x120..0x11ff
    f32 field_0x1200;               // 0x1200
    f32 field_0x1204;               // 0x1204
    f32 field_0x1208;               // 0x1208

public:
    f32 field_0x120C;               // 0x120c base scale copy (UnkClass_8046D144::setBaseScale)

private:
    f32 field_0x1210;               // 0x1210
    f32 field_0x1214;               // 0x1214
    f32 field_0x1218;               // 0x1218
    u32 field_0x121C;               // 0x121c variation type (setVariation)
};

} // namespace LOD
