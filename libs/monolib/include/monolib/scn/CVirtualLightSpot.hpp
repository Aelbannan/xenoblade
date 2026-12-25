#pragma once

#include "monolib/scn/CVirtualLightObj.hpp"
#include "monolib/math/CVec3.hpp"

// Nothing in the game creates one; CScnVirtualLight can show it.
class CVirtualLightSpot : public CVirtualLightObj {
public:
    f32 getAngleX() const { return mAngleX; }
    f32 getAngleY() const { return mAngleY; }
    ml::CVec3* getPos() { return &mPos; }
    f32 getDist() const { return mDist; }
    f32 getCutoff() const { return mCutoff; }

    ml::CVec3 mPos;   // +0x34
    f32 mAngleX;      // +0x40
    f32 mAngleY;      // +0x44
    f32 mCutoff;      // +0x48
    f32 mDist;        // +0x4C
};
