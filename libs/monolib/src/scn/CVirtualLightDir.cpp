// Decompiled for monolib/src/scn/CVirtualLightDir

#include <types.h>
#include "monolib/scn/CVirtualLightDir.hpp"

CVirtualLightDir::CVirtualLightDir() {
    mAngleX = 0.0f;
    mAngleY = 0.0f;
    mField2C = 2;
}

// Stores the direction Euler angles at 0x34/0x38.
void VirtLight_SetPair(CVirtualLightDir* dirLight, float angleX, float angleY) {
    dirLight->mAngleX = angleX;
    dirLight->mAngleY = angleY;
}

CVirtualLightDir::~CVirtualLightDir() {}
