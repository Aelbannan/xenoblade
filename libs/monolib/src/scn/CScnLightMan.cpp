// Decompiled for monolib/src/scn/CScnLightMan

#include <types.h>
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/scn/CScnItemPool.hpp"

// Flat retail helpers (C linkage keeps the exact retail symbol names).
// Retail references this helper under its unmangled C name.

// OPEN ITEM: the statements match retail, but its instruction order does not:
// ours stores the vptr after `li r4,0` and needs one extra `mr` (0xC4 vs 0xC0).
// Only `#pragma scheduling 603` reproduces it, and no other unit supports that
// pragma, so it is not used here.
CScnLightMan::CScnLightMan(CScn* scene) {
    CScnItemLight* item;

    mScene = scene;
    item = constructItemLightNw4r(scene, 0, this);
    mLight = item;

    // Walk the scene pool's light-item list; keep the last item whose id is
    // zero as the active light (the one that gets armed by CLightEnv::setEnable).
    CScnLightList* list = (CScnLightList*)mScene->mItemPool->lookupSubPool(3);
    CScnLightNode* node = list->sentinel->next;
    while (node != list->sentinel) {
        item = node->item;
        item->mEnv.setEnable(item->mIndex == 0);
        if (item->mIndex == 0) {
            mLight = item;
        }
        node = node->next;
    }
}

CScnLightMan::~CScnLightMan() {}

// Arms the selected light item: applies env's light rig, then sets the arm
// flag (+0x121c) of the current light item.
void CScnLightMan::armSelectedLight(CScnEnvLgtData* env) {
    env->applyLightRig();
    mLight->mDirty = 1;
}

// Selects the active light: if the current pool light is armed, deactivate
// its param block (CLightEnv::upload) and clear the arm flag.
void CScnLightMan::deactivateArmedLight() {
    CScnItemLight* light = mLight;
    if (light->mDirty) {
        light->mEnv.upload(0);
        mLight->mDirty = 0;
    }
}

// Applies the selected light item (CScnItem::apply, vtable slot 0x14).
void LightManInvokeLightV3(CScnLightMan* ths) {
    ths->mLight->apply();
}
