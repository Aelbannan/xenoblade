// Auto-scaffolded catalog TU for kyoshin/cf/CCharEffect
// Replace stubs with high-level C/C++ during decomp.

#include "nw4r/g3d/res/g3d_resfile.h"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CCharEffect.hpp"
// Retail C-ABI view of hasParamByteVal (byte-list probe on the target's
// param block); CActParamData.hpp owns the typed declaration.
extern "C" u32 hasParamByteVal(u8* p, u32 v);
#include "kyoshin/cf/CCharEffectHelpers.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cfsys/CfObjectImplPc.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/code_802B8A3C.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

#include <string.h>

// name-guess: per-effect-type action selector read by CharEffApplyToTarget
// (retail 0x80501DF8: 1 = copy the data string, 2 = scale the target).
static const s8 sCharEffTypeAction[0x30] = {
    2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,
    2, 2, 1, 1, 1, 0, 1, 1, 2, 2, 2, 1, 0, 0, 0, 0,
};

// Clears the latch flags and the fixed words, then zeroes both 0xB0-byte
// effect-slot arrays (the vptr store comes first, from the compiler).
cf::CCharEffect::CCharEffect() {
    mFlags = 0;
    mManager = NULL;
    mBattleObj = NULL;
    mField2A4 = 0;
    mField2A8 = 0;
    mField2AC = 0;
    mField2B0 = 0;
    mField2B4 = 0;
    mField2B8 = 0;
    mField2BC = 0;
    mField2C0 = 0;
    mField2C4 = 0;
    mField2C8 = 0;
    mField2FC = 0;
    memset(mEffects, 0, 0xb0);
    memset(mEffects2, 0, 0xb0);
}

// Binds the manager / battle object, clears every per-slot table (slot ids to
// -1) and latches flag 4 when the manager's resource token is a 4/7/1/1..6 one.
// The params stay untyped (shared C import decl in CfObjectImplPc.hpp); typed
// locals reorder the callee-saved registers, so each use casts.
void CharEffInit(void* effect, void* manager, void* battleObj) {
    static_cast<CCharEffect*>(effect)->mManager = manager;
    static_cast<CCharEffect*>(effect)->mBattleObj = static_cast<cf::CfObjectActor*>(battleObj);
    gmScene->getBaseHandle();
    memset(&static_cast<CCharEffect*>(effect)->mSlots[1], 0, 0xb0);
    memset(static_cast<CCharEffect*>(effect)->mSlots2, 0, 0xb0);
    memset(static_cast<CCharEffect*>(effect)->mSlotList2, 0, 0x20);
    memset(static_cast<CCharEffect*>(effect)->pad_2EC, 0, 0x10);
    memset(static_cast<CCharEffect*>(effect)->mField_214, 0, 0x58);
    memset(static_cast<CCharEffect*>(effect)->mField_26E, 0, 0x2c);
    for (int i = 0; i < 44; i++) {
        static_cast<CCharEffect*>(effect)->mField_164[i] = -1;
        static_cast<CCharEffect*>(effect)->mField_1BC[i] = -1;
    }
    if (manager != NULL) {
        u32 a, b, c, d;
        Tok_Unpack(static_cast<CCharEffectMgr*>(manager)->field_70, &a, &b, &c, &d);
        if (a == 4 && b == 7 && c == 1 && d >= 1 && d <= 6) {
            static_cast<CCharEffect*>(effect)->mFlags |= 4;
        }
    }
}

// CharEffSetPointEnabled: walk the 44 effect slots (mSlots[1..44]) and forward a
// value to each non-NULL slot via cf::CfObject slot 0x158
// (setPointEnabled). Slots are CfObject-family effect objects
// (getObj/factory results: cf::CfObjectEff* at creation sites), so the
// dispatch goes through the cf::CfObject base (heterogeneous dynamic
// types share this slot; the former CCharEffectSlot::v158 pad is folded
// onto it, same offset and arity).
void CharEffSetPointEnabled(CCharEffect* effect, u32 param) {
    for (u32 i = 0; i < 0x2c; i++) {
        cf::CfObject* obj = (cf::CfObject*)effect->mSlots[i + 1];
        if (obj != NULL) {
            obj->setPointEnabled((int)param);
        }
    }
}

// CharEffDetachAllSlots: detach all 44 effect slots (mSlots[1..44]) and the 8
// entries of the 0x2CC list. Each non-NULL slot has its owner back-pointer
// cleared, its in-use flag (0x40) set, and the slot/twin entries NULLed.
// The loops walk 4 slots per group (same shape as CharEffSetSlotFloat).
// CharEffDetachAllSlots: detach all 44 effect slots (mSlots[1..44]) and the 8
// entries of the 0x2CC list. Each non-NULL slot has its owner back-pointer
// cleared, its in-use flag (0x40) set, and the slot/twin entries NULLed.
// The loops walk 4 slots per group; the step-3 trip counter next to the
// 4-slot walk (same shape as CharEffSetSlotFloat) is kept by the retail
// build, so it is kept here too. Slots are re-read from the array for the
// flag update (retail reloads the pointer after the back-pointer store).
void CharEffDetachAllSlots(CCharEffect* effect) {
    void** p = effect->mSlots;
    void** t = effect->mSlots2;
    for (u32 i = 0; i < 0x21; i += 3) {
        for (u32 k = 0; k < 4; k++) {
            CCharEffectSlot* s = (CCharEffectSlot*)p[k + 1];
            if (s != NULL) {
                s->field_B0 = NULL;
                ((CCharEffectSlot*)p[k + 1])->field_68 |= 0x40;
                p[k + 1] = NULL;
                t[k] = NULL;
            }
        }
        p += 4;
        t += 4;
    }
    void** q = effect->mSlotList2;
    for (u32 i = 0; i < 0x6; i += 3) {
        for (u32 k = 0; k < 4; k++) {
            CCharEffectSlot* s = (CCharEffectSlot*)q[k];
            if (s != NULL) {
                s->field_B0 = NULL;
                ((CCharEffectSlot*)q[k])->field_68 |= 0x40;
                q[k] = NULL;
            }
        }
        q += 4;
    }
}

// CharEffRemoveSlot: remove a slot object from the effect lists. Clears the
// owner back-pointer at slot+0xB0 first, then scans the 44 primary slots
// (mSlots[1..44]): on a match the twin entry and the slot pointer are
// cleared, and unless the slot's removal-guard byte (+0xB4) is set (or the
// index is above 9) the matching bit is set in the 0x2A8/0x2BC word. Falls
// back to the 8-entry list at 0x2CC.
void CharEffRemoveSlot(CCharEffect* effect, CCharEffectSlot* p) {
    p->field_B0 = NULL;
    for (u32 i = 0; i < 0x2c; i++) {
        if (effect->mSlots[i + 1] == p) {
            u32 bit = 1u << i;
            u32* dst = &effect->mField2A8;
            if (i >= 0x20) {
                bit = 1u << (i - 0x20);
                dst = &effect->mField2BC;
            }
            effect->mSlots[i + 1] = NULL;
            effect->mSlots2[i] = NULL;
            if (p->field_B4 != 0) return;
            if (i > 9) return;
            *dst |= bit;
            return;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (effect->mSlotList2[i] == p) {
            effect->mSlotList2[i] = NULL;
            return;
        }
    }
}

// CharEffRegisterSlot: register a slot value at index idx. Sets the bitmap bit
// (OR into 0x2AC/0x2C0) while clearing the two mirror words
// (0x2B0/0x2B4 or 0x2C4/0x2C8), defaulting a NULL value to
// lbl_eu_80664228. Also stores the per-slot u16/u8 data and latches
// mFlags bit 1.
void CharEffRegisterSlot(CCharEffect* effect, u32 idx, CCharEffectSlot* value, s16 a, u16 b, u8 c) {
    u32 bit = 1u << idx;
    u32* dstOr = &effect->mField2AC;
    u32* dstClr1 = &effect->mField2B0;
    u32* dstClr2 = &effect->mField2B4;
    if (idx >= 0x20) {
        bit = 1u << (idx - 0x20);
        dstOr = &effect->mField2C0;
        dstClr1 = &effect->mField2C4;
        dstClr2 = &effect->mField2C8;
    }
    *dstOr |= bit;
    *dstClr1 &= ~bit;
    *dstClr2 &= ~bit;
    if (value == NULL) {
        value = (CCharEffectSlot*)lbl_eu_80664228;
    }
    effect->mSlots2[idx] = value;
    effect->mField_164[idx] = a;
    effect->mField_214[idx] = b;
    effect->mField_26E[idx] = c;
    effect->mFlags |= 2;
}

// CharEffSetSlotBit: set one bit of the effect bitmap. Bits 0-31 live in the
// word at 0x2B4, bits 32+ in the word at 0x2C8; mFlags bit1 is latched.
void CharEffSetSlotBit(CCharEffect* effect, u32 idx) {
    u32 bit = 1u << idx;
    u32* dst = &effect->mField2B4;
    if (idx >= 0x20) {
        idx -= 0x20;
        bit = 1u << idx;
        dst = &effect->mField2C8;
    }
    *dst |= bit;
    effect->mFlags |= 2;
}

// CharEffMoveBit: clear a bit in one word and set it in another. For
// idx < 32 the clear/set words are at 0x2AC/0x2B0, for idx >= 32 at
// 0x2C0/0x2C4; mFlags bit1 is latched.
void CharEffMoveBit(CCharEffect* effect, u32 idx) {
    u32 bit = 1u << idx;
    u32* set = &effect->mField2B0;
    u32* clr = &effect->mField2AC;
    if (idx >= 0x20) {
        idx -= 0x20;
        bit = 1u << idx;
        set = &effect->mField2C4;
        clr = &effect->mField2C0;
    }
    *clr &= ~bit;
    *set |= bit;
    effect->mFlags |= 2;
}

// CharEffReleaseSlots0A10: release the effect slots 0x0A..0x10. For each index the
// slot is detached (clear back-pointer, set flag 0x40, NULL the slot), the
// twin entry and per-slot s16/u8 tables are reset (0xFFFF/-1 for the first
// two s16 tables, 0 for the third and the u8 table), and the five bitmap
// words (0x2A4/0x2B4/0x2A8/0x2AC/0x2B0 or the 0x2B8/0x2C8/0x2BC/0x2C0/
// 0x2C4 mirror set) have the bit cleared.
void CharEffReleaseSlots0A10(CCharEffect* effect) {
    for (u32 idx = 0xa; idx < 0x11; idx++) {
        u32 bit = 1u << idx;
        u32* w2 = &effect->mField2B4;
        u32* w1 = &effect->mField2A4;
        u32* w3 = &effect->mField2A8;
        u32* w4 = &effect->mField2AC;
        u32* w5 = &effect->mField2B0;
        if (idx >= 0x20) {
            bit = 1u << (idx - 0x20);
            w1 = &effect->mField2B8;
            w2 = &effect->mField2C8;
            w3 = &effect->mField2BC;
            w4 = &effect->mField2C0;
            w5 = &effect->mField2C4;
        }
        CCharEffectSlot* slot = (CCharEffectSlot*)effect->mSlots[idx + 1];
        if (slot != NULL) {
            ((CCharEffectSlot*)effect->mSlots[idx + 1])->field_B0 = NULL;
            ((CCharEffectSlot*)effect->mSlots[idx + 1])->field_68 |= 0x40;
            effect->mSlots[idx + 1] = NULL;
        }
        effect->mSlots2[idx] = NULL;
        effect->mField_1BC[idx] = -1;
        effect->mField_164[idx] = -1;
        *w1 &= ~bit;
        *w2 &= ~bit;
        *w3 &= ~bit;
        *w4 &= ~bit;
        *w5 &= ~bit;
        effect->mField_214[idx] = 0;
        effect->mField_26E[idx] = 0;
    }
}

// CharEffSetSlotFloat: for each of the 11 slot groups (4 slots per 0x10 block)
// push f1 into each non-NULL slot's sub-object float at +0x4C. The EU build
// keeps a step-3 trip counter alongside the 4-slot group walk.
extern "C" void CharEffSetSlotFloat(CCharEffect* effect, f32 f1) {
    for (u32 i = 0, j = 0; i < 0x21; i += 3, j += 4) {
        CCharEffectSlot* obj = (CCharEffectSlot*)effect->mSlots[j + 1];
        if (obj != NULL) {
            CCharEffectSlotSub* sub = (CCharEffectSlotSub*)obj->field_94;
            if (sub != NULL) {
                sub->field_4C = f1;
            }
        }
        obj = (CCharEffectSlot*)effect->mSlots[j + 2];
        if (obj != NULL) {
            CCharEffectSlotSub* sub = (CCharEffectSlotSub*)obj->field_94;
            if (sub != NULL) {
                sub->field_4C = f1;
            }
        }
        obj = (CCharEffectSlot*)effect->mSlots[j + 3];
        if (obj != NULL) {
            CCharEffectSlotSub* sub = (CCharEffectSlotSub*)obj->field_94;
            if (sub != NULL) {
                sub->field_4C = f1;
            }
        }
        obj = (CCharEffectSlot*)effect->mSlots[j + 4];
        if (obj != NULL) {
            CCharEffectSlotSub* sub = (CCharEffectSlotSub*)obj->field_94;
            if (sub != NULL) {
                sub->field_4C = f1;
            }
        }
    }
}

// CharEffRemoveByPtr: remove p from the 44-slot list (clearing the matching
// twin entry), else from the 8-slot list at 0x2CC.
void CharEffRemoveByPtr(CCharEffect* effect, void* p) {
    for (u32 i = 0; i < 0x2c; i++) {
        if (effect->mSlots[i + 1] == p) {
            effect->mSlots[i + 1] = NULL;
            effect->mSlots2[i] = NULL;
            return;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (effect->mSlotList2[i] == p) {
            effect->mSlotList2[i] = NULL;
            return;
        }
    }
}

bool CharEffIsSlotOccupied(cf::CCharEffect* effect, int idx) {
    return effect->mEffects[idx] != 0;
}

// CharEffApplyToTarget: apply an effect to a target object. Resolves the effect
// data source from the manager, ORs the (flags>>7)&1 bit with the result
// of hasParamByteVal (data holder + 0x10, type&0xFF) to get a boolean flag,
// then attaches the target to the manager, drives its setEffLockFg_ method
// with the flag, and dispatches a per-type handler (byte table
// sCharEffTypeAction: 1 = copy the data string into the target, 2 = scale
// the target via CfObject_setObjScale by 0.25f * data->field_2E8).
void CharEffApplyToTarget(CCharEffect* effect, cf::CfObjectEff* eff, u32 type, u32 flags) {
    CCharEffectData* data = (CCharEffectData*)((CCharEffectMgr*)effect->mManager)->field_98;
    if (data == NULL) return;

    u8* p = ((CCharEffectMgr*)effect->mManager)->field_C4;
    p += 0x10;
    u32 x = ((flags >> 7) & 1) | hasParamByteVal(p, type & 0xFF);
    bool bitFlag = (x != 0);
    const char* name = ((CScnItemModel*)((CCharEffectMgr*)effect->mManager)->field_98)->getName();
    if (strstr(name, lbl_eu_80501E38) != NULL && type == 3) {
        bitFlag = 1;
    }

    bindPartnerO_((cf::CfObjectEff*)eff, (cf::CfObjectModel*)effect->mManager, NULL);
    eff->setEffLockFg_(bitFlag);

    s8 v = sCharEffTypeAction[type];
    if (v == 1) {
        CCharEffectData* d = (CCharEffectData*)((CCharEffectMgr*)effect->mManager)->field_98;
        setChild34Sc_(eff, &d->field_304);
    } else if (v == 2) {
        CCharEffectData* d = (CCharEffectData*)((CCharEffectMgr*)effect->mManager)->field_98;
        eff->CfObject_setObjScale(0.25f * d->field_2E8);
    }

    setChildF50G_(eff, simGetLeafDist7B0((CScnItemModel*)(((CCharEffectMgr*)effect->mManager)->field_98)));
}

void CharEffUpdateSlot(){}

// CharEffDetachBySubId: detach every effect slot whose sub-object id (+0x14)
// matches the manager's vtable-0xA8 result. Each match clears the slot
// back-pointer and sub-object id, sets slot flag 0x40, and NULLs the slot
// pointer. Returns early when no manager is given.
void CharEffDetachBySubId(CCharEffect* effect, CScnItemModel* manager) {
    u32 id;
    if (manager == NULL) return;
    void** p = (void**)effect;
    for (u32 i = 0; i < 0x2c; i++) {
        CCharEffectSlot* slot = (CCharEffectSlot*)p[1];
        if (slot != NULL) {
            CCharEffectSlotSub* sub = (CCharEffectSlotSub*)slot->field_94;
            if (sub != NULL) {
                id = sub->field_14;
                if (id == reinterpret_cast<u32>(manager->vfuncA8())) {
                    ((CCharEffectSlot*)p[1])->field_B0 = NULL;
                    ((CCharEffectSlotSub*)((CCharEffectSlot*)p[1])->field_94)->field_14 = 0;
                    ((CCharEffectSlot*)p[1])->field_68 |= 0x40;
                    p[1] = NULL;
                }
            }
        }
        p++;
    }
}

void CharEffUpdateAll(){}

int CharEffAlwaysTrue() { return 1; }

// CharEffIsTimeNot4: 1 when the current game time is not 4.
int CharEffIsTimeNot4() {
    return cf::CfGameManager::getCurrentSlotIndex() != 4;
}

// CharEffIsTime4: 1 when the current game time is 4.
int CharEffIsTime4() {
    return cf::CfGameManager::getCurrentSlotIndex() == 4;
}

// CharEffGetBattleActorId: resolve the current actor id from the battle actor's
// object state (getStateData) and query its flags via testActorStatus
// (selector 0x802). Returns 1 when no battle object is present.
int CharEffGetBattleActorId(CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != NULL) {
        int id = *battleObj->CActorState::unk4->getStateData();
        return testActorStatus(battleObj, &id, 0x802);
    }
    return 1;
}

// CharEffGetActorId803: like CharEffGetBattleActorId but queries selector 0x803 and returns
// 0 when no battle object is present.
int CharEffGetActorId803(CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != NULL) {
        int id = *battleObj->CActorState::unk4->getStateData();
        return testActorStatus(battleObj, &id, 0x803);
    }
    return 0;
}

int CharEffAlwaysFalse() { return 0; }
