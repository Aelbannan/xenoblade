#pragma once

#include <types.h>

class CScnItemModel;

namespace cf {
class CfObjectActor;
class CfObjectEff;
class CfObjectModel;
class CfObjectMove;

// Per-object character effect table: 44 effect slots, each with a target
// object, a requested / loaded effect id, a step interval and apply flags.
// The 5 bit words per 32-slot bank (active / blocked / request / release /
// kill) drive updateSlot.
//
// Retail class tree (__vt__ in CCharEffect.o / CCharEffectEne.o .data):
//   +0x08 dtor, +0x0C releaseEffect, +0x10 update, +0x14 vfunc14,
//   +0x18 getObj (pure in the base), +0x1C applyEffect.
// CCharEffectEne/Npc/Obj/Pc override getObj (Pc also applyEffect); their
// RTTI records list CCharEffect as the only base. CCharEffect's own RTTI
// record has no base list, so it is a root class: the +0x0C slot has the
// IObjectInfo::releaseEffect shape, but CCharEffect does not derive from it.
// The destructors are inline (the out-of-line copies sit in CfGameManager's
// text, where the CfObjectImpl constructors first need them).
class CCharEffect {
public:
    CCharEffect();
    virtual ~CCharEffect() {}
    virtual void releaseEffect(CfObjectEff* eff);                    // 0x0C
    virtual void update();                                           // 0x10
    virtual void vfunc14() {}                                        // 0x14
    virtual CfObjectEff* getObj(u32 idx, s32 id) = 0;                // 0x18
    virtual void applyEffect(CfObjectEff* eff, u32 type, u32 flags); // 0x1C

    void init(CfObjectMove* manager, CfObjectActor* battleObj);
    void setPointEnabled(u32 enable);
    void detachAllSlots();
    void registerSlot(u32 idx, CfObjectModel* target, s16 id, u16 interval, u8 flags);
    void setSlotBit(u32 idx);
    void moveBit(u32 idx);
    void releaseSlots0A10();
    void setSlotAlpha(f32 alpha);
    void removeByPtr(CfObjectEff* eff);
    bool isSlotOccupied(int idx);
    void updateSlot(u32 idx);
    void detachBySubId(CScnItemModel* model);

    CfObjectEff* mEffects[44];   // 0x004
    CfObjectModel* mTargets[44]; // 0x0B4
    s16 mEffectIds[44];          // 0x164 requested effect id (-1: table default)
    s16 mLoadedIds[44];          // 0x1BC id of the effect currently loaded
    u16 mIntervals[44];          // 0x214 schedule step interval (0: default)
    u16 mFlags;                  // 0x26C 1 = Ene, 2 = dirty, 4 = restricted
    u8 mApplyFlags[44];          // 0x26E
    CfObjectMove* mManager;      // 0x29C
    CfObjectActor* mBattleObj;   // 0x2A0
    u32 mField2A4;               // 0x2A4 active,  bits 0-31
    u32 mField2A8;               // 0x2A8 blocked, bits 0-31
    u32 mField2AC;               // 0x2AC request, bits 0-31
    u32 mField2B0;               // 0x2B0 release, bits 0-31
    u32 mField2B4;               // 0x2B4 kill,    bits 0-31
    u32 mField2B8;               // 0x2B8 active,  bits 32-43
    u32 mField2BC;               // 0x2BC blocked, bits 32-43
    u32 mField2C0;               // 0x2C0 request, bits 32-43
    u32 mField2C4;               // 0x2C4 release, bits 32-43
    u32 mField2C8;               // 0x2C8 kill,    bits 32-43
    CfObjectEff* mExtraEffects[8]; // 0x2CC
    u8 pad_2EC[0x10];            // 0x2EC
    u32 mField2FC;               // 0x2FC
};

class CCharEffectEne : public CCharEffect {
public:
    CCharEffectEne();
    virtual CfObjectEff* getObj(u32 idx, s32 id);
};

class CCharEffectNpc : public CCharEffect {
public:
    CCharEffectNpc() {}
    virtual CfObjectEff* getObj(u32 idx, s32 id);
};

class CCharEffectObj : public CCharEffect {
public:
    CCharEffectObj() {}
    virtual CfObjectEff* getObj(u32 idx, s32 id);
};

class CCharEffectPc : public CCharEffect {
public:
    CCharEffectPc() {}
    virtual CfObjectEff* getObj(u32 idx, s32 id);
    virtual void applyEffect(CfObjectEff* eff, u32 type, u32 flags);
};

} // namespace cf

// Slot-check predicates run by cf::CCharEffect::updateSlot (sSlotCheckFuncs).
int CharEffAlwaysTrue(cf::CCharEffect* effect);
int CharEffAlwaysFalse(cf::CCharEffect* effect);
