// Auto-scaffolded catalog TU for kyoshin/cfsys/CfObjectImplMove
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp" // canonical cf::CfObjectEff definition
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp" // CfObjectMove_setAnimModeArgs (owner decl)
#include "libs/monolib/src/scn/CScn_8049603C.hpp" // Scn_QueryUnk80State (single owner decl)
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getInstance (owner)
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include <nw4r/math.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/quat.h>
#include <math.h>
#include <stdlib.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfObjectEnumList.hpp" // canonical nw4r warning-string decls
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/code_8028130C.hpp"   // SysWinLog_GateOwner
#include "kyoshin/menu/code_8018C5FC.hpp" // cf::PartyGaugeSetClamped
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// Variant ScnRes_VertRayForward_E398 ABI (r7 ptr + f1 float) for the groundProbeA /
// groundProbeB ground probes; TU-local no-arg view of CfCode_GetSubObject below.
extern "C" void* CfCode_GetSubObject();
typedef int (*BE398PtrF32)(void*, u32, u32, u32, void*, f32);

// name-guess: the neck joint name (retail .sdata pointer to an .sdata2 string).
const char* volatile sMoveNeckJoint = "JUneck";


void cf::CfObjectImplMove::initFields() {
    // Init helper: -1 at 0x20, 0 at 0x1c, shared float constant at 0x24.
    mField20 = 0xFFFFFFFF;
    mLinkEff = 0;
    mField24 = 0.0f;
}

// Move-state update: when an actor is bound, run the four dispatch virtuals
// (0xd4-0xe0); then, if the driver's flag word (bit 0x2 or bit 0x80) is set,
// chain vfE4 -> slot 0x10; finally run updatePosition on the embedded buffer
// when the status word and flag bit 0x2 are both live.
void cf::CfObjectImplMove::updateState() {
    if (mActor != nullptr) {
        onBattleChange();
        sweepMoveEffects();
        noopDC();
        repositionEffect();
    }
    u32 flags = mDriver->field_0x64;
    if ((flags & 2) != 0 || (flags & 0x80) != 0) {
        getCharEffect()->CharEffUpdateAll();
    }
    if (mDriver->field_0x90 != 0 && (mDriver->field_0x64 & 2) != 0) {
        updatePosition(&mVoice);
    }
}

// Full reset: unregister this object's callback source on the bound actor,
// tear down effects, run the buffer cleanup, and clear the attached
// flag-word object (+0xb0 word zeroed, bit 0x40 set, pointer released).
void cf::CfObjectImplMove::resetFull() {
    CfActorObj* actor = mActor;
    if (actor != 0 && actor->sub.field_98 != 0) {
        void* src = static_cast<CfObjectImplEffectIntf*>(this);
        simRemoveWordFromBuf((CScnItemModel*)actor->sub.field_98, (u32)src);
    }
    if (getCharEffect() != 0) {
        CharEffDetachAllSlots((::CCharEffect*)getCharEffect());
    }
    stopVoiceA(&mVoice);
    if (mLinkEff != 0) {
        mLinkEff->mFieldB0 = 0;
        mLinkEff->mFlags68 |= 0x40;
        mLinkEff = 0;
    }
}

void cf::CfObjectImplMove::pushEventId() {
    // Dispatch the sub-object's event id to the callback source (this+0xc).
    unsigned int id = mDriver->field_0x98;
    if (id == 0) {
        return;
    }
    void* src = static_cast<CfObjectImplEffectIntf*>(this);
    simPushWordToBuf((CScnItemModel*)id, (u32)src);
}

void cf::CfObjectImplMove::onBattleChange() {}

// name-guess: actorHasStatus. Reads the actor's status-holder id word and
// tests `id` against it (retail re-reads the actor per call).
static inline s32 actorHasStatus(CfActorObj* actor, u32 id) {
    u32 v = actor->field_04->b30()->field_0;
    return testActorStatus(actor, &v, id);
}

// Move-start dispatcher: plays the entry sound for ids 0x111/0x112, then
// runs the per-id jump-table body (embedded-handler teardown, driver state
// resets, and move-state requests), and finally forwards the param through
// the presentation gate. Case bodies are laid out in retail's emission order
// (0x10, 0xf, 9/0xb, 0xa/0xc-0xe) so MWCC's jump table and body placement
// match.
void cf::CfObjectImplMove::dispatchStart(cf::CBattleStateEntry* param) {
    u32 id = param->unk0C;
    CfObjectImplMove::dispatch204(id);
    switch (id) {
    case 0x111:
        cf::CfSoundMan::playActorSound(0, 0x1c8, 0, 0, 1.0f);
        break;
    case 0x112:
        cf::CfSoundMan::playActorSound(0, 0x1c7, 0, 0, 1.0f);
        break;
    }
    switch (id) {
    case 0x10:
        // Release embedded handler objects 0xef/0xf0/0xf1, then request
        // move state 0xb.
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xef) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xef);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf0) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf0);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf1) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf1);
        CfObjectMove_setAnimModeArgs((u8*)&mActor->sub, 0xb, 0, -1, 1);
        break;
    case 0xf:
        if ((param->unk30 & 8) == 0)
            cf::CfSoundMan::playActorSound(0, 0x194, 0, 0, 1.0f);
        // Reset driver state and re-init the move buffer (retail reloads
        // mActor for each of these stores).
        {
            CfActorMstBlock* mst = &mActor->mst;
            mst->field_214 = 0;
            mst->field_210 = 0;
        }
        aiRingCompact(mActor->mst.buf);
        mActor->field_3E98 = 0;
        mActor->mst.field_8 &= ~0x10;
        // Retail caches the actor in r29 for exactly this probe pair.
        {
            if (actorHasStatus(mActor, 0x805) == 0) {
                // Re-request the base move state unless the c4 object
                // reports 5.
            CfEmbeddedSubObj_3E9C* sub = &mActor->sub;
            if (((CfMoveC4Obj*)sub->field_C4)->field_374 != 5) {
                CfObjectMove_setAnimModeArgs((u8*)sub, 0xc, 0, -1, 1);
                sub = &mActor->sub;
                if (((CfMoveC4Obj*)sub->field_C4)->field_374 != 5)
                    CfObjectMove_setAnimModeArgs((u8*)sub, 0x31, 0, -1, 1);
            }
            } else {
                aiActionClearBlockADC(mActor->mst.buf);
            }
        }
        // Release handlers 0xee..0x112.
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xee) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xee);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf4) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf4);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xef) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xef);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf0) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf0);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf1) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf1);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0x111) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0x111);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0x112) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0x112);
        // Gate word at +0x1528 feeds both the test and the dispatch argument.
        if (((CfMoveHandlerWide*)mActor->field_08)->field_0x1528 != 0)
            ((CfMoveHandlerWide*)mActor->field_08)->w20(
                ((CfMoveHandlerWide*)mActor->field_08)->field_0x1528);
        break;
    case 6:
        // Registration probe 0x802: on success push command 0x100 into the
        // embedded sub-object.
        if (actorHasStatus(mActor, 0x802) != 0)
            mActor->sub.vfn00(0x100);
        break;
    case 9:
    case 0xb:
        // Clear the request word and presentation bit and tear down the
        // buffer, then share the 0xa/0xc-0xe sub-object teardown.
        mActor->field_3E98 = 0;
        mActor->mst.field_8 &= ~0x10;
        aiActionClearBlockADC(mActor->mst.buf);
        // fallthrough
    case 0xa:
    case 0xc:
    case 0xd:
    case 0xe:
        // Run the sub-object teardown entry point.
        mActor->sub.f03();
        if (id == 0xc) {
            // Bit 1 of the +0x3f00 flag word selects which registration
            // probe (both id 0xa) gates the 0x31 request; retail emits both
            // arms as separate bodies.
            CfActorObj* ac = mActor;
            if ((ac->sub.field_64 & 2) != 0) {
                if (actorHasStatus(ac, 0xa) != 0)
                    CfObjectMove_setAnimModeArgs((u8*)&mActor->sub, 0x31, 0, -1, 1);
            } else {
                if (actorHasStatus(ac, 0xa) != 0)
                    CfObjectMove_setAnimModeArgs((u8*)&mActor->sub, 0x31, 0, -1, 1);
            }
        } else {
            if (actorHasStatus(mActor, 0x805) == 0)
                CfObjectMove_setAnimModeArgs((u8*)&mActor->sub, 0x31, 0, -1, 1);
        }
        // Release handlers 0xee..0xf8.
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xee) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xee);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf4) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf4);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xef) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xef);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf0) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf0);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf1) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf1);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xeb) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xeb);
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xf8) != 0)
            ((CfMoveHandler8*)mActor->field_08)->h20(0xf8);
        break;
    }
    // Presentation tail: forward the param unless both gate bits are set.
    if (param->unk2E == 0 || (param->unk30 & 2) != 0) {
        releaseVisionSlot(mActor, (int)param);
    }
}

void cf::CfObjectImplMove::dispatch204(u32 id) {
    // Tail-call dispatch: each case issues an embedded sub-object virtual call
    // (vtable 0x204) and returns; retail compiles each case to a bctr tail call.
    // Case order is retail's body emission order (MWCC emits in source order).
    switch (id) {
    case 9:
        mActor->sub.vfn204(0x1f, 0, -1, 0, 0);
        break;
    case 6:
        mActor->sub.vfn204(0x28, 0, -1, 0, 0);
        break;
    case 12:
        mActor->sub.vfn204(0x29, 0, -1, 0, 0);
        break;
    case 11:
        mActor->sub.vfn204(0x2a, 0, -1, 0, 0);
        break;
    case 0xce:
        mActor->sub.vfn204(0x1c, 0, -1, 0, 0);
        break;
    case 0xcf:
        mActor->sub.vfn204(0x1e, 0, -1, 0, 0);
        break;
    case 0xd0:
        mActor->sub.vfn204(0x1e, 0, -1, 0, 0);
        break;
    case 0xd1:
        mActor->sub.vfn204(0x1d, 0, -1, 0, 0);
        break;
    case 15:
        mActor->sub.vfn204(0x1, 0, -1, 0, 0);
        break;
    case 0x111:
        mActor->sub.vfn204(0x20, 0, -1, 0, 0);
        break;
    case 0x112:
        mActor->sub.vfn204(0x21, 0, -1, 0, 0);
        break;
    }
}

// Move-event dispatcher: runs the MoveImplGateEventCmd pre-dispatch with the event
// id, then routes per id. Cases 9/0xb-0xe share the battle-gated request
// build (case 0xb first raises the actor's 0x40 presentation mask); case 0xa
// only refreshes via vfB4; case 0xf adds the 0x194 sound request and a
// conditional 0x31 move-state request behind three handler probes; case 0x10
// re-registers handlers behind a 0x30 request; ids 0x33/0xf7 discard eight
// vf29C results while clearing flag-bit groups of the actor's +0x74 word.
void cf::CfObjectImplMove::dispatchEvent(cf::CBattleStateEntry* param) {
    // Retail reloads the id halfword from the parameter block for every
    // comparison (param stays cached in r31), so no local copy is kept.
    CfObjectImplMove::gateEventCmd(param->unk0C);
    switch (param->unk0C) {
    case 0xa:
        mActor->f43();
        break;
    case 0xb:
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(mActor), 0x40);
        // fallthrough
    case 9:
    case 0xc: {
        mActor->f43();
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
            break;
        CfMoveBMId* bmId =
            (CfMoveBMId*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bmId == nullptr ||
            mActor->sub.field_74 != bmId->field_0)
            break;
        void* src = CfCode_GetSubObject();
        CfMoveAcReq req;
        memset(&req.at4.raw, 0, 0xe);
        memset(&req, 0, sizeof(req));
        if (src != nullptr) {
            u8 id = ((u8*)src)[0x77];
            req.at4.body.field_D = 0x5a;
            req.field_12 = id;
            req.field_14 = 0.0f;
            req.at4.body.field_10 = 0;
            req.at4.body.field_6 = 6;
        } else {
            req.at4.body.field_D = 4;
            req.field_12 = -1;
            req.field_14 = 0.0f;
            req.at4.body.field_10 = 0;
            req.at4.body.field_6 = 6;
        }
        aiRingPrepend(mActor->mst.buf, &req);
        break;
    }
    case 0x10: {
        // Handler re-registration: all three probes must come back empty;
        // then request state 0x30 unless the driver flag (or its +0x4ec
        // mirror on the +0xc4 object) blocks it.
        if (actorHasStatus(mActor, 0x1a) != 0)
            break;
        if (actorHasStatus(mActor, 0x19) != 0)
            break;
        if (mActor->f173() != 0)
            break;
        CfEmbeddedSubObj_3E9C* sub = &mActor->sub;
        if ((sub->field_64 & 2) != 0) {
            if ((((CfMoveC4Obj*)sub->field_C4)->field_4EC & 2) == 0) {
                CfObjectMove_setAnimModeArgs((u8*)sub, 0x30, 0, -1, 1);
            }
        } else {
            CfObjectMove_setAnimModeArgs((u8*)sub, 0x30, 0, -1, 1);
        }
        break;
    }
    case 0xf: {
        mActor->f43();
        CfSoundMan_StopSlotByMode(0, 0x194, 0);
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
            break;
        CfMoveBMId* bmId = (CfMoveBMId*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bmId != nullptr &&
            mActor->sub.field_74 == bmId->field_0) {
            void* src = CfCode_GetSubObject();
            CfMoveAcReq req;
            memset(&req.at4.raw, 0, 0xe);
            memset(&req, 0, sizeof(req));
            if (src != nullptr) {
                u8 id = ((u8*)src)[0x77];
                req.at4.body.field_D = 0x5a;
                req.field_12 = id;
                req.field_14 = 0.0f;
                req.at4.body.field_10 = 0;
                req.at4.body.field_6 = 6;
            } else {
                req.at4.body.field_D = 4;
                req.field_12 = -1;
                req.field_14 = 0.0f;
                req.at4.body.field_10 = 0;
                req.at4.body.field_6 = 6;
            }
            aiRingPrepend(mActor->mst.buf, &req);
        }
        // Handler probes (ids 0x805/0x1a/0x19), then a conditional 0x31
        // move-state request gated on the driver flag word.
        if (actorHasStatus(mActor, 0x805) != 0)
            break;
        if (actorHasStatus(mActor, 0x1a) != 0)
            break;
        if (actorHasStatus(mActor, 0x19) != 0)
            break;
        if (mActor->f173() != 0)
            break;
        CfEmbeddedSubObj_3E9C* subF = &mActor->sub;
        if ((subF->field_64 & 2) != 0)
            CfObjectMove_setAnimModeArgs((u8*)subF, 0x31, 0, -1, 1);
        break;
    }
    case 0x33:
        // Clear bit 0x8000 of the +0x74 flag word on each of the eight
        // vf29C items.
        for (int i = 0; i < 8; i++) {
            mActor->vf29C(i)->field_0x74 &= ~0x8000;
        }
        break;
    case 0xf7:
        // Same sweep clearing bit 0x80 instead.
        for (int i = 0; i < 8; i++) {
            mActor->vf29C(i)->field_0x74 &= ~0x80;
        }
    }
    // Presentation tail: forward the param unless both gate bits are set.
    if (param->unk2E == 0 || (param->unk30 & 2) != 0) {
        releaseVisionSlot(mActor, (int)param);
    }
}

// Presentation event gate: the embedded handler at actor +0x08 must accept
// the id before the vf8C presentation virtual is dispatched.
void cf::CfObjectImplMove::gatePresent(u32 id) {
    if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(id) == 0) {
        gateEventCmd(id);
    }
}

void cf::CfObjectImplMove::gateEventCmd(u32 id) {
    // Presentation/event gate: when the 0x04000000 event flag is set, skip all
    // move dispatch. Otherwise map the incoming id to an embedded sub-object
    // command (vtable 0x20c). Case order is retail's body emission order.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        return;
    }
    switch (id) {
    case 9:
        mActor->sub.vfn20C(0x1f);
        break;
    case 6:
        mActor->sub.vfn20C(0x28);
        break;
    case 12:
        mActor->sub.vfn20C(0x29);
        break;
    case 11:
        mActor->sub.vfn20C(0x2a);
        break;
    case 0xce:
        // Event 0xce is gated on the +0x8 sub-object's handler accepting it;
        // only then issue command 0x1c.
        if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xce) == 0) {
            mActor->sub.vfn20C(0x1c);
        }
        break;
    case 0xcf:
        mActor->sub.vfn20C(0x1e);
        break;
    case 0xd0:
        mActor->sub.vfn20C(0x1e);
        break;
    case 0xd1:
        mActor->sub.vfn20C(0x1d);
        break;
    case 15:
        mActor->sub.vfn20C(0x1);
        break;
    case 0x111:
        mActor->sub.vfn20C(0x20);
        break;
    case 0x112:
        mActor->sub.vfn20C(0x21);
        break;
    case 0x113:
    case 0x114:
    case 0x115:
    case 0x116:
        mActor->sub.vfn20C(0x26);
        break;
    }
}

// Move-event handler. Bails while the global cam flag is set or the frame is
// paused; drops the bound handler when its target is gone or accepts status
// 0xf8; while status 6/0x806 and 0x400000/0x800000 hold, enumerates nearby
// objects and retargets to the closest one (or clears the drive state); and
// finally fires the 0x200 request when status 5 holds with a positive counter.
void cf::CfObjectImplMove::sweepMoveEffects() {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        return;
    }
    if (0.0f == Scn_GetFrameDelta(gmScene)) {
        return;
    }
    if (mActor->sub.vfn13() != 0) {
        CfActorObj* found = (CfActorObj*)MapFx_ResolveOwner(
            findObjectById((int)mActor->sub.vfn13()));
        if (found == nullptr || found->f173() != 0 ||
            ((cf::CBattleState*)found->field_08)->CBattleState_isStatusActive(0xf8) != 0) {
            rebindHandler(nullptr);
            dispatchItemLoad(mActor, 0x800000);
        }
    } else if (mActor->sub.vfn13() == 0) {
        dispatchItemLoad(mActor, 0x800000);
    }
    if ((actorHasStatus(mActor, 6) != 0 || actorHasStatus(mActor, 0x806) != 0) &&
        (actorHasStatus(mActor, 0x400000) != 0 || actorHasStatus(mActor, 0x800000) != 0)) {
        CfEnumListHolder holder;
        startEnumObjects(holder.get(), 0x20, 0x800);
        ml::CVec3* pos = dispatchObjectFunc23();
        sortEntriesByDistance(holder.get(), pos);
        if (((CfMoveEnumList*)holder.get())->field_620 != 0) {
            rebindHandler(findFirstCleanObjectId(holder.get()));
            void* entry = getObjectAt(holder.get(), 0);
            void* arg = entry;
            if (entry != nullptr) {
                arg = (u8*)entry - 0x3e9c;
            }
            mActor->vf2C4(arg, 0.0f, 0.0f, 0.0f);
            if (actorHasStatus(mActor, 0x806) == 0) {
                aiActionClearBlockADC(mActor->mst.buf);
            }
        } else if (actorHasStatus(mActor, 0x806) != 0) {
            // No targets left: clear the driver state and re-register the sub-object.
            CfActorMstBlock* mst = &mActor->mst;
            mst->field_214 = 0;
            mst->field_210 = 0;
            aiActionClearBlockADC(mActor->mst.buf);
            CfObjectMove_setAnimModeArgs((u8*)&mActor->sub, 0x31, 0, -1, 1);
        } else {
            dispatchItemLoad(mActor, 5);
            mActor->f138();
            for (u32 i = 0; i < ((CfMoveEnumList*)holder.get())->field_620; i++) {
                MapFx_ResolveOwner(getObjectAt(holder.get(), i));
            }
        }
    }
    if (actorHasStatus(mActor, 5) != 0 && mActor->f139()->field_0 > 0.0f) {
        mActor->sub.vfn00(0x200);
    }
}

void cf::CfObjectImplMove::noopDC() {}

// name-guess: actorAsMove. Retail's implicit actor -> CfObjectMove upcast
// (null-preserving +0x3e9c adjust); CfActorObj models that base as `sub`.
static inline cf::CfObjectMove* actorAsMove(CfActorObj* actor) {
    return actor != nullptr ? (cf::CfObjectMove*)&actor->sub : (cf::CfObjectMove*)actor;
}

inline ml::CMat34* cf::CfObjectImplMove::getJointMtx(const char* name) {
    CfMoveEvt98* model = (CfMoveEvt98*)mActor->sub.field_98;
    if (model == nullptr) {
        return nullptr;
    }
    if ((model->field_0x7A4 & 0x40000000) == 0) {
        return nullptr;
    }
    if (mField20 == 0xFFFFFFFF) {
        mField20 = model->vf44(name);
    }
    if (mField20 == 0xFFFFFFFF) {
        return nullptr;
    }
    return ((CfMoveEvt98*)mActor->sub.field_98)->vf40(mField20);
}

// Move-effect update driver. While the bound event (+0x3F60) runs and the
// actor sits low enough, keeps the linked effect (npc 0x16) at the neck joint
// just above the event height; otherwise releases it. Then applies the
// event's percentage drain (status 0xe8 scales it, the camera player is
// clamped to 1 and raises event 0x82), fires presentEffect, and ticks the
// presentation timer and the effect cooldown.
void cf::CfObjectImplMove::repositionEffect() {
    CfMoveEvt60* evt = (CfMoveEvt60*)mActor->sub.field_C4;
    if (evt == nullptr) {
        return;
    }
    if (0.0f == Scn_GetFrameDelta(gmScene)) {
        return;
    }
    bool release = true;
    f32 t = evt->field_4F8;
    if (t > 0.0f && evt->field_4AC != 8) {
        mActor->f52();
        CfEmbeddedSubObj_3E9C* sub = &mActor->sub;
        if ((sub->field_64 & 2) != 0 &&
            ((gmGameFlags & 0x2000000) | (gmGameFlags & 0x400)) == 0 && t > 0.6f) {
            t = evt->field_4FC;
            if (t - ((ml::CVec3*)sub->getPos())->y < 2.0f) {
                ml::CVec3* src = dispatchObjectFunc23();
                ml::CVec3 pos;
                pos.x = src->x;
                pos.y = src->y;
                pos.z = src->z;
                ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
                if (mtx == nullptr) {
                    CfMoveEvt98* model = (CfMoveEvt98*)mDriver->field_0x98;
                    if (model != nullptr && (model->field_0x7A4 & 0x40000000) != 0) {
                        mtx = (ml::CMat34*)model->field_0x14AC;
                    }
                }
                if (mtx != nullptr) {
                    f32 z = mtx->m[2][3];
                    f32 y = mtx->m[1][3];
                    f32 x = mtx->m[0][3];
                    pos.x = x;
                    pos.y = y;
                    pos.z = z;
                }
                pos.y = 0.01f + evt->field_4FC;
                if (mLinkEff == nullptr) {
                    mLinkEff = (CfObjectEff*)cf::CfGameManager::createNpcActor(0x16);
                    if (mLinkEff != nullptr) {
                        mLinkEff->mFieldB0 = (u8*)static_cast<IObjectInfo*>(this);
                    }
                }
                if (mLinkEff != nullptr) {
                    mLinkEff->CfObject_setMoveTargetVec(&pos);
                    release = false;
                }
            }
        }
    }
    if (release && mLinkEff != nullptr) {
        mLinkEff->mFieldB0 = 0;
        mLinkEff->mFlags68 |= 0x40;
        mLinkEff = 0;
    }
    if ((evt->field_4EC & 0x10000) != 0) {
        if (mActor->f173() == 0) {
            s16 rate = evt->field_532;
            f32 drain = mActor->f73();
            drain = drain * rate / 100.0f;
            bool clamped = false;
            if ((mActor->sub.field_64 & 2) != 0) {
                if ((gmGameFlags & 0x200) != 0) {
                    drain = 0.0f;
                } else {
                    if (((cf::CBattleState*)mActor->field_08)->CBattleState_isStatusActive(0xe8) != 0 &&
                        evt->field_532 < 100) {
                        drain *= 1.0f - ((cf::CBattleState*)mActor->field_08)->CBattleState_findStatusEntry(0xe8)->unk10 / 100.0f;
                    }
                    if (actorAsMove(mActor) !=
                        cf::CfGameManager::getPlayerContainerForCam()) {
                        if (mActor->f72() - 1.0f <= drain) {
                            drain = mActor->f72() - 1.0f;
                        }
                    } else if (mActor->f72() <= drain) {
                        clamped = true;
                        drain = mActor->f72();
                        if (cf::CfGameManager::getEventValue40(0x82) == 0) {
                            cf::CfGameManager::setEventManagerValue(0x82, 1);
                            cf::CfGameManager::queueEventId(0x82);
                        }
                        if (cf::CBattleManager::getInstance() != nullptr) {
                            cf::PartyGaugeSetClamped(&cf::CBattleManager::getInstance()->unk194, 0);
                        }
                    }
                }
            }
            if (drain) {
                if (clamped) {
                    mActor->f68(0.0f);
                } else {
                    mActor->f69(-drain);
                }
                if (mActor->f173() != 0 || clamped) {
                    mActor->field_3374 |= 0x2000000;
                    SysWinLog_GateOwner((CScenarioLogOwner*)mActor);
                }
            }
        } else if (evt->field_532 >= 100 &&
                   actorAsMove(mActor) ==
                       cf::CfGameManager::getPlayerContainerForCam()) {
            mActor->field_3374 |= 0x2000000;
            if (cf::CBattleManager::getInstance() != nullptr) {
                cf::PartyGaugeSetClamped(&cf::CBattleManager::getInstance()->unk194, 0);
            }
        }
    }
    if (mField24 <= 0.0f && (evt->field_4EC & 0x400000) != 0 && evt->field_3C4 < -0.01f &&
        ((gmGameFlags & 0x2000000) | (gmGameFlags & 0x400)) == 0 && evt->field_4AC != 8) {
        presentEffect();
    }
    if (mField24 > 0.0f) {
        mField24 = mField24 - Scn_GetFrameDelta(gmScene);
        if (mField24 < 0.0f) {
            mField24 = 0.0f;
        }
    }
    if ((mDriver->mPresentFlags & 0x10000) != 0 && sMoveImplEffectCooldown > 0) {
        sMoveImplEffectCooldown--;
    }
}

// Battle-entry hook: when the incoming id matches the bound actor's battle
// id (+0x3F60), fire the vf64 entry virtual and hand the actor to the battle
// manager's party-chain helper.
void cf::CfObjectImplMove::onBattleEntry(void* src) {
    CfActorObj* actor = mActor;
    if (actor != 0 && src == actor->sub.field_C4) {
        dispatchObjectFunc48();
        evalBattleTarget(cf::CBattleManager::getInstance(), mActor);
    }
}

void cf::CfObjectImplMove::driveRequest(void* src, CfMoveParam* param) {
    // Move-request driver: gate on the driver's id, then resolve the move
    // object from the request mode, reposition it for the 0x65/0x66 event
    // pair, and finally attach partner objects / fire the count effect.
    // The driver/mode are re-read from memory at each use (retail reloads
    // 0x14(r28) / 0xa(r29)), so no locals are cached across calls.
    if (src != mDriver->mSomeId) {
        return;
    }
    CfMoveEventObj* evt = (CfMoveEventObj*)mDriver->field_0x98;
    if (evt != nullptr && evt->f17() > 0.9f) {
        return;
    }
    u8 mode = param->field_0xA;    // scratch r3 (born first, dies before calls)
    u8 type7;                       // saved r31 (1st declared local)
    CfMoveEffObj* obj = nullptr;    // saved r30 (2nd)
    u8 bit7;                        // saved r27 (3rd)
    type7 = param->field_0xE & 0x7f;   // low 7 bits: effect type
    bit7 = (param->field_0xE >> 7) & 1;  // bit 7: flag passed to vfn194
    if (mode == 0) {
        obj = (CfMoveEffObj*)cf::CfGameManager::createNpcActor(param->field_0xC);
    } else if (mode == 2) {
        obj = (CfMoveEffObj*)cf::CfGameManager::createBattleActor(param->field_0xC, 0);
    } else if (mode == 1) {
        obj = (CfMoveEffObj*)mDriver->vfn220(param->field_0xC);
    }
    if (obj == nullptr) {
        return;
    }
    if (param->field_0xA == 0 && param->field_0xC >= 0x65 && param->field_0xC <= 0x66) {
        // Reposition: start from the driver's position, prefer the
        // translation of its world matrix when present, and hand the result
        // to the move object's slot 0x9C.
        ml::CMat34* mtx = (ml::CMat34*)mDriver->vfn128();
        ml::CVec3* ac = (ml::CVec3*)mDriver->vfnAC();
        ml::CVec3 pos;
        pos.x = ac->x;
        pos.y = ac->y;
        pos.z = ac->z;
        if (mtx != nullptr) {
            pos = mtx->getTranslation();
        }
        obj->vfn9C((CfMoveVec3f*)&pos);
        return;
    }
    // Common path: attach to the driver, pass the flag, then dispatch by
    // effect type (MWCC folds the == chain into a bit test + range check).
    bindPartnerO_((cf::CfObjectEff*)obj, (u8*)mDriver, (u8*)0);
    obj->vfn194(bit7);
    if (mDriver->field_0x98 != 0) {
        setChild34Sc_(obj, (u8*)mDriver->field_0x98 + 0x304);
    }
    bool keep = type7 == 1 || type7 == 4 || type7 == 5 || type7 == 6 || type7 == 0x85 || type7 == 0x86;
    if (keep) {
        setTargetObj_((cf::CfObjectEff*)obj, (u8*)findObjectById((int)mActor->vf298()->field_0x4));
    }
    if (type7 == 2 || type7 == 5 || type7 == 0x85) {
        if (mDriver->field_0x6F8 != 0) {
            bindPartnerO_((cf::CfObjectEff*)obj, (u8*)nullptr, (u8*)(u32)((CfMoveDriverSubObj*)mDriver->field_0x6F8)->vfnA8());
        }
    } else if (type7 == 3 || type7 == 6 || type7 == 0x86) {
        if (mDriver->field_0x6FC != 0) {
            bindPartnerO_((cf::CfObjectEff*)obj, (u8*)nullptr, (u8*)(u32)((CfMoveDriverSubObj*)mDriver->field_0x6FC)->vfnA8());
        }
    }
    if (param->field_0xF != 0 && obj != 0 && obj->field_0x94 != 0) {
        // u8 count -> f32: MWCC emits the int->float conversion sequence.
        schedSetStepIntervals(obj->field_0x94, (f32)param->field_0xF, 1.0f);
    }
}

// Move-event dispatcher (id pre-filtered against mSomeId by the caller
// contract). Switches on the request mode byte (+0xa of the parameter block):
// most modes drive the pair of partner objects at driver +0x6f8 / +0x6fc via
// embedded-sub-object commands, two entries forward the raw block to the
// contact handlers.
// CfMoveReqParam (CfObjectImplMove.hpp) mirrors the raw retail layout: mode
// byte +0xa, flag byte +0xb, float +0xc (loaded with lfs) and an ASCII digit
// string at +0x1c fed to atoi.
void cf::CfObjectImplMove::dispatchRequest(void* src, CfMoveReqParam* param) {
    if (src != ((CfEmbeddedSubObj_3E9C*)mDriver)->field_C4) {
        return;
    }
    // Case order follows the retail jump-table body emission order (one body
    // per case; retail re-reads mDriver around every dispatch).
    switch (param->field_A) {
    case 0:
        groundProbeA((CfMoveContact*)param);
        break;
    case 1:
        groundProbeB((CfMoveContact*)param);
        break;
    case 2: {
        // Only the first player's own driver plays the jingle.
        if (cf::CfGameManager::getPlayer(0) != (void*)mDriver) {
            return;
        }
        int snd = 0xd0;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            snd = atoi(&param->field_1C[0]);
        }
        if (sMoveImplEffectCooldown != 0) {
            return;
        }
        u32 handle = ((CfObjectImplMoveSubObj*)mDriver)->field_0x74;
        f32 vol = ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3];
        CfSoundMan_PlayActorParam(0, snd, (u8*)(uintptr_t)handle,
            1.0f - vol, 30.0f);
        break;
    }
    case 3: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6F8 != 0 &&
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn210(0xa) == 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xa, 0, digit, 0, 0);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6FC != 0 &&
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn210(0xb) == 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xb, 0, digit, 0, 0);
        }
        break;
    }
    case 4: {
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            atoi(&param->field_1C[0]);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6F8 != 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xa);
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xc);
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xe);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6FC != 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xb);
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xd);
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xf);
        }
        // When the actor's 0x3f28 state halfword is 1, raise command 0x27 too.
        CfActorObj* actor = mActor;
        if (actor->sub.field_0x8C == 1) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0x27);
        }
        break;
    }
    case 5: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6F8 != 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xc, 0, digit, 0, 0);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6FC != 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xd, 0, digit, 0, 0);
        }
        break;
    }
    case 6: {
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            atoi(&param->field_1C[0]);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6F8 != 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xc);
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6FC != 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xd);
        }
        break;
    }
    case 7: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        f32 val = param->field_C_f;
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6F8 != 0) {
            if (val != 0.0f) {
                ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xe, 0, digit, 0, 0);
            }
            if (val == 2.0f) {
                ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xa);
            }
        }
        if (((CfEmbeddedSubObj_3E9C*)mDriver)->field_6FC != 0) {
            if (val != 0.0f) {
                ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xf, 0, digit, 0, 0);
            }
            if (val == 2.0f) {
                ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xb);
            }
        }
        break;
    }
    case 8: {
        // Like case 7 but the non-default volume probe drives the partner
        // object's own 0x20c slot, and the digit argument is fixed at -1.
        CfEmbeddedSubObj_3E9C* drv = (CfEmbeddedSubObj_3E9C*)mDriver;
        f32 val = param->field_C_f;
        if (drv->field_6F8 != 0) {
            ((CfEmbeddedSubObj_3E9C*)drv->field_6F8)->vfn20C(0xe);
            if (val == 2.0f) {
                ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xa, 0, -1, 0, 0);
            }
        }
        if (drv->field_6FC != 0) {
            ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn20C(0xf);
            if (val == 2.0f) {
                ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0xb, 0, -1, 0, 0);
            }
        }
        break;
    }
    case 9: {
        // Actor-id request: resolve the actor through the vf298 block first,
        // then parse the digit argument.
        u32 aid = (u32)findObjectById((int)mActor->vf298()->field_0x4);
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x15, aid, digit, 0,
            param->field_B);
        break;
    }
    case 0xa: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x16, 0, digit, 0,
            param->field_B);
        break;
    }
    case 0xb: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x17, 0, digit, 0,
            param->field_B);
        break;
    }
    case 0xc: {
        u32 aid = (u32)findObjectById((int)mActor->vf298()->field_0x4);
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x18, aid, digit, 0,
            param->field_B);
        break;
    }
    case 0xd: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x19, 0, digit, 0,
            param->field_B);
        break;
    }
    case 0xe: {
        // Partner objects receive the raw 0x208 slot dispatch with 0x19.
        CfEmbeddedSubObj_3E9C* drv = (CfEmbeddedSubObj_3E9C*)mDriver;
        if (drv->field_6F8 != 0) {
            ((CfEmbeddedSubObj_3E9C*)drv->field_6F8)->f128(0x19);
        }
        if (drv->field_6FC != 0) {
            ((CfEmbeddedSubObj_3E9C*)drv->field_6FC)->f128(0x19);
        }
        break;
    }
    case 0xf: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x1a, 0, digit, 0,
            param->field_B);
        break;
    }
    case 0x16: {
        // Battle-gated 0x27 request: skipped while a battle intro counter is
        // running (CBattleManager +0x20c8).
        CBattleManagerCcGate* bm =
            (CBattleManagerCcGate*)cf::CBattleManager::getInstance();
        if (bm != nullptr && bm->field_20C8 != 0) {
            break;
        }
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x27, 0, digit, 0,
            param->field_B);
        break;
    }
    case 0x17:
    case 0x18: {
        int digit = -1;
        if ((u32)((u8)param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        ((CfEmbeddedSubObj_3E9C*)mDriver)->vfn204(0x2b, 0, digit, 0,
            param->field_B);
        break;
    }
    default:
        break;
    }
}

extern "C" void CfObjectMove_relaySubB0Slot54(void* self, int a, int b, int c, float f1, float f2);

// Sound trigger: when the event comes from the bound anim target (and no
// presentation cooldown runs), play the parameter block's sound at the named
// bone, at the actor, or relayed through the driver, scaled by the percent
// volume and the scene's master fade.
void cf::CfObjectImplMove::driveMoveSounds(void* src, CfMoveSndParam* param) {
    CfObjectImplMoveSubObj* drv = mDriver;
    if (src != drv->mSomeId) {
        return;
    }
    if (sMoveImplEffectCooldown != 0) {
        return;
    }
    f32 range = param->range;
    if (0.0f == range) {
        range = 30.0f;
    }
    ml::CMat34* bone = nullptr;
    if (param->boneName[0] != '\0' && drv->field_0x98 != 0) {
        bone = ((CfMoveEvt98*)drv->field_0x98)->findBone(param->boneName);
    }
    u32 linked;
    switch ((u32)param->mode) {
    default:
        return;
    case 2: {
        CfObjectMove_relaySubB0Slot54(mDriver, param->soundId, param->relayId, 0,
            0.01f * param->volume * (1.0f - ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3]), range);
        return;
    }
    case 0:
        linked = 0;
        break;
    case 1:
        linked = 1;
        break;
    }
    if (bone != nullptr) {
        ml::CVec3 pos = bone->getTranslation();
        CfSoundMan_PlayLinkedParam(linked, param->soundId, (u32)&pos,
            0.01f * param->volume * (1.0f - ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3]), range);
    } else {
        u8* handle = (u8*)mDriver->field_0x74;
        CfSoundMan_PlayActorParam(linked, param->soundId, handle,
            0.01f * param->volume * (1.0f - ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3]), range);
    }
}

// Camera-shake trigger: when the bound move event object exists, measure the
// distance between the actor's target position and the scene pose position;
// if it is within the threshold (param override, or base constant x event
// scale), fade a shake scale from 1 down to 0 across the threshold band and
// fire the camera shake with the parameter block's vectors scaled by it.
void cf::CfObjectImplMove::triggerCamShake(void* src, CfMoveCd460Arg* param) {
    CfMoveEvt60* evt = (CfMoveEvt60*)mActor->sub.field_98;
    if (evt == nullptr) {
        return;
    }

    CfMoveCd460Pose* pose = (CfMoveCd460Pose*)Scn_FindCamItem(gmScene, -1);

    // Position delta between the actor and the scene pose: VEC3Sub lowers to
    // the inlined PS kernel; the components are then re-stored through a
    // stack-slot pointer whose address feeds PSVECMag.
    CfMoveVec3f magIn;
    CfMoveVec3f diff;
    Vec* pMag = (Vec*)&magIn;
    nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                        (nw4r::math::VEC3*)&((CfMoveCd460Target*)src)->pos,
                        (nw4r::math::VEC3*)&pose->pos);
    pMag->x = diff.x; pMag->y = diff.y; pMag->z = diff.z;
    f32 dist = PSVECMag(pMag);

    f32 thresh = param->field_40;
    if (lbl_eu_80666C60 == thresh) {
        CfMoveEvt60* cur = (CfMoveEvt60*)mActor->sub.field_98;
        thresh = lbl_eu_80666C68 * cur->field_2E8;
    }
    if (dist > thresh) {
        return;
    }

    // Falloff: full shake at 0 distance, fading to 0 at the threshold edge.
    // Written without intermediates so MWCC fuses (dist - C9C*thresh) into
    // the retail fnmsubs.
    f32 scale = 1.0f;
    if (lbl_eu_80666C9C * thresh <= dist) {
        scale = 1.0f -
                (dist - lbl_eu_80666C9C * thresh) /
                    (lbl_eu_80666C88 * thresh);
    }

    CfMoveCd460Shake shake;
    memcpy(&shake, &param->shake, sizeof(shake));
    // VEC3Scale is the inlined PS kernel behind retail's ps_muls0 pairs.
    nw4r::math::VEC3Scale((nw4r::math::VEC3*)&shake.vecA,
                          (nw4r::math::VEC3*)&shake.vecA, scale);
    nw4r::math::VEC3Scale((nw4r::math::VEC3*)&shake.vecB,
                          (nw4r::math::VEC3*)&shake.vecB, scale);
    CamEvtForwardShakeFlag((int)(uintptr_t)&shake, 0);
}

void CfObjectMove_setRegionAttached(void*, int);

void cf::CfObjectImplMove::matchIdSetRegion(void* src, u32 region) {
    CfObjectImplMoveSubObj* inner = mDriver;
    if (src == inner->mSomeId) {
        CfObjectMove_setRegionAttached(inner, region);
    }
}

// Move-state transition driver (shared entry): gates on the bound move id,
// toggles the 0x1000 state bits on the driver sub-object, runs the
// chainId==2 vf29C presentation chain, executes the per-kind body, then
// forwards the transition to the partner actor linked at sub.field_71C.
void cf::CfObjectImplMove::driveTransition(void* src, u32 kind, u32, u32 chainId, u32 extraParam) {
    if (src != mDriver->mSomeId) {
        return;
    }
    if (mDriver->f07(0x1000) != 0 && kind != 3) {
        mDriver->f06(0x1000);
        if (mDriver->f01(1) != 0) {
            mDriver->f02(1);
            mDriver->f04(1);
        }
    }
    if (kind == 3) {
        mDriver->f04(0x1000);
        mDriver->f02(4);
    }
    CfActorObj* actor = mActor;
    if (actor == nullptr) {
        return;
    }
    if (chainId == 2) {
        // Presentation chain: walk the actor's vf29C item list; when a chained
        // item carries a live state halfword, raise it on this object.
        if (actor->vf29C(0)->field_0x50 != nullptr) {
            if (((CfMoveVf29CItem*)actor->vf29C(0)->field_0x50)->field_0x48 != 0) {
                gatePresent(
                    ((CfMoveVf29CItem*)actor->vf29C(0)->field_0x50)->field_0x48);
            }
        }
        if ((actor->vf29C(0)->field_0x78 & 0x400) != 0) {
            if (actor->vf2A8() == nullptr) {
                CfObjectImplMove::gateEventCmd((u32)((CfMoveVf29CItem*)actor->vf29C(0)->field_0x50)->field_0x48);
            }
        }
        actor->sub.vfn90(1.0f);
        if (kind == 2 || kind == 0x11) {
            if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x400)) {
                actor->vf2AC();
            }
        } else {
            if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x400)) {
                if (kind == 0x2d) {
                    u32 prev = actor->vf2A4()->field_48;
                    if (actor->vf2A0()->field_48 == prev) {
                        actor->vf2B0();
                    }
                } else {
                    actor->vf2B0();
                }
            }
        }
    }
    if (kind == 0x31) {
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() == nullptr) {
            actor->vf2B0();
        } else if ((((CfMoveBM824*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj())
                        ->field_824 &
                       0x800) == 0) {
            actor->vf2B0();
        }
    }
    switch (kind) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 0xc:
    case 0xf:
    case 0x11:
    case 0x17:
    case 0x1b:
    case 0x1e:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2a:
    case 0x2b:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
    case 0x30: {
        // Shared interrupt/cancel body: battle-gated vision refresh, then a
        // sweep over the bound event object's state word.
        mActor->sub.vfn204(0, 0, -1, 0, 0);
        CfActorObj* ac1 = mActor;
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() != nullptr &&
            ((CfMoveBMId*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj())
                    ->field_0 == ac1->sub.field_74 &&
            ((cf::CBattleState*)ac1->field_08)->CBattleState_isStatusActive(0xf) == 0 &&
            ((cf::CBattleState*)ac1->field_08)->CBattleState_isStatusActive(9) == 0 &&
            ((cf::CBattleState*)ac1->field_08)->CBattleState_isStatusActive(0xc) == 0 &&
            ((cf::CBattleState*)ac1->field_08)->CBattleState_isStatusActive(0xb) == 0 &&
            (((CfMoveBM824*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj())
                 ->field_824 &
                0x800) == 0) {
            ScMain_Reset((ScMain*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj());
        }
        CfActorObj* ac2 = mActor;
        CfMoveC4Obj* evt = (CfMoveC4Obj*)ac2->sub.field_C4;
        u32 t = (evt != nullptr) ? evt->field_374 : 0;
        if (t >= 0xb) {
            t = (evt != nullptr) ? evt->field_374 : 0;
            if (t <= 0xf) {
                t = (evt != nullptr) ? evt->field_374 : 0;
                if (t == 0xf && ac2->sub.field_0x8C >= 0x9c5 &&
                    ac2->sub.field_0x8C <= 0x9c7) {
                    dispatchItemLoad(ac2, 0x10);
                    goto tail;
                }
                if (CBattleMan_ListHasValue(cf::CBattleManager::getInstance(), (unsigned int)ac2) == 0) {
                    CfActorObj* ac3 = mActor;
                    if ((ac3->field_3374 & 8) == 0) {
                        u32 v1d = ac3->field_04->b30()->field_0;
                        if (testActorStatus(ac3, &v1d, 0x1d) == 0) {
                            CfActorObj* ac4 = mActor;
                            u32 v8 = ac4->field_04->b30()->field_0;
                            if (testActorStatus(ac4, &v8, 8) == 0) {
                                CfActorObj* ac5 = mActor;
                                ac5->sub.vfn00(0x200);
                                registerBattleActor(cf::CBattleManager::getInstance(),
                                    mActor);
                            }
                        }
                    }
                }
                mActor->sub.vfn20C(0x100);
                dispatchItemLoad(mActor, 6);
                goto tail;
            }
        }
        t = (evt != nullptr) ? evt->field_374 : 0;
        if (t == 4) {
            dispatchItemLoad(mActor, 0x17);
            goto tail;
        }
        t = (evt != nullptr) ? evt->field_374 : 0;
        if (t == 5) {
            dispatchItemLoad(mActor, 0x15);
            goto tail;
        }
        t = (evt != nullptr) ? evt->field_374 : 0;
        if (t == 1) {
            dispatchItemLoad(mActor, 0x11);
            goto tail;
        }
        t = (evt != nullptr) ? evt->field_374 : 0;
        if (t == 0xa) {
            dispatchItemLoad(mActor, 0x10);
            goto tail;
        }
        {
            CfActorObj* ac6 = mActor;
            u32 v1 = ac6->field_04->b30()->field_0;
            if (testActorStatus(ac6, &v1, 1) != 0) {
                goto tail;
            }
            CfActorObj* ac7 = mActor;
            u32 v2 = ac7->field_04->b30()->field_0;
            if (testActorStatus(ac7, &v2, 2) != 0) {
                goto tail;
            }
            mActor->sub.vfn20C(0x200);
            dispatchItemLoad(mActor, 3);
        }
        break;
    }
    case 7:
        dispatchItemLoad(mActor, 7);
        mActor->sub.vfn20C(0x100);
        mActor->sub.vfn20C(0x200);
        mActor->sub.vfn00(4);
        registerBattleActor(cf::CBattleManager::getInstance(), mActor);
        break;
    case 0x1f:
        dispatchItemLoad(mActor, 0x1f);
        break;
    case 8: {
        // Full teardown: clear counters, reset the move buffer state and hand
        // the actor back to the battle/voice managers.
        dispatchItemLoad(mActor, 8);
        mActor->sub.vfn204(0, 0, -1, 0, 0);
        mActor->sub.vfn204(2, 0, -1, 0, 0);
        mActor->sub.vfn20C(0x200);
        mActor->sub.vfn20C(0x100);
        CfActorObj* a4 = mActor;
        a4->mst.field_214 = 0;
        a4->mst.field_210 = 0;
        rebindHandler(nullptr);
        unregisterBattleActor(cf::CBattleManager::getInstance(), mActor);
        CCharVoiceMan_FlushPendingActorVoice(mActor);
        break;
    }
    case 0x10:
        dispatchItemLoad(mActor, 0x10);
        mActor->sub.vfn204(0, 0, -1, 0, 0);
        break;
    case 0x16:
        mActor->sub.f03();
        mActor->sub.vfn204(0, 0, -1, 0, 0);
        mActor->sub.vfn204(2, 0, -1, 0, 0);
        dispatchItemLoad(mActor, 0x16);
        break;
    case 0x15:
        mActor->sub.f03();
        dispatchItemLoad(mActor, 0x15);
        break;
    case 0x18:
        dispatchItemLoad(mActor, 0x18);
        break;
    case 0x19: {
        // Release the presentation handler set unless either flag-word bit 30
        // pair is live, in which case refresh vision first.
        mActor->sub.f03();
        CfActorObj* a9 = mActor;
        CfMoveC4Obj* e9 = (CfMoveC4Obj*)a9->sub.field_C4;
        if ((a9->sub.field_64 & 2) == 0 || (e9->field_4EC & 2) == 0) {
            setAnimCount(e9, 0xb);
            dispatchItemLoad(mActor, 0x19);
        }
        ((CfMoveHandler8*)mActor->field_08)->h20(0x10);
        ((CfMoveHandler8*)mActor->field_08)->h20(0xef);
        ((CfMoveHandler8*)mActor->field_08)->h20(0xf0);
        ((CfMoveHandler8*)mActor->field_08)->h20(0xf1);
        break;
    }
    case 0x1a: {
        mActor->sub.f03();
        CfActorObj* aa = mActor;
        CfMoveC4Obj* ea = (CfMoveC4Obj*)aa->sub.field_C4;
        if ((aa->sub.field_64 & 2) == 0 || (ea->field_4EC & 2) == 0) {
            setAnimCount(ea, 0xb);
            dispatchItemLoad(mActor, 0x1a);
        }
        ((CfMoveHandler8*)mActor->field_08)->h20(0x10);
        ((CfMoveHandler8*)mActor->field_08)->h20(0xf);
        ((CfMoveHandler8*)mActor->field_08)->h20(0xef);
        ((CfMoveHandler8*)mActor->field_08)->h20(0xf0);
        ((CfMoveHandler8*)mActor->field_08)->h20(0xf1);
        break;
    }
    case 0x1c:
    case 0x31: {
        // Reset body: clear both request words and the embedded handlers,
        // then re-arm the move buffer bookkeeping.
        setAnimCount((CfMoveC4Obj*)((CfActorObj*)mActor)->sub.field_C4,
            0xb);
        mActor->sub.vfn204(0, 0, -1, 0, 0);
        mActor->sub.vfn204(1, 0, -1, 0, 0);
        mActor->sub.vfn204(2, 0, -1, 0, 0);
        mActor->sub.f03();
        CfActorObj* ab = mActor;
        ab->mst.field_214 = 0;
        ab->mst.field_210 = 0;
        dispatchItemLoad(mActor, 0x1c);
        mActor->field_3E98 = 0;
        mActor->mst.field_8 &= ~0x10;
        break;
    }
    case 0x1d:
        mActor->field_04->b20(0x200000);
        mActor->field_04->b20(0x400000);
        dispatchItemLoad(mActor, 0x1d);
        break;
    case 9:
    case 0xa:
    case 0xb: {
        // Knockback-strength scaling: the registered probe gates the float
        // dance driven by the slot-0x218 signed halfword.
        mActor->sub.vfn204(0, 0, -1, 0, 0);
        initBattleActorState(cf::CBattleManager::getInstance(), mActor,
            extraParam);
        if (mActor->vf298()->field_48 >= 0x10) {
            dispatchItemLoad(mActor, 0xa);
        } else if (mActor->vf298()->field_48 >= 7) {
            dispatchItemLoad(mActor, 0xb);
        } else {
            dispatchItemLoad(mActor, 9);
        }
        CfActorObj* aT = mActor;
        u32 v9 = aT->field_04->b30()->field_0;
        if (testActorStatus(aT, &v9, 9) == 0) {
            f32 val = ((CfVf218Result*)mActor->vf218())->field_28;
            if (val > 0.0f) {
                mActor->sub.vfn90(1.0f + val / 100.0f);
            } else {
                mActor->sub.vfn90(1.0f /
                    (1.0f + (-val / 100.0f)));
            }
            if (mActor->sub.vfn94() == 0.0f) {
                mActor->sub.vfn90(1.0f);
            }
        }
        break;
    }
    case 0xd:
    case 0xe: {
        CfActorObj* ad = mActor;
        u32 v802 = ad->field_04->b30()->field_0;
        if (testActorStatus(ad, &v802, 0x802) != 0) {
            dispatchItemLoad(mActor, 0xe);
            mActor->sub.vfn00(0x100);
            goto tail;
        }
        CfActorObj* ae = mActor;
        u32 v805 = ae->field_04->b30()->field_0;
        if (testActorStatus(ae, &v805, 0x805) != 0) {
            mActor->sub.vfn00(0x100);
        }
        dispatchItemLoad(mActor, 0xd);
        break;
    }
    case 0x12: {
        CfActorObj* af = mActor;
        u32 v802 = af->field_04->b30()->field_0;
        if (testActorStatus(af, &v802, 0x802) != 0) {
            mActor->sub.vfn00(0x100);
        }
        dispatchItemLoad(mActor, 0x12);
        break;
    }
    case 0x13: {
        CfActorObj* ag = mActor;
        u32 v802 = ag->field_04->b30()->field_0;
        if (testActorStatus(ag, &v802, 0x802) != 0) {
            mActor->sub.vfn00(0x100);
        }
        dispatchItemLoad(mActor, 0x13);
        break;
    }
    case 0x14: {
        CfActorObj* ah = mActor;
        u32 v802 = ah->field_04->b30()->field_0;
        if (testActorStatus(ah, &v802, 0x802) != 0) {
            mActor->sub.vfn00(0x100);
        }
        dispatchItemLoad(mActor, 0x14);
        break;
    }
    default:
        break;
    }
tail:
    // Partner forward: when this actor links a partner (sub.field_71C), swap
    // the bound move objects through slot 0x110 and replay the transition on
    // the partner actor; otherwise clear the link.
    {
        CfActorObj* aT2 = mActor;
        if (aT2->sub.field_71C != 0) {
            CfActorObj* other =
                (CfActorObj*)MapFx_ResolveOwner(findObjectById((int)aT2->sub.field_71C));
            if (other != nullptr && other->sub.field_C4 != 0) {
                void* moved = aT2->sub.vfn110()->field_0x18;
                other->sub.vfn110()->field_0x18 = moved;
                void* xfer = aT2->vf5cc();
                other->vf5c8(xfer);
                CfMoveC4Obj* oEvt = (CfMoveC4Obj*)other->sub.field_C4;
                CfMoveC4Obj* sEvt = (CfMoveC4Obj*)aT2->sub.field_C4;
                setAnimCount(oEvt, (sEvt != nullptr) ? sEvt->field_374 : 0);
                CfObjectMove_setAnimModeArgs((u8*)&other->sub, kind, 0, -1, 1);
                aT2->vf5d0();
            } else {
                aT2->sub.field_71C = 0;
            }
        }
    }
}

// Enum-list effect sweep: wake both field_04 channels, build a filtered enum
// list (type 0x20) bound to this object's vf48 handle, then re-position each
// listed effect at the shared constant vector and hand the list head to
// vf70 before tearing the holder down.
void cf::CfObjectImplMove::sweepReposition() {
    mActor->field_04->b20(0x400000);
    mActor->field_04->b20(0x800000);
    CfEnumListHolder holder;
    startEnumObjects(holder.get(), 0x20, 0);
    ml::CVec3* pos = dispatchObjectFunc23();
    sortEntriesByDistance(holder.get(), pos);
    // The count is re-read through get__16CfEnumListHolderFv on every use (retail makes
    // a fresh call each time).
    if (((CfMoveEnumList*)holder.get())->field_620 != 0) {
        for (u32 i = 0; i < ((CfMoveEnumList*)holder.get())->field_620; i++) {
            void* entry =
                MapFx_ResolveOwner(getObjectAt(holder.get(), i));
            mActor->vf2C4(entry, 0.0f, 0.0f,
                0.0f);
        }
    }
    rebindHandler(findFirstCleanObjectId(holder.get()));
    resolveActorRef();
}

// Move-state reset driver: probes the actor's vf29C item chain (up to three
// calls, each gated on the chained item's +0x50 pointer / +0x48 halfword) to
// raise the presentation virtual or the MoveImplGateEventCmd event dispatch, then
// releases the embedded handlers (0xf via slot 0x20, 0x100 via slot 0x30),
// clears the move state bits and resets the driver bookkeeping fields.
void cf::CfObjectImplMove::resetStateDriver() {
    CfMoveVf29CItem* item = mActor->vf29C(0);
    if (item->field_0x50 != nullptr) {
        CfMoveVf29CItem* item2 = mActor->vf29C(0);
        if (((CfMoveVf29CItem*)item2->field_0x50)->field_0x48 != 0) {
            // Chained item's state halfword is live: forward it as an event id.
            CfMoveVf29CItem* item3 = mActor->vf29C(0);
            gatePresent(((CfMoveVf29CItem*)item3->field_0x50)->field_0x48);
        }
    }
    item = mActor->vf29C(0);
    if ((item->field_0x78 & 0x400) != 0) {
        // Only when the actor's 0x2a8 probe is empty, re-raise the event.
        if (mActor->vf2A8() == nullptr) {
            CfMoveVf29CItem* item4 = mActor->vf29C(0);
            CfObjectImplMove::gateEventCmd(((CfMoveVf29CItem*)item4->field_0x50)->field_0x48);
        }
    }
    // Release the embedded handler for ids 0xf (slot 0x20) and 0x100
    // (slot 0x30); retail uses lwzu onto actor+8 for each dispatch.
    ((CfMoveHandler8*)mActor->field_08)->h20(0xf);
    ((CfMoveHandler8*)mActor->field_08)->h30(0x100);
    mActor->field_04->b20(0x00400000);
    mActor->field_04->b20(0x00800000);
    mActor->sub.vfn14(nullptr);
    dispatchItemLoad(mActor, 0x08000000);
    dispatchItemLoad(mActor, 0x10000000);
    mActor->field_3E98 = 0;
    mActor->mst.field_8 &= ~0x10;
    CfActorMstBlock* mst = &mActor->mst;
    mst->field_afc = 1;
    mst->field_4 = 1;
    aiActionClearBlockADC(mst->buf);
    CfActorObj* actor = mActor;
    actor->mst.field_214 = 0;
    actor->mst.field_210 = 0;
    mActor->vf2B0();
}

void cf::CfObjectImplMove::resolveActorRef() {
    // Virtual dispatch on the sub-object embedded at +0x3e9c of the actor
    // object (vtable slot 0x4c), then chain the result through
    // findObjectById (actor id lookup) into MapFx_ResolveOwner.
    MapFx_ResolveOwner(findObjectById(
        (int)mActor->sub.vfn13()));
}

// Handler rebind: validate the actor against two registered handlers (ids
// 0xa/0xb), bail under the game manager presentation mask, then - unless the
// embedded handler already resolves to param - rebind it via CCharVoiceMan_EnqueueRebindVoice,
// refresh the handler slots, and forward the parameter to vf84.
void cf::CfObjectImplMove::rebindHandler(void* param) {
    // Retail reloads mActor (actor) from memory before every use.
    CfActorObj* actor = mActor;
    u32 valA = actor->field_04->b30()->field_0;
    if (testActorStatus(actor, &valA, 0xa) != 0) {
        return;
    }
    actor = mActor;
    u32 valB = actor->field_04->b30()->field_0;
    if (testActorStatus(actor, &valB, 0xb) != 0) {
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        return;
    }
    if ((void*)mActor->sub.vfn13() == param) {
        return;
    }
    CCharVoiceMan_EnqueueRebindVoice(mActor, (void*)mActor->sub.vfn13(), param);
    mActor->sub.vfn14(param);
    if (param != nullptr) {
        mActor->sub.vfn00(4);
    }
    syncBattleRoster(param);
}

// Battle roster sync: wake both field_04 sub-object channels (0x40/0x80),
// resolve this object's actor via the id lookup chain, then copy the battle
// state's per-slot handles into the actor's vf29C item list.
void cf::CfObjectImplMove::syncBattleRoster(void*) {
    mActor->field_04->b20(0x400000);
    mActor->field_04->b20(0x800000);
    // The embedded handler probe result feeds straight into the actor-id lookup.
    if (findObjectById((int)mActor->sub.vfn13()) == 0) {
        return;
    }
    void* bmRes = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (bmRes == nullptr) {
        return;
    }
    void* found = MapFx_ResolveOwner(findObjectById((int)((CfMoveBMId*)bmRes)->field_0));
    if (found != (void*)mActor) {
        return;
    }
    int count = 0;
    CfMoveBattleState* state =
        (CfMoveBattleState*)((CfActorObj*)found)->vf298()->field_0x50;
    if (state == nullptr) {
        return;
    }
    int kind = state->field_0x43;
    if (kind == 1) {
        count = state->field_0x44;
    }
    if (kind == 2) {
        count = 1;
    }
    for (int i = 0; i < count; i++) {
        CfMoveVf29CItem* item = ((CfActorObj*)found)->vf29C(i);
        item->field_0x4 = (void*)((CfActorObj*)mActor)->sub.vfn13();
    }
}

// Rebind the driver sub-object: store the request word at +0x04, resolve the
// source object via func_800BBC0C into +0x14, then derive the actor pointer
// back from it (source - 0x3e9c) when its slot-0x200 probe succeeds.
void cf::CfObjectImplMove::bindDriver(CfObject* obj) {
    u8* param = (u8*)obj;
    mObject = obj;
    CfObjectImplMoveSubObj* src = (CfObjectImplMoveSubObj*)func_800BBC0C(param);
    mDriver = src;
    if (src->vfn200() != 0) {
        if (param != 0) {
            param -= 0x3e9c;
        }
        mActor = (CfActorObj*)param;
    } else {
        mActor = 0;
    }
}

// Move-start dispatcher: when the driver flag word bit 0x4 is clear or the
// global presentation word has bit 0x40000 set, start with enable=0 instead of
// 1; then, if an event object is bound, push the resulting active state into
// its slot-0x88 callback.
void cf::CfObjectImplMove::startDispatch() {
    if ((mDriver->field_0x64 & 4) != 0 && (gmGameFlags & 0x40000) == 0) {
        toggleObjectMask8(0x100, 1);
        if (mDriver->field_0x98 == 0) {
            return;
        }
        if (hasAnyFlags(0x200) != 0) {
            ((CfMoveEventObj*)mDriver->field_0x98)->vfn88(1);
        } else {
            ((CfMoveEventObj*)mDriver->field_0x98)->vfn88(hasAnyFlags(0x100));
        }
    } else {
        toggleObjectMask8(0x100, 0);
        if (mDriver->field_0x98 == 0) {
            return;
        }
        if (hasAnyFlags(0x200) != 0) {
            ((CfMoveEventObj*)mDriver->field_0x98)->vfn88(1);
        } else {
            ((CfMoveEventObj*)mDriver->field_0x98)->vfn88(hasAnyFlags(0x100));
        }
    }
}

// Effect-state sync: run the driver's mode query (vf30), bail when no event
// object is bound, then forward the resolved state to the event object's
// slot 0x88 - a literal 1 when vf40(0x200) reports active, otherwise the
// result of the fallback query vf40(0x100).
void cf::CfObjectImplMove::syncEffectState(bool param) {
    toggleObjectMask8(0x100, param);
    if (mDriver->field_0x98 == 0) {
        return;
    }
    if (hasAnyFlags(0x200) != 0) {
        ((CfMoveEventObj*)mDriver->field_0x98)->vfn88(1);
    } else {
        u32 state = hasAnyFlags(0x100);
        ((CfMoveEventObj*)mDriver->field_0x98)->vfn88(state);
    }
}

// When the +0x18 actor and its +0x3F2C flag are present, run the vfE4 and
// vf14 virtuals (retail dispatches 0xE4 first, then 0x14).
void cf::CfObjectImplMove::runEffectVirtuals(u32 arg) {
    if (mActor == 0)
        return;
    struct Actor3F2CView {
        u8 _pad00[0x3F2C];
        u32 field_3F2C;  // 0x3F2C
    };
    if (reinterpret_cast<Actor3F2CView*>(mActor)->field_3F2C == 0)
        return;
    getCharEffect()->MoveImplNoopC();
}

void MoveImplNoopC(void) {}

// Impact/land presentation driver: resolves an effect object through the
// bound move event (slot 0x44 refreshes the cached handle at +0x20 when it is
// unset, slot 0x40 queries the active effect), falls back to the event's
// +0x14ac object, builds the presentation vector, picks effect/sound ids from
// the move timers, then drives the effect manager, the attach helper and the
// positional sound.
void cf::CfObjectImplMove::presentEffect() {
    if (mDriver->field_0x98 == nullptr) {
        return;
    }
    ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
    // No live joint: fall back to the event's stored result object.
    if (mtx == nullptr) {
        CfMoveEvt98* fb = (CfMoveEvt98*)mDriver->field_0x98;
        if ((fb->field_0x7A4 & 0x40000000) != 0) {
            mtx = (ml::CMat34*)fb->field_0x14AC;
        }
    }
    if (mtx == nullptr) {
        return;
    }
    u32 flag = 0;      // set when the shake counter is positive
    u32 kind = 0x2e;   // default effect id
    ml::CVec3 vec = mtx->getTranslation();
    u32 sndId = 0xd9;  // default impact sound
    vec.y = 0.01f +
            ((CfMoveEvt60*)((CfActorObj*)mActor)->sub.field_C4)
                ->field_4FC;

    CfObjectImplMoveSubObj* sub = mDriver;
    CfMoveEvt60* e60 =
        (CfMoveEvt60*)((CfEmbeddedSubObj_3E9C*)sub)->field_C4;
    if (e60->field_3C4 > -4.0f ||
        e60->field_4F8 < 0.9f) {
        // Move window expired: fixed tier plus a shake trigger while the
        // global presentation counter runs.
        kind = 0x2d;
        sndId = 0xd8;
        if (sMoveImplEffectCooldown > 0) {
            flag = 1;
        }
    } else if ((sub->mPresentFlags & 0x10000) != 0) {
        sMoveImplEffectCooldown = 0x3c;
    }
    cf::CfObjectEff* mgr =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(kind));
    mgr->CfObject_setMoveTargetVec(&vec);
    CfMoveEvt98* evp = (CfMoveEvt98*)mDriver->field_0x98;
    f32 epos[4] = {evp->field_760, evp->field_764, evp->field_768,
        lbl_eu_80666C64};
    setChildV40__(mgr, epos);
    if (flag == 0) {
        f32 vol = ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3];
        CfSoundMan_PlayLinkedParam(0, sndId, (u32)(uintptr_t)&vec, 1.0f - vol,
            30.0f);
    }
    mField24 = 14.0f;
}

// Contact/move-start driver: transforms the contact point into world space,
// runs the screen-edge checks, then either fires the fixed 0xce presentation
// chain or selects tiered move/sound ids from the move state (+0x4ac) and
// drives the effect-manager orientation update (quaternion decomposition of
// the surface-relative direction into the slot-0xbc angle triple).
void cf::CfObjectImplMove::groundProbeA(CfMoveContact* param) {
    if (mDriver->field_0x98 == 0) {
        return;
    }
    if (mDriver->mSomeId == 0) {
        return;
    }
    if ((((CfMoveEvt60*)mDriver->mSomeId)->field_0xC & 2) == 0) {
        return;
    }

    // World-space transform of the contact point (matrix from the driver or
    // the shared presentation matrix + 0x48).
    void* mtx;
    if ((s8)param->field_1C == 0) {
        mtx = (u8*)simGetLeafActData((void*)mDriver->field_0x98) + 0x48;
    } else {
        mtx = ((CfDriverSlot120*)mDriver)->vfn120(&param->field_1C);
    }
    if (mtx == nullptr) {
        return;
    }
    ml::CVec3 world;
    PSMTXMultVec((const f32(*)[4])mtx, (Vec*)&param->field_10[0], world);

    // Lift by the constant Y offset, run the screen probe on a copy of the
    // lifted point; the normal buffer is filled by ScnRes_CopyEntryMid.
    nw4r::math::VEC3 lift;
    lift.x = 0.0f;
    lift.y = 0.3f;
    lift.z = 0.0f;
    nw4r::math::VEC3 lifted;
    nw4r::math::VEC3Add(&lifted, (const nw4r::math::VEC3*)&world, &lift);
    nw4r::math::VEC3 chk = lifted;
    // Variant ABI (r7 ptr + f1): cast keeps the retail arg marshaling while
    // the header decl stays canonical (CfCam BE398Fn convention).
    if (((BE398PtrF32)ScnRes_VertRayForward_E398)(&chk, 0, 0, 0, &lifted, -1.0f) == 0) {  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
        return;
    }
    ScnRes_CopyEntryHead(&world, 0);
    CfMoveVec3f nrm;
    ScnRes_CopyEntryMid(&nrm, 0);

    // Only assigned on the early path; the orientation block below reads the
    // stack slot stale on the tier-selection path (matches retail).
    f32 timer98;
    if (((CfMoveEvt60*)mDriver->mSomeId)->field_4F8 > 0.0f) {
        if (((CfMoveEvt60*)mDriver->mSomeId)->field_4AC == 8) {
            return;
        }
        if (param->field_0xA == 0x13 &&
            ((CfMoveEvt60*)mDriver->mSomeId)->field_4F8 >= 0.1f) {
            presentEffect();
            return;
        }
        if (!(((CfMoveEvt60*)mDriver->mSomeId)->field_4F8 <= 0.6f)) {
            return;
        }
        // Early presentation path: attach effect 0x15 at the contact point
        // and fire the fixed 0xce sound chain.
        timer98 = 0.01f +
                  ((CfMoveEvt60*)mDriver->mSomeId)->field_4FC;
        cf::CfObjectEff* mgr =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(0x15));
        mgr->CfObject_setMoveTargetVec(&world);
        CfMoveEvt98* evt = (CfMoveEvt98*)mDriver->field_0x98;
        f32 epos[4] = {evt->field_760, evt->field_764, evt->field_768,
            lbl_eu_80666C64};
        setChildV40__(mgr, epos);
        if (sMoveImplEffectCooldown != 0) {
            return;
        }
        f32 vol = ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3];
        u32 handle = mDriver->field_0x74;
        CfSoundMan_PlayActorParam(0, 0xce, (u8*)(uintptr_t)handle,
            0.3f * (1.0f - vol), 30.0f);
        return;
    }

    // Tier selection: map (request mode byte, move state) to an effect id
    // (effId, -1 = skip) and a sound id (sndId, -1 = none).
    int effId = -1;
    u32 sndId = (u32)-1;
    u32 state = ((CfMoveEvt60*)mDriver->mSomeId)->field_4AC;
    u8 sel = param->field_0xA;
    if (sel == 0) {
        if (state == 4) {
            sndId = state + 0xc9;
            effId = 0x17;
        } else if (state == 5) {
            sndId = 0xcf;
            effId = 0x18;
            if ((mDriver->field_0x64 & 2) != 0 &&
            mDriver->field_0x8C == 6) {
                effId = 0x1a;
            }
        } else if (state == 6) {
            effId = 0x19;
            sndId = 0xd1;
        } else if (state == 7) {
            sndId = 0xd2;
        }
    } else if (sel == 0x13) {
        sndId = state + 0xd3;
        if (state <= 3) {
            effId = 0x2b;
        } else if (state == 4) {
            effId = 0x29;
        } else if (state == 5) {
            effId = 0x32;
            sndId = 0xda;
        }
        if (((CfMoveEvt60*)mDriver->mSomeId)->field_39C < -6.0f) {
            effId += 1;
        }
        if (state == 6) {
            effId = 0x19;
            sndId = 0xdb;
        } else if (state == 7) {
            sndId = 0xd3;
        }
    }

    if (effId >= 0 && state != 1 && state != 2 &&
        (((CfMoveEvt60*)mDriver->mSomeId)->field_4EC & 0x01000000) == 0) {
        // Orientation update: spawn the tiered effect, rebuild its rotation
        // from the move direction (quaternion toward the surface normal),
        // then decompose into the angle triple.
        cf::CfObjectEff* mgr =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(effId));
        timer98 += 0.05f;
        if (state == 5) {
            timer98 += 0.04f;
        }
        mgr->CfObject_setMoveTargetVec(&world);
        CfMoveEvt60* mv = (CfMoveEvt60*)mDriver->mSomeId;
        f32 ang = 0.5f * mv->field_444;
        f32 k = 40.743664f * ang;
        (void)nw4r::math::SinFIdx(ang);
        Quaternion dirq;
        dirq.x = ml::CVec3::unitY.x * k;
        dirq.y = ml::CVec3::unitY.y * k;
        dirq.z = ml::CVec3::unitY.z * k;
        f32 k2 = 40.743664f * ang;
        dirq.w = k2;
        (void)nw4r::math::CosFIdx(k2);
        f32 d = nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&ml::CVec3::unitY,
                                    (const nw4r::math::VEC3*)&nrm);

        // Rotation quaternion from unitY toward the surface normal.
        Quaternion q;
        if (d < -0.9999f) {
            q.x = 0.0f;
            q.y = 1.0f;
            q.z = 0.0f;
            q.w = 0.0f;
        } else {
            Vec cross;
            PSVECCrossProduct((const Vec*)&ml::CVec3::unitY,
                              (const Vec*)&nrm, &cross);
            f32 m = 2.0f * (1.0f + d);
            f32 norm = nw4r::math::FSqrt(m);
            f32 inv = 1.0f / norm;
            q.x = cross.x * inv;
            q.y = cross.y * inv;
            q.z = cross.z * inv;
            q.w = 0.5f * norm;
        }
        PSQUATMultiply(&q, &dirq, &q);

        // Quaternion -> angle triple (pitch clamped to +/-pi/2; the doubled
        // clamp sequence mirrors retail).
        f32 dy2 = q.y + q.y;
        f32 dz2 = q.z + q.z;
        f32 dx2 = q.x + q.x;
        f32 pitch = q.w * dy2 - q.x * dz2;
        if (pitch >= 1.0f) {
            pitch = 1.0f;
        } else if (pitch <= -1.0f) {
            pitch = -1.0f;
        }
        if (pitch < -1.0f) {
            pitch = -1.0f;
        }
        if (pitch > 1.0f) {
            pitch = 1.0f;
        }
        pitch = nw4r::math::AsinRad(pitch);
        f32 axd = q.x * dx2;
        f32 axy = q.x * dy2;
        f32 azd = q.z * dz2;
        f32 awd = q.w * dz2;
        f32 angs[3];
        f32 lim = ml::halfpi;
        if (pitch < lim) {
            if (pitch > -lim) {
                f32 ayd = q.y * dy2;
                f32 awx = q.w * dx2;
                angs[0] = 0.024543693f *
                          nw4r::math::Atan2FIdx(
                              q.y * dz2 + awx,
                              1.0f - (axd + ayd));
                angs[2] = 0.024543693f *
                          nw4r::math::Atan2FIdx(
                              axy + awd,
                              1.0f - (ayd + azd));
            } else {
                angs[2] = 0.0f;
                angs[0] = -(0.024543693f *
                            nw4r::math::Atan2FIdx(
                                axy - awd,
                                1.0f - (axd + azd)));
            }
        } else {
            angs[2] = 0.0f;
            angs[0] = 0.024543693f *
                      nw4r::math::Atan2FIdx(
                          axy - awd,
                          1.0f - (axd + azd));
        }
        mgr->CfObject_setRotVec(angs);
        CfMoveEvt98* evt2 = (CfMoveEvt98*)mDriver->field_0x98;
        f32 epos2[4] = {evt2->field_760, evt2->field_764, evt2->field_768,
            lbl_eu_80666C64};
        setChildV40__(mgr, epos2);
    }

    // Tail: tiered impact sound.
    if ((int)sndId >= 0 && sMoveImplEffectCooldown == 0) {
        f32 vol = ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3];
        u32 handle = mDriver->field_0x74;
        CfSoundMan_PlayActorParam(0, sndId, (u8*)(uintptr_t)handle,
            0.3f * (1.0f - vol), 30.0f);
    }
}

// Impact-effect spawner: transforms the incoming contact point into world
// space, runs the screen/ground probes, then either fires the fixed 0x2d dust
// effect (short-timer path) or rebuilds the effect orientation from the move
// direction (quaternion decomposition into the slot-0xbc angle triple) before
// the tiered impact sound.
void cf::CfObjectImplMove::groundProbeB(CfMoveContact* param) {
    CfObjectImplMoveSubObj* drv = mDriver;
    if (drv->field_0x98 == 0)
        return;
    if (drv->mSomeId == 0)
        return;
    if ((((CfMoveEvt60*)drv->mSomeId)->field_0xC & 2) == 0)
        return;

    // Contact point -> world space: driver matrix (slot 0x120) or the shared
    // presentation matrix + 0x48.
    void* mtx;
    if ((s8)param->field_1C != 0) {
        mtx = ((CfDriverSlot120*)drv)->vfn120(&param->field_1C);
    } else {
        mtx = (u8*)simGetLeafActData((void*)drv->field_0x98) + 0x48;
    }
    if (mtx == nullptr)
        return;

    ml::CVec3 world;
    PSMTXMultVec((const f32(*)[4])mtx, (Vec*)&param->field_10[0],
                 world);

    // Lift to presentation height and run the screen/ground probes; the
    // probe buffer at +0xa0 receives the surface normal used below.
    CfMoveVec3f lift;
    lift.x = 0.0f;
    lift.y = 0.3f;
    lift.z = 0.0f;
    CfMoveVec3f wpos;
    nw4r::math::VEC3Add((nw4r::math::VEC3*)&wpos, (nw4r::math::VEC3*)&world,
                        (nw4r::math::VEC3*)&lift);
    CfMoveVec3f probe;
    probe.x = wpos.x;
    probe.y = wpos.y;
    probe.z = wpos.z;
    if (((BE398PtrF32)ScnRes_VertRayForward_E398)(&probe, 0, 0, 0, &wpos, -3.0f) == 0)  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
        return;
    ScnRes_CopyEntryHead(&world, 0);
    CfMoveVec3f nrm;
    ScnRes_CopyEntryMid(&nrm, 0);

    f32 scale =
        ((CfMoveEvt60*)mDriver->field_0x98)->field_2E8;   // f26
    f32 timer = ((CfMoveEvt60*)mDriver->mSomeId)->field_4F8;
    // NOTE: retail only initializes t on the short-timer path; the long path
    // reads the stack slot stale and adds its offsets to garbage.
    f32 t;
    u32 sndId;
    if (timer > 0.0f) {
        if (timer > 0.6f)
            return;
        t = 0.01f +
            ((CfMoveEvt60*)mDriver->mSomeId)->field_4FC;
        cf::CfObjectEff* mgr =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(0x2d));
        if (mgr == nullptr)
            return;
        mgr->CfObject_setMoveTargetVec(&world);
        f32 epos[4];
        epos[0] = ((CfMoveEvt98*)mDriver->field_0x98)->field_760;
        epos[1] = ((CfMoveEvt98*)mDriver->field_0x98)->field_764;
        epos[2] = ((CfMoveEvt98*)mDriver->field_0x98)->field_768;
        epos[3] = 1.0f;
        setChildV40__(mgr, epos);
        if ((mDriver->field_0x64 & 0x10) != 0) {
            CfMoveVec3f sv;
            sv.x = 0.6f * scale;
            sv.y = sv.x;
            sv.z = sv.x;
            setChild34Sc_(mgr, &sv);
        }
        sndId = 0x19a;
        if (scale > 12.0f)
            sndId = 0x19d;
        else if (scale > 8.0f)
            sndId = 0x19c;
        else if (scale > 2.0f)
            sndId = 0x19b;
    } else {
        u32 state = ((CfMoveEvt60*)mDriver->mSomeId)->field_4AC;
        int effId = 0x2b;
        if (state == 4)
            effId = 0x29;
        else if (state == 5)
            effId = 0x32;
        else if (state == 6)
            effId = 0x18;
        effId++;
        if (effId >= 0 && state != 1 &&
            (((CfMoveEvt60*)mDriver->mSomeId)->field_4EC &
             0x01000000) == 0) {
            // Orientation update: rebuild the effect rotation from the move
            // direction. dirQuat is unitY scaled by k with w = k.
            t += 0.05f;
            if (state == 5)
                t += 0.04f;
            cf::CfObjectEff* mgr = static_cast<cf::CfObjectEff*>(
                cf::CfGameManager::createNpcActor(effId));
            mgr->CfObject_setMoveTargetVec(&world);
            f32 ang = 0.5f *
                      ((CfMoveEvt60*)mDriver->mSomeId)->field_444;
            f32 k = 40.743664f * ang;
            f32 sy = nw4r::math::SinFIdx(k);
            Quaternion dirq;
            dirq.x = ml::CVec3::unitY.x * k;
            dirq.y = ml::CVec3::unitY.y * k;
            dirq.z = ml::CVec3::unitY.z * k;
            f32 cy = nw4r::math::CosFIdx(k);
            dirq.w = k;
            (void)sy;
            (void)cy;
            f32 d = nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&dirq,
                                        (const nw4r::math::VEC3*)&nrm);

            // Rotation quaternion from unitY toward the surface normal,
            // then compose with the direction quaternion.
            Quaternion q;
            if (d < -0.9999f) {
                q.x = 0.0f;
                q.y = 1.0f;
                q.z = 0.0f;
                q.w = 0.0f;
            } else {
                Vec cross;
                PSVECCrossProduct((const Vec*)&ml::CVec3::unitY,
                                  (const Vec*)&nrm, &cross);
                f32 m = 2.0f * (1.0f + d);
                f32 norm = nw4r::math::FSqrt(m);
                f32 inv = 1.0f / norm;
                q.x = cross.x * inv;
                q.y = cross.y * inv;
                q.z = cross.z * inv;
                q.w = 0.5f * norm;
            }
            PSQUATMultiply(&q, &dirq, &q);

            // Quaternion -> angle triple for the effect's slot-0xbc setter.
            f32 dx = q.x + q.x;
            f32 dy = q.y + q.y;
            f32 dz = q.z + q.z;
            f32 sp = -(q.x * dz - q.w * dy);
            if (sp > 1.0f)
                sp = 1.0f;
            else if (sp <= -1.0f)
                sp = -1.0f;
            if (sp < -1.0f)
                sp = -1.0f;
            if (sp > 1.0f)
                sp = 1.0f;
            f32 pitch = asin(sp);
            f32 lim = ml::halfpi;
            f32 axd = q.x * dx;
            f32 axy = q.x * dy;
            f32 azdz = q.z * dz;
            f32 awdz = q.w * dz;
            f32 angs[3];
            angs[1] = pitch;
            if (pitch < lim) {
                if (pitch > -lim) {
                    f32 aydy = q.y * dy;
                    f32 aydz = q.y * dz;
                    f32 awdx = q.w * dx;
                    angs[0] = 0.024543693f *
                              nw4r::math::Atan2FIdx(
                                  aydz + awdx,
                                  1.0f - (axd + aydy));
                    angs[2] = 0.024543693f *
                              nw4r::math::Atan2FIdx(
                                  axy + awdz,
                                  1.0f - (aydy + azdz));
                } else {
                    angs[2] = 0.0f;
                    angs[0] = -(0.024543693f *
                                nw4r::math::Atan2FIdx(
                                    axy - awdz,
                                    1.0f - (axd + azdz)));
                }
            } else {
                angs[2] = 0.0f;
                angs[0] = 0.024543693f *
                          nw4r::math::Atan2FIdx(
                              axy - awdz,
                              1.0f - (axd + azdz));
            }
            mgr->CfObject_setRotVec(angs);
            f32 epos[4];
            epos[0] = ((CfMoveEvt98*)mDriver->field_0x98)->field_760;
            epos[1] = ((CfMoveEvt98*)mDriver->field_0x98)->field_764;
            epos[2] = ((CfMoveEvt98*)mDriver->field_0x98)->field_768;
            epos[3] = 1.0f;
            setChildV40__(mgr, epos);
            if ((mDriver->field_0x64 & 0x10) != 0) {
                CfMoveVec3f sv;
                sv.x = 0.6f * scale;
                sv.y = sv.x;
                sv.z = sv.x;
                setChild34Sc_(mgr, &sv);
            }
        }
        sndId = 0x196;
        if (scale > 12.0f)
            sndId = 0x199;
        else if (scale > 8.0f)
            sndId = 0x198;
        else if (scale > 2.0f)
            sndId = 0x197;
    }
    // Shared tail: tiered impact sound at the scene volume.
    if (sMoveImplEffectCooldown != 0)
        return;
    u32 handle = mDriver->field_0x74;
    f32 vol = ((f32*)Scn_QueryUnk80State((CScn*)gmScene))[3];
    CfSoundMan_PlayActorParam(0, sndId, (u8*)(uintptr_t)handle,
                  0.3f * (1.0f - vol),
                  30.0f);
}

void cf::CfObjectImplMove::releaseEffect(CfObjectEff* eff) {
    if (eff == mLinkEff) {
        eff->mFieldB0 = 0;
        mLinkEff = 0;
    }
}
