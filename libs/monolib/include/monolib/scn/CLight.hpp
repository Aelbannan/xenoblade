#pragma once

#include <types.h>
#include "nw4r/g3d/g3d_light.h"
#include "nw4r/math/math_types.h"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/util/CFlag.hpp"

class CLight {
public:
    CLight();
    // Empty virtual dtor: retail __dt__6CLightFv has no vptr store. The vtable
    // (no key function) is emitted by CLight.cpp, which defines the ctor.
    virtual ~CLight(){}                 // only virtual: retail vtable is 0xC (+ TU-end pad)

    CLight* copy(const CLight* src);
    void setObj(nw4r::g3d::LightObj* obj);
    void setAttnMode(int mode);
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

    // 0x00: vptr
    ml::CVec3 mPos;                     // 0x04 - position
    ml::CCol4 mColor;                   // 0x10 - color RGBA
    ml::CVec3 mDir;                     // 0x20 - direction
    nw4r::g3d::LightObj* mpLightObj;    // 0x2C
    CFlag32 unk30;                      // 0x30
    s32 unk34;                          // 0x34 - light type
    f32 mIntensity;                     // 0x38 - color scale
    f32 unk3C;                          // 0x3C - attenuation end
};
