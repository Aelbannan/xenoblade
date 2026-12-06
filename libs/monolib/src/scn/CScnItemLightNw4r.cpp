// Translation unit: monolib/src/scn/CScnItemLightNw4r
// Light item factory: names the light "Global(%d)" and registers it in the
// scene-item pool.

#include <types.h>
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include <monolib/util/FixStr.hpp>
#include "monolib/util/MemManager.hpp"

extern "C" {
    extern "C++" u32 CScnItemPool_hasFreeSlot(u8* pool, s32 kind);
    extern mtl::ALLOC_HANDLE Scn_CallUnk8C_V8(CScnLightItemHost* scene);
    extern "C++" u32 CScnItemPool_registerOtherList(u8* pool, u8* item);
}

extern "C" CScnItemLightNw4r* __ct__CScnItemLightNw4r(CScnLightItemHost* ths, int index,
                                                      void* pUserData) {
    if (CScnItemPool_hasFreeSlot((u8*)ths->mPool, 3) == 0) {
        return 0;
    }
    ml::FixStr<32> str(true);
    str.format("Global(%d)", index);
    CScnItemLightNw4r* light = new (Scn_CallUnk8C_V8(ths))
        CScnItemLightNw4r(ths, str.c_str(), index, pUserData);
    ((u32 (*)(u8*, void*, u32))CScnItemPool_registerOtherList)((u8*)ths->mPool, light, 0);
    return light;
}
