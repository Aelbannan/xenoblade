#pragma once

#include "monolib/scn/CVirtualLightObj.hpp"
#include "monolib/math/CVec3.hpp"

// Nothing in the game creates one; CScnVirtualLight can show it.
class CVirtualLightPoint : public CVirtualLightObj {
public:
    ml::CVec3* getPos() { return &mPos; }
    f32 getDist() const { return mDist; }

    ml::CVec3 mPos;   // +0x34
    f32 mDist;        // +0x40
};
