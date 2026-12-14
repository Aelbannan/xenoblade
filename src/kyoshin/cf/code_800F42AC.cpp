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
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// Imported C-ABI symbols used only inside this TU.


void* findObjectById(int id);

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
/// 0; otherwise prefers the owner actor's status-0x10 value plus the
/// sub-object's, then the fader value while the vision camera flag is up,
/// then the sub-object's own value.
f32 cf::CVisionSub::getRoundedMetric() {
    if (field_0C == NULL)
        return 0.0f;

    cf::CfObjectActor* actor = MapFx_ResolveOwner(findObjectById((int)field_00));
    if (actor->CBattleState_isStatusActive(0x10) != 0) {
        cf::CBattleStateEntry* entry = actor->CBattleState_findStatusEntry(0x10);
        double round;
        f32 a = entry->unk20;
        f32 b = field_0C->unk7C;
        f32 sum = a + b;
        if (sum > 0.0f)
            round = 0.5;
        else
            round = -0.5;
        return (f32)((s32)((double)sum + round));
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
        return roundf_to_f32(field_830);
    return roundf_to_f32(field_0C->unk7C);
}

/// Returns a normalized ratio depending on status flags:
/// bit 20 of field_824 -> 0; vision camera flag -> 1; no sub-object -> 0;
/// else sub->field_7C / field_830.
f32 cf::CVisionSub::getRatio() {
    if (field_824 & 0x100000)
        return 0.0f;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
        return 1.0f;
    if (field_0C == 0)
        return 0.0f;
    return field_0C->unk7C / field_830;
}

/// (Re)initialises the record: clears all slots, resets the first five
/// items and zeroes the status flags. When the bit-17 status flag is set,
/// first tears down the window with id 0x375.
void cf::CVisionSub::reset() {
    if (field_824 & 0x20000) {
        if (UIWin_QueryPageFlag(0x375) == 0) {
            CtrlRemote_SetSharedBit(0x30e3, 0);
            UIWin_BuildFlagBuf(0x375);
            UIWin_FlagBufClear();
        }
    }
    field_04 = 0;
    field_00 = 0;
    field_08 = 0;
    field_0C = 0;
    field_830 = 0.0f;
    memset(field_828, 0, 8);
    unk10.init();
    for (int i = 0; i < 5; i++) {
        items[i].init();
    }
    field_824 = 0;
}

/// Applies status-flag priority to a combined size value, rounding to int.
/// bit 17 of field_824 -> 99999; otherwise the move block's rounded damage.
int cf::CVisionSub::getSummedInt() {
    if (field_824 & 0x20000)
        return 99999;
    return unk10.getRoundedDamage();
}

/// Returns whether neither the actor's self object id nor its own id word
/// matches the engaged target id (field_04).
int cf::CVisionSub::isDistinctFrom(cf::CfObjectActor* actor) {
    void* target = (void*)field_04;
    int result = 0;
    // Pointer compare keeps the call result as the left cmplw operand; an
    // integer compare is commuted by MWCC (retail: cmplw r3, r30).
    if ((void*)actor->CObjectParam_getSelfObjectId() != target && (void*)actor->field_0x74 != target)
        result = 1;
    return result;
}

/// Decodes low 5 bits of field_824: returns 5/4/3/2 for the top-priority bit
/// that is set, else the value of bit 4.
int cf::CVisionSub::decodeFlagPriority() {
    u32 flags = field_824;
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

cf::CAttackParam* cf::CVisionSub::getSubObject() {
    return field_0C;
}

cf::CAttackParam* cf::CVisionSub::getOptSubObject() {
    cf::CAttackParam* v = field_0C;
    return v ? v : 0;
}
