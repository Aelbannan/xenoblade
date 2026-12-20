#pragma once

#include "monolib/scn/CVirtualLightObj.hpp"
#include "monolib/math/CVec3.hpp"

// Point virtual light (light kind 3). Its ctor/vtable were dead-stripped from
// retail; the layout comes from the surviving CScnVirtualLight accessors
// (+0x34 position pointer, +0x40 float) and bindAttenuatedLight(env, color,
// pos, dist), which receives them.
class CVirtualLightPoint : public CVirtualLightObj {
public:
    ml::CVec3 mPos;   // +0x34
    f32 mDist;        // +0x40: distance-attenuation reference
};
