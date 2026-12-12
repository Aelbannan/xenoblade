#pragma once

#include <types.h>
#include "nw4r/g3d/g3d_light.h"
#include "nw4r/math/math_types.h"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"

class CLight {
public:
    CLight();
    // Empty virtual dtor: retail __dt__6CLightFv has no vptr store. The vtable
    // (no key function) is emitted by CLight.cpp, which defines the ctor.
    virtual ~CLight(){}                 // only virtual: retail vtable is 0xC (+ TU-end pad)

    // 0x00: vptr
    ml::CVec3 mPos;                     // 0x04 - position
    ml::CCol4 mColor;                   // 0x10 - color RGBA
    ml::CVec3 mDir;                     // 0x20 - direction
    nw4r::g3d::LightObj* mpLightObj;    // 0x2C
    u32 unk30;                          // 0x30
    s32 unk34;                          // 0x34 - light type
    f32 mIntensity;                     // 0x38 - color scale
    f32 unk3C;                          // 0x3C - attenuation end
};

// Light-control entry points defined in monolib/src/scn/CLight.cpp.
extern "C" {
CLight* LightCtlCopyObj(CLight* dst, const CLight* src);
void LightCtlSetAttnMode(CLight* self, int mode);
void LightCtlSetPos(CLight* self, const ml::CVec3* pos);
void LightCtlSetDir(CLight* self, const ml::CVec3* dir);
void LightCtlSetColor(CLight* self, const ml::CCol4* color);
void LightCtlScaleColor(CLight* self, f32 intensity);
void LightCtlInitDistAttn(CLight* self, f32 refDist, f32 refBright, GXDistAttnFn fn);
void LightCtlInitGXLight(CLight* self, GXLightObj* pOut, const Mtx mtx);
}
void LightCtlSetObj(CLight* self, int lightObjPtr);
void LightCtlSetDirFromAngle(CLight* self, f32 angleX, f32 angleY);
void LightCtlSetEnable(CLight* self, int enable);
void LightCtlInitSpot(CLight* self, float cutoff, _GXSpotFn spotFn);
