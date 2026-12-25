// Translation unit: monolib/src/scn/CScnItemLightNw4r
// nw4r-backed light item, plus its factory (names the light "Global(%d)" and
// registers it in the scene-item pool).

#include "monolib/scn/CScn.hpp"
#include <types.h>
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include <monolib/util/FixStr.hpp>
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScnItemPool.hpp"

CScnItemLightNw4r::~CScnItemLightNw4r() {}

// Import this light's nw4r light setting into the scene root, then clear
// the dirty flag.
void CScnItemLightNw4r::apply() {
    mpScnRoot->mLightSetting.Import(mEnv.mLightSetting);
    mDirty = 0;
}

CScnItemLightNw4r* createItemLightNw4r(CScn* scene, int index, void* pUserData) {
    if (scene->mItemPool->hasFreeSlot(CScnItem::ITEM_LIGHT) == 0) {
        return nullptr;
    }
    ml::FixStr<32> str(true);
    str.format("Global(%d)", index);
    CScnItemLightNw4r* light = new (scene->getGroupHandle())
        CScnItemLightNw4r(scene, str.c_str(), index, pUserData);
    scene->mItemPool->registerOtherList(light, nullptr);
    return light;
}
