// Decompiled for monolib/src/scn/CScnLightMan

#include <types.h>
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"

// Flat retail helpers (C linkage keeps the exact retail symbol names).
CScnItemLight* constructItemLightNw4r(u8* param, int val);
extern "C" CScnLightList* CScnItemPool_lookupSubPool(u8* pool, int kind);  // scene-pool list accessor
extern "C" void setLightEnvEnable(u8* ths, int val);
extern "C" void uploadLightEnv(u8* ths, int val);
// Retail references this helper under its unmangled C name.
extern "C" void ScnEnvLgt_ApplyLightRig(u8* ths);

// OPEN ITEM: retail also passes `this` in r5 to the light factory (the
// 8-byte wrapper forwards it untouched), and stores the vptr before the
// argument set-up; a three-argument call here grows the ctor by one `mr`
// (vptr store scheduled after `li r4,0`), so the two-argument shape stays
// until the source form that reproduces retail's scheduling is found.
CScnLightMan::CScnLightMan(CScnLightParam* param) {
    CScnItemLight* item;

    mParam = param;
    item = constructItemLightNw4r((u8*)param, 0);
    mLight = item;

    // Walk the scene pool's light-item list; keep the last item whose id is
    // zero as the active light (the one that gets armed by setLightEnvEnable).
    CScnLightList* list = CScnItemPool_lookupSubPool(mParam->mPool, 3);
    CScnLightNode* node = list->sentinel->next;
    while (node != list->sentinel) {
        item = node->item;
        setLightEnvEnable(&item->_14[0], (u32)__cntlzw(item->id10) >> 5);
        if (item->id10 == 0) {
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
    ths->mLight->flag121C = 1;
}

// Selects the active light: if the current pool light is armed, deactivate
// its param block (uploadLightEnv) and clear the arm flag.
// Flat retail symbol; declared extern "C" in CScnEnvLgtCtrl.hpp.
void LightManDeactivateArmedLight(CScnLightMan* ths) {
    CScnItemLight* light = ths->mLight;
    if (light->flag121C) {
        uploadLightEnv(&light->_14[0], 0);
        ths->mLight->flag121C = 0;
    }
}

// Virtual dispatch thunk: invokes slot 3 of the object at +0x8 (flat retail
// symbol, declared in CScnRootNw4r.hpp). VTarget models the callee vtable:
// v_i sits at vtable offset 8+4*i. No virtual dtor: retail emits none here.
struct VTarget {
    virtual void v0() = 0;
    virtual void v1() = 0;
    virtual void v2() = 0;
    virtual void v3() = 0;
    virtual void v4() = 0;
    virtual void v5() = 0;
    virtual void v6() = 0;
    virtual void v7() = 0;
    virtual void v8() = 0;
    virtual void v9() = 0;
    virtual void v10() = 0;
};

void LightManInvokeLightV3(CScnLightMan* ths) {
    VTarget* obj = (VTarget*)ths->mLight;
    obj->v3();
}
