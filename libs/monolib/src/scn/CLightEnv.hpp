#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/scn/CLight.hpp"
#include "monolib/util/MemManager.hpp"
#include <nw4r/g3d/g3d_light.h>

class CScnEnvLgtData;

// Not in g3d_state.h.
namespace nw4r {
namespace g3d {
namespace G3DState {
void SetLightObj(const LightObj& rLightObj, int idx);
}
}
}

// The lights of a scene, in four slots of eight.
class CLightEnv {
public:
    // name-guess
    enum Slot {
        SLOT_MODEL = 0,
        SLOT_MAP_AMBIENT = 1,
        SLOT_MAP = 2,
        SLOT_INDOOR = 3, // models and map, whatever the time of the day
        SLOT_NUM = 4
    };

    CLightEnv(mtl::ALLOC_HANDLE handle);
    ~CLightEnv();

    void setEnable(int enable);
    void blendSlotAmbient(const ml::CCol4* color);
    void init();
    void selectSlot(u32 idx);
    void resetSlotIndex();
    void bindOrientedLight(const ml::CCol4* color, f32 angleX, f32 angleY);
    void bindAttenuatedLight(const ml::CCol4* color, const ml::CVec3* pos, f32 dist);
    void bindSpotLight(const ml::CCol4* color, f32 angleX, f32 angleY, const ml::CVec3* pos,
                       f32 dist, f32 cutoff);
    void upload(int idx);
    void exportSlotLights(CScnEnvLgtData* data, int slot);

    u32 getSlotUsed(int idx) const { return mSlotUsed[idx]; }
    u32 getSlotMax(int idx) const { return mSlotMax[idx]; }
    CLight* getSlotPtr(int idx) const { return mSlotPtrs[idx]; }
    nw4r::g3d::LightSet getLightSet(u32 idx) { return mLightSetting.GetLightSet(idx); }
    void setSlotUsed(u32 val, int idx) { mSlotUsed[idx] = val; }

    nw4r::g3d::LightObj mGxLights[0x20];          // +0x000..0x880
    nw4r::g3d::AmbLightObj mAmbLight[0x20];       // +0x880..0x900
    nw4r::g3d::LightSetData mLightSetData[0x4];   // +0x900..0x930
    nw4r::g3d::LightSetting mLightSetting;        // +0x930..0x940
    CLight mSlotLights0[8];                       // +0x940
    CLight mSlotLights1[8];                       // +0xB40
    CLight mSlotLights2[8];                       // +0xD40
    CLight mSlotLights3[8];                       // +0xF40..0x1140
    CLight* mSlotPtrs[4];                         // +0x1140
    u32 mSlotMax[4];                           // +0x1150 lights there are
    u32 mSlotUsed[4];                           // +0x1160 lights in use
    s32 mFirstDirLight;                               // +0x1170 in the model slot, -1 = none
    u8 mLightEnable;                                 // +0x1174 of the lights added next
    u8 pad_0x1175[3];                               // +0x1175
    mtl::ALLOC_HANDLE mAllocHandle;                           // +0x1178
    u32 mCurSlot;                               // +0x117C -1 = none
    s32 mAmbientCount;                               // +0x1180 ambient colours in the slot so far
    ml::CCol4 mSlotColors[4];                     // +0x1184
};
