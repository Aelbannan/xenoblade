#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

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

// Wandering points and swinging chains that the elements of a map follow.
class UnkClass_8046A530 {
public:
    UnkClass_8046A530();
    ~UnkClass_8046A530();
    void initLodState();
    void isLodActive(int flags, f32 scale);
    void setVariation(int type);
    void advanceLodAnim(int flags, f32 scale);
    void updateLodWalk(LODWalkElem_8046A530* e);
    void updateLodBatch0(LODElement_8046A530* e, f32 rate);
    void updateLodBatch1(LODElement_8046A530* e, f32 rate);
    void updateLodBatch2(LODElement_8046A530* e, f32 rate);

    LODWalkElem_8046A530 mWalks[8]; // 0x000..0x11f
    LODElement_8046A530 mElems[24]; // 0x120..0x11ff  three sets of eight, by record type

private:
    f32 field_0x1200;
    f32 field_0x1204;
    f32 field_0x1208;

public:
    f32 mPlaySpeed;                 // 0x120C

private:
    f32 field_0x1210;
    f32 field_0x1214;
    f32 field_0x1218;
    u32 mVariation;                 // 0x121C
};

} // namespace LOD
