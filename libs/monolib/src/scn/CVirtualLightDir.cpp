#include <types.h>
#include "monolib/scn/CVirtualLightDir.hpp"

CVirtualLightDir::CVirtualLightDir() {
    mAngleX = 0.0f;
    mAngleY = 0.0f;
    mType = TYPE_DIRECTIONAL;
}

void CVirtualLightDir::setAngles(f32 angleX, f32 angleY) {
    mAngleX = angleX;
    mAngleY = angleY;
}

CVirtualLightDir::~CVirtualLightDir() {}
