// The lights of a model (see CScnEnvLgtData.hpp).

#include <types.h>
#include "monolib/scn/ScnColi.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "monolib/scn/CScnEnvLgtData.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include <nw4r/g3d/g3d_state.h>

inline void CScnEnvLgtData::initLights() {
    for (u32 i = 0; i < 8; i++) {
        mLightObjs[i].Clear();
        mLightObjs[i].Disable();
        mLights[i].setObj(&mLightObjs[i]);
    }
    mColor.x = 0.0f;
    mColor.y = 0.0f;
    mColor.z = 0.0f;
    mAmbient.x = 0.0f;
    mAmbient.y = 0.0f;
    mAmbient.z = 0.0f;
    mPrevAmbient.x = 0.0f;
    mPrevAmbient.y = 0.0f;
    mPrevAmbient.z = 0.0f;
    mLightCount = 0;
}

CScnEnvLgtData::CScnEnvLgtData() {
    mGroundPos.x = 0.0f;
    mGroundPos.y = 0.0f;
    mGroundPos.z = 0.0f;
    mGroundColor.x = 0.5f;
    mGroundColor.y = 0.5f;
    mGroundColor.z = 0.5f;
    mAmbient.x = 0.5f;
    mAmbient.y = 0.5f;
    mAmbient.z = 0.5f;
    mTint.x = 0.5f;
    mTint.y = 0.5f;
    mTint.z = 0.5f;
    mPrevRate = 0.0f;
    mIndoorRate = 0.0f;
    mIndoorAmbientScale = 1.0f;
    mOutdoorAmbientScale = 1.0f;
    mIndoorLightScale = 1.0f;
    mOutdoorLightScale = 1.0f;
    mFlags.clear();
    initLights();
}

CScnEnvLgtData::~CScnEnvLgtData() {}

// Takes only the lights that are on, without gaps.
CScnEnvLgtData& CScnEnvLgtData::operator=(const CScnEnvLgtData& rhs) {
    if (this != &rhs) {
        for (int i = 0; i < 8; i++) {
            mLightObjs[i].Disable();
        }
        const CLight* src = rhs.mLights;
        CLight* dst = mLights;
        const nw4r::g3d::LightObj* obj = rhs.mLightObjs;
        int count = 0;
        for (int i = 0; i < 8; i++, obj++, src++) {
            if (obj->IsEnable()) {
                dst->copyFrom(src);
                dst++;
                count++;
            }
        }
        mLightCount = count;
        mFlags = rhs.mFlags;
        mIndoorRate = rhs.mIndoorRate;
        mTint = rhs.mTint;
        mColor = rhs.mColor;
        applyScales();
    }
    return *this;
}

void CScnEnvLgtData::clearLights() {
    for (u32 i = 0; i < 8; i++) {
        mLightObjs[i].Clear();
        mLightObjs[i].Disable();
    }
    mColor.x = 0.0f;
    mColor.y = 0.0f;
    mColor.z = 0.0f;
    mAmbient.x = 0.0f;
    mAmbient.y = 0.0f;
    mAmbient.z = 0.0f;
    mLightCount = 0;
}

// Called after the lights have changed.
void CScnEnvLgtData::onUpdate() {}

// Passes the lights to the drawing state, and the fog that belongs to them.
void CScnEnvLgtData::load() {
    nw4r::g3d::G3DState::Invalidate(nw4r::g3d::G3DState::INVALIDATE_LIGHT);
    nw4r::g3d::AmbLightObj amb;
    amb.r = 255.0f * mColor.x;
    amb.g = 255.0f * mColor.y;
    amb.b = 255.0f * mColor.z;
    nw4r::g3d::G3DState::SetAmbLightObj(amb, 0);
    for (int i = 0; i < 8; i++) {
        nw4r::g3d::G3DState::SetLightObj(mLightObjs[i], i);
    }
    if (isFlag(FLAG_NO_FOG)) {
        CScn::getCurrentScene()->mLgtCtrl->useNoFog();
    } else if (mIndoorRate != 0.0f && mIndoorRate != 1.0f) {
        CScn::getCurrentScene()->mLgtCtrl->blendFogs(mIndoorRate);
    } else if (isFlag(FLAG_INDOOR)) {
        CScn::getCurrentScene()->mLgtCtrl->useIndoorFog();
    } else {
        CScn::getCurrentScene()->mLgtCtrl->useOutdoorFog();
    }
}

// Looks at the ground up to `depth` below `pos`, and moves the tint and the indoor rate towards
// what is found there.
void CScnEnvLgtData::updateGround(const ml::CVec3* pos, int visible, f32 depth, int enabled) {
    bool indoor;
    if (!enabled || !isFlag(FLAG_GROUND)) {
        mFlags.reset(FLAG_NO_FOG | FLAG_GROUND_KNOWN | FLAG_STARTED | FLAG_TINT_CHANGED | FLAG_INDOOR);
        mTint.x = 0.5f;
        mTint.y = 0.5f;
        mTint.z = 0.5f;
        mGroundColor.x = 0.5f;
        mGroundColor.y = 0.5f;
        mGroundColor.z = 0.5f;
        mIndoorRate = 0.0f;
        return;
    }
    if (isFlag(FLAG_NO_GROUND)) {
        mFlags.reset(FLAG_NO_FOG | FLAG_GROUND_KNOWN | FLAG_INDOOR);
        mGroundColor.x = 0.5f;
        mGroundColor.y = 0.5f;
        mGroundColor.z = 0.5f;
        mIndoorRate = 0.0f;
    } else {
        if (isFlag(FLAG_FORCE_OUTDOOR | FLAG_FORCE_INDOOR)) {
            indoor = isFlag(FLAG_FORCE_OUTDOOR) == 0;
            mGroundColor.x = 0.5f;
            mGroundColor.y = 0.5f;
            mGroundColor.z = 0.5f;
            mFlags.reset(FLAG_GROUND_KNOWN);
        } else {
            int cast = 1;
            if (isFlag(FLAG_GROUND_KNOWN)) {
                nw4r::math::VEC3 d = *(const nw4r::math::VEC3*)&mGroundPos - *(const nw4r::math::VEC3*)pos;
                if (((const ml::CVec3*)&d)->lenSq() <= 0.05f * 0.05f) {
                    indoor = isFlag(FLAG_INDOOR);
                    cast = 0;
                } else {
                    mFlags.reset(FLAG_GROUND_KNOWN);
                }
            }
            if (cast) {
                ml::CVec3 top = *pos + ml::CVec3(0.0f, 1.0f, 0.0f);
                if (ScnColi_QueryGroundColor(&mGroundColor, &top, SCN_COLI_SKIP_ALL | SCN_COLI_CLIMB, 0, -depth, 0.0f)) {
                    indoor = ScnColi_IsIndoor();
                    if (mGroundColor.x == 0.0f && mGroundColor.y == 0.0f && mGroundColor.z == 0.0f) {
                        mGroundColor.x = 0.5f;
                        mGroundColor.y = 0.5f;
                        mGroundColor.z = 0.5f;
                    }
                    if (ScnColi_AnyHitHasFlag(SCN_COLI_NO_FOG)) {
                        mFlags.set(FLAG_NO_FOG);
                    } else {
                        mFlags.reset(FLAG_NO_FOG);
                    }
                    mFlags.set(FLAG_GROUND_KNOWN);
                    mGroundPos = *pos;
                } else {
                    indoor = CScn::getCurrentScene()->mLgtCtrl->isIndoor();
                    mGroundColor = mTint;
                    mFlags.reset(FLAG_GROUND_KNOWN);
                }
            }
        }
        if (indoor) {
            if (!isFlag(FLAG_INDOOR)) {
                mPrevRate = 1.0f;
                mPrevAmbient.x = mAmbient.x;
                mPrevAmbient.y = mAmbient.y;
                mPrevAmbient.z = mAmbient.z;
            }
            mFlags.set(FLAG_INDOOR);
        } else {
            if (isFlag(FLAG_INDOOR)) {
                mPrevRate = 1.0f;
                mPrevAmbient.x = mAmbient.x;
                mPrevAmbient.y = mAmbient.y;
                mPrevAmbient.z = mAmbient.z;
            }
            mFlags.reset(FLAG_INDOOR);
        }
    }
    if (isFlag(FLAG_STARTED) && visible) {
        mTint.x = 0.2f * (mGroundColor.x - mTint.x) + mTint.x;
        mTint.y = 0.2f * (mGroundColor.y - mTint.y) + mTint.y;
        mTint.z = 0.2f * (mGroundColor.z - mTint.z) + mTint.z;
        if (isFlag(FLAG_INDOOR)) {
            mIndoorRate += 0.05f;
            if (mIndoorRate > 1.0f) {
                mIndoorRate = 1.0f;
            }
        } else {
            mIndoorRate -= 0.05f;
            if (mIndoorRate < 0.0f) {
                mIndoorRate = 0.0f;
            }
        }
    } else {
        mPrevRate = 0.0f;
        if (isFlag(FLAG_INDOOR)) {
            mIndoorRate = 1.0f;
        } else {
            mIndoorRate = 0.0f;
        }
        mTint = mGroundColor;
        if (visible) {
            mFlags.set(FLAG_STARTED);
        } else {
            mFlags.reset(FLAG_STARTED);
        }
    }
    mFlags.set(FLAG_TINT_CHANGED);
}

void CScnEnvLgtData::updateColor() {
    if (isFlag(FLAG_TINT_CHANGED)) {
        f32 s = 1.0f - mPrevRate;
        f32 t = mPrevRate;
        mColor.x = 2.0f * mTint.x * (mPrevAmbient.x * t + mAmbient.x * s);
        mColor.y = 2.0f * mTint.y * (mPrevAmbient.y * t + mAmbient.y * s);
        mColor.z = 2.0f * mTint.z * (mPrevAmbient.z * t + mAmbient.z * s);
        if (mColor.x > 1.0f) {
            mColor.x = 1.0f;
        }
        if (mColor.y > 1.0f) {
            mColor.y = 1.0f;
        }
        if (mColor.z > 1.0f) {
            mColor.z = 1.0f;
        }
        mPrevRate -= 0.1f;
        if (mPrevRate < 0.0f) {
            mPrevRate = 0.0f;
        }
        mFlags.reset(FLAG_TINT_CHANGED);
    } else {
        mColor.x = mAmbient.x;
        mColor.y = mAmbient.y;
        mColor.z = mAmbient.z;
        mIndoorRate = 0.0f;
    }
}

// Limit and lowest value of the tint, for the outdoors and for the indoors; see scaleTint.
f32 sLightTintCurve[4] = { 0.6f, 0.2f, 0.3f, 0.1f };
u32 sLightTintCurveIdx;

// Below the first value of the curve the tint is the second one; from there it rises to 1.
static inline f32 scaleTint(f32 x) {
    if (x <= 1.0f) {
        f32* curve = &sLightTintCurve[sLightTintCurveIdx];
        if (x <= curve[0]) {
            x = curve[1];
        } else {
            x = (1.0f - curve[1]) * ((x - curve[0]) / (1.0f - curve[0])) + curve[1];
        }
    }
    return x;
}

static inline void ScnEnvLgt_Saturate(f32& v) {
    if (v > 1.0f) {
        v = 1.0f;
    }
}

void CScnEnvLgtData::applyScales() {
    f32 scale;
    f32 intensity;
    if (isFlag(FLAG_INDOOR)) {
        scale = mIndoorAmbientScale;
        intensity = mIndoorLightScale;
        sLightTintCurveIdx = 2;
    } else {
        scale = mOutdoorAmbientScale;
        intensity = mOutdoorLightScale;
        sLightTintCurveIdx = 0;
    }
    mColor.x *= scale;
    mColor.y *= scale;
    mColor.z *= scale;

    ml::CCol4 color(1.0f, 1.0f, 1.0f, 1.0f);
    CLight* light = mLights;
    for (int i = 0; i < 8; i++, light++) {
        if (!light->isEnabled()) {
            break;
        }
        if (light->mType == CLight::TYPE_DIRECTIONAL) {
            f32 r = scaleTint(2.0f * mTint.x);
            color.r = intensity * (r * light->mColor.r);
            f32 g = scaleTint(2.0f * mTint.y);
            color.g = intensity * (g * light->mColor.g);
            f32 b = scaleTint(2.0f * mTint.z);
            color.b = intensity * (b * light->mColor.b);
            ScnEnvLgt_Saturate(color.r);
            ScnEnvLgt_Saturate(color.g);
            ScnEnvLgt_Saturate(color.b);
            light->setColor(&color);
        }
    }
}

void CScnEnvLgtData::forceOutdoor(int enable) {
    if (enable != 0) {
        mFlags.reset(FLAG_FORCE_INDOOR);
        mFlags.set(FLAG_FORCE_OUTDOOR);
    } else {
        mFlags.reset(FLAG_FORCE_OUTDOOR);
    }
}

void CScnEnvLgtData::forceIndoor(int enable) {
    if (enable != 0) {
        mFlags.reset(FLAG_FORCE_OUTDOOR);
        mFlags.set(FLAG_FORCE_INDOOR);
    } else {
        mFlags.reset(FLAG_FORCE_INDOOR);
    }
}
