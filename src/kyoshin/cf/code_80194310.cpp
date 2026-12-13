// TU: kyoshin/cf/code_80194310
// cf::UnkClass_80192BF4 - battle timer/accumulator block owned by
// cf::CBattleManager (+0x19C). Sits between CMenuPTState and CPartsChange in
// the retail link order (after CMenuPTState's this-adjusting thunks, so it is
// a separate translation unit).

#include "kyoshin/cf/CBattleManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "kyoshin/cf/object/CAIAction.hpp"   // getObjectAt / isBattleStatusActive
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"


// ---------------------------------------------------------------------------
// UnkClass_80192BF4: PT-state FX/timer accumulator
// ---------------------------------------------------------------------------


// us-80194310 - FUNC_80192BF4 constructor.
// Initializes the counter/timer/wealth block. Byte-identical (implicit float pool).
cf::UnkClass_80192BF4::UnkClass_80192BF4() {
    field_0x00 = 0;
    field_0x04 = 0.0f;
    field_0x08 = 1.0f;
}

// Initializes a UnkClass_80192BF4-like struct at offsets 0x00/0x04/0x08.
// Retail-unmangled symbol name (see refreshPtStateAccum).
extern "C" void __ct__80192C10(cf::UnkClass_80192BF4* self) {
    self->field_0x00 = 0;
    self->field_0x04 = 0.0f;
    self->field_0x08 = 1.0f;
}

// us-80194348 - refreshPtStateAccum.
// If the accumulator is still positive, bump the counter, then query the
// passed actor (vtable slot 0x308) for a count and store (count*2+6) into both
// the value and the timer fields.
// Retail-unmangled symbol: MWCC would mangle a plain free function here, so
// C linkage keeps the exact linker name.
extern "C" void refreshPtStateAccum(cf::UnkClass_80192BF4* self, cf::CActorParam* obj) {
    if (self->field_0x04 > 0.0f) {
        self->field_0x00++;
    }

    int count = obj->CActorParam_getStatusCount();

    f32 val = (f32)(count * 2 + 6);
    self->field_0x08 = val;
    self->field_0x04 = val;
}

// ---------------------------------------------------------------------------
// updatePtStateTimer: continuous PT-state timer update
// ---------------------------------------------------------------------------

// Opaque list holder/list views (CPartyStateWin.hpp declares the shared
// retail-unmangled helper family with void* parameters).
struct CEnumList {
    u8 _00[0x620];
    u32 count; // 0x620
};

// Scan the battle object list for any actor carrying status 0x10 or 0xf.
static inline bool hasPtStateActor() {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x80000000, 0);

    u8* actor;
    u32 i = 0;
    // List handle is re-fetched twice per iteration (count check + element
    // fetch); never cached in a register across calls.
    while (((CEnumList*)holder.get())->count > i) {
        // Test-before-copy shape: retail tests r3 straight from the call,
        // copies it, then subtracts the record offset when non-null.
        actor = (u8*)holder.get()->getObjectAt(i);
        if (actor != nullptr) {
            actor -= 0x3e9c;
        }
        if (((cf::CBattleState*)(actor + 8))->CBattleState_isStatusActive(0x10) != 0 ||
            ((cf::CBattleState*)(actor + 8))->CBattleState_isStatusActive(0xf) != 0) {
            return true;
        }
        i++;
    }
    return false;
}

// us-801943cc - updatePtStateTimer.
// If the timer is still running (>threshold), scan the battle object list for any
// actor carrying status 0x10 or 0xf. If none is found, decay the timer by the
// per-frame delta; when it crosses zero reset the whole block.
// NOTE: the element address is (elem - 0x3e9c) + 8, i.e. the status getter is
// invoked on a fixed header offset within the battle-actor record.
// Retail-unmangled symbol (see refreshPtStateAccum).
void updatePtStateTimer(cf::UnkClass_80192BF4* self) {
    // Written as a '>' guard so MWCC tests the GT bit (plain bge-style skip),
    // matching retail; '<' forms emit an extra cror.
    if (self->field_0x04 > 0.0f) {
        bool found = hasPtStateActor();
        if (!found) {
            // No matching actor: decay the timer; when it crosses the threshold,
            // reset the block.
            // The product is materialized separately -- writing it as one
            // expression makes MWCC contract to fnmsubs, which retail lacks.
            f32 decay = 0.033333335f * gmScene->getFrameDelta();
            self->field_0x04 -= decay;
            if (self->field_0x04 <= 0.0f) {
                self->field_0x00 = 0;
                self->field_0x04 = 0.0f;
                self->field_0x08 = 1.0f;
            }
        }
    }
}

