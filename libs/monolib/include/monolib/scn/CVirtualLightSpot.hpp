#pragma once

#include "monolib/scn/CVirtualLightObj.hpp"
#include "monolib/math/CVec3.hpp"

// Spot virtual light (light kind 4). Its ctor/vtable were dead-stripped from
// retail; the layout comes from the surviving CScnVirtualLight accessors and
// bindSpotLight(env, angleX, angleY, color, pos, dist, cutoff), which receives
// +0x40, +0x44, the color, +0x34, +0x4C and +0x48 in that order.
class CVirtualLightSpot : public CVirtualLightObj {
public:
    ml::CVec3 mPos;   // +0x34
    f32 mAngleX;      // +0x40
    f32 mAngleY;      // +0x44
    f32 mCutoff;      // +0x48
    f32 mDist;        // +0x4C
};
