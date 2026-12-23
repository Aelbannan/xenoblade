#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/scn/CLight.hpp"
#include <nw4r/g3d/g3d_light.h>

class CScnEnvLgtData;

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

    // Slot helpers (CLightEnv.cpp).
    void setEnable(int enable);
    void blendSlotAmbient(const ml::CCol4* color);
    void init();
    void selectSlot(u32 idx);
    void resetSlotIndex();
    void bindOrientedLight(const ml::CCol4* color, f32 angleX, f32 angleY);
    void bindAttenuatedLight(const ml::CCol4* color, const ml::CVec3* pos, f32 dist);
    void bindSpotLight(f32 angleX, f32 angleY, const ml::CCol4* color, const ml::CVec3* pos,
                       f32 dist, f32 cutoff);
    void upload(int idx);
    void exportSlotLights(CScnEnvLgtData* data, int slot);

    // Out-of-line copies: scnVlGetSlotFld / scnVlGetSlotPtr / scnVlSetSlotFld in CScnVirtualLight.
    u32 getSlotField(int idx) const { return mSlotFields[idx]; }
    CLight* getSlotPtr(int idx) const { return mSlotPtrs[idx]; }
    nw4r::g3d::LightSet getLightSet(u32 idx) { return mLightSetting.GetLightSet(idx); }
    void setSlotField(u32 val, int idx) { mSlotFields[idx] = val; }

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
    s32 mField1180;                               // +0x1180 samples blended into the slot color
    ml::CCol4 mSlotColors[4];                     // +0x1184
};
