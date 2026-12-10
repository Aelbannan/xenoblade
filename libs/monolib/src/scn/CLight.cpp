#include "monolib/scn/CLight.hpp"
#include "monolib/math/CMat33.hpp"
#include <nw4r/math/math_triangular.h>

using namespace ml;


CLight::CLight(){
    u8* self = (u8*)this;
    extern char lbl_eu_8056F950[];
    void* lp = nullptr;
    *(void**)self = (void*)&lbl_eu_8056F950;
    *(float*)(self + 0x04) = 0.0f;
    *(float*)(self + 0x08) = 0.0f;
    *(float*)(self + 0x0C) = 0.0f;
    *(float*)(self + 0x10) = 0.5f;
    *(float*)(self + 0x14) = 0.5f;
    *(float*)(self + 0x18) = 0.5f;
    *(float*)(self + 0x1C) = 1.0f;
    *(float*)(self + 0x20) = 0.0f;
    *(float*)(self + 0x24) = 0.0f;
    *(float*)(self + 0x28) = 1.0f;
    *(u32*)(self + 0x2C) = (u32)lp;
    *(u32*)(self + 0x34) = (u32)lp;
    *(float*)(self + 0x38) = 1.0f;
    *(float*)(self + 0x3C) = 10000.0f;
    this->unk30 = (u32)this->mpLightObj | 0xF;
}

// Copies light state from src into an existing CLight without disturbing its
// vtable (offset 0) or its LightObj pointer (0x2C): plain fields first, then
// the LightObj contents through operator=, then the trailing field.
CLight* LightCtlCopyObj(CLight* dst, const CLight* src) {
    dst->mPos = src->mPos;
    dst->mColor = src->mColor;
    dst->mDir = src->mDir;
    dst->unk30 = src->unk30;
    dst->unk34 = src->unk34;
    dst->mIntensity = src->mIntensity;
    *dst->mpLightObj = *src->mpLightObj;
    dst->unk3C = src->unk3C;
    return dst;
}
void LightCtlSetObj(CLight* self, int lightObjPtr) {
    self->mpLightObj = (nw4r::g3d::LightObj*)lightObjPtr;
}
void LightCtlSetAttnMode(CLight* self, int mode) {
    self->unk34 = mode;
    self->mpLightObj->Clear();
    switch (self->unk34) {
    case 1:
        self->mpLightObj->InitLightAttnA(1.0f, 0.0f, 0.0f);
        self->mpLightObj->InitLightAttnK(1.0f, 0.0f, 0.0f);
        break;
    case 3:
        self->mpLightObj->InitLightAttnA(1.0f, 0.0f, 0.0f);
        break;
    case 0:
        self->mpLightObj->Disable();
        self->unk30 &= ~0x10000;
        break;
    default:
        break;
    }
}
// Set the light position, then forward it to the LightObj (tail call).
void LightCtlSetPos(CLight* self, const ml::CVec3* pos) {
    self->mPos = *pos;
    self->mpLightObj->InitLightPos(self->mPos.x, self->mPos.y, self->mPos.z);
}
// Set the light direction, then forward it to the LightObj per the unk34
// light type. Case 1 scales the direction to a far position (then
// InitLightPos, as in LightCtlSetPos).
void LightCtlSetDir(CLight* self, const ml::CVec3* dir) {
    self->mDir = *dir;
    switch (self->unk34) {
    case 1: {
        f32 dist = 1000000.0f;
        nw4r::math::VEC3 tmp = *(const nw4r::math::VEC3*)&self->mDir * dist;
        ml::CVec3 pos;
        pos.x = tmp.x;
        pos.y = tmp.y;
        pos.z = tmp.z;
        self->mPos = pos;
        self->mpLightObj->InitLightPos(self->mPos.x, self->mPos.y, self->mPos.z);
        break;
    }
    case 2:
        self->mpLightObj->InitSpecularDir(self->mDir.x, self->mDir.y, self->mDir.z);
        break;
    case 4:
        self->mpLightObj->InitLightDir(self->mDir.x, self->mDir.y, self->mDir.z);
        break;
    }
}
// Computes a light direction by building the XYZ Euler rotation matrix for
// (X = angleY, Y = angleX, Z fixed at 0) and applying it to the +Z unit
// vector. Input angles are in degrees (radians via ml::deg2rad); the
// matrix math looks up nw4r trig from the radian values (index via
// 40.743664f).
void LightCtlSetDirFromAngle(CLight* self, f32 angleX, f32 angleY) {
    // Euler angles in radians; angle.x gets the angleY contribution (X-axis
    // rotation) computed first so it spills to the frame like retail.
    ml::CVec3 angle(
        angleY * ml::deg2rad,
        angleX * ml::deg2rad,
        0.0f
    );

    // Base +Z unit vector that gets rotated.
    ml::CVec3 base(0.0f, 0.0f, 1.0f);

    // XYZ rotation matrix elements (matches ml::CMat33::setRotXYZ layout).
    f32 srr = nw4r::math::SinFIdx(40.743664f * angle.x);
    f32 crr = nw4r::math::CosFIdx(40.743664f * angle.x);
    f32 spy = nw4r::math::SinFIdx(40.743664f * angle.y);
    f32 cpy = nw4r::math::CosFIdx(40.743664f * angle.y);
    f32 sw = nw4r::math::SinFIdx(40.743664f * angle.z);
    f32 cw = nw4r::math::CosFIdx(40.743664f * angle.z);

    ml::CMat33 mat;
    mat.set(
        cpy * cw, srr * spy * cw - crr * sw, crr * spy * cw + srr * sw,
        cpy * sw, srr * spy * sw + crr * cw, crr * spy * sw - srr * cw,
        -spy,     srr * cpy,                  crr * cpy
    );

    // Direction = rotation matrix * base (matrix Z column since base == +Z).
    f32 dirX = mat.m[0][0] * base.x + mat.m[0][1] * base.y + mat.m[0][2] * base.z;
    f32 dirY = mat.m[1][0] * base.x + mat.m[1][1] * base.y + mat.m[1][2] * base.z;
    f32 dirZ = mat.m[2][0] * base.x + mat.m[2][1] * base.y + mat.m[2][2] * base.z;

    self->mDir.x = dirX;
    self->mDir.y = dirY;
    self->mDir.z = dirZ;

    switch (self->unk34) {
    case 1: {
        // Scale the direction to a position distance and set the light position.
        ml::CVec3 pos = ml::CVec3(self->mDir.x, self->mDir.y, self->mDir.z) * 1000000.0f;
        self->mPos = pos;
        self->mpLightObj->InitLightPos(pos.x, pos.y, pos.z);
        break;
    }
    case 2:
        self->mpLightObj->InitSpecularDir(self->mDir.x, self->mDir.y, self->mDir.z);
        break;
    case 4:
        self->mpLightObj->InitLightDir(self->mDir.x, self->mDir.y, self->mDir.z);
        break;
    }
}
// Stores the light color, then feeds the LightObj the 8-bit GX color of the
// RGB scaled by the light intensity (alpha unscaled).
void LightCtlSetColor(CLight* self, const ml::CCol4* color) {
    self->mColor = *color;
    f32 s = self->mIntensity;
    ml::CCol4 col(self->mColor.r * s, self->mColor.g * s, self->mColor.b * s, self->mColor.a);
    GXColor gx = {(u8)(255.0f * col.r), (u8)(255.0f * col.g), (u8)(255.0f * col.b),
                  (u8)(255.0f * col.a)};
    self->mpLightObj->InitLightColor(gx);
}

// Toggles a light-enable flag (bit 16 of unk30) and propagates it
// to the GX LightObj's enable bit (bit 2 of its internal flag).
void LightCtlSetEnable(CLight* self, int enable) {
    if (enable)
        self->unk30 |= 0x10000;
    else
        self->unk30 &= ~0x10000;

    if (self->unk30 & 0x10000)
        self->mpLightObj->Enable();
    else
        self->mpLightObj->Disable();
}
void LightCtlInitSpot(CLight* self, float cutoff, _GXSpotFn spotFn) {
    self->mpLightObj->InitLightSpot(cutoff, spotFn);
}
// Stores a new light intensity and re-feeds the LightObj the scaled color.
void LightCtlScaleColor(CLight* self, f32 intensity) {
    self->mIntensity = intensity;
    f32 s = intensity;
    ml::CCol4 col(self->mColor.r * s, self->mColor.g * s, self->mColor.b * s, self->mColor.a);
    GXColor gx = {(u8)(255.0f * col.r), (u8)(255.0f * col.g), (u8)(255.0f * col.b),
                  (u8)(255.0f * col.a)};
    self->mpLightObj->InitLightColor(gx);
}
// retail: lwz r3,0x2c(r3); b InitLightDistAttn__... (args pass through)
void LightCtlInitDistAttn(CLight* self, f32 refDist, f32 refBright, GXDistAttnFn fn) {
    self->mpLightObj->InitLightDistAttn(refDist, refBright, fn);
}
// Fills a GX light object from the LightObj, transforming the light's
// direction/position into the given view matrix by light type.
void LightCtlInitGXLight(CLight* self, GXLightObj* pOut, const Mtx mtx) {
    ml::CVec3 v;
    *pOut = *(GXLightObj*)*self->mpLightObj;

    switch (self->unk34) {
    case 4:
        nw4r::math::VEC3TransformNormal(v, (const nw4r::math::MTX34*)mtx, self->mDir);
        v.normalizeSub();
        GXInitLightDir(pOut, v.x, v.y, v.z);
    case 1:
    case 3:
        PSMTXMultVec(mtx, self->mPos, v);
        GXInitLightPos(pOut, v.x, v.y, v.z);
        break;
    case 2:
        nw4r::math::VEC3TransformNormal(v, (const nw4r::math::MTX34*)mtx, self->mPos);
        v.normalizeSub();
        GXInitSpecularDir(pOut, v.x, v.y, v.z);
        break;
    }
}
