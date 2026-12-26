#pragma once

#include <types.h>

class CScnItemModel;

#include "kyoshin/cf/object/IObjectInfo.hpp"
namespace cf {
class CfObjectActor;
class CfObjectEff;
class CfObjectModel;
class CfObjectMove;

// One 32-slot bank of effect slot state bitmasks (bit n = slot n of the bank).
struct CCharEffectSlotBits {
    u32 mActive;   // 0x00
    u32 mBlocked;  // 0x04
    u32 mRequest;  // 0x08
    u32 mRelease;  // 0x0C
    u32 mKill;     // 0x10
};

// Effects of a character: 44 slots, each with a target object, the effect asked for and the one loaded, a step interval
// and flags. The five words of bits for each 32 slots (active, blocked, request, release, kill) drive updateSlot.
//
// CCharEffectEne, Npc, Obj and Pc override createEffect, Pc also applyEffect. IObjectInfo is a private base: CfGameManager
// registers the effects as an IObjectInfo and the first two virtuals are those of that interface, but the RTTI lists no
// base, which rules out a public one only. The destructors are inline, their copies stand in CfGameManager.cpp, where
// the CfObjectImpl constructors use them first.
class CCharEffect : IObjectInfo {
public:
    // name-guess: bits of mFlags.
    enum Flag {
        FLAG_ENEMY = 0x1, // slots start by themselves (sSlotCheckFuncs), so they are looked at in every frame
        FLAG_CHANGED = 0x2, // a slot was started, stopped or killed; never cleared
        FLAG_FEW_CHECKS = 0x4 // of the checks only that of slot 3 counts
    };

    CCharEffect();
    virtual ~CCharEffect() {}
    virtual void releaseEffect(CfObjectEff* eff);                    // 0x0C
    virtual void update();                                           // 0x10
    virtual void vfunc14() {}                                        // 0x14
    virtual CfObjectEff* createEffect(u32 idx, s32 id) = 0;                // 0x18
    virtual void applyEffect(CfObjectEff* eff, u32 idx, u32 flags); // 0x1C

    void init(CfObjectMove* manager, CfObjectActor* battleObj);
    void setVisible(u32 enable);
    void detachAll();
    void startEffect(u32 idx, CfObjectModel* target, s16 id, u16 interval, u8 flags);
    void killEffect(u32 idx);
    void stopEffect(u32 idx);
    void clearWeaponEffects();
    void setAlpha(f32 alpha);
    void removeEffect(CfObjectEff* eff);
    bool hasEffect(int idx);
    void updateSlot(u32 idx);
    void detachModel(CScnItemModel* model);

    CfObjectEff* mEffects[44];   // 0x004
    CfObjectModel* mTargets[44]; // 0x0B4
    s16 mEffectIds[44];          // 0x164 requested effect id (-1: table default)
    s16 mLoadedIds[44];          // 0x1BC id of the effect currently loaded
    u16 mIntervals[44];          // 0x214 schedule step interval (0: default)
    u16 mFlags;                  // 0x26C Flag
    u8 mApplyFlags[44];          // 0x26E
    CfObjectMove* mManager;      // 0x29C
    CfObjectActor* mBattleObj;   // 0x2A0
    CCharEffectSlotBits mSlotBits[2]; // 0x2A4: slots 0-31, 0x2B8: slots 32-43
    CfObjectEff* mExtraEffects[8]; // 0x2CC
    u8 pad_2EC[0x10];            // 0x2EC
    u32 mField2FC;               // 0x2FC
};

class CCharEffectEne : public CCharEffect {
public:
    CCharEffectEne();
    virtual CfObjectEff* createEffect(u32 idx, s32 id);
};

class CCharEffectNpc : public CCharEffect {
public:
    CCharEffectNpc() {}
    virtual CfObjectEff* createEffect(u32 idx, s32 id);
};

class CCharEffectObj : public CCharEffect {
public:
    CCharEffectObj() {}
    virtual CfObjectEff* createEffect(u32 idx, s32 id);
};

class CCharEffectPc : public CCharEffect {
public:
    CCharEffectPc() {}
    virtual CfObjectEff* createEffect(u32 idx, s32 id);
    virtual void applyEffect(CfObjectEff* eff, u32 idx, u32 flags);
};

} // namespace cf

// Slot-check predicates run by cf::CCharEffect::updateSlot (sSlotCheckFuncs).
int CharEffAlwaysTrue(cf::CCharEffect* effect);
int CharEffAlwaysFalse(cf::CCharEffect* effect);
