#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CRect16.hpp"
#include "monolib/scn/CLight.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"
#include "monolib/math/CVec3.hpp"
#include <nw4r/g3d/g3d_light.h>
#include <revolution/GX.h>

// Retail data symbols (C-linkage names; global scope is not C++-mangled).
extern const f32 lbl_eu_8066AA90;  // color scale for quad verts (drawFlatQuad)
extern const f32 lbl_eu_8066AA98;  // slot color alpha default (selectLightSlot)
extern double lbl_eu_8066AAA0;     // 0x4330000000000000 int->double bias
extern const f32 lbl_eu_8066AAA8;  // slot color rgb default (selectLightSlot)
extern const f32 lbl_eu_8066AAAC;  // distance-attenuation brightness (bindAttenuatedLight/804958B8)


class CScnEnvLgtData;
// (memberized: ScnEnvLgt_ClearLights -> CScnEnvLgtData::ClearLights; declaration moved into class CScnEnvLgtData) // clears the data object's light state

// nw4r g3d G3DState::SetLightObj is missing from the (read-only) g3d_state.h;
// declare it here so calls emit the retail mangled name.
namespace nw4r {
namespace g3d {
namespace G3DState {
void SetLightObj(const LightObj& rLightObj, int idx);
}
}
}


// Light environment owned by CScnItemLight (+0x14): 32 nw4r GX light objects
// (0x44 each), four CLight[8] banks, and per-slot bookkeeping.
class CLightEnv {
public:
    CLightEnv(u32 param);
    ~CLightEnv();

    nw4r::g3d::LightObj mGxLights[0x20];          // +0x000..0x880
    nw4r::g3d::AmbLightObj mAmbLight[0x20];       // +0x880..0x900
    nw4r::g3d::LightSetData mLightSetData[0x4];   // +0x900..0x930
    nw4r::g3d::LightSetting mLightSetting;        // +0x930..0x940
    // Four separate banks: retail constructs and destroys each with its own
    // __construct_array / __destroy_arr call.
    CLight mSlotLights0[8];                       // +0x940
    CLight mSlotLights1[8];                       // +0xB40
    CLight mSlotLights2[8];                       // +0xD40
    CLight mSlotLights3[8];                       // +0xF40..0x1140
    CLight* mSlotPtrs[4];                         // +0x1140
    u32 mSlotCounts[4];                           // +0x1150
    u32 mSlotFields[4];                           // +0x1160
    s32 mField1170;                               // +0x1170
    u8 mByte1174;                                 // +0x1174
    u8 mPad1175[3];                               // +0x1175
    u32 mField1178;                               // +0x1178 (nw4r scene handle, set by the ctor)
    u32 mField117C;                               // +0x117C
    u32 mField1180;                               // +0x1180
    struct SLightColor { f32 x, y, z, w; } mSlotColors[4];  // +0x1184
};

// Light-environment slot helpers (CVirtualLightObj.cpp).
void setLightEnvEnable(CLightEnv* env, u8 enable);
void blendSlotAmbient(CLightEnv* env, const ml::CCol4* color);
void initLightEnv(CLightEnv* env);
void selectLightSlot(CLightEnv* env, u32 idx);
void resetLightSlotIndex(CLightEnv* env);
void bindOrientedLight(CLightEnv* env, const ml::CCol4* color, f32 angleX, f32 angleY);
void bindAttenuatedLight(CLightEnv* env, const ml::CCol4* color, const ml::CVec3* pos, f32 dist);
void bindSpotLight(CLightEnv* env, f32 angleX, f32 angleY, const ml::CCol4* color,
                   const ml::CVec3* pos, f32 dist, f32 cutoff);
void uploadLightEnv(CLightEnv* env, int idx);
void exportSlotLights(CLightEnv* env, CScnEnvLgtData* data, int slot);

// Screen-quad GX setup / draw helpers (CVirtualLightObj.cpp).
void setupLightVtxFormat(GXVtxFmt fmt, int mode);
void setupLightTevColor(GXTevStageID stage, int mode, GXTevRegID reg);
void setupLightTevAlpha(GXTevStageID stage, int mode, GXTevRegID reg);
void drawFlatQuad(const ml::CRect16* rect, const ml::CCol4* color);
void drawTexturedQuad(const ml::CRect16* rect, const ml::CCol4* color, const ml::CCol4* st);
