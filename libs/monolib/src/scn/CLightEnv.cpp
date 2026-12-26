#include <types.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <string.h>
#include "libs/monolib/src/scn/CLightEnv.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"

CLightEnv::CLightEnv(mtl::ALLOC_HANDLE handle)
    : mLightSetting(mGxLights, mAmbLight, 0x20, mLightSetData, 0x4) {
    mFirstDirLight = -1;
    mLightEnable = 0;
    mAllocHandle = handle;
    mCurSlot = -1;
    mAmbientCount = 0;
    init();
}

CLightEnv::~CLightEnv() {}

// The ambient colour of a slot is the mean of the colours added to it.
void CLightEnv::blendSlotAmbient(const ml::CCol4* color) {
    f32 blend = 1.0f / (f32)(mAmbientCount + 1);
    mSlotColors[mCurSlot].r = blend * ((f32)mAmbientCount * mSlotColors[mCurSlot].r) + color->r * blend;
    mSlotColors[mCurSlot].g = blend * ((f32)mAmbientCount * mSlotColors[mCurSlot].g) + color->g * blend;
    mSlotColors[mCurSlot].b = blend * ((f32)mAmbientCount * mSlotColors[mCurSlot].b) + color->b * blend;

    nw4r::g3d::AmbLightObj* amb = getLightSet(mCurSlot).GetAmbLightObj();
    amb->r = (u8)(255.0f * mSlotColors[mCurSlot].r);
    amb->g = (u8)(255.0f * mSlotColors[mCurSlot].g);
    amb->b = (u8)(255.0f * mSlotColors[mCurSlot].b);
    amb->a = (u8)(255.0f * mSlotColors[mCurSlot].a);

    mAmbientCount++;
}

void CLightEnv::setEnable(int enable) {
    mLightEnable = enable;
}

// Black slots; every light of a slot gets its light object.
void CLightEnv::init() {
    mAmbientCount = 0;
    for (int i = 0; i < 4; i++) {
        mSlotColors[i].r = 0.0f;
        mSlotColors[i].g = 0.0f;
        mSlotColors[i].b = 0.0f;
        mSlotColors[i].a = 1.0f;
    }
    mSlotPtrs[0] = mSlotLights0;
    mSlotPtrs[1] = mSlotLights1;
    mSlotPtrs[2] = mSlotLights2;
    mSlotPtrs[3] = mSlotLights3;
    mSlotMax[0] = 8;
    mSlotMax[1] = 8;
    mSlotMax[2] = 8;
    mSlotMax[3] = 8;
    memset(mSlotUsed, 0, sizeof(mSlotUsed));

    int lightIdx = 0;
    for (int slot = 0; slot < 4; slot++) {
        nw4r::g3d::LightSet lightSet = getLightSet(slot);
        CLight* light = mSlotPtrs[slot];
        for (u32 i = 0; i < mSlotMax[slot]; i++) {
            lightSet.SelectLightObj(i, lightIdx);
            lightSet.GetLightObj(i)->Clear();
            light[i].setObj(lightSet.GetLightObj(i));
            lightIdx++;
        }
        lightSet.SelectAmbLightObj(slot);
        mCurSlot = -1;
    }
}

// Empties a slot and makes it the current one.
void CLightEnv::selectSlot(u32 idx) {
    mAmbientCount = 0;
    mSlotColors[idx].r = 0.0f;
    mSlotColors[idx].g = 0.0f;
    mSlotColors[idx].b = 0.0f;
    mSlotColors[idx].a = 1.0f;
    for (s32 i = 0; i < (s32)mSlotMax[idx]; i++) {
        mSlotPtrs[idx][i].setType(CLight::TYPE_NONE);
    }
    mSlotUsed[idx] = 0;
    if (idx == 0) {
        mFirstDirLight = -1;
    }
    mCurSlot = idx;
}

void CLightEnv::resetSlotIndex() { mCurSlot = -1; }

// Adds a directional light to the current slot.
void CLightEnv::bindOrientedLight(const ml::CCol4* color, f32 angleX, f32 angleY) {
    u32 n = mSlotUsed[mCurSlot];
    CLight* light = mSlotPtrs[mCurSlot] + n;
    light->setType(CLight::TYPE_DIRECTIONAL);
    light->setColor(color);
    light->setDirFromAngle(angleX, angleY);
    light->setEnable(mLightEnable);
    if (mCurSlot == 0 && mFirstDirLight < 0) {
        mFirstDirLight = n;
    }
    mSlotUsed[mCurSlot]++;
}

// Adds a point light to the current slot.
void CLightEnv::bindAttenuatedLight(const ml::CCol4* color, const ml::CVec3* pos, f32 dist) {
    u32 n = mSlotUsed[mCurSlot];
    CLight* light = mSlotPtrs[mCurSlot] + n;
    light->setType(CLight::TYPE_POINT);
    light->setColor(color);
    light->setPos(pos);
    light->initDistAttn(dist, 0.5f, GX_DA_MEDIUM);
    light->setEnable(mLightEnable);
    mSlotUsed[mCurSlot]++;
}

// Adds a spot light to the current slot.
void CLightEnv::bindSpotLight(const ml::CCol4* color, f32 angleX, f32 angleY, const ml::CVec3* pos,
                              f32 dist, f32 cutoff) {
    u32 n = mSlotUsed[mCurSlot];
    CLight* light = mSlotPtrs[mCurSlot] + n;
    light->setType(CLight::TYPE_SPOT);
    light->setColor(color);
    light->setDirFromAngle(angleX, angleY);
    light->setPos(pos);
    light->initDistAttn(dist, 0.5f, GX_DA_MEDIUM);
    light->initSpot(cutoff, GX_SP_COS);
    light->setEnable(mLightEnable);
    mSlotUsed[mCurSlot]++;
}

// Loads a slot into the drawing state.
void CLightEnv::upload(int idx) {
    nw4r::g3d::LightObj* pLight;
    u32 bound = mSlotMax[idx];
    u32 count = 0;
    for (int k = 0; k < 4; k++) {
        if (idx == k) {
            break;
        }
        count += mSlotMax[k];
    }
    nw4r::g3d::G3DState::Invalidate(nw4r::g3d::G3DState::INVALIDATE_LIGHT);
    pLight = &mGxLights[count];
    int lightIdx = count;
    for (int i = 0; i < (int)bound; i++) {
        nw4r::g3d::G3DState::SetLightObj(*pLight, lightIdx);
        pLight++;
        lightIdx++;
    }
    nw4r::g3d::G3DState::SetAmbLightObj(*getLightSet(idx).GetAmbLightObj(), idx);
}

// Copies the lights of a slot that are on.
void CLightEnv::exportSlotLights(CScnEnvLgtData* data, int slot) {
    data->clearLights();
    data->mAmbient.x = mSlotColors[slot].r;
    data->mAmbient.y = mSlotColors[slot].g;
    data->mAmbient.z = mSlotColors[slot].b;

    nw4r::g3d::LightSet lightSet = getLightSet(slot);
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if (lightSet.GetLightObj(i)->IsEnable()) {
            CLight* src = &mSlotPtrs[slot][i];
            CLight* dst = &data->mLights[count];
            dst->setType(CLight::TYPE_DIRECTIONAL);
            dst->setColor(&src->mColor);
            dst->scaleColor(src->mIntensity);
            dst->setDir(&src->mDir);
            dst->setEnable(1);
            count++;
        }
    }
    data->onUpdate();
    data->mLightCount = count;
}
