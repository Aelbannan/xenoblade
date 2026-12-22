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

extern "C" CScnItemLightNw4r* __ct__CScnItemLightNw4r(CScn* ths, int index,
                                                      void* pUserData) {
    if (ths->mItemPool->hasFreeSlot(3) == 0) {
        return 0;
    }
    ml::FixStr<32> str(true);
    str.format("Global(%d)", index);
    CScnItemLightNw4r* light = new (ths->getGroupHandle())
        CScnItemLightNw4r(ths, str.c_str(), index, pUserData);
    ths->mItemPool->registerOtherList(light, 0);
    return light;
}
