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
    mType = TYPE_NONE;
    mIntensity = 1.0f;
    mRange = 10000.0f;
    mFlags.set(FLAG_SLOTS);
}

// Everything but the pointer to the light object, whose contents are copied.
CLight* CLight::copyFrom(const CLight* src) {
    mPos = src->mPos;
    mColor = src->mColor;
    mDir = src->mDir;
    mFlags = src->mFlags;
    mType = src->mType;
    mIntensity = src->mIntensity;
    *mpLightObj = *src->mpLightObj;
    mRange = src->mRange;
    return this;
}

void CLight::setObj(nw4r::g3d::LightObj* obj) {
    mpLightObj = obj;
}

void CLight::setType(int type) {
    mType = type;
    mpLightObj->Clear();
    switch (mType) {
    case TYPE_DIRECTIONAL:
        mpLightObj->InitLightAttnA(1.0f, 0.0f, 0.0f);
        mpLightObj->InitLightAttnK(1.0f, 0.0f, 0.0f);
        break;
    case TYPE_POINT:
        mpLightObj->InitLightAttnA(1.0f, 0.0f, 0.0f);
        break;
    case TYPE_NONE:
        mpLightObj->Disable();
        mFlags.reset(FLAG_ENABLED);
        break;
    default:
        break;
    }
}

void CLight::setPos(const ml::CVec3* pos) {
    mPos = *pos;
    mpLightObj->InitLightPos(mPos.x, mPos.y, mPos.z);
}

// A directional light has a position only: it is moved far away along the direction.
inline void CLight::updateDir() {
    switch (mType) {
    case TYPE_DIRECTIONAL:
        mPos = mDir * 1000000.0f;
        mpLightObj->InitLightPos(mPos.x, mPos.y, mPos.z);
        break;
    case TYPE_SPECULAR:
        mpLightObj->InitSpecularDir(mDir.x, mDir.y, mDir.z);
        break;
    case TYPE_SPOT:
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

void CLight::setEnable(int enable) {
    if (enable)
        mFlags.set(FLAG_ENABLED);
    else
        mFlags.reset(FLAG_ENABLED);

    if (mFlags.test(FLAG_ENABLED))
        mpLightObj->Enable();
    else
        mpLightObj->Disable();
}

void CLight::initSpot(f32 cutoff, GXSpotFn spotFn) {
    mpLightObj->InitLightSpot(cutoff, spotFn);
}

void CLight::scaleColor(f32 intensity) {
    mIntensity = intensity;
    mpLightObj->InitLightColor(getScaledColor(mIntensity));
}

void CLight::initDistAttn(f32 refDist, f32 refBright, GXDistAttnFn fn) {
    mpLightObj->InitLightDistAttn(refDist, refBright, fn);
}

// The light as seen through `mtx`.
void CLight::initGXLight(GXLightObj* pOut, const Mtx mtx) {
    ml::CVec3 v;
    *pOut = *(GXLightObj*)*mpLightObj;

    switch (mType) {
    case TYPE_SPOT:
        nw4r::math::VEC3TransformNormal(v, (const nw4r::math::MTX34*)mtx, mDir);
        v.normalizeSub();
        GXInitLightDir(pOut, v.x, v.y, v.z);
    case TYPE_DIRECTIONAL:
    case TYPE_POINT:
        PSMTXMultVec(mtx, mPos, v);
        GXInitLightPos(pOut, v.x, v.y, v.z);
        break;
    case TYPE_SPECULAR:
        nw4r::math::VEC3TransformNormal(v, (const nw4r::math::MTX34*)mtx, mPos);
        v.normalizeSub();
        GXInitSpecularDir(pOut, v.x, v.y, v.z);
        break;
    }
}
