// monolib/src/scn/CScnEnvLgtCtrl.cpp
#include <harness_catalog.h>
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
#include "monolib/scn/code_804BD8E8.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/scn/CScnBloomView.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"

CScnEnvLgtCtrl::CScnEnvLgtCtrl(CScnEnvLgtCtrlHeader* data, s32 lightCap) {
    const CScnEnvLgtElem* elem = data->mElems;
    mFlags = 0;
    mBuffer = 0;
    mLightStates = 0;
    mFogStates = 0;
    mAnimLights = 0;
    mSlots = 0;
    mOffBits = 0;
    mLightCtl = 0;
    mSpheres = 0;
    mFogCtl = 0;
    mFilterCtl = 0;
    mAnimCtl = 0;
    mFlashRows = 0;
    mTime = 0;
    mResource = (const u8*)data;
    mFlashSlot = 0;
    mFlashWeight = 0.0f;
    mFlashStep = 1.0f;
    mAnimTime = 0.0f;
    mSpeed = 1.0f;
    mFadeLightId = -1;
    mFlashColor = ml::CCol3::black;
    mPrevFlashColor = ml::CCol3::black;
    mLightCap = lightCap;
    mFlags = 0;
    if (data->mFlags & 1) {
        mFlags |= FLAG_KEEP | FLAG_ANIM_HOLD;
    }
    if (data->mFlags & 2) {
        mFlags |= FLAG_EXCLUSIVE;
    }
    if (data->mElemCount != 0) {
        // Work-buffer layout: the byte size of every part, and the total.
        int total = 0;
        int itemSize = 0;
        int prevItemSize = 0;
        int rowSize = 0;
        int slotSize = 0;
        int fogRowSize = 0;
        int prevFogRowSize = 0;
        int typeEntrySize = 0;
        int offBitSize = 0;
        for (u32 i = 0; i < data->mElemCount; i++, elem++) {
            if (elem->mType == 1) {
                mLightCtl = getData<CScnEnvLgtLightCtl>(elem->mOffset);
                mLightKeys = getData<CScnEnvLgtLightKey>(mLightCtl->mKeyOffset);
                if (mLightCtl->mSphereNum != 0) {
                    mSpheres = getData<CScnEnvLgtSphere>(mLightCtl->mSphereOffset);
                    mSphereIds = getData<u16>(mLightCtl->mSphereIdOffset);
                }
                if (mLightCtl->mStateNum != 0) {
                    itemSize = mLightCtl->mStateNum * sizeof(CScnEnvLgtLightState);
                    total += itemSize;
                }
                if (mLightCtl->mFlags & 1) {
                    prevItemSize = mLightCtl->mPrevStateNum * sizeof(CScnEnvLgtLightState);
                    total += prevItemSize;
                }
                if (mLightCtl->mFlags & 2) {
                    rowSize = mLightCtl->mAnimLightNum * sizeof(CScnEnvLgtAnimLight);
                    total += rowSize;
                }
                if (!(data->mFlags & 1)) {
                    slotSize = 4 * sizeof(CScnEnvLgtSlot);
                    total += slotSize;
                }
                offBitSize = 0x28;
                total += offBitSize;
            }
            if (elem->mType == 2) {
                mFogCtl = getData<CScnEnvLgtFogCtl>(elem->mOffset);
                mFogKeys = getData<CScnEnvLgtFogKey>(mFogCtl->mKeyOffset);
                if (mFogCtl->mStateNum != 0) {
                    fogRowSize = mFogCtl->mStateNum * sizeof(CScnEnvLgtFogState);
                    total += fogRowSize;
                }
                if (mFogCtl->mFlags & 2) {
                    prevFogRowSize = mFogCtl->mPrevStateNum * sizeof(CScnEnvLgtFogState);
                    total += prevFogRowSize;
                }
            }
            if (elem->mType == 3) {
                mAnimCtl = getData<CScnEnvLgtAnimCtl>(elem->mOffset);
                mFlags |= FLAG_ANIM;
            }
            if (elem->mType == 5) {
                mFilterCtl = getData<CScnEnvLgtFilterCtl>(elem->mOffset);
                typeEntrySize += mFilterCtl->mFilterNum * sizeof(CScnEnvLgtFilter);
                total += typeEntrySize;
                if (mFilterCtl->mFlags & 1) {
                    mFlags |= FLAG_BLEND;
                }
                if (mFilterCtl->mFlags & 2) {
                    mFlags |= FLAG_SCENE_BLOOM;
                }
                if (mFilterCtl->mFlags & 4) {
                    mFlags |= FLAG_BLOOM;
                }
            }
            if (elem->mType == 6) {
                mFlashRows = getData<f32>(elem->mOffset);
            }
        }
        if (total != 0) {
            mBuffer = (u8*)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(), total, 0x20);
        }
        total = 0;
        if (itemSize != 0) {
            mLightStates = getWork<CScnEnvLgtLightState>(total);
            total += itemSize;
            for (u32 i = 0; i < mLightCtl->mStateNum; i++) {
                mLightStates[i].mFlags.clear();
            }
        }
        if (prevItemSize != 0) {
            mPrevLightStates = getWork<CScnEnvLgtLightState>(total);
            total += prevItemSize;
        }
        if (rowSize != 0) {
            mAnimLights = getWork<CScnEnvLgtAnimLight>(total);
            total += rowSize;
        }
        if (slotSize != 0) {
            mSlots = getWork<CScnEnvLgtSlot>(total);
            total += slotSize;
            for (int i = 0; i < 4; i++) {
                mSlots[i].mFlags = 0;
            }
        }
        if (fogRowSize != 0 || prevFogRowSize != 0) {
            mFogStates = getWork<CScnEnvLgtFogState>(total);
            for (u32 i = 0; i < mFogCtl->mStateNum; i++) {
                mFogStates[i].mFlags = 0;
            }
            mPrevFogStates = getWork<CScnEnvLgtFogState>(total + fogRowSize);
            for (u32 i = 0; i < mFogCtl->mPrevStateNum; i++) {
                mPrevFogStates[i].mFlags = 0;
            }
            total += fogRowSize + prevFogRowSize;
        }
        if (typeEntrySize != 0) {
            mFilters = getWork<CScnEnvLgtFilter>(total);
            total += typeEntrySize;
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
    if (mLightCtl != NULL && mOffBits != NULL) {
        const CScnEnvLgtAmbient* lightA = getData<CScnEnvLgtAmbient>(mLightCtl->mAmbientOffset);
        for (u32 i = 0; i < mLightCtl->mAmbientNum; i++, lightA++) {
            if (lightA->mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(lightA->mLight.mId);
            }
        }
        const CScnEnvLgtDirLight* lightB = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, lightB++) {
            if (lightB->mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(lightB->mLight.mId);
            }
        }
        const CScnEnvLgtPointLight* lightC = getData<CScnEnvLgtPointLight>(mLightCtl->mPointOffset);
        for (u32 i = 0; i < mLightCtl->mPointNum; i++, lightC++) {
            if (lightC->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(lightC->mPoint.mLight.mId);
            }
        }
        const CScnEnvLgtSpotLight* lightD = getData<CScnEnvLgtSpotLight>(mLightCtl->mSpotOffset);
        for (u32 i = 0; i < mLightCtl->mSpotNum; i++, lightD++) {
            if (lightD->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_START_OFF) {
                setLightOff(lightD->mPoint.mLight.mId);
            }
        }
    }
    mFlags |= FLAG_ACTIVE;
    for (int i = 0; i < 7; i++) {
        mFlashWeights[i] = 1.0f;
    }
}

CScnEnvLgtCtrl::~CScnEnvLgtCtrl() {
    void* cache = mBuffer;
    if (cache != 0) {
        if (cache != 0) {
            mtl::MemManager::deallocate(cache);
            mBuffer = 0;
        }
    }
}

// Advances the running light fade, then updates the keys and the animation.
void CScnEnvLgtCtrl::scnLgtFrameStep(float step) {
    u32 flags = mFlags;
    if (flags & FLAG_ACTIVE) {
        f32 delta = mSpeed * step;
        if (flags & (FLAG_FADE_IN | FLAG_FADE_OUT)) {
            f32 newTime = mFadeTime + delta;
            f32 length = mFadeLength;
            mFadeTime = newTime;
            if (length <= newTime) {
                if (flags & FLAG_FADE_OUT) {
                    scnLgtSetLightBit(mFadeLightId, 0);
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
void CScnEnvLgtCtrl::scnLgtBlendCurveSlots(const ml::CVec3* src) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == 0) return;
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

void CScnEnvLgtCtrl::scnLgtRebuildSlots(CLightEnv* env) {
    if (mLightCtl == 0)
        return;
    updateAmbient(env);
}

// Adds the lights around `pos` to the four slots of `env`.
void CScnEnvLgtCtrl::scnLgtApplyAmbColor(CLightEnv* env, const ml::CVec3* pos) {
    if (mLightCtl == 0) return;
    mRadius = 0.0f;
    mPos = *pos;
    for (u32 i = 0; i < 4; i++) {
        mLightNum = env->getSlotField(i);
        env->setSlotField(gatherLights(env->getSlotPtr(i), i, 0), i);
    }
}

// Sums the ambient lights of every layer into the slots of `env`.
void CScnEnvLgtCtrl::updateAmbient(CLightEnv* env) {
    mAmbient1.set(0.0f, 0.0f, 0.0f, 0.0f);
    mAmbient3.set(0.0f, 0.0f, 0.0f, 0.0f);
    if (mLightCtl->mAmbientNum == 0) return;
    for (u32 layer = 0; layer < 4; layer++) {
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
        if (layer == 1) {
            mFlags |= FLAG_AMBIENT1;
            mAmbient1 = sum;
        }
        if (layer == 3) {
            mFlags |= FLAG_AMBIENT3;
            mAmbient3 = sum;
        }
    }
}

// Sets `view` up from a directional light. Returns 0 when the light is off.
int CScnEnvLgtCtrl::setupDirLight(CLight* view, const CScnEnvLgtDirLight* ctl) {
    u16 index = ctl->mLight.mId;
    if (isLightOff(index)) {
        return 0;
    }
    ml::CCol4 out;
    if (ctl->mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
        CScnEnvLgtAnimLight* entry = &mAnimLights[ctl->mLight.mAnimIndex];
        view->setAttnMode(1);
        if (ctl->mLight.mId == mFadeLightId) {
            ml::CCol4 col;
            ml::CCol3 tmp = entry->mColor * mFadeWeight;
            col.set(tmp.r, tmp.g, tmp.b, 1.0f);
            view->setColor(&col);
        } else {
            ml::CCol4 col;
            col.r = entry->mColor.r;
            col.g = entry->mColor.g;
            col.b = entry->mColor.b;
            col.a = 1.0f;
            view->setColor(&col);
        }
        view->setDir(&entry->mDir);
        view->setEnable(1);
        return 1;
    }
    f32 scale;
    if (ctl->mLight.mId == mFadeLightId) {
        scale = mFadeWeight;
    } else {
        scale = 1.0f;
    }
    if (getLightColor(&out, &ctl->mLight, scale)) {
        out.a = 1.0f;
        view->setAttnMode(1);
        view->setColor(&out);
        view->setDir(&static_cast<const ml::CVec3&>(ctl->mDir));
        view->setEnable(1);
        return 1;
    }
    return 0;
}

// Sets `view` up from a point light. Returns 0 when the light is off.
int CScnEnvLgtCtrl::setupPointLight(CLight* view, const CScnEnvLgtPointLight* ctl, float intensity) {
    u16 index = ctl->mPoint.mLight.mId;
    if (isLightOff(index)) {
        return 0;
    }
    if (index == mFadeLightId) {
        intensity *= mFadeWeight;
    }
    ml::CCol4 out;
    if (ctl->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
        CScnEnvLgtAnimLight* entry = &mAnimLights[ctl->mPoint.mLight.mAnimIndex];
        view->setAttnMode(3);
        ml::CCol4 col;
        ml::CCol3 tmp = entry->mColor * intensity;
        col.set(tmp.r, tmp.g, tmp.b, 1.0f);
        view->setColor(&col);
        view->setPos(&entry->mPos);
        view->initDistAttn(entry->getAttnRef(), entry->getAttnRefBright(),
                             entry->mAttnFn);
        view->setEnable(1);
        return 1;
    }
    if (getLightColor(&out, &ctl->mPoint.mLight, intensity)) {
        out.a = 1.0f;
        view->setAttnMode(3);
        view->setColor(&out);
        view->setPos(&static_cast<const ml::CVec3&>(ctl->mPoint.mPos));
        view->initDistAttn(ctl->mAttnRef, ctl->mAttnRefBright, ctl->mAttnFn);
        view->setEnable(1);
        return 1;
    }
    return 0;
}

// Sets `view` up from a spot light. Returns 0 when the light is off.
int CScnEnvLgtCtrl::setupSpotLight(CLight* view, const CScnEnvLgtSpotLight* ctl, float intensity) {
    u16 index = ctl->mPoint.mLight.mId;
    if (isLightOff(index)) {
        return 0;
    }
    if (index == mFadeLightId) {
        intensity *= mFadeWeight;
    }
    ml::CCol4 out;
    if (ctl->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_ANIM) {
        CScnEnvLgtAnimLight* entry = &mAnimLights[ctl->mPoint.mLight.mAnimIndex];
        view->setAttnMode(4);
        ml::CCol4 col;
        ml::CCol3 tmp = entry->mColor * intensity;
        col.set(tmp.r, tmp.g, tmp.b, 1.0f);
        view->setColor(&col);
        view->setPos(&entry->mPos);
        view->setDir(&entry->mDir);
        view->initDistAttn(entry->getAttnRef(), entry->getAttnRefBright(),
                             entry->mAttnFn);
        view->initSpot(entry->mCutoff, entry->mSpotFn);
        view->setEnable(1);
        return 1;
    }
    if (getLightColor(&out, &ctl->mPoint.mLight, intensity)) {
        out.a = 1.0f;
        view->setAttnMode(4);
        view->setColor(&out);
        view->setPos(&static_cast<const ml::CVec3&>(ctl->mPoint.mPos));
        view->setDir(&static_cast<const ml::CVec3&>(ctl->mDir));
        view->initDistAttn(ctl->mAttnRef, ctl->mAttnRefBright, ctl->mAttnFn);
        view->initSpot(ctl->mCutoff, ctl->mSpotFn);
        view->setEnable(1);
        return 1;
    }
    return 0;
}

// Adds the two slots of the light group. Point light slots fade over the last tenth of their radius.
void CScnEnvLgtCtrl::gatherSlotLights(CLight* lights, int flag) {
    CScnEnvLgtSlot* slot = &mSlots[flag != 0 ? 2 : 0];
    for (int i = 0; i < 2; i++, slot++) {
        if (!(slot->mFlags & CScnEnvLgtSlot::FLAG_USED)) continue;
        CLight& light = lights[mLightNum];
        CLight* view = &light;
        if ((slot->mFlags & CScnEnvLgtSlot::FLAG_WINDOW) && !(slot->mFlags & CScnEnvLgtSlot::FLAG_IN_WINDOW)) continue;
        if (slot->mFlags & CScnEnvLgtSlot::FLAG_POINT) {
            ml::CVec3 diff;
            diff.sub(mPos, slot->mVec);
            f32 d2 = diff.lenSq();
            f32 slotRadius = slot->mRadius;
            f32 radius = mRadius + slotRadius;
            if (!(radius * radius >= d2)) continue;
            view->setAttnMode(3);
            view->setPos(&slot->mVec);
            view->initDistAttn(14.0f, 0.4f, GX_DA_OFF);
            f32 inner = 0.9f * radius;
            if (inner * inner < d2) {
                f32 t = (radius - ml::math::sqrt(d2)) / (radius - inner);
                view->setColor(&ml::CCol4(slot->mColor * t, 1.0f));
            } else {
                view->setColor(&ml::CCol4(slot->mColor, 1.0f));
            }
        } else {
            view->setAttnMode(1);
            view->setDir(&slot->mVec);
            view->setColor(&ml::CCol4(slot->mColor, 1.0f));
        }
        mLightPriority[mLightNum] = 0.0f;
        view->setEnable(1);
        mLightNum++;
    }
}

// Colour of a light times its intensity. Lights with keys take the current state; returns 0 when
// that is off.
int CScnEnvLgtCtrl::getLightColor(ml::CCol4* out, const CScnEnvLgtLight* ctl, float intensity) {
    if (ctl->mFlags & CScnEnvLgtLight::FLAG_KEYS) {
        CScnEnvLgtLightState* item = &mLightStates[ctl->mStateIndex];
        if (item->mFlags.test(CScnEnvLgtLightState::FLAG_OFF)) return 0;
        if (mFlags & FLAG_FLASH_COLOR && item->mFlags.test(CScnEnvLgtLightState::FLAG_FLASH_COLOR)) {
            ml::CCol3 tmp = mFlashColor * (intensity * item->mIntensity);
            out->set(tmp.r, tmp.g, tmp.b, 1.0f);
            mFlags |= FLAG_FLASH_COLOR;
        } else {
            ml::CCol3 tmp = item->mColor * (intensity * item->mIntensity);
            out->set(tmp.r, tmp.g, tmp.b, 1.0f);
        }
    } else {
        f32 scale = ctl->mIntensity * intensity;
        f32 r = ctl->mColor.r * scale;
        f32 g = ctl->mColor.g * scale;
        f32 b = ctl->mColor.b * scale;
        out->r = r;
        out->g = g;
        out->b = b;
    }
    return 1;
}

inline void CScnEnvLgtCtrl::updateFilters() {
    int slot = 0;
    if (mFlags & FLAG_FLASH) {
        slot = mFlashSlot + 1;
    }
    for (u32 i = 0; i < mFilterCtl->mFilterNum; i++) {
        mFilters[i].updateValues(mTime, slot, mFlashWeight);
    }
}

// Updates the states of all lights, fogs and filters for the current time, and the flash weight.
void CScnEnvLgtCtrl::updateStates(float f) {
    if (mLightCtl != NULL) {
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
    if (mFogCtl != NULL) {
        const CScnEnvLgtFog* q = getData<CScnEnvLgtFog>(mFogCtl->mFogOffset);
        int count = mFogCtl->mFogNum;
        for (int k = 0; k < count; k++, q++) {
            updateFogState(q);
        }
    }
    if (mFilterCtl != NULL) {
        updateFilters();
    }
    mFlashWeight += f * mFlashStep;
    if (mFlashWeight > 1.0f) {
        mFlashWeight = 1.0f;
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
    scnLgtInitAnim(&anim, mResource, mAnimCtl, mAnimTime, mLightStates);
    if (mLightCtl != 0 && mAnimLights != 0) {
        scnLgtAnimateLights(&anim, mLightCtl,
                      mAnimLights);
    }
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != 0 && (ctl->mFlags & 0x10)) {
        for (u32 i = 0; i < mFilterCtl->mFilterNum; i++) {
            scnLgtAnimateFilter(&anim, &mFilters[i]);
        }
    }
}

// State of a light at the current time: blends from the previous key to the current one, then to the
// colour of the flash slot.
void CScnEnvLgtCtrl::updateLightState(const CScnEnvLgtLight* item) {
    const CScnEnvLgtLightKey* cur = NULL;
    const CScnEnvLgtLightKey* prev = NULL;
    int row = 0;
    int count = item->mKeyNum;
    const CScnEnvLgtLightKey* key = &mLightKeys[item->mKeyStart];
    for (int i = 0; i < count; i++, key++) {
        if (key->mTime * 60 > mTime) {
            break;
        }
        prev = cur;
        cur = key;
        row = i + 1;
    }
    CScnEnvLgtLightState* dst = &mLightStates[item->mStateIndex];
    dst->mFlags.reset(CScnEnvLgtLightState::FLAG_OFF | CScnEnvLgtLightState::FLAG_FLASH_COLOR);
    f32 weight;
    f32 t = 0.0f;
    f32 u = t;
    ml::CCol3 color;
    ml::CCol3 flash;
    if (cur != NULL) {
        int fade = cur->mFade;
        int fadeEnd = (cur->mTime + fade) * 60;
        if (fadeEnd > mTime) {
            t = (f32)(fadeEnd - mTime) / (f32)(fade * 60);
            u = 1.0f - t;
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            color *= u;
            weight = cur->mIntensity * u;
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_CENTER) && row == 1) {
                // First key while a flash runs: the flash starts from the grey of the colour.
                dst->mFlags.set(CScnEnvLgtLightState::FLAG_FLASH_COLOR);
                flash.r = flash.g = flash.b = (1.0f / 3.0f) * (color.r + color.g + color.b);
                if (prev != NULL) {
                    flash.r += prev->mColor.r * t;
                    flash.g += prev->mColor.g * t;
                    flash.b += prev->mColor.b * t;
                } else {
                    flash.r += item->mColor.r * t;
                    flash.g += item->mColor.g * t;
                    flash.b += item->mColor.b * t;
                }
            }
            if (prev != NULL) {
                color.r += prev->mColor.r * t;
                color.g += prev->mColor.g * t;
                color.b += prev->mColor.b * t;
                weight += prev->mIntensity * t;
            } else {
                color.r += item->mColor.r * t;
                color.g += item->mColor.g * t;
                color.b += item->mColor.b * t;
                weight += item->mIntensity * t;
            }
        } else {
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            weight = cur->mIntensity;
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_CENTER) && row == 1) {
                dst->mFlags.set(CScnEnvLgtLightState::FLAG_FLASH_COLOR);
                flash.r = flash.g = flash.b = (1.0f / 3.0f) * (color.r + color.g + color.b);
            }
            if (cur->mFlags & CScnEnvLgtSlot::FLAG_USED) {
                dst->mFlags.set(CScnEnvLgtLightState::FLAG_OFF);
            }
        }
    } else {
        color.set(item->mColor.r, item->mColor.g, item->mColor.b);
        weight = item->mIntensity;
        if (weight == 0.0f) {
            dst->mFlags.set(CScnEnvLgtLightState::FLAG_OFF);
        }
    }
    if ((mFlags & (FLAG_FLASH | FLAG_FLASH_LIGHT)) && (item->mFlags & CScnEnvLgtLight::FLAG_FLASH)) {
        int blended = 0;
        if (mFlags & FLAG_FLASH) {
            int slot = mFlashSlot;
            if (item->mFlags & (0x40000 << slot)) {
                int n = 0;
                // Column = number of enabled slots below this one, as in updateFogState.
                for (int k = 0; k < slot; k++) {
                    if (slot == k) {
                        break;
                    }
                    if (item->mFlags & (0x40000 << k)) {
                        n++;
                    }
                }
                n = n * 16u; // words per slot: 4 rows of 4
                const f32* cell;
                const f32* rows = &mFlashRows[item->mFlashRow + n];
                cell = &rows[row * 4];
                color.set(cell);
                weight = cell[3];
                if (t != 0.0f) {
                    cell = &rows[(row - 1) * 4];
                    color *= u;
                    weight *= u;
                    color.r += cell[0] * t;
                    color.g += cell[1] * t;
                    color.b += cell[2] * t;
                    weight += cell[3] * t;
                }
                mFlags |= FLAG_FLASH_LIGHT;
                blended = 1;
            }
        }
        if (mFlashWeight >= 1.0f) {
            if (!blended) {
                mFlags &= ~FLAG_FLASH_LIGHT;
            }
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_FLASH_COLOR)) {
                mFlashColor = color;
                dst->mFlags.reset(CScnEnvLgtLightState::FLAG_FLASH_COLOR);
            }
        } else {
            f32 w = mFlashWeight;
            f32 rem = 1.0f - w;
            const CScnEnvLgtLightState* old = &mPrevLightStates[item->mPrevStateIndex];
            f32 oldWeight = old->mIntensity;
            weight *= w;
            weight += rem * oldWeight;
            color *= w;
            color += old->mColor * rem;
            if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_FLASH_COLOR)) {
                if (mFlags & FLAG_FLASH) {
                    flash = color * w;
                } else {
                    flash *= w;
                }
                flash += mPrevFlashColor * rem;
            }
        }
    }
    dst->mColor = color;
    dst->mIntensity = weight;
    if (dst->mFlags.test(CScnEnvLgtLightState::FLAG_FLASH_COLOR)) {
        mFlashColor = flash;
    }
}

// State of a fog at the current time, as in updateLightState.
void CScnEnvLgtCtrl::updateFogState(const CScnEnvLgtFog* ent) {
    const CScnEnvLgtFogKey* cur = NULL;
    const CScnEnvLgtFogKey* prev = NULL;
    int row = 0;
    const CScnEnvLgtFogKey* key = &mFogKeys[ent->mKeyStart];
    int count = ent->mKeyNum;
    int i;
    for (i = 0; i < count; i++, key++) {
        if (key->mTime * 60 > mTime) {
            break;
        }
        prev = cur;
        cur = key;
        row = i + 1;
    }
    CScnEnvLgtFogState* dst = &mFogStates[ent->mStateIndex];
    f32 t = 0.0f;
    f32 u = t;
    ml::CCol3 color;
    f32 start;
    f32 end;
    if (cur != NULL) {
        int fade = cur->mFade;
        int fadeEnd = (cur->mTime + fade) * 60;
        if (fadeEnd > mTime) {
            t = (f32)(fadeEnd - mTime) / (f32)(fade * 60);
            u = 1.0f - t;
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            start = cur->mStart * u;
            end = cur->mEnd * u;
            color *= u;
            if (prev != NULL) {
                color.r += prev->mColor.r * t;
                color.g += prev->mColor.g * t;
                color.b += prev->mColor.b * t;
                start += prev->mStart * t;
                end += prev->mEnd * t;
            } else {
                color.r += ent->mColor.r * t;
                color.g += ent->mColor.g * t;
                color.b += ent->mColor.b * t;
                start += ent->mStart * t;
                end += ent->mEnd * t;
            }
        } else {
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            start = cur->mStart;
            end = cur->mEnd;
        }
    } else {
        color.set(ent->mColor.r, ent->mColor.g, ent->mColor.b);
        start = ent->mStart;
        end = ent->mEnd;
    }
    u32 flags = mFlags;
    if ((flags & (FLAG_FLASH | FLAG_FLASH_FOG)) && (ent->mFlags & CScnEnvLgtFog::FLAG_FLASH)) {
        int slot;
        int blended = 0;
        if (flags & FLAG_FLASH) {
            slot = mFlashSlot;
            if (ent->mFlags & (2 << slot)) {
                int n = 0;
                // Column = number of enabled slots below this one.
                for (int k = 0; k < slot; k++) {
                    if (slot == k) {
                        break;
                    }
                    if (ent->mFlags & (2 << k)) {
                        n++;
                    }
                }
                n = n * 20u; // words per slot: 4 rows of 5
                blendFlashFog(&color.r, &start, &end, t, u, ent->mFlashRow + n, row);
                mFlags |= FLAG_FLASH_FOG;
                blended = 1;
            }
        }
        f32 w = mFlashWeight;
        if (w >= 1.0f) {
            if (!blended) {
                mFlags &= ~FLAG_FLASH_FOG;
            }
        } else {
            f32 rem = 1.0f - w;
            CScnEnvLgtFogState* old = &mPrevFogStates[ent->mPrevStateIndex];
            color.r *= w;
            color.g *= w;
            color.b *= w;
            start *= w;
            end *= w;
            ml::CCol3 tmp = old->mColor * rem;
            color.r += tmp.r;
            color.g += tmp.g;
            color.b += tmp.b;
            start += rem * old->mStart;
            end += rem * old->mEnd;
        }
    }
    dst->mColor = color;
    dst->mStart = start;
    dst->mEnd = end;
}

// Values of a fog for a flash slot, blended with the row before it.
void CScnEnvLgtCtrl::blendFlashFog(f32* out4, f32* out5, f32* out6,
                   f32 prevWeight, f32 scale, u32 col, u32 rowIdx) {
    f32 v = 0.0f;
    const f32* row = mFlashRows + col + rowIdx * 5;
    f32 x = row[0];
    f32 y;
    f32 z;
    z = row[2];
    y = row[1];
    out4[1] = y;
    out4[0] = x;
    out4[2] = z;
    out5[0] = row[3];
    out6[0] = row[4];
    if (v == prevWeight) return;
    const f32* prev = mFlashRows + col + (rowIdx - 1) * 5;
    out5[0] *= scale;
    out6[0] *= scale;
    out4[0] *= scale;
    out4[1] *= scale;
    out4[2] *= scale;
    out4[0] += prev[0] * prevWeight;
    out4[1] += prev[1] * prevWeight;
    out4[2] += prev[2] * prevWeight;
    out5[0] += prev[3] * prevWeight;
    out6[0] += prev[4] * prevWeight;
}

// Gives the fog states to the scene fogs and reads back the fogs of the two views, in grey when
// `flag` is set.
void CScnEnvLgtCtrl::scnLgtRefreshFogList(nw4r::g3d::ScnRoot* root, u32 flag) {
    if (mFogCtl == NULL) return;
    const CScnEnvLgtFog* ent = getData<CScnEnvLgtFog>(mFogCtl->mFogOffset);
    int count = mFogCtl->mFogNum;
    for (int i = 0; i < count; i++, ent++) {
        nw4r::g3d::Fog fog = root->GetFog(ent->mFogId);
        CScnEnvLgtFogState* row = &mFogStates[ent->mStateIndex];
        fog.SetFogColor(row->mColor);
        f32 end = row->mEnd;
        f32 start = row->mStart;
        fog.SetZ(start, end);
        if (!(row->mFlags & 1)) {
            GXFogType type;
            fog.GetFog(&type, NULL, NULL, NULL, NULL, NULL);
            row->mFogType = type;
            row->mFlags |= 1;
        } else {
            fog.SetFogType(row->mFogType);
        }
    }
    if (mFogCtl->mFlags & 1) {
        nw4r::g3d::Fog fogA = root->GetFog(mFogCtl->mFogId);
        fogA.GetFog(&mFog.mType[0], &mFog.mStart[0], &mFog.mEnd[0], NULL, NULL,
                    &mFog.mColor[0]);
        nw4r::g3d::Fog fogB = root->GetFog(0);
        fogB.GetFog(&mFog.mType[1], &mFog.mStart[1], &mFog.mEnd[1], NULL, NULL,
                    &mFog.mColor[1]);
        if (flag != 0) {
            for (int i = 0; i < 2; i++) {
                int lum = (int)(0.298912f * mFog.mColor[i].r + 0.586611f * mFog.mColor[i].g +
                                0.114477f * mFog.mColor[i].b);
                if (lum > 255) lum = 255;
                mFog.mColor[i].r = lum;
                mFog.mColor[i].g = lum;
                mFog.mColor[i].b = lum;
            }
        }
    }
}

bool CScnEnvLgtCtrl::scnLgtReadLightDataWords(ml::CCol4* out) const {
    if (mFlags & FLAG_AMBIENT1) {
        *out = mAmbient1;
        return true;
    }
    return false;
}

bool CScnEnvLgtCtrl::scnLgtReadLightDataRaw(ml::CCol4* out) const {
    if (mFlags & FLAG_AMBIENT3) {
        *out = mAmbient3;
        return true;
    }
    return false;
}

// Ambient colour of layer 3 or layer 1, by the group of `data`.
void CScnEnvLgtCtrl::scnLgtCopyAmbBase(CScnEnvLgtData* data) {
    if (data->isFlag(1)) {
        if (mFlags & FLAG_AMBIENT3) {
            data->mAmbColorBase[0] = mAmbient3.r;
            data->mAmbColorBase[1] = mAmbient3.g;
            data->mAmbColorBase[2] = mAmbient3.b;
        }
    } else if (mFlags & FLAG_AMBIENT1) {
        data->mAmbColorBase[0] = mAmbient1.r;
        data->mAmbColorBase[1] = mAmbient1.g;
        data->mAmbColorBase[2] = mAmbient1.b;
    }
}

// Adds the lights around `pos` to `data`, starting at light `index`. Returns the new number of lights.
u32 CScnEnvLgtCtrl::scnLgtRefreshSlot(CScnEnvLgtData* data, const ml::CVec3* pos, u32 index, float radiusBias) {
    if (mLightCap <= (s32)index) {
        return mLightNum;
    }
    u32 ret = index;
    mRadius = radiusBias;
    mLightNum = index;
    mPos = *pos;
    if (data->isFlag(1)) {
        if (mLightCtl != 0) {
            if (mFlags & FLAG_SLOTS1) {
                gatherSlotLights(data->mLights, 1);
            }
            ret = gatherLights(&data->mLights[mLightNum], 3, 1);
        }
    } else {
        if (mLightCtl != 0) {
            if (mFlags & FLAG_SLOTS0) {
                gatherSlotLights(data->mLights, 0);
            }
            mFlags |= FLAG_FLASH_COLOR;
            ret = gatherLights(&data->mLights[mLightNum], 0, 1);
            mFlags &= ~FLAG_FLASH_COLOR;
        }
    }
    return ret;
}

void CScnEnvLgtCtrl::scnLgtPushFogView0(nw4r::g3d::ScnRoot* root) {
    const CScnEnvLgtFogCtl* gate = mFogCtl;
    if (gate != NULL && (gate->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        fog.SetFogType(mFog.mType[0]);
        fog.SetFogColor(mFog.mColor[0]);
        fog.SetZ(mFog.mStart[0], mFog.mEnd[0]);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

void CScnEnvLgtCtrl::scnLgtPushFogView1(nw4r::g3d::ScnRoot* root) {
    const CScnEnvLgtFogCtl* gate = mFogCtl;
    if (gate != NULL && (gate->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        fog.SetFogType(mFog.mType[1]);
        fog.SetFogColor(mFog.mColor[1]);
        fog.SetZ(mFog.mStart[1], mFog.mEnd[1]);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// Blends the fogs of the two views: 1 gives view 0, 0 gives view 1.
void CScnEnvLgtCtrl::scnLgtPushFogSlot0(nw4r::g3d::ScnRoot* root, float f) {
    if (mFogCtl != NULL && (mFogCtl->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        if (f <= 0.0f) {
            fog.SetFogType(mFog.mType[0]);
        } else {
            fog.SetFogType(mFog.mType[1]);
        }
        f32 t = 1.0f - f;
        f32 r = mFog.mColor[0].r * f + mFog.mColor[1].r * t;
        f32 g = mFog.mColor[0].g * f + mFog.mColor[1].g * t;
        f32 b = mFog.mColor[0].b * f + mFog.mColor[1].b * t;
        if (r > 255.0f) r = 255.0f;
        if (g > 255.0f) g = 255.0f;
        if (b > 255.0f) b = 255.0f;
        GXColor col = {0, 0, 0, 255};
        col.r = (u8)r;
        col.g = (u8)g;
        col.b = (u8)b;
        fog.SetFogColor(col);
        f32 start = mFog.mStart[0] * f + mFog.mStart[1] * t;
        f32 end = mFog.mEnd[0] * f + mFog.mEnd[1] * t;
        fog.SetZ(start, end);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// Applies the first blend filter to `blend`. Returns 0 when there is none.
int CScnEnvLgtCtrl::scnLgtBindType1Entry(CScnBlend* blend, int row) {
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != 0 && (mFlags & FLAG_BLEND)) {
        u32 count = ctl->mFilterNum;
        for (u32 i = 0; i < count; i++) {
            if (mFilters[i].mType == CScnEnvLgtFilter::TYPE_BLEND) {
                if (mFilters[i].applyBlend(blend, row)) {
                    blend->mFlags.set(2);
                } else {
                    blend->mFlags.reset(2);
                }
                return 1;
            }
        }
    }
    return 0;
}

// Applies the first scene bloom filter to `view`. Returns 0 when there is none.
int CScnEnvLgtCtrl::scnLgtBindType2Entry(CScnBloomView* view, int row) {
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != 0 && (mFlags & FLAG_SCENE_BLOOM)) {
        u32 count = ctl->mFilterNum;
        for (u32 i = 0; i < count; i++) {
            if (mFilters[i].mType == CScnEnvLgtFilter::TYPE_SCENE_BLOOM) {
                if (mFilters[i].applyBloom(view, row)) {
                    view->mFlags |= 1;
                } else {
                    view->mFlags &= ~1;
                }
                return 1;
            }
        }
    }
    return 0;
}

// Applies the first bloom filter to `bloom`. Returns 0 when there is none.
int CScnEnvLgtCtrl::scnLgtBindType3Entry(CScnBloom* bloom, int row) {
    const CScnEnvLgtFilterCtl* ctl = mFilterCtl;
    if (ctl != 0 && (mFlags & FLAG_BLOOM)) {
        u32 count = ctl->mFilterNum;
        for (u32 i = 0; i < count; i++) {
            if (mFilters[i].mType == CScnEnvLgtFilter::TYPE_BLOOM) {
                if (mFilters[i].applyBloom(bloom, row)) {
                    bloom->mFlags.set(2);
                } else {
                    bloom->mFlags.reset(2);
                }
                return 1;
            }
        }
    }
    return 0;
}

// Blends to a flash slot, or back from it, over `duration` frames.
void CScnEnvLgtCtrl::scnLgtSetFlashSlot(int enable, int slot, float duration) {
    if (enable != 0) {
        if (slot >= 2) slot = 1;
        u32 flags = mFlags;
        if (flags & FLAG_UPDATED) {
            if (flags & FLAG_FLASH) {
                if (slot != mFlashSlot) {
                    saveStates();
                }
            } else {
                saveStates();
            }
        } else {
            mFlashWeight = 1.0f;
        }
        mFlashSlot = slot;
        mFlags |= FLAG_FLASH;
    } else {
        u32 flags = mFlags;
        if (flags & FLAG_UPDATED) {
            if (flags & FLAG_FLASH) {
                saveStates();
            }
        } else {
            mFlashWeight = 1.0f;
        }
        mFlags &= ~FLAG_FLASH;
    }
    f32 zero = 0.0f;
    if (duration != zero) {
        mFlashStep = 1.0f / duration;
    } else {
        mFlashWeight = 1.0f;
        mFlashStep = 1.0f;
    }
}

// Switches a light on (`clear`) or off.
void CScnEnvLgtCtrl::scnLgtSetLightBit(int bit, int clear) {
    u32* arr = mOffBits;
    if (arr == 0) return;
    if (bit >= 0x140) return;
    if (clear != 0) {
        arr[bit >> 5] &= ~(1u << (bit & 31));
    } else {
        arr[bit >> 5] |= (1u << (bit & 31));
    }
}

// Fades a light in (`dir`) or out over `duration` frames.
void CScnEnvLgtCtrl::scnLgtStartFlash(int slot, int dir, float duration) {
    if (mFlags & FLAG_FADE_OUT) {
        scnLgtSetLightBit(mFadeLightId, 0);
    }
    mFlags &= ~(FLAG_FADE_IN | FLAG_FADE_OUT);
    if (duration <= 0.0f) {
        scnLgtSetLightBit(slot, dir);
        mFadeLightId = -1;
    } else {
        mFadeLightId = slot;
        scnLgtSetLightBit((s16)slot, 1);
        mFadeTime = 0.0f;
        mFadeLength = duration;
        mFadeWeight = 0.0f;
        if (dir != 0) {
            mFlags |= FLAG_FADE_IN;
        } else {
            mFlags |= FLAG_FADE_OUT;
        }
    }
}

void CScnEnvLgtCtrl::scnLgtGetFogCount(u32* out) {
    const CScnEnvLgtFogCtl* gate = mFogCtl;
    if (gate == nullptr) return;
    if (!(gate->mFlags & 1)) return;
    *out = gate->mFogId;
}

// Switches the light slots of one light group on or off.
void CScnEnvLgtCtrl::scnLgtSetSlotBits(int set, int bit) {
    if (mSlots == 0) return;
    if (bit != 0) {
        if (set != 0)
            mFlags |= FLAG_SLOTS1;
        else
            mFlags &= ~FLAG_SLOTS1;
    } else {
        if (set != 0)
            mFlags |= FLAG_SLOTS0;
        else
            mFlags &= ~FLAG_SLOTS0;
    }
}

// Makes a slot a directional light.
void CScnEnvLgtCtrl::scnLgtWriteSlotVecs(int unit, int sub, const ml::CVec3* pos, const ml::CCol3* color) {
    if (mSlots == 0) return;
    if (sub > 1) sub = 0;
    sub += unit != 0 ? 2 : 0;
    mSlots[sub].mColor = *color;
    mSlots[sub].mVec = *pos;
    mSlots[sub].mFlags |= CScnEnvLgtSlot::FLAG_USED;
    mSlots[sub].mFlags &= ~CScnEnvLgtSlot::FLAG_POINT;
}

// Makes a slot a point light; scnLgtBlendCurveSlots gives it its position.
void CScnEnvLgtCtrl::scnLgtWriteSlotScale(int unit, int sub, const ml::CCol3* color, float radius) {
    if (mSlots == 0) return;
    if (sub > 1) sub = 0;
    sub += unit != 0 ? 2 : 0;
    mSlots[sub].mColor = *color;
    mSlots[sub].mBaseColor = *color;
    mSlots[sub].mVec = ml::CVec3(0.0f, 0.0f, 0.0f);
    mSlots[sub].mRadius = radius;
    mSlots[sub].mFlags |= CScnEnvLgtSlot::FLAG_USED;
    mSlots[sub].mFlags |= CScnEnvLgtSlot::FLAG_POINT;
}

void CScnEnvLgtCtrl::scnLgtClearSlotEn(int unit, int sub) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += unit != 0 ? 2 : 0;
    slot[sub].mFlags &= ~CScnEnvLgtSlot::FLAG_USED;
}

// Limits a slot to a part of the day, given in hours and minutes.
void CScnEnvLgtCtrl::scnLgtSetSlotCurve(int unit, int sub, int base0, int idx0, int base1, int idx1, int raw) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += unit != 0 ? 2 : 0;
    CScnEnvLgtSlot* cur = &slot[sub];
    cur->mFlags |= CScnEnvLgtSlot::FLAG_WINDOW;
    cur->mStart = (u16)(idx0 + base0 * 0x3C);
    cur->mEnd = (u16)(idx1 + base1 * 0x3C);
    cur->mFade = (u16)raw;
}

void CScnEnvLgtCtrl::scnLgtClrSlotCurve(int unit, int sub) {
    CScnEnvLgtSlot* slot = mSlots;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += unit != 0 ? 2 : 0;
    slot[sub].mFlags &= ~CScnEnvLgtSlot::FLAG_WINDOW;
}

// Marks the first directional light with keys as the one the flash follows.
void CScnEnvLgtCtrl::scnLgtToggleItemBit(int set) {
    if (mLightCtl == 0) return;
    if (set != 0) {
        const CScnEnvLgtDirLight* light = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, light++) {
            if (light->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                mLightStates[light->mLight.mStateIndex].mFlags.set(CScnEnvLgtLightState::FLAG_CENTER);
                return;
            }
        }
    } else {
        const CScnEnvLgtDirLight* light = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, light++) {
            if (light->mLight.mFlags & CScnEnvLgtLight::FLAG_KEYS) {
                mLightStates[light->mLight.mStateIndex].mFlags.reset(CScnEnvLgtLightState::FLAG_CENTER);
                return;
            }
        }
    }
}

// Saves the current states as the start of a flash blend.
void CScnEnvLgtCtrl::saveStates() {
    const CScnEnvLgtLightState* src;
    CScnEnvLgtLightState* dst;
    if (mLightCtl != NULL) {
        const CScnEnvLgtAmbient* eA = getData<CScnEnvLgtAmbient>(mLightCtl->mAmbientOffset);
        for (u32 i = 0; i < mLightCtl->mAmbientNum; i++, eA++) {
            if (eA->mLight.mFlags & CScnEnvLgtLight::FLAG_FLASH) {
                dst = &mPrevLightStates[eA->mLight.mPrevStateIndex];
                src = &mLightStates[eA->mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_CENTER)) {
                    mPrevFlashColor = mFlashColor;
                }
            }
        }
        const CScnEnvLgtDirLight* eB = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
        for (u32 i = 0; i < mLightCtl->mDirNum; i++, eB++) {
            if (eB->mLight.mFlags & CScnEnvLgtLight::FLAG_FLASH) {
                dst = &mPrevLightStates[eB->mLight.mPrevStateIndex];
                src = &mLightStates[eB->mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_CENTER)) {
                    mPrevFlashColor = mFlashColor;
                }
            }
        }
        const CScnEnvLgtPointLight* eC = getData<CScnEnvLgtPointLight>(mLightCtl->mPointOffset);
        for (u32 i = 0; i < mLightCtl->mPointNum; i++, eC++) {
            if (eC->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_FLASH) {
                dst = &mPrevLightStates[eC->mPoint.mLight.mPrevStateIndex];
                src = &mLightStates[eC->mPoint.mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_CENTER)) {
                    mPrevFlashColor = mFlashColor;
                }
            }
        }
        const CScnEnvLgtSpotLight* eD = getData<CScnEnvLgtSpotLight>(mLightCtl->mSpotOffset);
        for (u32 i = 0; i < mLightCtl->mSpotNum; i++, eD++) {
            if (eD->mPoint.mLight.mFlags & CScnEnvLgtLight::FLAG_FLASH) {
                dst = &mPrevLightStates[eD->mPoint.mLight.mPrevStateIndex];
                src = &mLightStates[eD->mPoint.mLight.mStateIndex];
                *dst = *src;
                if (src->mFlags.test(CScnEnvLgtLightState::FLAG_CENTER)) {
                    mPrevFlashColor = mFlashColor;
                }
            }
        }
    }
    if (mFogCtl != NULL) {
        const CScnEnvLgtFog* fog = getData<CScnEnvLgtFog>(mFogCtl->mFogOffset);
        int count = mFogCtl->mFogNum;
        for (int i = 0; i < count; i++, fog++) {
            if (fog->mFlags & CScnEnvLgtFog::FLAG_FLASH) {
                CScnEnvLgtFogState* dst = &mPrevFogStates[fog->mPrevStateIndex];
                CScnEnvLgtFogState* src = &mFogStates[fog->mStateIndex];
                *dst = *src;
            }
        }
    }
    if (mFilterCtl != NULL) {
        for (u32 i = 0; i < mFilterCtl->mFilterNum; i++) {
            mFilters[i].saveValues();
        }
    }
    mFlashWeight = 0.0f;
}

// Sets the lights up that belong to a layer or light group, directional lights first.
u32 CScnEnvLgtCtrl::gatherLights(CLight* light, u32 slot, u32 reset) {
    mLightGroup = reset;
    mLayerBit = 1 << slot;
    const CScnEnvLgtDirLight* ent = getData<CScnEnvLgtDirLight>(mLightCtl->mDirOffset);
    for (u32 i = 0; i < mLightCtl->mDirNum; i++, ent++) {
        int idx = ent->mLight.mId;
        if (mOffBits[idx >> 5] & (1 << (idx & 31))) continue;
        if (!(ent->mLight.mFlags & mLayerBit)) continue;
        if (setupDirLight(light, ent)) {
            mLightPriority[mLightNum] = 0.0f;
            light++;
            mLightNum++;
            if (mLightCap <= mLightNum) {
                return mLightNum;
            }
        }
    }
    const CScnEnvLgtSphere* gate = mSpheres;
    if (gate != NULL) {
        mFirstSphereLight = mLightNum;
        gatherSphereLights(gate);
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
void CScnEnvLgtCtrl::gatherSphereLights(const CScnEnvLgtSphere* gate) {
    if (gate->mLightCount != 0) {
        const CScnEnvLgtSphereLight* ids =
            (const CScnEnvLgtSphereLight*)(mSphereIds + gate->mLightStart);
        for (int i = 0; i < gate->mLightCount; i++, ids++) {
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
                if (mAnimLights[row->mLight.mAnimIndex].mFlags & 1) continue;
            }
            if (!(row->mLight.mFlags & mLayerBit) && (row->mLight.mFlags & CScnEnvLgtLight::FLAG_LAYERS) != mLightGroup) continue;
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
    if (gate->mChildCount == 0) return;
    const u16* child = mSphereIds + gate->mChildStart;
    for (int i = 0; i < gate->mChildCount; i++, child++) {
        const CScnEnvLgtSphere* sphere = &mSpheres[*child];
        ml::CVec3 diff;
        diff.sub(mPos, sphere->mCenter);
        f32 d2 = diff.lenSq();
        f32 radius = mRadius + sphere->mRadius;
        if (radius * radius >= d2) {
            gatherSphereLights(sphere);
        }
    }
}

CScnEnvLgtCtrl* scnLgtFactoryCreate(u32 handle, CScnEnvLgtCtrlHeader* data, s32 lightCap) {
    CScnEnvLgtCtrl* obj;
    if (data->mMagic == 0x5354474C) {   // 'STGL'
        obj = new ((mtl::ALLOC_HANDLE)handle) CScnEnvLgtCtrl(data, lightCap);
    } else {
        obj = 0;
    }
    return obj;
}

u32 CScnEnvLgtCtrl::scnLgtGetFlag29() { return (mFlags >> 29) & 1; }

int CScnEnvLgtCtrl::scnLgtGetFlag28() {
    return (mFlags >> 28) & 1;
}

void CScnEnvLgtCtrl::scnLgtSetFlag30(int flag) {
    if (flag != 0) {
        mFlags |= FLAG_SUSPENDED;
    } else {
        mFlags &= ~FLAG_SUSPENDED;
    }
}

void CScnEnvLgtCtrl::scnLgtSetFlag31(int flag) {
    if (flag != 0) {
        mFlags |= FLAG_ACTIVE;
    } else {
        mFlags &= ~FLAG_ACTIVE;
    }
}

u32 CScnEnvLgtCtrl::scnLgtIsStepping() {
    u32 flags = mFlags;
    u32 ret = 0;
    if ((flags & FLAG_ACTIVE) && !(flags & FLAG_SUSPENDED))
        ret = 1;
    return ret;
}

void CScnEnvLgtCtrl::scnLgtSetBound(u32 val) { mTime = (s32)val; }

float CScnEnvLgtCtrl::scnLgtGetLimit() {
    const CScnEnvLgtAnimCtl* obj = mAnimCtl;
    if (obj != 0)
        return obj->mLength;
    return 0.0f;
}

float CScnEnvLgtCtrl::scnLgtGetTime() { return mAnimTime; }

void CScnEnvLgtCtrl::scnLgtSetTime(float val) { mAnimTime = val; }

float CScnEnvLgtCtrl::scnLgtGetDelta() { return mSpeed; }

void CScnEnvLgtCtrl::scnLgtSetDelta(float val) { mSpeed = val; }

