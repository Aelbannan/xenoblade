// monolib/src/scn/CScnEnvLgtCtrl.cpp
#include <types.h>
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmobj.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmtexpat.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_fog.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>
#include <revolution/MTX.h>
#include "monolib/math/CCol3.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include "libs/monolib/src/scn/CLightEnv.hpp"
#include <new>
#include "monolib/scn/ScnColi.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/scn/CScnBloomView.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"

CScnEnvLgtCtrl::CScnEnvLgtCtrl(CScnEnvLgtCtrlHeader* data, s32 lightCap) {
    const CScnEnvLgtElem* elem = data->mElems;
    mFlags = 0;
    mBuffer = nullptr;
    mLightStates = nullptr;
    mFogStates = nullptr;
    mAnimLights = nullptr;
    mSlots = nullptr;
    mOffBits = nullptr;
    mLightCtl = nullptr;
    mSpheres = nullptr;
    mFogCtl = nullptr;
    mFilterCtl = nullptr;
    mAnimCtl = nullptr;
    mWeatherRows = nullptr;
    mTime = 0;
    mResource = (const u8*)data;
    mWeatherArea = 0;
    mWeatherWeight = 0.0f;
    mWeatherStep = 1.0f;
    mAnimTime = 0.0f;
    mSpeed = 1.0f;
    mFadeLightId = -1;
    mModelSunColor = ml::CCol3::black;
    mPrevModelSunColor = ml::CCol3::black;
    mLightCap = lightCap;
    mFlags = 0;
    if (data->mFlags & CScnEnvLgtCtrlHeader::FLAG_KEEP) {
        mFlags |= FLAG_KEEP | FLAG_ANIM_HOLD;
    }
    if (data->mFlags & CScnEnvLgtCtrlHeader::FLAG_EXCLUSIVE) {
        mFlags |= FLAG_EXCLUSIVE;
    }
    if (data->mElemCount != 0) {
        // Work-buffer layout: the byte size of every part, and the total.
        int total = 0;
        int lightSize = 0;
        int prevLightSize = 0;
        int animLightSize = 0;
        int slotSize = 0;
        int fogSize = 0;
        int prevFogSize = 0;
        int filterSize = 0;
        int offBitSize = 0;
        for (u32 i = 0; i < data->mElemCount; i++, elem++) {
            if (elem->mType == CScnEnvLgtElem::TYPE_LIGHTS) {
                mLightCtl = getData<CScnEnvLgtLightCtl>(elem->mOffset);
                mLightKeys = getData<CScnEnvLgtLightKey>(mLightCtl->mKeyOffset);
                if (mLightCtl->mSphereNum != 0) {
                    mSpheres = getData<CScnEnvLgtSphere>(mLightCtl->mSphereOffset);
                    mSphereIds = getData<u16>(mLightCtl->mSphereIdOffset);
                }
                if (mLightCtl->mStateNum != 0) {
                    lightSize = mLightCtl->mStateNum * sizeof(CScnEnvLgtLightState);
                    total += lightSize;
                }
                if (mLightCtl->mFlags & CScnEnvLgtLightCtl::FLAG_PREV_STATES) {
                    prevLightSize = mLightCtl->mPrevStateNum * sizeof(CScnEnvLgtLightState);
                    total += prevLightSize;
                }
                if (mLightCtl->mFlags & CScnEnvLgtLightCtl::FLAG_ANIM_LIGHTS) {
                    animLightSize = mLightCtl->mAnimLightNum * sizeof(CScnEnvLgtAnimLight);
                    total += animLightSize;
                }
                if (!(data->mFlags & CScnEnvLgtCtrlHeader::FLAG_KEEP)) {
                    slotSize = 4 * sizeof(CScnEnvLgtSlot);
                    total += slotSize;
                }
                offBitSize = LIGHT_ID_NUM / 8;
                total += offBitSize;
            }
            if (elem->mType == CScnEnvLgtElem::TYPE_FOGS) {
                mFogCtl = getData<CScnEnvLgtFogCtl>(elem->mOffset);
                mFogKeys = getData<CScnEnvLgtFogKey>(mFogCtl->mKeyOffset);
                if (mFogCtl->mStateNum != 0) {
                    fogSize = mFogCtl->mStateNum * sizeof(CScnEnvLgtFogState);
                    total += fogSize;
                }
                if (mFogCtl->mFlags & CScnEnvLgtFogCtl::FLAG_PREV_STATES) {
                    prevFogSize = mFogCtl->mPrevStateNum * sizeof(CScnEnvLgtFogState);
                    total += prevFogSize;
                }
            }
            if (elem->mType == CScnEnvLgtElem::TYPE_ANIM) {
                mAnimCtl = getData<CScnEnvLgtAnimCtl>(elem->mOffset);
                mFlags |= FLAG_ANIM;
            }
            if (elem->mType == CScnEnvLgtElem::TYPE_FILTERS) {
                mFilterCtl = getData<CScnEnvLgtFilterCtl>(elem->mOffset);
                filterSize += mFilterCtl->mFilterNum * sizeof(CScnEnvLgtFilter);
                total += filterSize;
                if (mFilterCtl->mFlags & CScnEnvLgtFilterCtl::FLAG_BLEND) {
                    mFlags |= FLAG_BLEND;
                }
                if (mFilterCtl->mFlags & CScnEnvLgtFilterCtl::FLAG_SCENE_BLOOM) {
                    mFlags |= FLAG_SCENE_BLOOM;
                }
                if (mFilterCtl->mFlags & CScnEnvLgtFilterCtl::FLAG_BLOOM) {
                    mFlags |= FLAG_BLOOM;
                }
            }
            if (elem->mType == CScnEnvLgtElem::TYPE_WEATHER_ROWS) {
                mWeatherRows = getData<f32>(elem->mOffset);
            }
        }
        if (total != 0) {
            mBuffer = (u8*)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(), total, 0x20);
        }
        total = 0;
        if (lightSize != 0) {
            mLightStates = getWork<CScnEnvLgtLightState>(total);
            total += lightSize;
            for (u32 i = 0; i < mLightCtl->mStateNum; i++) {
                mLightStates[i].mFlags.clear();
            }
        }
        if (prevLightSize != 0) {
            mPrevLightStates = getWork<CScnEnvLgtLightState>(total);
            total += prevLightSize;
        }
        if (animLightSize != 0) {
            mAnimLights = getWork<CScnEnvLgtAnimLight>(total);
            total += animLightSize;
        }
        if (slotSize != 0) {
            mSlots = getWork<CScnEnvLgtSlot>(total);
            total += slotSize;
            for (int i = 0; i < 4; i++) {
                mSlots[i].mFlags = 0;
            }
        }
        if (fogSize != 0 || prevFogSize != 0) {
            mFogStates = getWork<CScnEnvLgtFogState>(total);
            for (u32 i = 0; i < mFogCtl->mStateNum; i++) {
                mFogStates[i].mFlags = 0;
            }
            mPrevFogStates = getWork<CScnEnvLgtFogState>(total + fogSize);
            for (u32 i = 0; i < mFogCtl->mPrevStateNum; i++) {
                mPrevFogStates[i].mFlags = 0;
            }
            total += fogSize + prevFogSize;
        }
        if (filterSize != 0) {
            mFilters = getWork<CScnEnvLgtFilter>(total);
            total += filterSize;
            const CScnEnvLgtFilterDesc* src = mFilterCtl->mFilters;
            for (u32 i = 0; i < mFilterCtl->mFilterNum; i++, src++) {
                mFilters[i].init(src, mResource);
            }
        }
        if (offBitSize != 0) {
            mOffBits = getWork<u32>(total);
            memset(mOffBits, 0, offBitSize);
        }
    }
    if (mLightCtl != nullptr && mOffBits != nullptr) {
        const CScnEnvLgtAmbient* ambient = getData<CScnEnvLgtAmbient>(mLightCtl->mAmbientOffset);
        for (u32 i = 0; i < mLightCtl->mAmbientNum; i++, ambient++) {
            if (ambient->mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(ambient->mLight.mId);
            }
        }
        const CScnEnvLgtDirLight* dirLight = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, dirLight++) {
            if (dirLight->mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(dirLight->mLight.mId);
            }
        }
        const CScnEnvLgtPointLight* pointLight = getData<CScnEnvLgtPointLight>(mLightCtl->mPointOffset);
        for (u32 i = 0; i < mLightCtl->mPointNum; i++, pointLight++) {
            if (pointLight->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(pointLight->mPoint.mLight.mId);
            }
        }
        const CScnEnvLgtSpotLight* spotLight = getData<CScnEnvLgtSpotLight>(mLightCtl->mSpotOffset);
        for (u32 i = 0; i < mLightCtl->mSpotNum; i++, spotLight++) {
            if (spotLight->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(spotLight->mPoint.mLight.mId);
            }
        }
    }
    mFlags |= FLAG_ACTIVE;
    for (int i = 0; i < 7; i++) {
        mWeights[i] = 1.0f;
    }
}

CScnEnvLgtCtrl::~CScnEnvLgtCtrl() {
    void* buffer = mBuffer;
    if (buffer != nullptr) {
        if (buffer != nullptr) {
            mtl::MemManager::deallocate(buffer);
            mBuffer = nullptr;
        }
    }
}

// Advances the running light fade, then updates the keys and the animation.
void CScnEnvLgtCtrl::advance(float step) {
    u32 flags = mFlags;
    if (flags & FLAG_ACTIVE) {
        f32 delta = mSpeed * step;
        if (flags & (FLAG_FADE_IN | FLAG_FADE_OUT)) {
            f32 newTime = mFadeTime + delta;
            f32 length = mFadeLength;
            mFadeTime = newTime;
            if (length <= newTime) {
                if (flags & FLAG_FADE_OUT) {
                    enableLight(mFadeLightId, 0);
                }
                mFadeLightId = -1;
                mFlags &= ~(FLAG_FADE_IN | FLAG_FADE_OUT);
            } else {
                if (flags & FLAG_FADE_OUT)
                    mFadeWeight = (length - newTime) / length;
                else
                    mFadeWeight = newTime / length;
            }
        }
        updateStates(delta);
        updateAnim(delta);
    }
}

// Slots with a time window follow the time of day: they fade in after the start and out before
// the end (the window may pass midnight). Point light slots move to `src`.
void CScnEnvLgtCtrl::updateSlots(const ml::CVec3* src) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == nullptr) return;
    for (int i = 0; i < 4; i++) {
        u16 flags = slot->mFlags;
        if (flags & CScnEnvLgtSlot::FLAG_USED) {
            if (flags & CScnEnvLgtSlot::FLAG_WINDOW) {
                int start = slot->mStart * 60;
                int end = slot->mEnd * 60;
                int fade = slot->mFade * 60;
                int inWindow = 0;
                f32 weight = 1.0f;
                if (start > end) {
                    if (start <= mTime) {
                        if (fade != 0 && start + fade > mTime) {
                            weight = 1.0f - (f32)(start + fade - mTime) / (f32)fade;
                        }
                        inWindow = 1;
                    } else {
                        if (end >= mTime) {
                            if (fade != 0 && end - fade < mTime) {
                                weight = (f32)(end - mTime) / (f32)fade;
                            }
                            inWindow = 1;
                        }
                    }
                } else {
                    if (start <= mTime && end >= mTime) {
                        if (fade != 0) {
                            if (start + fade > mTime) {
                                weight = 1.0f - (f32)(start + fade - mTime) / (f32)fade;
                            } else if (end - fade < mTime) {
                                weight = (f32)(end - mTime) / (f32)fade;
                            }
                        }
                        inWindow = 1;
                    }
                }
                if (inWindow) {
                    slot->mFlags |= CScnEnvLgtSlot::FLAG_IN_WINDOW;
                    slot->mColor = slot->mBaseColor * weight;
                } else {
                    slot->mFlags &= ~CScnEnvLgtSlot::FLAG_IN_WINDOW;
                }
            }
            if (slot->mFlags & CScnEnvLgtSlot::FLAG_POINT) {
                slot->mVec = *src;
            }
        }
        slot++;
    }
}

void CScnEnvLgtCtrl::exportAmbient(CLightEnv* env) {
    if (mLightCtl == nullptr)
        return;
    updateAmbient(env);
}

// Adds the lights around `pos` to the four slots of `env`.
void CScnEnvLgtCtrl::exportLights(CLightEnv* env, const ml::CVec3* pos) {
    if (mLightCtl == nullptr) return;
    mRadius = 0.0f;
    mPos = *pos;
    for (u32 i = 0; i < CLightEnv::SLOT_NUM; i++) {
        mLightNum = env->getSlotUsed(i);
        env->setSlotUsed(gatherLights(env->getSlotPtr(i), i, 0), i);
    }
}

// Sums the ambient lights of every layer into the slots of `env`.
void CScnEnvLgtCtrl::updateAmbient(CLightEnv* env) {
    mMapAmbient.set(0.0f, 0.0f, 0.0f, 0.0f);
    mIndoorAmbient.set(0.0f, 0.0f, 0.0f, 0.0f);
    if (mLightCtl->mAmbientNum == 0) return;
    for (u32 layer = 0; layer < CLightEnv::SLOT_NUM; layer++) {
        u32 bit = 1 << layer;
        const CScnEnvLgtAmbient* item = getData<CScnEnvLgtAmbient>(mLightCtl->mAmbientOffset);
        ml::CCol4 sum(0.0f, 0.0f, 0.0f, 1.0f);
        for (u32 j = 0; j < mLightCtl->mAmbientNum; j++, item++) {
            if (isLightOff(item->mLight.mId)) continue;
            if (!(item->mLight.mFlags & bit)) continue;
            if (item->mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
                sum += ml::CCol4(mAnimLights[item->mLight.mAnimIndex].mColor, 1.0f);
            } else if (item->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                const CScnEnvLgtLightState* row = &mLightStates[item->mLight.mStateIndex];
                f32 scale = row->mIntensity;
                sum += ml::CCol4(row->mColor * scale, 1.0f);
            } else {
                sum.r += item->mLight.mColor.r * item->mLight.mIntensity;
                sum.g += item->mLight.mColor.g * item->mLight.mIntensity;
                sum.b += item->mLight.mColor.b * item->mLight.mIntensity;
            }
        }
        sum.a = 1.0f;
        env->selectSlot(layer);
        env->blendSlotAmbient(&sum);
        env->resetSlotIndex();
        if (layer == CLightEnv::SLOT_MAP_AMBIENT) {
            mFlags |= FLAG_MAP_AMBIENT;
            mMapAmbient = sum;
        }
        if (layer == CLightEnv::SLOT_INDOOR) {
            mFlags |= FLAG_INDOOR_AMBIENT;
            mIndoorAmbient = sum;
        }
    }
}

// Sets `light` up from a directional light. Returns 0 when the light is off.
int CScnEnvLgtCtrl::setupDirLight(CLight* light, const CScnEnvLgtDirLight* row) {
    u16 id = row->mLight.mId;
    if (isLightOff(id)) {
        return 0;
    }
    ml::CCol4 out;
    if (row->mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
        CScnEnvLgtAnimLight* anim = &mAnimLights[row->mLight.mAnimIndex];
        light->setType(CLight::TYPE_DIRECTIONAL);
        if (row->mLight.mId == mFadeLightId) {
            ml::CCol4 col;
            ml::CCol3 faded = anim->mColor * mFadeWeight;
            col.set(faded.r, faded.g, faded.b, 1.0f);
            light->setColor(&col);
        } else {
            ml::CCol4 col;
            col.r = anim->mColor.r;
            col.g = anim->mColor.g;
            col.b = anim->mColor.b;
            col.a = 1.0f;
            light->setColor(&col);
        }
        light->setDir(&anim->mDir);
        light->setEnable(1);
        return 1;
    }
    f32 scale;
    if (row->mLight.mId == mFadeLightId) {
        scale = mFadeWeight;
    } else {
        scale = 1.0f;
    }
    if (getLightColor(&out, &row->mLight, scale)) {
        out.a = 1.0f;
        light->setType(CLight::TYPE_DIRECTIONAL);
        light->setColor(&out);
        light->setDir(&static_cast<const ml::CVec3&>(row->mDir));
        light->setEnable(1);
        return 1;
    }
    return 0;
}

// Sets `light` up from a point light. Returns 0 when the light is off.
int CScnEnvLgtCtrl::setupPointLight(CLight* light, const CScnEnvLgtPointLight* row, float intensity) {
    u16 id = row->mPoint.mLight.mId;
    if (isLightOff(id)) {
        return 0;
    }
    if (id == mFadeLightId) {
        intensity *= mFadeWeight;
    }
    ml::CCol4 out;
    if (row->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
        CScnEnvLgtAnimLight* anim = &mAnimLights[row->mPoint.mLight.mAnimIndex];
        light->setType(CLight::TYPE_POINT);
        ml::CCol4 col;
        ml::CCol3 scaled = anim->mColor * intensity;
        col.set(scaled.r, scaled.g, scaled.b, 1.0f);
        light->setColor(&col);
        light->setPos(&anim->mPos);
        light->initDistAttn(anim->getAttnRef(), anim->getAttnRefBright(), anim->mAttnFn);
        light->setEnable(1);
        return 1;
    }
    if (getLightColor(&out, &row->mPoint.mLight, intensity)) {
        out.a = 1.0f;
        light->setType(CLight::TYPE_POINT);
        light->setColor(&out);
        light->setPos(&static_cast<const ml::CVec3&>(row->mPoint.mPos));
        light->initDistAttn(row->mAttnRef, row->mAttnRefBright, row->mAttnFn);
        light->setEnable(1);
        return 1;
    }
    return 0;
}

// Sets `light` up from a spot light. Returns 0 when the light is off.
int CScnEnvLgtCtrl::setupSpotLight(CLight* light, const CScnEnvLgtSpotLight* row, float intensity) {
    u16 id = row->mPoint.mLight.mId;
    if (isLightOff(id)) {
        return 0;
    }
    if (id == mFadeLightId) {
        intensity *= mFadeWeight;
    }
    ml::CCol4 out;
    if (row->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
        CScnEnvLgtAnimLight* anim = &mAnimLights[row->mPoint.mLight.mAnimIndex];
        light->setType(CLight::TYPE_SPOT);
        ml::CCol4 col;
        ml::CCol3 scaled = anim->mColor * intensity;
        col.set(scaled.r, scaled.g, scaled.b, 1.0f);
        light->setColor(&col);
        light->setPos(&anim->mPos);
        light->setDir(&anim->mDir);
        light->initDistAttn(anim->getAttnRef(), anim->getAttnRefBright(), anim->mAttnFn);
        light->initSpot(anim->mCutoff, anim->mSpotFn);
        light->setEnable(1);
        return 1;
    }
    if (getLightColor(&out, &row->mPoint.mLight, intensity)) {
        out.a = 1.0f;
        light->setType(CLight::TYPE_SPOT);
        light->setColor(&out);
        light->setPos(&static_cast<const ml::CVec3&>(row->mPoint.mPos));
        light->setDir(&static_cast<const ml::CVec3&>(row->mDir));
        light->initDistAttn(row->mAttnRef, row->mAttnRefBright, row->mAttnFn);
        light->initSpot(row->mCutoff, row->mSpotFn);
        light->setEnable(1);
        return 1;
    }
    return 0;
}

// Adds the two slots for models indoors or outdoors. Point light slots fade over the last tenth of their radius.
void CScnEnvLgtCtrl::gatherSlotLights(CLight* lights, int indoor) {
    CScnEnvLgtSlot* slot = &mSlots[indoor != 0 ? 2 : 0];
    for (int i = 0; i < 2; i++, slot++) {
        if (!(slot->mFlags & CScnEnvLgtSlot::FLAG_USED)) continue;
        CLight& light = lights[mLightNum];
        CLight* lightPtr = &light;
        if ((slot->mFlags & CScnEnvLgtSlot::FLAG_WINDOW) && !(slot->mFlags & CScnEnvLgtSlot::FLAG_IN_WINDOW)) continue;
        if (slot->mFlags & CScnEnvLgtSlot::FLAG_POINT) {
            ml::CVec3 diff;
            diff.sub(mPos, slot->mVec);
            f32 d2 = diff.lenSq();
            f32 slotRadius = slot->mRadius;
            f32 radius = mRadius + slotRadius;
            if (!(radius * radius >= d2)) continue;
            lightPtr->setType(CLight::TYPE_POINT);
            lightPtr->setPos(&slot->mVec);
            lightPtr->initDistAttn(14.0f, 0.4f, GX_DA_OFF);
            f32 inner = 0.9f * radius;
            if (inner * inner < d2) {
                f32 t = (radius - ml::math::sqrt(d2)) / (radius - inner);
                lightPtr->setColor(&ml::CCol4(slot->mColor * t, 1.0f));
            } else {
                lightPtr->setColor(&ml::CCol4(slot->mColor, 1.0f));
            }
        } else {
            lightPtr->setType(CLight::TYPE_DIRECTIONAL);
            lightPtr->setDir(&slot->mVec);
            lightPtr->setColor(&ml::CCol4(slot->mColor, 1.0f));
        }
        mLightPriority[mLightNum] = 0.0f;
        lightPtr->setEnable(1);
        mLightNum++;
    }
}

// Colour of a light times its intensity. Lights with keys take the current state; returns 0 when
// that is off.
int CScnEnvLgtCtrl::getLightColor(ml::CCol4* out, const CScnEnvLgtLight* light, float intensity) {
    if (light->mFlags & CScnEnvLgtLight::FLAG_KEYS) {
        CScnEnvLgtLightState* state = &mLightStates[light->mStateIndex];
        if (state->mFlags.test(CScnEnvLgtLightState::FLAG_OFF)) return 0;
        if (mFlags & FLAG_MODEL_COLOR && state->mFlags.test(CScnEnvLgtLightState::FLAG_MODEL_COLOR)) {
            ml::CCol3 scaled = mModelSunColor * (intensity * state->mIntensity);
            out->set(scaled.r, scaled.g, scaled.b, 1.0f);
            mFlags |= FLAG_MODEL_COLOR;
        } else {
            ml::CCol3 scaled = state->mColor * (intensity * state->mIntensity);
            out->set(scaled.r, scaled.g, scaled.b, 1.0f);
        }
    } else {
        f32 scale = light->mIntensity * intensity;
        f32 r = light->mColor.r * scale;
        f32 g = light->mColor.g * scale;
        f32 b = light->mColor.b * scale;
        out->r = r;
        out->g = g;
        out->b = b;
    }
    return 1;
}

inline void CScnEnvLgtCtrl::updateFilters() {
    int weather = 0;
    if (mFlags & FLAG_WEATHER) {
        weather = mWeatherArea + 1;
    }
    for (u32 i = 0; i < mFilterCtl->mFilterNum; i++) {
        mFilters[i].updateValues(mTime, weather, mWeatherWeight);
    }
}

// Updates the states of all lights, fogs and filters for the current time and weather.
void CScnEnvLgtCtrl::updateStates(float step) {
    if (mLightCtl != nullptr) {
        const CScnEnvLgtAmbient* ambient = getData<CScnEnvLgtAmbient>(mLightCtl->mAmbientOffset);
        for (u32 i = 0; i < mLightCtl->mAmbientNum; i++, ambient++) {
            if (ambient->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                updateLightState(&ambient->mLight);
            }
        }
        const CScnEnvLgtDirLight* dir = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, dir++) {
            if (dir->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                updateLightState(&dir->mLight);
            }
        }
        const CScnEnvLgtPointLight* point = getData<CScnEnvLgtPointLight>(mLightCtl->mPointOffset);
        for (u32 i = 0; i < mLightCtl->mPointNum; i++, point++) {
            if (point->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                updateLightState(&point->mPoint.mLight);
            }
        }
        const CScnEnvLgtSpotLight* spot = getData<CScnEnvLgtSpotLight>(mLightCtl->mSpotOffset);
        for (u32 i = 0; i < mLightCtl->mSpotNum; i++, spot++) {
            if (spot->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                updateLightState(&spot->mPoint.mLight);
            }
        }
    }
    if (mFogCtl != nullptr) {
        const CScnEnvLgtFog* fog = getData<CScnEnvLgtFog>(mFogCtl->mFogOffset);
        int count = mFogCtl->mFogNum;
        for (int k = 0; k < count; k++, fog++) {
            updateFogState(fog);
        }
    }
    if (mFilterCtl != nullptr) {
        updateFilters();
    }
    mWeatherWeight += step * mWeatherStep;
    if (mWeatherWeight > 1.0f) {
        mWeatherWeight = 1.0f;
    }
    mFlags |= FLAG_UPDATED;
}

// Advances the animation, which loops or holds its last frame, and applies it.
void CScnEnvLgtCtrl::updateAnim(float f) {
    u32 flags = mFlags;
    if (!(flags & FLAG_ANIM)) return;
    f = mAnimTime + f;
    mAnimTime = f;
    f32 limit = mAnimCtl->mLength;
    if (limit < f) {
        if (flags & FLAG_ANIM_HOLD) {
            mAnimTime = limit;
        } else {
            mAnimTime = 0.0f;
        }
    }
    CScnEnvLgtAnim anim;
    anim.init(mResource, mAnimCtl, mAnimTime, mLightStates);
    if (mLightCtl != nullptr && mAnimLights != nullptr) {
        anim.animateLights(mLightCtl, mAnimLights);
    }
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != nullptr && (ctl->mFlags & CScnEnvLgtFilterCtl::FLAG_ANIMATED)) {
        for (u32 i = 0; i < mFilterCtl->mFilterNum; i++) {
            anim.animateFilter(&mFilters[i]);
        }
    }
}

// State of a light at the current time: blends from the previous key to the current one, then from
// the state before the weather changed to the one of the new weather.
void CScnEnvLgtCtrl::updateLightState(const CScnEnvLgtLight* light) {
    const CScnEnvLgtLightKey* cur = nullptr;
    const CScnEnvLgtLightKey* prev = nullptr;
    int row = 0;
    int count = light->mKeyNum;
    const CScnEnvLgtLightKey* key = &mLightKeys[light->mKeyStart];
    for (int i = 0; i < count; i++, key++) {
        if (key->mTime * 60 > mTime) {
            break;
        }
        prev = cur;
        cur = key;
        row = i + 1;
    }
    CScnEnvLgtLightState* dst = &mLightStates[light->mStateIndex];
    dst->mFlags.reset(CScnEnvLgtLightState::FLAG_OFF | CScnEnvLgtLightState::FLAG_MODEL_COLOR);
    f32 intensity;
    f32 t = 0.0f;
    f32 u = t;
    ml::CCol3 color;
    ml::CCol3 modelColor;
    if (cur != nullptr) {
        int fade = cur->mFade;
        int fadeEnd = (cur->mTime + fade) * 60;
        if (fadeEnd > mTime) {
            t = (f32)(fadeEnd - mTime) / (f32)(fade * 60);
            u = 1.0f - t;
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            color *= u;
            intensity = cur->mIntensity * u;
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_SUN) && row == 1) {
                // At its first key the sun shines grey on models outdoors.
                dst->mFlags.set(CScnEnvLgtLightState::FLAG_MODEL_COLOR);
                modelColor.r = modelColor.g = modelColor.b = (1.0f / 3.0f) * (color.r + color.g + color.b);
                if (prev != nullptr) {
                    modelColor.r += prev->mColor.r * t;
                    modelColor.g += prev->mColor.g * t;
                    modelColor.b += prev->mColor.b * t;
                } else {
                    modelColor.r += light->mColor.r * t;
                    modelColor.g += light->mColor.g * t;
                    modelColor.b += light->mColor.b * t;
                }
            }
            if (prev != nullptr) {
                color.r += prev->mColor.r * t;
                color.g += prev->mColor.g * t;
                color.b += prev->mColor.b * t;
                intensity += prev->mIntensity * t;
            } else {
                color.r += light->mColor.r * t;
                color.g += light->mColor.g * t;
                color.b += light->mColor.b * t;
                intensity += light->mIntensity * t;
            }
        } else {
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            intensity = cur->mIntensity;
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_SUN) && row == 1) {
                dst->mFlags.set(CScnEnvLgtLightState::FLAG_MODEL_COLOR);
                modelColor.r = modelColor.g = modelColor.b = (1.0f / 3.0f) * (color.r + color.g + color.b);
            }
            if (cur->mFlags & CScnEnvLgtLightKey::FLAG_OFF) {
                dst->mFlags.set(CScnEnvLgtLightState::FLAG_OFF);
            }
        }
    } else {
        color.set(light->mColor.r, light->mColor.g, light->mColor.b);
        intensity = light->mIntensity;
        if (intensity == 0.0f) {
            dst->mFlags.set(CScnEnvLgtLightState::FLAG_OFF);
        }
    }
    if ((mFlags & (FLAG_WEATHER | FLAG_WEATHER_LIGHT)) && (light->mFlags & CScnEnvLgtLight::FLAG_WEATHER)) {
        int shown = 0;
        if (mFlags & FLAG_WEATHER) {
            int area = mWeatherArea;
            if (light->mFlags & (0x40000 << area)) {
                int n = 0;
                // The rows of the areas before this one come first.
                for (int k = 0; k < area; k++) {
                    if (area == k) {
                        break;
                    }
                    if (light->mFlags & (0x40000 << k)) {
                        n++;
                    }
                }
                n = n * 16u; // values per area: 4 rows of 4
                const f32* cell;
                const f32* rows = &mWeatherRows[light->mWeatherRow + n];
                cell = &rows[row * 4];
                color.set(cell);
                intensity = cell[3];
                if (t != 0.0f) {
                    cell = &rows[(row - 1) * 4];
                    color *= u;
                    intensity *= u;
                    color.r += cell[0] * t;
                    color.g += cell[1] * t;
                    color.b += cell[2] * t;
                    intensity += cell[3] * t;
                }
                mFlags |= FLAG_WEATHER_LIGHT;
                shown = 1;
            }
        }
        if (mWeatherWeight >= 1.0f) {
            if (!shown) {
                mFlags &= ~FLAG_WEATHER_LIGHT;
            }
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_MODEL_COLOR)) {
                mModelSunColor = color;
                dst->mFlags.reset(CScnEnvLgtLightState::FLAG_MODEL_COLOR);
            }
        } else {
            f32 w = mWeatherWeight;
            f32 rem = 1.0f - w;
            const CScnEnvLgtLightState* old = &mPrevLightStates[light->mPrevStateIndex];
            f32 oldIntensity = old->mIntensity;
            intensity *= w;
            intensity += rem * oldIntensity;
            color *= w;
            color += old->mColor * rem;
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_MODEL_COLOR)) {
                if (mFlags & FLAG_WEATHER) {
                    modelColor = color * w;
                } else {
                    modelColor *= w;
                }
                modelColor += mPrevModelSunColor * rem;
            }
        }
    }
    dst->mColor = color;
    dst->mIntensity = intensity;
    if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_MODEL_COLOR)) {
        mModelSunColor = modelColor;
    }
}

// State of a fog at the current time, as in updateLightState.
void CScnEnvLgtCtrl::updateFogState(const CScnEnvLgtFog* fog) {
    const CScnEnvLgtFogKey* cur = nullptr;
    const CScnEnvLgtFogKey* prev = nullptr;
    int row = 0;
    const CScnEnvLgtFogKey* key = &mFogKeys[fog->mKeyStart];
    int count = fog->mKeyNum;
    int i;
    for (i = 0; i < count; i++, key++) {
        if (key->mTime * 60 > mTime) {
            break;
        }
        prev = cur;
        cur = key;
        row = i + 1;
    }
    CScnEnvLgtFogState* dst = &mFogStates[fog->mStateIndex];
    f32 t = 0.0f;
    f32 u = t;
    ml::CCol3 color;
    f32 start;
    f32 end;
    if (cur != nullptr) {
        int fade = cur->mFade;
        int fadeEnd = (cur->mTime + fade) * 60;
        if (fadeEnd > mTime) {
            t = (f32)(fadeEnd - mTime) / (f32)(fade * 60);
            u = 1.0f - t;
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            start = cur->mStart * u;
            end = cur->mEnd * u;
            color *= u;
            if (prev != nullptr) {
                color.r += prev->mColor.r * t;
                color.g += prev->mColor.g * t;
                color.b += prev->mColor.b * t;
                start += prev->mStart * t;
                end += prev->mEnd * t;
            } else {
                color.r += fog->mColor.r * t;
                color.g += fog->mColor.g * t;
                color.b += fog->mColor.b * t;
                start += fog->mStart * t;
                end += fog->mEnd * t;
            }
        } else {
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            start = cur->mStart;
            end = cur->mEnd;
        }
    } else {
        color.set(fog->mColor.r, fog->mColor.g, fog->mColor.b);
        start = fog->mStart;
        end = fog->mEnd;
    }
    u32 flags = mFlags;
    if ((flags & (FLAG_WEATHER | FLAG_WEATHER_FOG)) && (fog->mFlags & CScnEnvLgtFog::FLAG_WEATHER)) {
        int area;
        int shown = 0;
        if (flags & FLAG_WEATHER) {
            area = mWeatherArea;
            if (fog->mFlags & (2 << area)) {
                int n = 0;
                // The rows of the areas before this one come first.
                for (int k = 0; k < area; k++) {
                    if (area == k) {
                        break;
                    }
                    if (fog->mFlags & (2 << k)) {
                        n++;
                    }
                }
                n = n * 20u; // values per area: 4 rows of 5
                blendWeatherFog(&color.r, &start, &end, t, u, fog->mWeatherRow + n, row);
                mFlags |= FLAG_WEATHER_FOG;
                shown = 1;
            }
        }
        f32 w = mWeatherWeight;
        if (w >= 1.0f) {
            if (!shown) {
                mFlags &= ~FLAG_WEATHER_FOG;
            }
        } else {
            f32 rem = 1.0f - w;
            CScnEnvLgtFogState* old = &mPrevFogStates[fog->mPrevStateIndex];
            color.r *= w;
            color.g *= w;
            color.b *= w;
            start *= w;
            end *= w;
            ml::CCol3 oldPart = old->mColor * rem;
            color.r += oldPart.r;
            color.g += oldPart.g;
            color.b += oldPart.b;
            start += rem * old->mStart;
            end += rem * old->mEnd;
        }
    }
    dst->mColor = color;
    dst->mStart = start;
    dst->mEnd = end;
}

// Values of a fog for the weather of an area, blended with the row before.
void CScnEnvLgtCtrl::blendWeatherFog(f32* color, f32* start, f32* end,
                   f32 prevWeight, f32 weight, u32 firstRow, u32 rowIdx) {
    f32 zero = 0.0f;
    const f32* row = mWeatherRows + firstRow + rowIdx * 5;
    f32 x = row[0];
    f32 y;
    f32 z;
    z = row[2];
    y = row[1];
    color[1] = y;
    color[0] = x;
    color[2] = z;
    start[0] = row[3];
    end[0] = row[4];
    if (zero == prevWeight) return;
    const f32* prev = mWeatherRows + firstRow + (rowIdx - 1) * 5;
    start[0] *= weight;
    end[0] *= weight;
    color[0] *= weight;
    color[1] *= weight;
    color[2] *= weight;
    color[0] += prev[0] * prevWeight;
    color[1] += prev[1] * prevWeight;
    color[2] += prev[2] * prevWeight;
    start[0] += prev[3] * prevWeight;
    end[0] += prev[4] * prevWeight;
}

// Gives the fog states to the scene fogs and reads back the fogs indoors and outdoors, in grey when
// `monochrome` is set.
void CScnEnvLgtCtrl::importFogs(nw4r::g3d::ScnRoot* root, u32 monochrome) {
    if (mFogCtl == nullptr) return;
    const CScnEnvLgtFog* ent = getData<CScnEnvLgtFog>(mFogCtl->mFogOffset);
    int count = mFogCtl->mFogNum;
    for (int i = 0; i < count; i++, ent++) {
        nw4r::g3d::Fog fog = root->GetFog(ent->mFogId);
        CScnEnvLgtFogState* state = &mFogStates[ent->mStateIndex];
        fog.SetFogColor(state->mColor);
        f32 end = state->mEnd;
        f32 start = state->mStart;
        fog.SetZ(start, end);
        if (!(state->mFlags & CScnEnvLgtFogState::FLAG_TYPE_SAVED)) {
            GXFogType type;
            fog.GetFog(&type, nullptr, nullptr, nullptr, nullptr, nullptr);
            state->mFogType = type;
            state->mFlags |= CScnEnvLgtFogState::FLAG_TYPE_SAVED;
        } else {
            fog.SetFogType(state->mFogType);
        }
    }
    if (mFogCtl->mFlags & CScnEnvLgtFogCtl::FLAG_FOGS) {
        nw4r::g3d::Fog indoorFog = root->GetFog(mFogCtl->mFogId);
        indoorFog.GetFog(&mFogs.mType[FOG_INDOOR], &mFogs.mStart[FOG_INDOOR], &mFogs.mEnd[FOG_INDOOR],
                         nullptr, nullptr, &mFogs.mColor[FOG_INDOOR]);
        nw4r::g3d::Fog outdoorFog = root->GetFog(0);
        outdoorFog.GetFog(&mFogs.mType[FOG_OUTDOOR], &mFogs.mStart[FOG_OUTDOOR], &mFogs.mEnd[FOG_OUTDOOR],
                          nullptr, nullptr, &mFogs.mColor[FOG_OUTDOOR]);
        if (monochrome != 0) {
            for (int i = 0; i < FOG_NUM; i++) {
                int lum = (int)(0.298912f * mFogs.mColor[i].r + 0.586611f * mFogs.mColor[i].g +
                                0.114477f * mFogs.mColor[i].b);
                if (lum > 255) lum = 255;
                mFogs.mColor[i].r = lum;
                mFogs.mColor[i].g = lum;
                mFogs.mColor[i].b = lum;
            }
        }
    }
}

bool CScnEnvLgtCtrl::getMapAmbient(ml::CCol4* out) const {
    if (mFlags & FLAG_MAP_AMBIENT) {
        *out = mMapAmbient;
        return true;
    }
    return false;
}

bool CScnEnvLgtCtrl::getIndoorAmbient(ml::CCol4* out) const {
    if (mFlags & FLAG_INDOOR_AMBIENT) {
        *out = mIndoorAmbient;
        return true;
    }
    return false;
}

// Ambient colour for a model, which stands indoors or outdoors.
void CScnEnvLgtCtrl::exportModelAmbient(CScnEnvLgtData* data) {
    if (data->isFlag(CScnEnvLgtData::FLAG_INDOOR)) {
        if (mFlags & FLAG_INDOOR_AMBIENT) {
            data->mAmbient.x = mIndoorAmbient.r;
            data->mAmbient.y = mIndoorAmbient.g;
            data->mAmbient.z = mIndoorAmbient.b;
        }
    } else if (mFlags & FLAG_MAP_AMBIENT) {
        data->mAmbient.x = mMapAmbient.r;
        data->mAmbient.y = mMapAmbient.g;
        data->mAmbient.z = mMapAmbient.b;
    }
}

// Adds the lights around `pos` to `data`, starting at light `index`. Returns the new number of lights.
u32 CScnEnvLgtCtrl::exportModelLights(CScnEnvLgtData* data, const ml::CVec3* pos, u32 index, float radius) {
    if (mLightCap <= (s32)index) {
        return mLightNum;
    }
    u32 count = index;
    mRadius = radius;
    mLightNum = index;
    mPos = *pos;
    if (data->isFlag(CScnEnvLgtData::FLAG_INDOOR)) {
        if (mLightCtl != nullptr) {
            if (mFlags & FLAG_INDOOR_SLOTS) {
                gatherSlotLights(data->mLights, 1);
            }
            count = gatherLights(&data->mLights[mLightNum], CLightEnv::SLOT_INDOOR, 1 << CLightEnv::SLOT_MODEL);
        }
    } else {
        if (mLightCtl != nullptr) {
            if (mFlags & FLAG_OUTDOOR_SLOTS) {
                gatherSlotLights(data->mLights, 0);
            }
            mFlags |= FLAG_MODEL_COLOR;
            count = gatherLights(&data->mLights[mLightNum], CLightEnv::SLOT_MODEL, 1 << CLightEnv::SLOT_MODEL);
            mFlags &= ~FLAG_MODEL_COLOR;
        }
    }
    return count;
}

void CScnEnvLgtCtrl::loadIndoorFog(nw4r::g3d::ScnRoot* root) {
    const CScnEnvLgtFogCtl* ctl = mFogCtl;
    if (ctl != nullptr && (ctl->mFlags & CScnEnvLgtFogCtl::FLAG_FOGS)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        fog.SetFogType(mFogs.mType[FOG_INDOOR]);
        fog.SetFogColor(mFogs.mColor[FOG_INDOOR]);
        fog.SetZ(mFogs.mStart[FOG_INDOOR], mFogs.mEnd[FOG_INDOOR]);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

void CScnEnvLgtCtrl::loadOutdoorFog(nw4r::g3d::ScnRoot* root) {
    const CScnEnvLgtFogCtl* ctl = mFogCtl;
    if (ctl != nullptr && (ctl->mFlags & CScnEnvLgtFogCtl::FLAG_FOGS)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        fog.SetFogType(mFogs.mType[FOG_OUTDOOR]);
        fog.SetFogColor(mFogs.mColor[FOG_OUTDOOR]);
        fog.SetZ(mFogs.mStart[FOG_OUTDOOR], mFogs.mEnd[FOG_OUTDOOR]);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// Blends the fogs: 1 gives the one indoors, 0 the one outdoors.
void CScnEnvLgtCtrl::loadBlendedFog(nw4r::g3d::ScnRoot* root, float indoorRate) {
    if (mFogCtl != nullptr && (mFogCtl->mFlags & CScnEnvLgtFogCtl::FLAG_FOGS)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        if (indoorRate <= 0.0f) {
            fog.SetFogType(mFogs.mType[FOG_INDOOR]);
        } else {
            fog.SetFogType(mFogs.mType[FOG_OUTDOOR]);
        }
        f32 outdoorRate = 1.0f - indoorRate;
        f32 r = mFogs.mColor[FOG_INDOOR].r * indoorRate + mFogs.mColor[FOG_OUTDOOR].r * outdoorRate;
        f32 g = mFogs.mColor[FOG_INDOOR].g * indoorRate + mFogs.mColor[FOG_OUTDOOR].g * outdoorRate;
        f32 b = mFogs.mColor[FOG_INDOOR].b * indoorRate + mFogs.mColor[FOG_OUTDOOR].b * outdoorRate;
        if (r > 255.0f) r = 255.0f;
        if (g > 255.0f) g = 255.0f;
        if (b > 255.0f) b = 255.0f;
        GXColor col = {0, 0, 0, 255};
        col.r = (u8)r;
        col.g = (u8)g;
        col.b = (u8)b;
        fog.SetFogColor(col);
        f32 start = mFogs.mStart[FOG_INDOOR] * indoorRate + mFogs.mStart[FOG_OUTDOOR] * outdoorRate;
        f32 end = mFogs.mEnd[FOG_INDOOR] * indoorRate + mFogs.mEnd[FOG_OUTDOOR] * outdoorRate;
        fog.SetZ(start, end);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// Applies the first blend filter to `blend`. Returns 0 when there is none.
int CScnEnvLgtCtrl::applyBlend(CScnBlend* blend, int indoor) {
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != nullptr && (mFlags & FLAG_BLEND)) {
        u32 count = ctl->mFilterNum;
        for (u32 i = 0; i < count; i++) {
            if (mFilters[i].mType == CScnEnvLgtFilter::TYPE_BLEND) {
                if (mFilters[i].applyBlend(blend, indoor)) {
                    blend->mFlags.set(CScnFilter::FLAG_DRAW);
                } else {
                    blend->mFlags.reset(CScnFilter::FLAG_DRAW);
                }
                return 1;
            }
        }
    }
    return 0;
}

// Applies the first scene bloom filter to `view`. Returns 0 when there is none.
int CScnEnvLgtCtrl::applySceneBloom(CScnBloomView* view, int indoor) {
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != nullptr && (mFlags & FLAG_SCENE_BLOOM)) {
        u32 count = ctl->mFilterNum;
        for (u32 i = 0; i < count; i++) {
            if (mFilters[i].mType == CScnEnvLgtFilter::TYPE_SCENE_BLOOM) {
                if (mFilters[i].applyBloom(view, indoor)) {
                    view->mFlags |= CScnBloomView::FLAG_ON;
                } else {
                    view->mFlags &= ~CScnBloomView::FLAG_ON;
                }
                return 1;
            }
        }
    }
    return 0;
}

// Applies the first bloom filter to `bloom`. Returns 0 when there is none.
int CScnEnvLgtCtrl::applyBloom(CScnBloom* bloom, int indoor) {
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != nullptr && (mFlags & FLAG_BLOOM)) {
        u32 count = ctl->mFilterNum;
        for (u32 i = 0; i < count; i++) {
            if (mFilters[i].mType == CScnEnvLgtFilter::TYPE_BLOOM) {
                if (mFilters[i].applyBloom(bloom, indoor)) {
                    bloom->mFlags.set(CScnFilter::FLAG_DRAW);
                } else {
                    bloom->mFlags.reset(CScnFilter::FLAG_DRAW);
                }
                return 1;
            }
        }
    }
    return 0;
}

// Changes to the weather of an area (0 or 1), or back to the normal one, over `frames` frames.
void CScnEnvLgtCtrl::setWeather(int enable, int area, float frames) {
    if (enable != 0) {
        if (area >= 2) area = 1;
        u32 flags = mFlags;
        if (flags & FLAG_UPDATED) {
            if (flags & FLAG_WEATHER) {
                if (area != mWeatherArea) {
                    saveStates();
                }
            } else {
                saveStates();
            }
        } else {
            mWeatherWeight = 1.0f;
        }
        mWeatherArea = area;
        mFlags |= FLAG_WEATHER;
    } else {
        u32 flags = mFlags;
        if (flags & FLAG_UPDATED) {
            if (flags & FLAG_WEATHER) {
                saveStates();
            }
        } else {
            mWeatherWeight = 1.0f;
        }
        mFlags &= ~FLAG_WEATHER;
    }
    f32 zero = 0.0f;
    if (frames != zero) {
        mWeatherStep = 1.0f / frames;
    } else {
        mWeatherWeight = 1.0f;
        mWeatherStep = 1.0f;
    }
}

void CScnEnvLgtCtrl::enableLight(int id, int enable) {
    u32* offBits = mOffBits;
    if (offBits == nullptr) return;
    if (id >= LIGHT_ID_NUM) return;
    if (enable != 0) {
        offBits[id >> 5] &= ~(1u << (id & 31));
    } else {
        offBits[id >> 5] |= (1u << (id & 31));
    }
}

// Fades a light in or out over `frames` frames.
void CScnEnvLgtCtrl::fadeLight(int id, int fadeIn, float frames) {
    if (mFlags & FLAG_FADE_OUT) {
        enableLight(mFadeLightId, 0);
    }
    mFlags &= ~(FLAG_FADE_IN | FLAG_FADE_OUT);
    if (frames <= 0.0f) {
        enableLight(id, fadeIn);
        mFadeLightId = -1;
    } else {
        mFadeLightId = id;
        enableLight((s16)id, 1);
        mFadeTime = 0.0f;
        mFadeLength = frames;
        mFadeWeight = 0.0f;
        if (fadeIn != 0) {
            mFlags |= FLAG_FADE_IN;
        } else {
            mFlags |= FLAG_FADE_OUT;
        }
    }
}

void CScnEnvLgtCtrl::getActiveFog(u32* out) {
    const CScnEnvLgtFogCtl* ctl = mFogCtl;
    if (ctl == nullptr) return;
    if (!(ctl->mFlags & CScnEnvLgtFogCtl::FLAG_FOGS)) return;
    *out = ctl->mFogId;
}

void CScnEnvLgtCtrl::enableSlots(int enable, int indoor) {
    if (mSlots == nullptr) return;
    if (indoor != 0) {
        if (enable != 0)
            mFlags |= FLAG_INDOOR_SLOTS;
        else
            mFlags &= ~FLAG_INDOOR_SLOTS;
    } else {
        if (enable != 0)
            mFlags |= FLAG_OUTDOOR_SLOTS;
        else
            mFlags &= ~FLAG_OUTDOOR_SLOTS;
    }
}

// Makes a slot a directional light.
void CScnEnvLgtCtrl::setDirectionalSlot(int indoor, int index, const ml::CVec3* dir, const ml::CCol3* color) {
    if (mSlots == nullptr) return;
    if (index > 1) index = 0;
    index += indoor != 0 ? 2 : 0;
    mSlots[index].mColor = *color;
    mSlots[index].mVec = *dir;
    mSlots[index].mFlags |= CScnEnvLgtSlot::FLAG_USED;
    mSlots[index].mFlags &= ~CScnEnvLgtSlot::FLAG_POINT;
}

// Makes a slot a point light; updateSlots gives it its position.
void CScnEnvLgtCtrl::setPointSlot(int indoor, int index, const ml::CCol3* color, float radius) {
    if (mSlots == nullptr) return;
    if (index > 1) index = 0;
    index += indoor != 0 ? 2 : 0;
    mSlots[index].mColor = *color;
    mSlots[index].mBaseColor = *color;
    mSlots[index].mVec = ml::CVec3(0.0f, 0.0f, 0.0f);
    mSlots[index].mRadius = radius;
    mSlots[index].mFlags |= CScnEnvLgtSlot::FLAG_USED;
    mSlots[index].mFlags |= CScnEnvLgtSlot::FLAG_POINT;
}

void CScnEnvLgtCtrl::clearSlot(int indoor, int index) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == nullptr) return;
    if (index > 1) index = 0;
    index += indoor != 0 ? 2 : 0;
    slot[index].mFlags &= ~CScnEnvLgtSlot::FLAG_USED;
}

// Limits a slot to a part of the day, given in hours and minutes.
void CScnEnvLgtCtrl::setSlotWindow(int indoor, int index, int startHour, int startMinute, int endHour, int endMinute,
                                   int fadeMinutes) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == nullptr) return;
    if (index > 1) index = 0;
    index += indoor != 0 ? 2 : 0;
    CScnEnvLgtSlot* cur = &slot[index];
    cur->mFlags |= CScnEnvLgtSlot::FLAG_WINDOW;
    cur->mStart = (u16)(startMinute + startHour * 60);
    cur->mEnd = (u16)(endMinute + endHour * 60);
    cur->mFade = (u16)fadeMinutes;
}

void CScnEnvLgtCtrl::clearSlotWindow(int indoor, int index) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == nullptr) return;
    if (index > 1) index = 0;
    index += indoor != 0 ? 2 : 0;
    slot[index].mFlags &= ~CScnEnvLgtSlot::FLAG_WINDOW;
}

// Marks the first directional light with keys as the sun.
void CScnEnvLgtCtrl::pickSunLight(int enable) {
    if (mLightCtl == nullptr) return;
    if (enable != 0) {
        const CScnEnvLgtDirLight* light = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, light++) {
            if (light->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                mLightStates[light->mLight.mStateIndex].mFlags.set(CScnEnvLgtLightState::FLAG_SUN);
                return;
            }
        }
    } else {
        const CScnEnvLgtDirLight* light = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, light++) {
            if (light->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                mLightStates[light->mLight.mStateIndex].mFlags.reset(CScnEnvLgtLightState::FLAG_SUN);
                return;
            }
        }
    }
}

// Saves the current states as the start of a change of the weather.
void CScnEnvLgtCtrl::saveStates() {
    const CScnEnvLgtLightState* src;
    CScnEnvLgtLightState* dst;
    if (mLightCtl != nullptr) {
        const CScnEnvLgtAmbient* ambient = getData<CScnEnvLgtAmbient>(mLightCtl->mAmbientOffset);
        for (u32 i = 0; i < mLightCtl->mAmbientNum; i++, ambient++) {
            if (ambient->mLight.mFlags & CScnEnvLgtLight::FLAG_WEATHER) {
                dst = &mPrevLightStates[ambient->mLight.mPrevStateIndex];
                src = &mLightStates[ambient->mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_SUN)) {
                    mPrevModelSunColor = mModelSunColor;
                }
            }
        }
        const CScnEnvLgtDirLight* dirLight = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, dirLight++) {
            if (dirLight->mLight.mFlags & CScnEnvLgtLight::FLAG_WEATHER) {
                dst = &mPrevLightStates[dirLight->mLight.mPrevStateIndex];
                src = &mLightStates[dirLight->mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_SUN)) {
                    mPrevModelSunColor = mModelSunColor;
                }
            }
        }
        const CScnEnvLgtPointLight* pointLight = getData<CScnEnvLgtPointLight>(mLightCtl->mPointOffset);
        for (u32 i = 0; i < mLightCtl->mPointNum; i++, pointLight++) {
            if (pointLight->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_WEATHER) {
                dst = &mPrevLightStates[pointLight->mPoint.mLight.mPrevStateIndex];
                src = &mLightStates[pointLight->mPoint.mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_SUN)) {
                    mPrevModelSunColor = mModelSunColor;
                }
            }
        }
        const CScnEnvLgtSpotLight* spotLight = getData<CScnEnvLgtSpotLight>(mLightCtl->mSpotOffset);
        for (u32 i = 0; i < mLightCtl->mSpotNum; i++, spotLight++) {
            if (spotLight->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_WEATHER) {
                dst = &mPrevLightStates[spotLight->mPoint.mLight.mPrevStateIndex];
                src = &mLightStates[spotLight->mPoint.mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_SUN)) {
                    mPrevModelSunColor = mModelSunColor;
                }
            }
        }
    }
    if (mFogCtl != nullptr) {
        const CScnEnvLgtFog* fog = getData<CScnEnvLgtFog>(mFogCtl->mFogOffset);
        int count = mFogCtl->mFogNum;
        for (int i = 0; i < count; i++, fog++) {
            if (fog->mFlags & CScnEnvLgtFog::FLAG_WEATHER) {
                CScnEnvLgtFogState* dst = &mPrevFogStates[fog->mPrevStateIndex];
                CScnEnvLgtFogState* src = &mFogStates[fog->mStateIndex];
                *dst = *src;
            }
        }
    }
    if (mFilterCtl != nullptr) {
        for (u32 i = 0; i < mFilterCtl->mFilterNum; i++) {
            mFilters[i].saveValues();
        }
    }
    mWeatherWeight = 0.0f;
}

// Sets the lights of a layer up, directional lights first; point and spot lights also when
// `otherLayers` are all their layers.
u32 CScnEnvLgtCtrl::gatherLights(CLight* light, u32 layer, u32 otherLayers) {
    mOtherLayers = otherLayers;
    mLayerBit = 1 << layer;
    const CScnEnvLgtDirLight* dirLight = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
    for (u32 i = 0; i < mLightCtl->mDirNum; i++, dirLight++) {
        int id = dirLight->mLight.mId;
        if (isLightOff(id)) continue;
        if (!(dirLight->mLight.mFlags & mLayerBit)) continue;
        if (setupDirLight(light, dirLight)) {
            mLightPriority[mLightNum] = 0.0f;
            light++;
            mLightNum++;
            if (mLightCap <= mLightNum) {
                return mLightNum;
            }
        }
    }
    const CScnEnvLgtSphere* sphere = mSpheres;
    if (sphere != nullptr) {
        mFirstSphereLight = mLightNum;
        gatherSphereLights(sphere);
        const CScnEnvLgtPointLight* points = getPointLights();
        const CScnEnvLgtSpotLight* spots = getSpotLights();
        for (int i = mFirstSphereLight; i < mLightNum; i++) {
            if (mLightIsSpot[i] != 0) {
                const CScnEnvLgtSpotLight* row = &spots[mLightRow[i]];
                f32 d2 = mLightDistSq[i];
                f32 scale = 1.0f;
                f32 inner = mRadius + row->mPoint.mInnerRadius;
                if (inner * inner < d2) {
                    f32 dist = nw4r::math::FSqrt(d2);
                    scale = (row->mPoint.mOuterRadius + mRadius - dist) /
                            (row->mPoint.mOuterRadius - row->mPoint.mInnerRadius);
                }
                if (setupSpotLight(light, row, scale)) light++;
            } else {
                const CScnEnvLgtPointLight* row = &points[mLightRow[i]];
                f32 d2 = mLightDistSq[i];
                f32 scale = 1.0f;
                f32 inner = mRadius + row->mPoint.mInnerRadius;
                if (inner * inner < d2) {
                    f32 dist = nw4r::math::FSqrt(d2);
                    scale = (row->mPoint.mOuterRadius + mRadius - dist) /
                            (row->mPoint.mOuterRadius - row->mPoint.mInnerRadius);
                }
                if (setupPointLight(light, row, scale)) light++;
            }
        }
    }
    return mLightNum;
}

// Records the lights of a sphere that reach mPos, then of its child spheres. When the list is full
// a nearer light replaces the farthest one.
void CScnEnvLgtCtrl::gatherSphereLights(const CScnEnvLgtSphere* sphere) {
    if (sphere->mLightCount != 0) {
        const CScnEnvLgtSphereLight* ids = (const CScnEnvLgtSphereLight*)(mSphereIds + sphere->mLightStart);
        for (int i = 0; i < sphere->mLightCount; i++, ids++) {
            const CScnEnvLgtPosLight* row;
            if (ids->mIsSpot != 0) {
                row = &getSpotLights()[ids->mRow].mPoint;
            } else {
                row = &getPointLights()[ids->mRow].mPoint;
            }
            if (row->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                if (mLightStates[row->mLight.mStateIndex].mFlags.test(CScnEnvLgtLightState::FLAG_OFF)) continue;
            }
            if (row->mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
                if (mAnimLights[row->mLight.mAnimIndex].mFlags & CScnEnvLgtAnimLight::FLAG_OFF) continue;
            }
            if (!(row->mLight.mFlags & mLayerBit) && (row->mLight.mFlags & CScnEnvLgtLight::FLAG_LAYERS) != mOtherLayers) continue;
            ml::CVec3 diff;
            diff.sub(mPos, row->mPos);
            f32 d2 = diff.lenSq();
            f32 radius = mRadius + row->mOuterRadius;
            if (radius * radius >= d2) {
                f32 priority;
                if (row->mOuterRadius >= 100.0f) {
                    priority = 4.0f;
                } else {
                    priority = d2;
                }
                int slot;
                if (mLightNum < mLightCap) {
                    slot = mLightNum++;
                } else {
                    int found = 0;
                    for (int k = mFirstSphereLight; k < mLightCap; k++) {
                        if (mLightPriority[k] >= priority) {
                            if (!found || !(mLightPriority[slot] > mLightPriority[k])) {
                                found = 1;
                                slot = k;
                            }
                        }
                    }
                    if (!found) continue;
                }
                mLightRow[slot] = ids->mRow;
                mLightDistSq[slot] = d2;
                mLightPriority[slot] = priority;
                mLightIsSpot[slot] = ids->mIsSpot;
            }
        }
    }
    if (sphere->mChildCount == 0) return;
    const u16* childId = mSphereIds + sphere->mChildStart;
    for (int i = 0; i < sphere->mChildCount; i++, childId++) {
        const CScnEnvLgtSphere* child = &mSpheres[*childId];
        ml::CVec3 diff;
        diff.sub(mPos, child->mCenter);
        f32 d2 = diff.lenSq();
        f32 radius = mRadius + child->mRadius;
        if (radius * radius >= d2) {
            gatherSphereLights(child);
        }
    }
}

CScnEnvLgtCtrl* createEnvLgtCtrl(u32 handle, CScnEnvLgtCtrlHeader* data, s32 lightCap) {
    CScnEnvLgtCtrl* obj;
    if (data->mMagic == 'STGL') {
        obj = new ((mtl::ALLOC_HANDLE)handle) CScnEnvLgtCtrl(data, lightCap);
    } else {
        obj = nullptr;
    }
    return obj;
}

bool CScnEnvLgtCtrl::isExclusive() { return (mFlags & FLAG_EXCLUSIVE) != 0; }

bool CScnEnvLgtCtrl::isKept() {
    return (mFlags & FLAG_KEEP) != 0;
}

void CScnEnvLgtCtrl::setSuspended(int suspended) {
    if (suspended != 0) {
        mFlags |= FLAG_SUSPENDED;
    } else {
        mFlags &= ~FLAG_SUSPENDED;
    }
}

void CScnEnvLgtCtrl::setActive(int active) {
    if (active != 0) {
        mFlags |= FLAG_ACTIVE;
    } else {
        mFlags &= ~FLAG_ACTIVE;
    }
}

bool CScnEnvLgtCtrl::isRunning() {
    return (mFlags & FLAG_ACTIVE) && !(mFlags & FLAG_SUSPENDED);
}

void CScnEnvLgtCtrl::setTime(u32 val) { mTime = (s32)val; }

float CScnEnvLgtCtrl::getAnimLength() {
    const CScnEnvLgtAnimCtl* obj = mAnimCtl;
    if (obj != nullptr)
        return obj->mLength;
    return 0.0f;
}

float CScnEnvLgtCtrl::getAnimTime() { return mAnimTime; }

void CScnEnvLgtCtrl::setAnimTime(float val) { mAnimTime = val; }

float CScnEnvLgtCtrl::getAnimSpeed() { return mSpeed; }

void CScnEnvLgtCtrl::setAnimSpeed(float val) { mSpeed = val; }
