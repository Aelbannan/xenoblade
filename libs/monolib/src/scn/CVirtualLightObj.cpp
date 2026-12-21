// Auto-scaffolded catalog TU for monolib/src/scn/CVirtualLightObj
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <string.h>
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include "monolib/scn/code_804BF59C.hpp"

// Arms/disarms the light environment (+0x1174).
void CLightEnv::setEnable(u8 enable) {
    mByte1174 = enable;
}

// ---------------------------------------------------------------------------
// CVirtualLightObj constructor: default light state - white color, unit
// intensity, disabled slot index (-1).
// ---------------------------------------------------------------------------
CVirtualLightObj::CVirtualLightObj() {
    mField04 = 1.0f;
    mField08 = 1.0f;
    mField0C = 1.0f;
    mField10 = 1.0f;
    mField14 = 1.0f;
    mByte18 = 1;
    mByte19 = 0;
    mField1C = 1.0f;
    mField20 = 1.0f;
    mField24 = 1.0f;
    mField28 = 1.0f;
    mField2C = 0;
    mField30 = -1;
}

// ---------------------------------------------------------------------------
// Resolve the virtual light's current color (returned by value). Lights whose type byte
// is 0 use the static black color; otherwise the two color triples (ambient
// at +0x04, diffuse at +0x1C) are scaled by the intensity at +0x14 and the
// alpha is the product of +0x10 and +0x28.
// ---------------------------------------------------------------------------
ml::CCol4 CVirtualLightObj::getColor() {
    if (mByte18 == 0) {
        return ml::CCol4::black;
    }
    ml::CCol4 col(mField04 * mField1C, mField08 * mField20,
                  mField0C * mField24, mField10 * mField28);
    f32 s = mField14;
    return ml::CCol4(col.r * s, col.g * s, col.b * s, col.a);
}

// ---------------------------------------------------------------------------
// Query whether this virtual light still carries its default (white) state.
// Returns the "default" sentinel while the color fields are untouched, and
// the "white" sentinel once any field has been customized.
// ---------------------------------------------------------------------------
f32 CVirtualLightObj::getSentinel() {
    if (mField14 <= 0.0f) {
        return 0.0f;
    }
    if (0.0f == mField1C &&
        0.0f == mField20 &&
        0.0f == mField24) {
        return 0.0f;
    }
    if (0.0f == mField04 &&
        0.0f == mField08 &&
        0.0f == mField0C) {
        return 0.0f;
    }
    return 1.0f;
}

// ---------------------------------------------------------------------------
// Blend the current slot's ambient rgb color toward `color` with a running
// average: new = (count*old + scale*in) / (count+1). The blended slot color is
// then written byte-wise into the selected light set's ambient light object,
// and the sample counter is incremented.
// ---------------------------------------------------------------------------
void CLightEnv::blendSlotAmbient(const ml::CCol4* color) {
    u32 count = mField1180;
    f32 blend = 1.0f / (f32)(count + 1);
    f32 countF = (f32)count;

    // Running average: new = blend*in + count*old*blend.
    mSlotColors[mField117C].x =
        blend * (countF * mSlotColors[mField117C].x) +
        color->r * blend;
    mSlotColors[mField117C].y =
        blend * (countF * mSlotColors[mField117C].y) +
        color->g * blend;
    mSlotColors[mField117C].z =
        blend * (countF * mSlotColors[mField117C].z) +
        color->b * blend;

    nw4r::g3d::LightSet lightSet =
        mLightSetting.GetLightSet(mField117C);
    nw4r::g3d::AmbLightObj* amb = lightSet.GetAmbLightObj();
    amb->r = (u8)(255.0f * mSlotColors[mField117C].x);
    amb->g = (u8)(255.0f * mSlotColors[mField117C].y);
    amb->b = (u8)(255.0f * mSlotColors[mField117C].z);
    amb->a = (u8)(255.0f * mSlotColors[mField117C].w);

    mField1180 = count + 1;
}

// Post-construction light-environment setup (retail 0x190-byte function, not
// yet matched; kept out-of-line so the CLightEnv ctor emits the retail call).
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
        mSlotColors[i].x = 0.0f;
        mSlotColors[i].y = 0.0f;
        mSlotColors[i].z = 0.0f;
        mSlotColors[i].w = 1.0f;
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
    mSlotColors[idx].x = lbl_eu_8066AAA8;
    mSlotColors[idx].y = lbl_eu_8066AAA8;
    mSlotColors[idx].z = lbl_eu_8066AAA8;
    mSlotColors[idx].w = lbl_eu_8066AA98;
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
    light->initDistAttn(dist, lbl_eu_8066AAAC, GX_DA_MEDIUM);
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
    light->initDistAttn(dist, lbl_eu_8066AAAC, GX_DA_MEDIUM);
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
    nw4r::g3d::LightSet lightSet = mLightSetting.GetLightSet(idx);
    nw4r::g3d::AmbLightObj* amb = lightSet.GetAmbLightObj();
    nw4r::g3d::G3DState::SetAmbLightObj(*amb, idx);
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
    data->mAmbColorBase[0] = mSlotColors[slot].x;
    data->mAmbColorBase[1] = mSlotColors[slot].y;
    data->mAmbColorBase[2] = mSlotColors[slot].z;

    nw4r::g3d::LightSet lightSet = mLightSetting.GetLightSet(slot);
    CLight* dst = data->mLights;
    int count = 0;
    for (int i = 0; i < 8; i++) {
        if (lightSet.GetLightObj(i)->IsEnable()) {
            dst->setAttnMode(1);
            CLight* src = mSlotPtrs[slot] + i;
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

// ---------------------------------------------------------------------------
// setupLightVtxFormat: configure the GX vertex description / attribute formats for
// the given vertex format. Always enables POS and CLR0 as direct data; mode 1
// additionally enables TEX0, mode 2 additionally enables TEX0 and TEX1.
// ---------------------------------------------------------------------------
void setupLightVtxFormat(GXVtxFmt fmt, int mode) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    switch (mode) {
    case 0:
        GXSetVtxAttrFmt(fmt, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        break;
    case 1:
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(fmt, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        break;
    case 2:
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXSetVtxAttrFmt(fmt, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        break;
    }
}
// ---------------------------------------------------------------------------
// setupLightTevColor: configure a TEV stage's color combine op and inputs for one
// of seven blend modes. All modes use ADD with zero bias/scale, clamped; only
// the color input register combination differs per mode.
// ---------------------------------------------------------------------------
void setupLightTevColor(GXTevStageID stage, int mode, GXTevRegID reg) {
    switch (mode) {
    case 0:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        break;
    case 1:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        break;
    case 2:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
        break;
    case 3:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
        break;
    case 4:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASA, GX_CC_C0, GX_CC_ZERO);
        break;
    case 5:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        break;
    case 6:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        break;
    }
}
// ---------------------------------------------------------------------------
// setupLightTevAlpha: configure a TEV stage's alpha combine op and inputs for one
// of five blend modes. All modes use ADD with zero bias/scale, clamped; only
// the alpha input register combination differs per mode.
// ---------------------------------------------------------------------------
void setupLightTevAlpha(GXTevStageID stage, int mode, GXTevRegID reg) {
    switch (mode) {
    case 0:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        break;
    case 1:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        break;
    case 2:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        break;
    case 3:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        break;
    case 4:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        break;
    }
}
// ---------------------------------------------------------------------------
// drawFlatQuad: draw a flat quad (4 vertices, fmt 0) covering the rect
// (x, y, w, h) at z = 0, colored with the scaled RGBA color. Position is
// written as s16 triples and color as 4 u8 bytes into the GX FIFO pipe.
// ---------------------------------------------------------------------------
void drawFlatQuad(const ml::CRect16* rect, const ml::CCol4* color) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    const f32 scale = lbl_eu_8066AA90;
    s16 y2 = rect->mPos.y + rect->mSize.y;
    GXPosition3s16(rect->mPos.x, rect->mPos.y, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
    GXPosition3s16(rect->mPos.x + rect->mSize.x, rect->mPos.y, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
    GXPosition3s16(rect->mPos.x + rect->mSize.x, y2, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
    GXPosition3s16(rect->mPos.x, y2, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
}
// ---------------------------------------------------------------------------
// drawTexturedQuad: draw a textured quad (4 vertices, fmt 0) covering the rect
// (x, y, w, h) at z = 0, colored with the scaled RGBA color and UVs taken
// from the four texture coordinates (u0, v0, u1, v1).
// ---------------------------------------------------------------------------
void drawTexturedQuad(const ml::CRect16* rect, const ml::CCol4* color, const ml::CCol4* st) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    const f32 scale = 255.0f;
    // Per-vertex texture coordinates: (u0,v0), (u1,v0), (u1,v1), (u0,v1).
    // MWCC materializes this array on the stack (retail keeps the dead stores)
    // while writing the FIFO from the register copies.
    f32 uv[8];
    uv[0] = st->r;
    uv[1] = st->g;
    uv[2] = st->b;
    uv[3] = st->g;
    GXPosition3s16(rect->mPos.x, rect->mPos.y, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
    GXTexCoord2f32(uv[0], uv[1]);
    GXPosition3s16(rect->mPos.x + rect->mSize.x, rect->mPos.y, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
    GXTexCoord2f32(uv[2], uv[3]);
    uv[4] = st->b;
    uv[5] = st->a;
    uv[6] = st->r;
    uv[7] = st->a;
    GXPosition3s16(rect->mPos.x + rect->mSize.x, rect->mPos.y + rect->mSize.y, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
    GXTexCoord2f32(uv[4], uv[5]);
    GXPosition3s16(rect->mPos.x, rect->mPos.y + rect->mSize.y, 0);
    GXColor4u8((u8)(scale * color->r), (u8)(scale * color->g), (u8)(scale * color->b),
               (u8)(scale * color->a));
    GXTexCoord2f32(uv[6], uv[7]);
}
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
