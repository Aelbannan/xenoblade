#include <harness_catalog.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <string.h>
#include "libs/monolib/src/scn/CLightEnv.hpp"
#include "monolib/scn/code_804BF59C.hpp"

// ---------------------------------------------------------------------------
// CLightEnv: light-environment constructor. Constructs the 0x20 LightObj
// array, the LightSetting over the ambient/light-set-data arrays and the four
// CLight[8] banks, then the per-slot bookkeeping and init() post-init.
// ---------------------------------------------------------------------------
CLightEnv::CLightEnv(u32 param)
    : mLightSetting(mGxLights, mAmbLight, 0x20, mLightSetData, 0x4) {
    mField1170 = -1;
    mByte1174 = 0;
    mField1178 = param;
    mField117C = -1;
    mField1180 = 0;
    init();
}

CLightEnv::~CLightEnv() {}

// ---------------------------------------------------------------------------
// Blend the current slot's ambient rgb color toward `color` with a running
// average: new = (count*old + scale*in) / (count+1). The blended slot color is
// then written byte-wise into the selected light set's ambient light object,
// and the sample counter is incremented.
// ---------------------------------------------------------------------------
void CLightEnv::blendSlotAmbient(const ml::CCol4* color) {
    f32 blend = 1.0f / (f32)(mField1180 + 1);
    f32 r = color->r * blend;
    f32 g = color->g * blend;
    f32 b = color->b * blend;
    mSlotColors[mField117C].r = blend * ((f32)mField1180 * mSlotColors[mField117C].r) + r;
    mSlotColors[mField117C].g = blend * ((f32)mField1180 * mSlotColors[mField117C].g) + g;
    mSlotColors[mField117C].b = blend * ((f32)mField1180 * mSlotColors[mField117C].b) + b;

    nw4r::g3d::AmbLightObj* amb = mLightSetting.GetLightSet(mField117C).GetAmbLightObj();
    amb->r = (u8)(255.0f * mSlotColors[mField117C].r);
    amb->g = (u8)(255.0f * mSlotColors[mField117C].g);
    amb->b = (u8)(255.0f * mSlotColors[mField117C].b);
    amb->a = (u8)(255.0f * mSlotColors[mField117C].a);

    mField1180++;
}

// Arms/disarms the light environment (+0x1174).
void CLightEnv::setEnable(int enable) {
    mByte1174 = enable;
}

// ---------------------------------------------------------------------------
// init: post-construction light-environment setup.
// Initializes the four slot colors (white rgb, 0.5 alpha), wires the slot
// pointer banks to the four CLight[8] arrays, sets each slot's light count to
// 8, zeroes the slot field counters, then for every slot selects its lights
// into the LightSetting's LightObj array: each LightObj is cleared and bound
// to the slot's CLight, and the slot's ambient light is selected.
// ---------------------------------------------------------------------------
void CLightEnv::init() {
    mField1180 = 0;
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
    mSlotCounts[0] = 8;
    mSlotCounts[1] = 8;
    mSlotCounts[2] = 8;
    mSlotCounts[3] = 8;
    memset(mSlotFields, 0, sizeof(mSlotFields));

    CLight* light;
    int lightIdx = 0;
    for (int slot = 0; slot < 4; slot++) {
        nw4r::g3d::LightSet lightSet = mLightSetting.GetLightSet(slot);
        light = mSlotPtrs[slot];
        for (u32 i = 0; i < mSlotCounts[slot]; i++) {
            lightSet.SelectLightObj(i, lightIdx);
            lightSet.GetLightObj(i)->Clear();
            light->setObj(lightSet.GetLightObj(i));
            lightIdx++;
            light++;
        }
        lightSet.SelectAmbLightObj(slot);
        mField117C = -1;
    }
}


// ---------------------------------------------------------------------------
// Select light slot `idx` on the environment: reset the slot color, clear
// every CLight referenced by the slot's bank, reset the slot state, and (for
// the first slot) release the shared "current" index.
// ---------------------------------------------------------------------------
void CLightEnv::selectSlot(u32 idx) {
    mField1180 = 0;
    mSlotColors[idx].r = 0.0f;
    mSlotColors[idx].g = 0.0f;
    mSlotColors[idx].b = 0.0f;
    mSlotColors[idx].a = 1.0f;
    for (s32 i = 0; i < (s32)mSlotCounts[idx]; i++) {
        mSlotPtrs[idx][i].setAttnMode(0);
    }
    mSlotFields[idx] = 0;
    if (idx == 0) {
        mField1170 = -1;
    }
    mField117C = idx;
}

void CLightEnv::resetSlotIndex() { mField117C = -1; }

// ---------------------------------------------------------------------------
// bindOrientedLight: bind the slot's next light, orient it and arm slot 0.
// Resets the current slot's next light (LightCtlSetAttnMode with 1), binds a
// color, orients it from two Euler angles, applies the slot enable byte,
// then (for slot 0 with no armed light) records the light index in
// mField1170 and bumps the slot's field counter.
// ---------------------------------------------------------------------------
void CLightEnv::bindOrientedLight(const ml::CCol4* color, f32 angleX, f32 angleY) {
    u32 n = mSlotFields[mField117C];
    CLight* light = mSlotPtrs[mField117C] + n;
    light->setAttnMode(1);
    light->setColor(color);
    light->setDirFromAngle(angleX, angleY);
    light->setEnable(mByte1174);
    if (mField117C == 0 && mField1170 < 0) {
        mField1170 = n;
    }
    mSlotFields[mField117C]++;
}

// ---------------------------------------------------------------------------
// bindAttenuatedLight: bind the slot's next light, color it and enable it.
// Resets the light (LightCtlSetAttnMode with 3), binds a color, binds a second
// color, sets distance attenuation with the given brightness, applies the
// slot enable byte and bumps the slot's field counter.
// ---------------------------------------------------------------------------
void CLightEnv::bindAttenuatedLight(const ml::CCol4* color, const ml::CVec3* pos, f32 dist) {
    u32 n = mSlotFields[mField117C];
    CLight* light = mSlotPtrs[mField117C] + n;
    light->setAttnMode(3);
    light->setColor(color);
    light->setPos(pos);
    light->initDistAttn(dist, 0.5f, GX_DA_MEDIUM);
    light->setEnable(mByte1174);
    mSlotFields[mField117C]++;
}

// ---------------------------------------------------------------------------
// bindSpotLight: full light setup for the slot's next light: reset, color,
// direction, second color, distance attenuation, spot cutoff and enable.
// ---------------------------------------------------------------------------
void CLightEnv::bindSpotLight(f32 angleX, f32 angleY, const ml::CCol4* color, const ml::CVec3* pos,
                              f32 dist, f32 cutoff) {
    u32 n = mSlotFields[mField117C];
    CLight* light = mSlotPtrs[mField117C] + n;
    light->setAttnMode(4);
    light->setColor(color);
    light->setDirFromAngle(angleX, angleY);
    light->setPos(pos);
    light->initDistAttn(dist, 0.5f, GX_DA_MEDIUM);
    light->initSpot(cutoff, GX_SP_COS);
    light->setEnable(mByte1174);
    mSlotFields[mField117C]++;
}

// ---------------------------------------------------------------------------
// upload: push this light set's lights into G3DState.
// The per-slot light range starts at the sum of the slot counts below `idx`
// (constant-trip loop, unrolled by MWCC into the retail flat beq chain); each
// light in the range is uploaded with G3DState::SetLightObj, then the ambient
// light selected by `idx` (via the LightSetting's LightSet) is uploaded with
// SetAmbLightObj.
// ---------------------------------------------------------------------------
void CLightEnv::upload(int idx) {
    nw4r::g3d::LightObj* pLight;
    u32 bound = mSlotCounts[idx];
    u32 count = 0;
    for (int k = 0; k < 4; k++) {
        if (idx == k) {
            break;
        }
        count += mSlotCounts[k];
    }
    nw4r::g3d::G3DState::Invalidate(0x200);
    pLight = &mGxLights[count];
    int lightIdx = count;
    for (int i = 0; i < (int)bound; i++) {
        nw4r::g3d::G3DState::SetLightObj(*pLight, lightIdx);
        pLight++;
        lightIdx++;
    }
    nw4r::g3d::G3DState::SetAmbLightObj(*mLightSetting.GetLightSet(idx).GetAmbLightObj(), idx);
}

// ---------------------------------------------------------------------------
// exportSlotLights: push the virtual light environment's slot `slot` into the
// scene light data object.
// Clears the data object's light state, copies the slot's ambient color into
// the data object's ambient color base, then walks the 8 GX lights of the
// slot's LightSet. For each enabled light, copies color/intensity/direction
// from the environment's slot light bank into the data object's CLight and
// enables it. The number of enabled lights is recorded in mActiveLightCount.
// ---------------------------------------------------------------------------
void CLightEnv::exportSlotLights(CScnEnvLgtData* data, int slot) {
    data->ClearLights();
    data->mAmbColorBase[0] = mSlotColors[slot].r;
    data->mAmbColorBase[1] = mSlotColors[slot].g;
    data->mAmbColorBase[2] = mSlotColors[slot].b;

    nw4r::g3d::LightSet lightSet = mLightSetting.GetLightSet(slot);
    CLight* dst = data->mLights;
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if (lightSet.GetLightObj(i)->IsEnable()) {
            CLight* src = &mSlotPtrs[slot][i];
            dst->setAttnMode(1);
            dst->setColor(&src->mColor);
            dst->scaleColor(src->mIntensity);
            dst->setDir(&src->mDir);
            dst->setEnable(1);
            dst++;
            count++;
        }
    }
    data->onUpdate();
    data->mActiveLightCount = count;
}
