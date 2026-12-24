// Decompiled for monolib/src/scn/CScnLightMan

#include <types.h>
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/scn/CScnItemPool.hpp"

// Creates the scene's default light (the scene makes only one of them), then takes
// the pool's light with index 0 as the active one.
CScnLightMan::CScnLightMan(CScn* scene) {
    CScnItemLight* item;

    mScene = scene;
    for (int i = 0; i < 1; i++) {
        mLight = constructItemLightNw4r(mScene, i, this);
    }

    CScnItemList* list = mScene->mItemPool->lookupSubPool(3);
    for (CScnItemNode* node = list->mStartNodePtr->mNext; node != list->mStartNodePtr; node = node->mNext) {
        item = (CScnItemLight*)node->mItem;
        item->mEnv.setEnable(item->mIndex == 0);
        if (item->mIndex == 0) {
            mLight = item;
        }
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
