// Decompiled for monolib/src/scn/CScnLightMan

#include <types.h>
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"

// Flat retail helpers (C linkage keeps the exact retail symbol names).
extern "C" void setLightEnvEnable(CLightEnv* env, int enable);
extern "C" void uploadLightEnv(CLightEnv* env, int idx);
// Retail references this helper under its unmangled C name.
extern "C" void ScnEnvLgt_ApplyLightRig(u8* ths);

// OPEN ITEM: retail also passes `this` in r5 to the light factory (the
// 8-byte wrapper forwards it untouched), and stores the vptr before the
// argument set-up; a three-argument call here grows the ctor by one `mr`
// (vptr store scheduled after `li r4,0`), so the two-argument shape stays
// until the source form that reproduces retail's scheduling is found.
CScnLightMan::CScnLightMan(CScn* scene) {
    CScnItemLight* item;

    mScene = scene;
    item = constructItemLightNw4r(scene, 0);
    mLight = item;

    // Walk the scene pool's light-item list; keep the last item whose id is
    // zero as the active light (the one that gets armed by setLightEnvEnable).
    CScnLightList* list = (CScnLightList*)CScnItemPool_lookupSubPool(mScene->mItemPool, 3);
    CScnLightNode* node = list->sentinel->next;
    while (node != list->sentinel) {
        item = node->item;
        setLightEnvEnable(&item->mEnv, item->mIndex == 0);
        if (item->mIndex == 0) {
            mLight = item;
        }
        node = node->next;
    }
}

CScnLightMan::~CScnLightMan() {}

// Arms the selected light item: runs the helper on arg2, then sets the arm
// flag (+0x121c) of the item pointer held at +0x8 of arg1.
extern "C" void LightManArmSelectedLight(CScnLightMan* ths, u8* arg2) {
    ScnEnvLgt_ApplyLightRig(arg2);
    ths->mLight->mDirty = 1;
}

// Selects the active light: if the current pool light is armed, deactivate
// its param block (uploadLightEnv) and clear the arm flag.
// Flat retail symbol; declared extern "C" in CScnEnvLgtCtrl.hpp.
void LightManDeactivateArmedLight(CScnLightMan* ths) {
    CScnItemLight* light = ths->mLight;
    if (light->mDirty) {
        uploadLightEnv(&light->mEnv, 0);
        ths->mLight->mDirty = 0;
    }
}

// Applies the selected light item (CScnItem::apply, vtable slot 0x14).
void LightManInvokeLightV3(CScnLightMan* ths) {
    ths->mLight->apply();
}
