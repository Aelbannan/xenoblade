#include <types.h>
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"
#include "monolib/scn/CScnItemPool.hpp"

// Creates the scene's default light (the scene makes only one of them), then takes
// the pool's light with index 0 as the active one.
CScnLightMan::CScnLightMan(CScn* scene) {
    CScnItemLight* item;

    mScene = scene;
    for (int i = 0; i < 1; i++) {
        mLight = createItemLight(mScene, i, this);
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

void CScnLightMan::loadModelLights(CScnEnvLgtData* lights) {
    lights->load();
    mLight->mDirty = 1;
}

// Loads the lights of the scene again after those of a model.
void CScnLightMan::loadSceneLights() {
    CScnItemLight* light = mLight;
    if (light->mDirty) {
        light->mEnv.upload(0);
        mLight->mDirty = 0;
    }
}

void applyLightMan(CScnLightMan* lightMan) {
    lightMan->mLight->apply();
}
