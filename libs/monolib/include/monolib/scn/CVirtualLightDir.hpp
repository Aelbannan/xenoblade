#pragma once

#include "monolib/scn/CVirtualLightObj.hpp"

class CVirtualLightDir : public CVirtualLightObj {
public:
    CVirtualLightDir();
    ~CVirtualLightDir();
    void setAngles(f32 angleX, f32 angleY);
    f32 getAngleX() const { return mAngleX; }
    f32 getAngleY() const { return mAngleY; }

    f32 mAngleX;   // +0x34
    f32 mAngleY;   // +0x38
};
