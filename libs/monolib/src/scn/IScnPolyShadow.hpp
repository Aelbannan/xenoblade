#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

class CScnItemModelNw4r;

// Shadow of a scene model.
class __declspec(novtable) IScnPolyShadow {
public:
    virtual void setFadeIn(int enable) = 0;        // 0x08
    virtual bool isEnabled() = 0;                     // 0x0C
    virtual void draw(CScnItemModelNw4r* model) = 0; // 0x10
    virtual void setGroundPos(const ml::CVec3* pos) = 0; // 0x14
    virtual void setLevelGround(u32 enable) = 0;          // 0x18
    virtual void setSlopeLimit(u32 enable, float v) = 0;  // 0x1C
};
