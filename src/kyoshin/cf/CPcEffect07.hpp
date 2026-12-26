#pragma once

#include <types.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/core/CSchedule.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"

namespace cf { class CfObjectActor; class CfObjectModel; }


// One of the elements around Melia.
struct PcEffectEntry {
    // name-guess: values of mState.
    enum State {
        STATE_EMPTY = 0,
        STATE_WAITING = 1, // floats around her
        STATE_RELEASED = 2 // on its way to the target
    };

    PcEffectEntry() : mObj(nullptr), mState(STATE_EMPTY), mFrames(0), mMat(nullptr), mElement(0), mDelay(0), mIsBoosted(0) {}
    /* 0x00 */ cf::CfObjectEff* mObj;
    /* 0x04 */ s16 mState;
    /* 0x06 */ s16 mFrames;   // since the release
    /* 0x08 */ ml::CMat34* mMat;
    /* 0x0C */ u8 mElement;     // cf::Element
    /* 0x0D */ u8 pad_0D[3];
    /* 0x10 */ u32 mDelay;      // frames until the released effect gets its signal
    /* 0x14 */ u8 mIsBoosted;   // released with FULL_TP
    /* 0x15 */ u8 pad_15[3];
};




namespace cf {

// Interface through which CfObjectImplPc keeps the elements of Melia.
class __declspec(novtable) IPcEffect {
public:
    virtual ~IPcEffect() {}
    // name-guess: slot names follow the CPcEffect07 implementations.
    virtual CfObjectEff* createEffect(s32 slot, s32 effectId, s32 interval, s32 flags) = 0;
    virtual void update() = 0;
    virtual void tick() = 0;
};

// The elements that Melia (character 7) has called and not yet let go, up to three. Every effect keeps this object in CfObjectEff::mListener and calls releaseEffect when it
// goes. IObjectInfo is private: the RTTI lists only cf::IPcEffect.
class CPcEffect07 : private IObjectInfo, public IPcEffect {
public:
    CPcEffect07(CfObjectActor* actor);
    virtual ~CPcEffect07();
    virtual void releaseEffect(CfObjectEff* pEffect);
    virtual CfObjectEff* createEffect(s32 slot, s32 effectId, s32 interval, s32 flags);
    virtual void tick();
    virtual void update();

    // name-guess: these functions.
    static s32 spawn(u32 element, s32 slot);
    static int spawnLast();
    static int getLastElement();
    static s32 getElement(int slot);
    static int getWaitingElement(int slot);
    static u32 countElement(u32 element);
    static s32 start(CfObjectModel* target, s32 slot, s32 boosted, s32 delay);
    static s32 findFreeSlot();
    static bool isWaiting(int slot);
    static bool hasEffect();
    static int countWaiting();
    static void freeAll(CPcEffect07* data);
    static void dropPending(CPcEffect07* data);

    u32 mField08;                 // 0x08
    CfObjectActor* mActor;      // 0x0C: owning actor (effects load through its CfObjectMove base)
    PcEffectEntry mEntries[3];    // 0x10
    u8 mLastElement;            // 0x58: cf::Element of the last one that was called
    f32 mSpawnCooldown;         // 0x5C: frames until the next one can be called
    f32 mStartCooldown;         // 0x60: frames until the next one can be let go
};  // size 0x64 (CfObjectImplPc allocates 0x64)

} // namespace cf





// name-guess
extern cf::CPcEffect07* gpPcEffectData;
