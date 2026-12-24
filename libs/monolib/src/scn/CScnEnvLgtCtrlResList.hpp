#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"
#include "monolib/util/reslist.hpp"

class CLightEnv;
class CScnEnvLgtData;

class IScnEnvCtl;

typedef _reslist_node<IScnEnvCtl*> CScnEnvLgtCtrlListNode;

class CScn;

struct CScnBlend;
class CScnBloom;
class CScnBloomView;

// The environment light controllers of a scene, with the filters they control. (name-guess)
struct CScnEnvLgtCtrlResList {
    CScnEnvLgtCtrlResList(CScn* owner);
    ~CScnEnvLgtCtrlResList();

    // mFlags: 0x2 has controllers, 0x4 under a roof, 0x8 filters created, 0x10/0x20/0x40 fog of view 0 /
    // view 1 / none is set, 0x80 test for a roof, 0x100 lights were stepped, 0x400 fog 30 is used
    CFlag32 mFlags;                // +0x00
    CScn* mOwner;                  // +0x04
    reslist<IScnEnvCtl*> mCtrls;   // +0x08
    CScnBlend* mBlend;             // +0x28
    CScnBloom* mBloom;             // +0x2C
    CScnBloomView* mSceneBloom;    // +0x30
    f32 mBlendTint;                // +0x34 eased by scnLgtPushSlotBlend
    f32 mBlendLevel;               // +0x38 eased by scnLgtPushSlotBlend
    int mTime;                     // +0x3C time of day, in seconds
    int mSurfaceCount;             // +0x40 frames since the roof test changed

    IScnEnvCtl* scnLgtCreateEnvController(void* data, s32 lightCap);
    void scnLgtRemoveLgtItem(IScnEnvCtl* target);
    void scnLgtPushLgtValue(s32 flag, float f);
    void dispatchEnv(CLightEnv* env);
    void scnLgtSetBlendBloom(int init);
    void scnLgtSetSinkBit1(int flag);
    bool isSinkBit1() const { return mFlags.test(2); }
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
    void setLightBit(int bit, int clear);
    void startLightFade(int slot, int dir, float duration);
};
