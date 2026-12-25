#pragma once

#include <types.h>
#include "monolib/scn/CLight.hpp"
#include <nw4r/g3d/g3d_light.h>

// The lights that shine on one model. The colour of the ground under the model tints them, and
// tells whether it stands indoors, where the time of the day does not matter.
class CScnEnvLgtData {
public:
    // name-guess
    enum Flag {
        FLAG_INDOOR = 0x1,
        FLAG_TINT_CHANGED = 0x2,   // for updateColor
        FLAG_STARTED = 0x4,        // the model has been visible: changes are eased
        FLAG_GROUND = 0x8,         // look for the ground at all
        FLAG_NO_GROUND = 0x10,     // outdoors, without a tint
        FLAG_NO_FOG = 0x20,
        FLAG_GROUND_KNOWN = 0x40,  // mGroundPos and mGroundColor are valid
        FLAG_FORCE_OUTDOOR = 0x80,
        FLAG_FORCE_INDOOR = 0x100
    };

    CScnEnvLgtData();
    ~CScnEnvLgtData();

    // Const, so that mFlags is read again after the test.
    bool isFlag(u32 flag) const { return mFlags.test(flag); }
    void setFlag(u32 flag, int enable) {
        if (enable) {
            mFlags.set(flag);
        } else {
            mFlags.reset(flag);
        }
    }
    bool isIndoor() const { return mFlags.test(FLAG_INDOOR); }
    u32 getLightCount() const { return mLightCount; }
    CLight* getLight(u32 index) { return &mLights[index]; }

    CScnEnvLgtData& operator=(const CScnEnvLgtData& rhs);
    void initLights();
    void clearLights();
    void onUpdate();
    void load();
    void applyScales();
    void updateGround(const ml::CVec3* pos, int visible, f32 depth, int enabled);
    void updateColor();
    void forceOutdoor(int enable);
    void forceIndoor(int enable);

    CLight mLights[8];                 // 0x000
    nw4r::g3d::LightObj mLightObjs[8]; // 0x200
    ml::CVec3 mGroundPos;              // 0x420 where the ground was looked for last
    ml::CVec3 mGroundColor;            // 0x42C 0.5 is neutral
    ml::CVec3 mAmbient;                // 0x438 of the scene
    ml::CVec3 mTint;                   // 0x444 follows mGroundColor
    ml::CVec3 mColor;                  // 0x450 ambient colour with the tint
    ml::CVec3 mPrevAmbient;            // 0x45C before the change between indoors and outdoors
    f32 mPrevRate;                     // 0x468 share of mPrevAmbient, falls to 0
    f32 mIndoorRate;                   // 0x46C follows FLAG_INDOOR, 0 to 1
    f32 mIndoorAmbientScale;           // 0x470
    f32 mOutdoorAmbientScale;          // 0x474
    f32 mIndoorLightScale;             // 0x478
    f32 mOutdoorLightScale;            // 0x47C
    s32 mLightCount;                   // 0x480
    CFlag32 mFlags;                    // 0x484
};
