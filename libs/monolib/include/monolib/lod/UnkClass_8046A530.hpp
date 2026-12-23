#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

// Forward declaration: LODMemMan is defined in LODMemMan.hpp, which includes
// this header.  Only pointer/reference access is needed here.
namespace LOD { class LODMemMan; }

namespace LOD {

/**
 * One wandering point; eight of them open the owner.
 */
struct LODWalkElem_8046A530 {
    ml::CVec3 mVel;     // 0x00
    ml::CVec3 mPos;     // 0x0C
    ml::CVec3 mDir;     // 0x18  random unit direction of the push
};

/**
 * One chain of three points: the first is fixed, the other two swing.
 */
struct LODElement_8046A530 {
    ml::CVec3 mPos[3];  // 0x00
    ml::CVec3 mVel[3];  // 0x24
    ml::CVec3 mDir;     // 0x48  random unit direction of the push
    ml::CMat34 mMtxA;          // 0x54  orientation from point 0 to point 2
    ml::CMat34 mMtxB;          // 0x84  orientation from point 0 to point 1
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
    /* 8046E594 */ void initLodState();
    /* 8046EAA8 */ void isLodActive(int flags, f32 scale);
    /* 8046EAAC */ void setVariation(int type);
    /* 8046EB24 */ void advanceLodAnim(int flags, f32 scale);
    /* 8046ECFC */ void updateLodWalk(LODWalkElem_8046A530* e);
    /* 8046F07C */ void updateLodBatch0(LODElement_8046A530* e, f32 rate);
    /* 8046FAB0 */ void updateLodBatch1(LODElement_8046A530* e, f32 rate);
    /* 80470550 */ void updateLodBatch2(LODElement_8046A530* e, f32 rate);

    LODWalkElem_8046A530 mWalks[8]; // 0x000..0x11f
    LODElement_8046A530 mElems[24]; // 0x120..0x11ff  three sets of eight, by record type

private:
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
