// Auto-scaffolded catalog TU for kyoshin/cf/code_800F42AC
// Replace stubs with high-level C/C++ during decomp.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <string.h>
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// NOTE: this import lost its declaring header (concurrent edits); restored
// TU-locally so the TU keeps compiling.
extern "C" void UIWin_FlagBufClear();

#include "kyoshin/cf/code_800F42AC.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// Imported C-ABI symbols used only inside this TU.


extern "C" int findObjectById__Fi(int id);
extern "C" void* MapFx_ResolveOwner(void* src);

extern "C" void* UIWin_QueryPageFlag(u32 a);
// UIWin_BuildFlagBuf is owned by kyoshin/CUIWindowManager.hpp.

// Rounds a float
// double-arithmetic + fctiwz idiom: (f32)(s32)((double)v + 0.5-ish).
static inline f32 roundf_to_f32(f32 v) {
    double round;
    if (v > 0.0f)
        round = 0.5;
    else
        round = -0.5;
    return (f32)((s32)((double)v + round));
}

/// Computes an on-screen status ratio. When there is no sub-object, returns
/// 1.0f; otherwise prefers a combination from an entity-derived object, then
/// a game-manager flag driven constant, then the sub-object's own value.
float ScMain_GetRoundedMetric(ScMain* scMain) {
    if (scMain->sub == NULL)
        return 0.0f;

    cf::Sc48778* node = (cf::Sc48778*)MapFx_ResolveOwner((void*)findObjectById__Fi((int)scMain->field_00));
    if (((cf::CBattleState*)node->data_08)->CBattleState_isStatusActive(0x10) != 0) {
        cf::Sc149154Ret* obj = (cf::Sc149154Ret*)((cf::CBattleState*)node->data_08)->CBattleState_findStatusEntry(0x10);
        double round;
        f32 a = obj->field_20;
        f32 b = scMain->sub->field_7C;
        f32 sum = a + b;
        if (sum > 0.0f)
            round = 0.5;
        else
            round = -0.5;
        return (f32)((s32)((double)sum + round));
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
        return roundf_to_f32(scMain->field_830);
    return roundf_to_f32(scMain->sub->field_7C);
}

/// Returns a normalized ratio depending on status flags:
/// bit 20 of field_824 -> 1.0f; if mask 0x400 is active in the game
/// manager -> constant A; no sub-object -> 1.0f; else sub->field_7C / field_830.
float ScMain_GetRatio(ScMain* scMain) {
    if (scMain->flags_824 & 0x100000)
        return 0.0f;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
        return 1.0f;
    if (scMain->sub == 0)
        return 0.0f;
    return scMain->sub->field_7C / scMain->field_830;
}

/// (Re)initialises a ScMain object: clears all slots, resets the per-sub
/// table (0xCC, 5 entries) and zeroes the status flags. When the bit-17
/// status flag is set, first tears down a register with id 0x375.
void ScMain_Reset(ScMain* scMain) {
    if (scMain->flags_824 & 0x20000) {
        if (UIWin_QueryPageFlag(0x375) == 0) {
            CtrlRemote_SetSharedBit(0x30e3, 0);
            UIWin_BuildFlagBuf(0x375);
            UIWin_FlagBufClear();
        }
    }
    scMain->field_04 = 0;
    scMain->field_00 = 0;
    scMain->field_08 = 0;
    scMain->sub = 0;
    scMain->field_830 = 0.0f;
    memset(&scMain->zero_828, 0, 8);
    scMain->field_10 = 0;
    scMain->field_14 = 0;
    scMain->field_58 = 0;
    scMain->field_5C = -1;
    scMain->field_60 = 0;
    scMain->f_64 = 0.0f;
    scMain->f_68 = 0.0f;
    scMain->f_6C = 0.0f;
    scMain->f_70 = 0.0f;
    scMain->f_74 = 0.0f;
    scMain->field_8C = 0;
    scMain->s_90 = 0;
    scMain->field_C8 = 0;
    scMain->f_78 = 0.0f;
    scMain->f_7C = 0.0f;
    scMain->s_80 = 0;
    scMain->s_82 = 0;
    memset(&scMain->data_18, 0, 0x40);
    memset(&scMain->data_94, 0, 0x34);
    scMain->flags_84 = 0;
    scMain->field_88 = 0;
    // Per-slot reset. Stores go through the indexed member so MWCC keeps the
    // counter live alongside the reduced walkers, matching retail regalloc.
    ScMain::ScSub* cur = scMain->subs;
    for (int i = 0; i < 5; i++) {
        scMain->subs[i].field_00 = 0;
        scMain->subs[i].field_04 = 0;
        scMain->subs[i].field_48 = 0;
        scMain->subs[i].field_4C = -1;
        scMain->subs[i].field_50 = 0;
        scMain->subs[i].f_54 = 0.0f;
        scMain->subs[i].f_58 = 0.0f;
        scMain->subs[i].f_5C = 0.0f;
        scMain->subs[i].f_60 = 0.0f;
        scMain->subs[i].f_64 = 0.0f;
        scMain->subs[i].field_7C = 0;
        scMain->subs[i].s_80 = 0;
        scMain->subs[i].field_B8 = 0;
        scMain->subs[i].f_68 = 0.0f;
        scMain->subs[i].f_6C = 0.0f;
        scMain->subs[i].s_70 = 0;
        scMain->subs[i].s_72 = 0;
        memset(cur->data_08, 0, 0x40);
        memset(cur->data_84, 0, 0x34);
        scMain->subs[i].field_74 = 0;
        scMain->subs[i].field_78 = 0;
        cur++;
    }
    scMain->flags_824 = 0;
}

/// Applies status-flag priority to a combined size value, rounding to int.
/// bit 17 of field_824 -> 99999; sum(f_6C+f_70) < 1.0 -> 0; bit 7 of field_84
/// -> 0; otherwise round the sum to nearest integer (half-up / half-down).
int ScMain_GetSummedInt(ScMain* scMain) {
    if (scMain->flags_824 & 0x20000)
        return 99999;
    f32 sum = scMain->f_6C + scMain->f_70;
    if (sum < 0.0f)
        return 0;
    if (scMain->flags_84 & 0x80)
        return 0;
    double r;
    if (sum > 0.0f)
        r = 0.5;
    else
        r = -0.5;
    return (int)((double)sum + r);
}

/// Returns whether `candidate`'s polymorphic query (vtable slot 19) and its
/// 0x3F10 pointer both differ from `other->field_04`.
int ScMain_IsDistinctFrom(ScMain* other, Sc46C0Other* candidate) {
    void* f = other->field_04;
    int result = 0;
    if (candidate->mSub.v17() != f && candidate->field_3F10 != f)
        result = 1;
    return result;
}

/// Decodes low 5 bits of field_824: returns 5/4/3/2 for the top-priority bit
/// that is set, else the value of bit 4.
u32 ScMain_DecodeFlagPriority(ScMain* scMain) {
    u32 flags = scMain->flags_824;
    if (flags & 1)
        return 5;
    if (flags & 2)
        return 4;
    if (flags & 4)
        return 3;
    if (flags & 8)
        return 2;
    return (flags & 0x10) != 0 ? 1 : 0;
}

/// Returns the sub-object pointer at offset 0x0C (field subObject).
cf::CfUnknownSub* CfCode_GetSubObject(cf::CfCode800F42AC* obj) {
    return obj->subObject;
}

void* CfCode_GetOptPtr0C(void* obj) {
    cf::CfUnknownSub* v = ((cf::CfCode800F42AC*)obj)->subObject;
    return v ? v : 0;
}

/// Returns items[idx]->v_14, negated when field_60C == 1.
float Sc4798_GetSignedItemValue(Sc4798* obj, int idx) {
    if (obj->field_60C == 1)
        return -obj->items[idx]->v_14;
    return obj->items[idx]->v_14;
}
