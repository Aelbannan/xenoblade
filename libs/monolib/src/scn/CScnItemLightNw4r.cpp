// Translation unit: monolib/src/scn/CScnItemLightNw4r
// Light item factory: names the light "Global(%d)" and registers it in the
// scene-item pool.

#include "monolib/scn/CScn.hpp"
#include <types.h>
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include <monolib/util/FixStr.hpp>
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScnItemPool.hpp"

extern "C" CScnItemLightNw4r* __ct__CScnItemLightNw4r(CScn* ths, int index,
                                                      void* pUserData) {
    if (CScnItemPool_hasFreeSlot((u8*)ths->mItemPool, 3) == 0) {
        return 0;
    }
    ml::FixStr<32> str(true);
    str.format("Global(%d)", index);
    CScnItemLightNw4r* light = new (ths->getGroupHandle())
        CScnItemLightNw4r(ths, str.c_str(), index, pUserData);
    CScnItemPool_registerOtherList((u8*)ths->mItemPool, light, 0);
    return light;
}
