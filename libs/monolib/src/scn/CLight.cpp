#include "monolib/scn/CLight.hpp"
#include "monolib/math/CMat33.hpp"

using namespace ml;


CLight::CLight(){
    mPos.x = 0.0f;
    mPos.y = 0.0f;
    mPos.z = 0.0f;
    mColor.r = 0.5f;
    mColor.g = 0.5f;
    mColor.b = 0.5f;
    mColor.a = 1.0f;
    mDir.x = 0.0f;
    mDir.y = 0.0f;
    mDir.z = 1.0f;
    mpLightObj = nullptr;
    unk34 = 0;
    mIntensity = 1.0f;
    unk3C = 10000.0f;
    this->unk30 = (u32)this->mpLightObj | 0xF;
}

// Copies light state from src into an existing CLight without disturbing its
// vtable (offset 0) or its LightObj pointer (0x2C): plain fields first, then
// the LightObj contents through operator=, then the trailing field.
CLight* CLight::copy(const CLight* src) {
    mPos = src->mPos;
    mColor = src->mColor;
    mDir = src->mDir;
    unk30 = src->unk30;
    unk34 = src->unk34;
    mIntensity = src->mIntensity;
    *mpLightObj = *src->mpLightObj;
    unk3C = src->unk3C;
    return this;
}

void CLight::setObj(nw4r::g3d::LightObj* obj) {
    mpLightObj = obj;
}

void CLight::setAttnMode(int mode) {
    unk34 = mode;
    mpLightObj->Clear();
    switch (unk34) {
    case 1:
        mpLightObj->InitLightAttnA(1.0f, 0.0f, 0.0f);
        mpLightObj->InitLightAttnK(1.0f, 0.0f, 0.0f);
        break;
    case 3:
        mpLightObj->InitLightAttnA(1.0f, 0.0f, 0.0f);
        break;
    case 0:
        mpLightObj->Disable();
        unk30 &= ~0x10000;
        break;
    default:
        break;
    }
}

// Set the light position, then forward it to the LightObj (tail call).
void CLight::setPos(const ml::CVec3* pos) {
    mPos = *pos;
    mpLightObj->InitLightPos(mPos.x, mPos.y, mPos.z);
}

// A type 1 light has a position only: it is moved far away along the direction.
inline void CLight::updateDir() {
    switch (unk34) {
    case 1:
        mPos = mDir * 1000000.0f;
        mpLightObj->InitLightPos(mPos.x, mPos.y, mPos.z);
        break;
    case 2:
        mpLightObj->InitSpecularDir(mDir.x, mDir.y, mDir.z);
        break;
    case 4:
        mpLightObj->InitLightDir(mDir.x, mDir.y, mDir.z);
        break;
    }
}

void CLight::setDir(const ml::CVec3* dir) {
    mDir = *dir;
    updateDir();
}

// Rotates vec by the Euler angles (radians).
static inline ml::CVec3 rotate(const ml::CVec3& vec, const ml::CVec3& angle) {
    ml::CMat33 rot;
    rot.setRotXYZ(angle);
    return rot * vec;
}

// Sets the direction from two angles in degrees; zero points along +Z.
void CLight::setDirFromAngle(f32 angleX, f32 angleY) {
    ml::CVec3 angle(angleY * ml::deg2rad, angleX * ml::deg2rad, 0.0f);
    mDir = rotate(ml::CVec3(0.0f, 0.0f, 1.0f), angle);
    updateDir();
}

void CLight::setColor(const ml::CCol4* color) {
    mColor = *color;
    mpLightObj->InitLightColor(getScaledColor(mIntensity));
}

// Toggles a light-enable flag (bit 16 of unk30) and propagates it
// to the GX LightObj's enable bit (bit 2 of its internal flag).
void CLight::setEnable(int enable) {
    if (enable)
        unk30 |= 0x10000;
    else
        unk30 &= ~0x10000;

    if (unk30 & 0x10000)
        mpLightObj->Enable();
    else
        mpLightObj->Disable();
}

void CLight::initSpot(f32 cutoff, GXSpotFn spotFn) {
    mpLightObj->InitLightSpot(cutoff, spotFn);
}

// Stores a new light intensity and re-feeds the LightObj the scaled color.
void CLight::scaleColor(f32 intensity) {
    mIntensity = intensity;
    mpLightObj->InitLightColor(getScaledColor(mIntensity));
}

// retail: lwz r3,0x2c(r3); b InitLightDistAttn__... (args pass through)
void CLight::initDistAttn(f32 refDist, f32 refBright, GXDistAttnFn fn) {
    mpLightObj->InitLightDistAttn(refDist, refBright, fn);
}

// Fills a GX light object from the LightObj, transforming the light's
// direction/position into the given view matrix by light type.
void CLight::initGXLight(GXLightObj* pOut, const Mtx mtx) {
    ml::CVec3 v;
    *pOut = *(GXLightObj*)*mpLightObj;

    switch (unk34) {
    case 4:
        nw4r::math::VEC3TransformNormal(v, (const nw4r::math::MTX34*)mtx, mDir);
        v.normalizeSub();
        GXInitLightDir(pOut, v.x, v.y, v.z);
    case 1:
    case 3:
        PSMTXMultVec(mtx, mPos, v);
        GXInitLightPos(pOut, v.x, v.y, v.z);
        break;
    case 2:
        nw4r::math::VEC3TransformNormal(v, (const nw4r::math::MTX34*)mtx, mPos);
        v.normalizeSub();
        GXInitSpecularDir(pOut, v.x, v.y, v.z);
        break;
    }
}
