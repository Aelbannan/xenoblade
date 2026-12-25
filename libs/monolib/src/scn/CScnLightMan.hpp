#pragma once

#include <types.h>
class CScn;
class CScnItemLight;
class CScnEnvLgtData;

// Holds the light item of the scene.
class CScnLightMan {
public:
    CScnLightMan(CScn* scene);
    virtual ~CScnLightMan();
    void loadModelLights(CScnEnvLgtData* lights);
    void loadSceneLights();
    void apply();
    CScnItemLight* getLight() const { return mLight; }

    CScn* mScene;              // +0x04
    CScnItemLight* mLight;     // +0x08
};
