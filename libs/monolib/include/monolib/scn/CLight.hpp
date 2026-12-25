#pragma once

#include <types.h>
#include "nw4r/g3d/g3d_light.h"
#include "nw4r/math/math_types.h"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/util/CFlag.hpp"

// One light source, passed on to a light object of nw4r.
class CLight {
public:
    enum Type {
        TYPE_NONE = 0,
        TYPE_DIRECTIONAL = 1,
        TYPE_SPECULAR = 2,
        TYPE_POINT = 3,
        TYPE_SPOT = 4
    };
    enum Flag {
        FLAG_SLOTS = 0xF, // slots of CLightEnv that take the light, one bit each
        FLAG_ENABLED = 0x10000
    };

    CLight();
    virtual ~CLight() {}

    CLight* copyFrom(const CLight* src);
    void setObj(nw4r::g3d::LightObj* obj);
    void setType(int type);
    void setPos(const ml::CVec3* pos);
    // Passes mDir on to the LightObj, depending on the light type.
    void updateDir();
    void setDir(const ml::CVec3* dir);
    void setDirFromAngle(f32 angleX, f32 angleY);
    // The color scaled by `scale`; alpha is not scaled.
    ml::CCol4 getScaledColor(f32 scale) const {
        return ml::CCol4(mColor.r * scale, mColor.g * scale, mColor.b * scale, mColor.a);
    }
    void setColor(const ml::CCol4* color);
    void setEnable(int enable);
    void initSpot(f32 cutoff, GXSpotFn spotFn);
    void scaleColor(f32 intensity);
    void initDistAttn(f32 refDist, f32 refBright, GXDistAttnFn fn);
    void initGXLight(GXLightObj* pOut, const Mtx mtx);

    bool isEnabled() const { return mFlags.test(FLAG_ENABLED); }
    bool isInSlot(u32 slots) const { return mFlags.test(slots); }
    ml::CVec3* getPos() { return &mPos; }
    f32 getRange() const { return mRange; }

    ml::CVec3 mPos;                     // 0x04
    ml::CCol4 mColor;                   // 0x10
    ml::CVec3 mDir;                     // 0x20
    nw4r::g3d::LightObj* mpLightObj;    // 0x2C
    CFlag32 mFlags;                      // 0x30
    s32 mType;                          // 0x34 - TYPE_
    f32 mIntensity;                     // 0x38 - of the color
    f32 mRange;                          // 0x3C
};
