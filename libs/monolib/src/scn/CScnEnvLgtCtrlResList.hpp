#pragma once

#include <types.h>
#include "monolib/util/reslist.hpp"

class CLightEnv;
class CScnEnvLgtData;

// Env-controller list owner (the object at CScn+0x7C). Split out of
// CScnEnvLgtCtrl.hpp so scene-side TUs (CScn, CTaskEnvironment, ...) can use the
// real owner type without pulling in the whole light-controller header.

// Light-item ring entries (real interface defined in CScnEnvLgtCtrl.hpp).
class IScnEnvCtl;

// Ring-list node for the light-item ring of the env-controller list owner
// (CScnEnvLgtCtrlResList::base, sentinel pointer at owner+0x0C).
typedef _reslist_node<IScnEnvCtl*> CScnEnvLgtCtrlListNode;

class CScn;

// The blend/bloom filter pair owned by the reslist (~CScnEnvLgtCtrlResList
// releases them) and the scene bloom it resets.
struct CScnBlend;
class CScnBloom;
class CScnBloomView;

// name-guess: CScnEnvLgtCtrlResList (no retail/jp name; the owner is
// non-polymorphic, so it has no RTTI string). The scene's env-light controller
// list owner (CScn::mLgtCtrl, CScn+0x7C). Holds an 8-byte prefix (flags word +
// scene-owner pointer) ahead of the embedded reslist<IScnEnvCtl*> at +0x08
// (whose mStartNodePtr at +0x0C is the light-item ring sentinel walked by the
// scnLgt* owner functions), then the fields at +0x28..+0x40 (the blend/bloom
// pair released by the destructor, the light-param control, the slot-blend pair
// and the flash counter).
struct CScnEnvLgtCtrlResList {
    CScnEnvLgtCtrlResList(CScn* owner);
    ~CScnEnvLgtCtrlResList();

    union {
        u32 mCount;                        // +0x00 interface vtable slot / count
        u32 flags;                         // +0x00 flags view (bit 3 = blend/bloom pair)
    };
    CScn* mOwner;                      // +0x04 owning scene
    reslist<IScnEnvCtl*> base;         // +0x08 embedded reslist<IScnEnvCtl*>
    CScnBlend* field_0x28;             // +0x28 blend filter (scnLgtSetBlendBloom allocates it)
    CScnBloom* field_0x2C;             // +0x2C bloom filter
    CScnBloomView* field_0x30;         // +0x30 the scene bloom (CScn::getBloom)
    f32 field_0x34;                    // +0x34 slot-blend weight (scnLgtPushSlotBlend)
    f32 field_0x38;                    // +0x38 slot-blend direction (scnLgtPushSlotBlend)
    int field_0x3C;                    // +0x3C light bound word (scnLgtBindLightArg)
    u32 field_0x40;                    // +0x40 flash step counter (scnLgtUpdateSceneLights)
    IScnEnvCtl* scnLgtCreateEnvController(void* data, s32 lightCap);
    void scnLgtRemoveLgtItem(IScnEnvCtl* target);
    void scnLgtPushLgtValue(s32 flag, float f);
    void dispatchEnv(CLightEnv* env);
    void scnLgtSetBlendBloom(int init);
    void scnLgtSetSinkBit1(int flag);
    bool isSinkBit1() const { return (flags & 2) != 0; }
    void scnLgtSetParamIdle(int flag);
    u32 scnLgtStepLightItems();
    void scnLgtGatherLights(CScnEnvLgtData* data, const ml::CVec3* pos, float f);
    void scnLgtBindLightArg(u32 arg);
    void scnLgtApplyFogByte();
    void scnLgtDeactLightMan(CScnEnvLgtData* lgt);
    void scnLgtRefreshLightMan();
    void scnLgtEnterMode10();
    void scnLgtEnterMode20();
    void scnLgtPushFogNone();
    void scnLgtScaleLgtRing(float f);
    void scnLgtPushSlotBlend(int flag);
    void scnLgtUpdateSceneLights();
    void scnLgtBindCamera();
    void scnLgtResetLightState();
    void CallLightV26(void* a, void* b);
    void CallLightV27(void* a, void* b, float f);
};
