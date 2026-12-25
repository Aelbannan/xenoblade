#pragma once

#include <types.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/core/CSchedule.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"

namespace cf { class CfObjectActor; }


// PcEffect07 effect entries (stride 0x18):
//   +0x00: effect object pointer
//   +0x04: active flag (s16)
//   +0x06: aux s16 cleared together with active
//   +0x08: transform matrix pointer
//   +0x0C: slot ID (u8)
struct PcEffectEntry {
    PcEffectEntry() : mObj(NULL), mActive(0), mFrames(0), mMat(NULL), mId(0), mFramesLeft(0), mSignal(0) {}
    /* 0x00 */ cf::CfObjectEff* mObj;
    /* 0x04 */ s16 mActive;
    /* 0x06 */ s16 mFrames;
    /* 0x08 */ ml::CMat34* mMat;
    /* 0x0C */ u8 mId;
    /* 0x0D */ u8 _0D[3];
    /* 0x10 */ u32 mFramesLeft;
    /* 0x14 */ u8 mSignal;
    /* 0x15 */ u8 _15[3];
};

// Imports from other TUs used by this TU's free functions.




namespace cf {

// Effect interface (retail RTTI "cf::IPcEffect", base at +4; CfObjectImplPc
// keeps the bank through this base). Slot order from the retail secondary
// vtable group: dtor, schedule fetch, update, tick.
class __declspec(novtable) IPcEffect {
public:
    virtual ~IPcEffect() {}
    // name-guess: slot names follow the CPcEffect07 implementations.
    virtual CfObjectEff* createEffect(s32 id, s32 sel, s32 amount, s32 unused) = 0;
    virtual void update() = 0;
    virtual void tick() = 0;
};

// Primary base: cf::IObjectInfo ({dtor, releaseEffect}); every spawned
// effect keeps the bank in CfObjectEff::mListener and calls releaseEffect when
// it is torn down. Private: retail RTTI lists only cf::IPcEffect.
class CPcEffect07 : private IObjectInfo, public IPcEffect {
public:
    CPcEffect07(CfObjectActor* actor);
    virtual ~CPcEffect07();
    virtual void releaseEffect(CfObjectEff* pEffect);
    virtual CfObjectEff* createEffect(s32 id, s32 sel, s32 amount, s32 unused);
    virtual void tick();
    virtual void update();

    static s32 spawn(u32 type, s32 slot);
    static int spawnBankByte();
    static int getBankByte();
    static s32 getSlotEffectId(int index);
    static int findActiveEntryId(int index);
    static u32 countSlots(u32 index);
    static s32 start(u32 handle, s32 index, s32 bankByte, s32 amount);
    static s32 getFirstFreeSlot();
    static int isSlotActive(int index);
    static int hasActiveSlot();
    static int countActiveSlots();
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



namespace cf {
class CPcEffect07;
}


// name-guess: CPcEffect07 bank singleton (sole retail .sbss object, 0x80664398).
extern cf::CPcEffect07* gpPcEffectData;
