#pragma once

#include <types.h>
class CScn;
class CScnItemLight;
class CScnEnvLgtData;

// A node in the light-manager's circular linked list.
// +0x00: next link, +0x08: the item.
struct CScnLightNode {
    CScnLightNode* next;           // +0x00
    u32 _04;                       // +0x04
    CScnItemLight* item;           // +0x08
};

// List handle returned by the scene-item-pool accessor (CScnItemPool_lookupSubPool).
// +0x04 holds the circular-list sentinel.
struct CScnLightList {
    u32 _00;                       // +0x00
    CScnLightNode* sentinel;       // +0x04
};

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
