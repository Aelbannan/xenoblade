#pragma once

#include <types.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/core/CSchedule.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"

namespace cf { class CfObjectActor; class CfObjectModel; }


// One effect of character 7.
struct PcEffectEntry {
    PcEffectEntry() : mObj(nullptr), mActive(0), mFrames(0), mMat(nullptr), mId(0), mFramesLeft(0), mSignal(0) {}
    /* 0x00 */ cf::CfObjectEff* mObj;
    /* 0x04 */ s16 mActive;
    /* 0x06 */ s16 mFrames;
    /* 0x08 */ ml::CMat34* mMat;
    /* 0x0C */ u8 mId;
    /* 0x0D */ u8 pad_0D[3];
    /* 0x10 */ u32 mFramesLeft;
    /* 0x14 */ u8 mSignal;
    /* 0x15 */ u8 pad_15[3];
};




namespace cf {

// Interface through which CfObjectImplPc keeps the effects of character 7.
class __declspec(novtable) IPcEffect {
public:
    virtual ~IPcEffect() {}
    // name-guess: slot names follow the CPcEffect07 implementations.
    virtual CfObjectEff* createEffect(s32 id, s32 sel, s32 amount, s32 unused) = 0;
    virtual void update() = 0;
    virtual void tick() = 0;
};

// Effects of character 7. Every effect keeps this object in CfObjectEff::mListener and calls releaseEffect when it
// goes. IObjectInfo is private: the RTTI lists only cf::IPcEffect.
class CPcEffect07 : private IObjectInfo, public IPcEffect {
public:
    CPcEffect07(CfObjectActor* actor);
    virtual ~CPcEffect07();
    virtual void releaseEffect(CfObjectEff* pEffect);
    virtual CfObjectEff* createEffect(s32 id, s32 sel, s32 amount, s32 unused);
    virtual void tick();
    virtual void update();

    // name-guess: these functions.
    static s32 spawn(u32 type, s32 slot);
    static int spawnLast();
    static int getLastType();
    static s32 getType(int index);
    static int getWaitingType(int index);
    static u32 countWaitingOf(u32 type);
    static s32 start(CfObjectModel* target, s32 index, s32 signal, s32 amount);
    static s32 findFreeSlot();
    static bool isWaiting(int index);
    static bool hasEffect();
    static int countWaiting();
    static void freeAll(CPcEffect07* data);
    static void dropPending(CPcEffect07* data);

    u32 mField08;                 // 0x08
    CfObjectActor* mActor;      // 0x0C: owning actor (effects load through its CfObjectMove base)
    PcEffectEntry mEntries[3];    // 0x10-0x58: effect entries (stride 0x18)
    u8 mLastType;                // 0x58
    f32 mSpawnCooldown;                 // 0x5C
    f32 mStartCooldown;                 // 0x60

    enum EffectType {
        PC_EFFECT_TYPE_NONE = 0,
        PC_EFFECT_TYPE_4 = 4,
        PC_EFFECT_TYPE_5 = 5,
        PC_EFFECT_TYPE_6 = 6,
        PC_EFFECT_TYPE_7 = 7,
        PC_EFFECT_TYPE_8 = 8,
        PC_EFFECT_TYPE_9 = 9
    };
};  // size 0x64 (CfObjectImplPc allocates 0x64)

} // namespace cf





// name-guess
extern cf::CPcEffect07* gpPcEffectData;
