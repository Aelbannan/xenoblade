#pragma once

#include <types.h>
class CScn;
class CScnItemLight;
class CScnEnvLgtData;

// Scene light manager: selects an active light item from the scene pool.
class CScnLightMan {
public:
    CScnLightMan(CScn* scene);
    virtual ~CScnLightMan();
    void armSelectedLight(CScnEnvLgtData* env);
    void deactivateArmedLight();

    // +0x04
    CScn* mScene;              // +0x04
    CScnItemLight* mLight;     // +0x08
};
