#pragma once

#include <types.h>

#include "monolib/math/CCol4.hpp"

// A light that the game places; CScnVirtualLight turns it into a CLight of the scene.
class CVirtualLightObj {
public:
    enum Type {
        TYPE_NONE = 0,
        TYPE_AMBIENT = 1,
        TYPE_DIRECTIONAL = 2,
        TYPE_POINT = 3,
        TYPE_SPOT = 4
    };

    CVirtualLightObj();
    virtual ~CVirtualLightObj() {}
    virtual ml::CCol4 getColor() const;
    virtual f32 isLit(); // name-guess: 1 when the colour is not black
    void setColor(const ml::CCol4& color) { mColor = color; }
    void setTint(const ml::CCol4& tint) { if (mTintLocked != 0) return; mTint = tint; }
    void setIntensity(f32 intensity) { mIntensity = intensity; }
    s32 getType() { return mType; }

    ml::CCol4 mColor;   // +0x04
    f32 mIntensity;     // +0x14
    u8 mEnabled;        // +0x18 black when 0
    u8 mTintLocked;     // +0x19 the time of the day does not matter
    ml::CCol4 mTint;    // +0x1C by the time of the day
    s32 mType;          // +0x2C TYPE_
    s32 mField30;       // +0x30 -1, not used
};
