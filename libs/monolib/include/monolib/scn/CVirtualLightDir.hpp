#pragma once

#include "monolib/scn/CVirtualLightObj.hpp"

// Directional virtual light (size 0x3C): base light + direction Euler angles.
class CVirtualLightDir : public CVirtualLightObj {
public:
    CVirtualLightDir();
    ~CVirtualLightDir();

    f32 mAngleX;   // +0x34 // name-guess: read by scnVlGetAngleX (CScnVirtualLight.cpp)
    f32 mAngleY;   // +0x38 // name-guess: read by scnVlGetAngleY (CScnVirtualLight.cpp)
};
