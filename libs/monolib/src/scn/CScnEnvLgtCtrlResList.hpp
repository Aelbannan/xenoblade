#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"
#include "monolib/util/reslist.hpp"

class CLightEnv;
class CScnEnvLgtData;

class IScnEnvCtl;

class CScn;

struct CScnBlend;
class CScnBloom;
class CScnBloomView;

// The environment light controllers of a scene, with the filters they control. (name-guess)
struct CScnEnvLgtCtrlResList {
    CScnEnvLgtCtrlResList(CScn* owner);
    ~CScnEnvLgtCtrlResList();

    enum Flag {
        FLAG_HAS_CONTROLLERS = 0x2,
        FLAG_INDOOR = 0x4,        // the camera is indoors
        FLAG_FILTERS = 0x8,       // the filters exist
        FLAG_INDOOR_FOG = 0x10,   // the fog that is loaded
        FLAG_OUTDOOR_FOG = 0x20,
        FLAG_NO_FOG = 0x40,
        FLAG_TEST_INDOOR = 0x80,  // look what the camera is over
        FLAG_ADVANCED = 0x100,
        FLAG_GROUND_NO_FOG = 0x200,
        FLAG_FOG_30 = 0x400       // use fog 30 (name-guess)
    };

    CFlag32 mFlags;                // +0x00
    CScn* mOwner;                  // +0x04
    reslist<IScnEnvCtl*> mCtrls;   // +0x08
    CScnBlend* mBlend;             // +0x28
    CScnBloom* mBloom;             // +0x2C
    CScnBloomView* mSceneBloom;    // +0x30
    f32 mBlendTint;                // +0x34 eased by updateBlend
    f32 mBlendLevel;               // +0x38 eased by updateBlend
    int mTime;                     // +0x3C time of day, in seconds
    int mIndoorTestCount;             // +0x40 frames in a row whose test contradicts FLAG_INDOOR

    IScnEnvCtl* createController(void* data, s32 lightCap);
    void removeController(IScnEnvCtl* target);
    void setWeather(s32 weather, float frames);
    void dispatchEnv(CLightEnv* env);
    void enableFilters(int enable);
    void showBlend(int show);
    bool hasControllers() const { return mFlags.test(FLAG_HAS_CONTROLLERS); }
    bool isIndoor() const { return mFlags.test(FLAG_INDOOR); }
    void showSceneBloom(int show);
    u32 advanceControllers();
    void exportToModel(CScnEnvLgtData* data, const ml::CVec3* pos, float radius);
    void setTime(u32 time);
    void importFogs();
    void loadModelLights(CScnEnvLgtData* lights);
    void loadSceneLights();
    void useIndoorFog();
    void useOutdoorFog();
    void useNoFog();
    void blendFogs(float indoorRate);
    void updateBlend(int indoor);
    void updateFilters();
    void updateSlots();
    void resetFilters();
    void enableLight(int id, int enable);
    void fadeLight(int id, int fadeIn, float frames);
};
