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

// Effects of a character: SLOT_COUNT slots, each with a target object, the effect asked for and the one loaded, a step
// interval and flags. The five words of bits for each 32 slots (active, blocked, request, release, kill) drive
// updateSlot.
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
        FLAG_FEW_CHECKS = 0x4 // of the checks only that of SLOT_ALWAYS counts
    };

    // name-guess: the slots, named after the status or the moment that starts them. Not named: 2 (nothing starts it, a
    // beaten enemy stays until it is over), 8, 0x10, 0x12 to 0x14, 0x22 and 0x24 (nothing starts them), 0x2B (asked for
    // by an action, ends when the arts will kill its target).
    enum Slot {
        SLOT_CAST = 0x0,
        SLOT_FAINT = 0x1,
        // These start and stop by themselves (sSlotCheckFuncs).
        SLOT_ALWAYS = 0x3,
        SLOT_DAY = 0x4,
        SLOT_NIGHT = 0x5,
        SLOT_OUT_OF_BATTLE = 0x6,
        SLOT_IN_BATTLE = 0x7,
        SLOT_NEVER = 0x9,
        // A and B are the two weapons, each has three slots.
        SLOT_WEAPON_A = 0xA,
        SLOT_WEAPON_B = 0xB,
        SLOT_WEAPON_A_2 = 0xC,
        SLOT_WEAPON_B_2 = 0xD,
        SLOT_WEAPON_A_3 = 0xE,
        SLOT_WEAPON_B_3 = 0xF,
        SLOT_AIMED_AT = 0x11, // one more enemy aims at the character
        SLOT_DUEL = 0x15,
        SLOT_STATUS = 0x16, // for the many statuses without a slot of their own
        SLOT_HIT_AND_EVADE_UP = 0x17,
        SLOT_DUEL_DOUBLE_ATTACK = 0x18,
        SLOT_STANCE = 0x19, // RECAST_STANCE and the REGENERATION_STANCEs
        SLOT_STEAL_TP = 0x1A, // also ELEMENT_AURA_WIDE and FULL_TP
        SLOT_REFLECT = 0x1B,
        SLOT_ARTS_GUARD = 0x1C,
        SLOT_EVADE = 0x1D,
        SLOT_PIERCE_ARMOUR = 0x1E,
        SLOT_SLEEP = 0x1F,
        SLOT_LEVEL_UP = 0x20,
        SLOT_AIM_AT_ONE = 0x21,
        SLOT_OBJ = 0x23, // that of a map object
        SLOT_FALL = 0x25, // a member of the party falls deep
        SLOT_ENEMY_AURA = 0x26, // the statuses 0x113 to 0x116
        SLOT_MONADO_ARTS = 0x27,
        SLOT_BIND = 0x28,
        SLOT_ARTS_SEAL = 0x29,
        SLOT_SWAY = 0x2A,
        SLOT_COUNT = 44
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

    CfObjectEff* mEffects[SLOT_COUNT];   // 0x004
    CfObjectModel* mTargets[SLOT_COUNT]; // 0x0B4
    s16 mEffectIds[SLOT_COUNT];  // 0x164 requested effect id (-1: table default)
    s16 mLoadedIds[SLOT_COUNT];  // 0x1BC id of the effect currently loaded
    u16 mIntervals[SLOT_COUNT];  // 0x214 schedule step interval (0: default)
    u16 mFlags;                  // 0x26C Flag
    u8 mApplyFlags[SLOT_COUNT];  // 0x26E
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
