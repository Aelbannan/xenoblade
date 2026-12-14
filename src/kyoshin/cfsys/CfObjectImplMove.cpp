// Auto-scaffolded catalog TU for kyoshin/cfsys/CfObjectImplMove
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp" // canonical cf::CfObjectEff definition
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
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
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/code_8028130C.hpp"   // SysWinLog_GateOwner
#include "kyoshin/menu/code_8018C5FC.hpp" // cf::PartyGaugeSetClamped
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// Variant ScnRes_VertRayForward_E398 ABI (r7 ptr + f1 float) for the groundProbeA /
// groundProbeB ground probes; TU-local no-arg view of CfCode_GetSubObject below.
extern "C" void* CfCode_GetSubObject();
typedef int (*BE398PtrF32)(void*, u32, u32, u32, void*, f32);

// name-guess: the neck joint name (retail .sdata pointer to an .sdata2 string).
const char* sMoveNeckJoint = "JUneck";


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
    u32 flags = mDriver->unk64;
    if ((flags & 2) != 0 || (flags & 0x80) != 0) {
        getCharEffect()->CharEffUpdateAll();
    }
    if (mDriver->field_0x90 != 0 && (mDriver->unk64 & 2) != 0) {
        updatePosition(&mVoice);
    }
}

// Full reset: unregister this object's callback source on the bound actor,
// tear down effects, run the buffer cleanup, and clear the attached
// flag-word object (+0xb0 word zeroed, bit 0x40 set, pointer released).
void cf::CfObjectImplMove::resetFull() {
    cf::CfObjectActor* actor = mActor;
    if (actor != 0 && actor->mSubObj98 != 0) {
        void* src = static_cast<CfObjectImplEffectIntf*>(this);
        simRemoveWordFromBuf((CScnItemModel*)actor->mSubObj98, (u32)src);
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
    CScnItemModelNw4r* model = mDriver->mSubObj98;
    if (model == 0) {
        return;
    }
    void* src = static_cast<CfObjectImplEffectIntf*>(this);
    simPushWordToBuf(model, (u32)src);
}

void cf::CfObjectImplMove::onBattleChange() {}

// name-guess: actorHasStatus. Reads the actor's status-holder id word and
// tests `id` against it (retail re-reads the actor per call).
static inline s32 actorHasStatus(cf::CfObjectActor* actor, u32 id) {
    u32 v = *actor->CActorState::unk4->getStateData();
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
        if (mActor->CBattleState_isStatusActive(0xef) != 0)
            mActor->CBattleState_clearStatusId(0xef);
        if (mActor->CBattleState_isStatusActive(0xf0) != 0)
            mActor->CBattleState_clearStatusId(0xf0);
        if (mActor->CBattleState_isStatusActive(0xf1) != 0)
            mActor->CBattleState_clearStatusId(0xf1);
        mActor->setAnimModeArgs(0xb, 0, -1, 1);
        break;
    case 0xf:
        if ((param->unk30 & 8) == 0)
            cf::CfSoundMan::playActorSound(0, 0x194, 0, 0, 1.0f);
        // Reset driver state and re-init the move buffer (retail reloads
        // mActor for each of these stores).
        {
            cf::CAIAction& mst = *mActor;
            mst.ring.queue.count = 0;
            mst.ring.queue.head = 0;
        }
        aiRingCompact(&static_cast<cf::CAIAction&>(*mActor));
        mActor->unkB18 = 0;
        mActor->ring.unk4 &= ~0x10;
        // Retail caches the actor in r29 for exactly this probe pair.
        {
            if (actorHasStatus(mActor, 0x805) == 0) {
                // Re-request the base move state unless the c4 object
                // reports 5.
            cf::CfObjectMove& move = *mActor;
            if (move.mTarget[0]->field374 != 5) {
                move.setAnimModeArgs(0xc, 0, -1, 1);
                cf::CfObjectMove& move2 = *mActor;
                if (move2.mTarget[0]->field374 != 5)
                    move2.setAnimModeArgs(0x31, 0, -1, 1);
            }
            } else {
                aiActionClearBlockADC(&static_cast<cf::CAIAction&>(*mActor));
            }
        }
        // Release handlers 0xee..0x112.
        if (mActor->CBattleState_isStatusActive(0xee) != 0)
            mActor->CBattleState_clearStatusId(0xee);
        if (mActor->CBattleState_isStatusActive(0xf4) != 0)
            mActor->CBattleState_clearStatusId(0xf4);
        if (mActor->CBattleState_isStatusActive(0xef) != 0)
            mActor->CBattleState_clearStatusId(0xef);
        if (mActor->CBattleState_isStatusActive(0xf0) != 0)
            mActor->CBattleState_clearStatusId(0xf0);
        if (mActor->CBattleState_isStatusActive(0xf1) != 0)
            mActor->CBattleState_clearStatusId(0xf1);
        if (mActor->CBattleState_isStatusActive(0x111) != 0)
            mActor->CBattleState_clearStatusId(0x111);
        if (mActor->CBattleState_isStatusActive(0x112) != 0)
            mActor->CBattleState_clearStatusId(0x112);
        // Gate word at +0x1528 feeds both the test and the dispatch argument.
        cf::CBattleState& battle = *mActor;
        if (battle.unk1528 != 0)
            battle.CBattleState_clearStatusId(battle.unk1528);
        break;
    case 6:
        // Registration probe 0x802: on success push command 0x100 into the
        // embedded sub-object.
        if (actorHasStatus(mActor, 0x802) != 0)
            mActor->setStateBitMask(0x100);
        break;
    case 9:
    case 0xb:
        // Clear the request word and presentation bit and tear down the
        // buffer, then share the 0xa/0xc-0xe sub-object teardown.
        mActor->unkB18 = 0;
        mActor->ring.unk4 &= ~0x10;
        aiActionClearBlockADC(&static_cast<cf::CAIAction&>(*mActor));
        // fallthrough
    case 0xa:
    case 0xc:
    case 0xd:
    case 0xe:
        // Run the sub-object teardown entry point.
        mActor->clearStateWord4();
        if (id == 0xc) {
            // Bit 1 of the +0x3f00 flag word selects which registration
            // probe (both id 0xa) gates the 0x31 request; retail emits both
            // arms as separate bodies.
            cf::CfObjectActor* ac = mActor;
            if ((ac->unk64 & 2) != 0) {
                if (actorHasStatus(ac, 0xa) != 0)
                    mActor->setAnimModeArgs(0x31, 0, -1, 1);
            } else {
                if (actorHasStatus(ac, 0xa) != 0)
                    mActor->setAnimModeArgs(0x31, 0, -1, 1);
            }
        } else {
            if (actorHasStatus(mActor, 0x805) == 0)
                mActor->setAnimModeArgs(0x31, 0, -1, 1);
        }
        // Release handlers 0xee..0xf8.
        if (mActor->CBattleState_isStatusActive(0xee) != 0)
            mActor->CBattleState_clearStatusId(0xee);
        if (mActor->CBattleState_isStatusActive(0xf4) != 0)
            mActor->CBattleState_clearStatusId(0xf4);
        if (mActor->CBattleState_isStatusActive(0xef) != 0)
            mActor->CBattleState_clearStatusId(0xef);
        if (mActor->CBattleState_isStatusActive(0xf0) != 0)
            mActor->CBattleState_clearStatusId(0xf0);
        if (mActor->CBattleState_isStatusActive(0xf1) != 0)
            mActor->CBattleState_clearStatusId(0xf1);
        if (mActor->CBattleState_isStatusActive(0xeb) != 0)
            mActor->CBattleState_clearStatusId(0xeb);
        if (mActor->CBattleState_isStatusActive(0xf8) != 0)
            mActor->CBattleState_clearStatusId(0xf8);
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
        mActor->CfObjectMove_attachEffectSlot(0x1f, 0, -1, 0, 0);
        break;
    case 6:
        mActor->CfObjectMove_attachEffectSlot(0x28, 0, -1, 0, 0);
        break;
    case 12:
        mActor->CfObjectMove_attachEffectSlot(0x29, 0, -1, 0, 0);
        break;
    case 11:
        mActor->CfObjectMove_attachEffectSlot(0x2a, 0, -1, 0, 0);
        break;
    case 0xce:
        mActor->CfObjectMove_attachEffectSlot(0x1c, 0, -1, 0, 0);
        break;
    case 0xcf:
        mActor->CfObjectMove_attachEffectSlot(0x1e, 0, -1, 0, 0);
        break;
    case 0xd0:
        mActor->CfObjectMove_attachEffectSlot(0x1e, 0, -1, 0, 0);
        break;
    case 0xd1:
        mActor->CfObjectMove_attachEffectSlot(0x1d, 0, -1, 0, 0);
        break;
    case 15:
        mActor->CfObjectMove_attachEffectSlot(0x1, 0, -1, 0, 0);
        break;
    case 0x111:
        mActor->CfObjectMove_attachEffectSlot(0x20, 0, -1, 0, 0);
        break;
    case 0x112:
        mActor->CfObjectMove_attachEffectSlot(0x21, 0, -1, 0, 0);
        break;
    }
}

// Move-event dispatcher: runs the MoveImplGateEventCmd pre-dispatch with the event
// id, then routes per id. Cases 9/0xb-0xe share the battle-gated request
// build (case 0xb first raises the actor's 0x40 presentation mask); case 0xa
// only refreshes via vfB4; case 0xf adds the 0x194 sound request and a
// conditional 0x31 move-state request behind three handler probes; case 0x10
// re-registers handlers behind a 0x30 request; ids 0x33/0xf7 discard eight
// stats entries (CActorParam_UnkVirtualFunc130) while clearing flag-bit groups of the actor's +0x74 word.
void cf::CfObjectImplMove::dispatchEvent(cf::CBattleStateEntry* param) {
    // Retail reloads the id halfword from the parameter block for every
    // comparison (param stays cached in r31), so no local copy is kept.
    CfObjectImplMove::gateEventCmd(param->unk0C);
    switch (param->unk0C) {
    case 0xa:
        mActor->CActorParam_resetArtsMatrix();
        break;
    case 0xb:
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(mActor), 0x40);
        // fallthrough
    case 9:
    case 0xc: {
        mActor->CActorParam_resetArtsMatrix();
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
            break;
        CfMoveBMId* bmId =
            (CfMoveBMId*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bmId == nullptr ||
            mActor->field_0x74 != bmId->field_0)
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
        aiRingPrepend(&static_cast<cf::CAIAction&>(*mActor), &req);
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
        if (mActor->CActorParam_isBattleLocked() != 0)
            break;
        cf::CfObjectMove& sub = *mActor;
        if ((sub.unk64 & 2) != 0) {
            if ((sub.mTarget[0]->field4EC & 2) == 0) {
                sub.setAnimModeArgs(0x30, 0, -1, 1);
            }
        } else {
            sub.setAnimModeArgs(0x30, 0, -1, 1);
        }
        break;
    }
    case 0xf: {
        mActor->CActorParam_resetArtsMatrix();
        CfSoundMan_StopSlotByMode(0, 0x194, 0);
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
            break;
        CfMoveBMId* bmId = (CfMoveBMId*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bmId != nullptr &&
            mActor->field_0x74 == bmId->field_0) {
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
            aiRingPrepend(&static_cast<cf::CAIAction&>(*mActor), &req);
        }
        // Handler probes (ids 0x805/0x1a/0x19), then a conditional 0x31
        // move-state request gated on the driver flag word.
        if (actorHasStatus(mActor, 0x805) != 0)
            break;
        if (actorHasStatus(mActor, 0x1a) != 0)
            break;
        if (actorHasStatus(mActor, 0x19) != 0)
            break;
        if (mActor->CActorParam_isBattleLocked() != 0)
            break;
        cf::CfObjectMove& subF = *mActor;
        if ((subF.unk64 & 2) != 0)
            subF.setAnimModeArgs(0x31, 0, -1, 1);
        break;
    }
    case 0x33:
        // Clear bit 0x8000 of the +0x74 flag word on each of the eight
        // stats entries (CActorParam_UnkVirtualFunc130).
        for (int i = 0; i < 8; i++) {
            ((CfMoveVf29CItem*)mActor->CActorParam_UnkVirtualFunc130(i))->field_0x74 &= ~0x8000;
        }
        break;
    case 0xf7:
        // Same sweep clearing bit 0x80 instead.
        for (int i = 0; i < 8; i++) {
            ((CfMoveVf29CItem*)mActor->CActorParam_UnkVirtualFunc130(i))->field_0x74 &= ~0x80;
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
    if (mActor->CBattleState_isStatusActive(id) == 0) {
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
        mActor->CfObjectMove_transferSlotBits(0x1f);
        break;
    case 6:
        mActor->CfObjectMove_transferSlotBits(0x28);
        break;
    case 12:
        mActor->CfObjectMove_transferSlotBits(0x29);
        break;
    case 11:
        mActor->CfObjectMove_transferSlotBits(0x2a);
        break;
    case 0xce:
        // Event 0xce is gated on the +0x8 sub-object's handler accepting it;
        // only then issue command 0x1c.
        if (mActor->CBattleState_isStatusActive(0xce) == 0) {
            mActor->CfObjectMove_transferSlotBits(0x1c);
        }
        break;
    case 0xcf:
        mActor->CfObjectMove_transferSlotBits(0x1e);
        break;
    case 0xd0:
        mActor->CfObjectMove_transferSlotBits(0x1e);
        break;
    case 0xd1:
        mActor->CfObjectMove_transferSlotBits(0x1d);
        break;
    case 15:
        mActor->CfObjectMove_transferSlotBits(0x1);
        break;
    case 0x111:
        mActor->CfObjectMove_transferSlotBits(0x20);
        break;
    case 0x112:
        mActor->CfObjectMove_transferSlotBits(0x21);
        break;
    case 0x113:
    case 0x114:
    case 0x115:
    case 0x116:
        mActor->CfObjectMove_transferSlotBits(0x26);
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
    if (0.0f == gmScene->getFrameDelta()) {
        return;
    }
    if (mActor->CObjectParam_getSelfObjectId() != 0) {
        cf::CfObjectActor* found = (cf::CfObjectActor*)MapFx_ResolveOwner(
            findObjectById((int)mActor->CObjectParam_getSelfObjectId()));
        if (found == nullptr || found->CActorParam_isBattleLocked() != 0 ||
            found->CBattleState_isStatusActive(0xf8) != 0) {
            rebindHandler(0);
            dispatchItemLoad(mActor, 0x800000);
        }
    } else if (mActor->CObjectParam_getSelfObjectId() == 0) {
        dispatchItemLoad(mActor, 0x800000);
    }
    if ((actorHasStatus(mActor, 6) != 0 || actorHasStatus(mActor, 0x806) != 0) &&
        (actorHasStatus(mActor, 0x400000) != 0 || actorHasStatus(mActor, 0x800000) != 0)) {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x20, 0x800);
        ml::CVec3* pos = dispatchObjectFunc23();
        holder.get()->sortEntriesByDistance(pos);
        if (holder.get()->mObjList.mCount != 0) {
            rebindHandler(holder.get()->findFirstCleanObjectId());
            void* entry = holder.get()->getObjectAt(0);
            void* arg = entry;
            if (entry != nullptr) {
                arg = (u8*)entry - 0x3e9c;
            }
            mActor->CActorParam_addHate(arg, 0.0f, 0.0f, 0.0f);
            if (actorHasStatus(mActor, 0x806) == 0) {
                aiActionClearBlockADC(&static_cast<cf::CAIAction&>(*mActor));
            }
        } else if (actorHasStatus(mActor, 0x806) != 0) {
            // No targets left: clear the driver state and re-register the sub-object.
            cf::CAIAction& mst = *mActor;
            mst.ring.queue.count = 0;
            mst.ring.queue.head = 0;
            aiActionClearBlockADC(&static_cast<cf::CAIAction&>(*mActor));
            mActor->setAnimModeArgs(0x31, 0, -1, 1);
        } else {
            dispatchItemLoad(mActor, 5);
            mActor->CActorParam_refreshBattleAction();
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                MapFx_ResolveOwner(holder.get()->getObjectAt(i));
            }
        }
    }
    if (actorHasStatus(mActor, 5) != 0 && *mActor->CActorParam_UnkVirtualFunc104() > 0.0f) {
        mActor->setStateBitMask(0x200);
    }
}

void cf::CfObjectImplMove::noopDC() {}

inline ml::CMat34* cf::CfObjectImplMove::getJointMtx(const char* name) {
    CfMoveEvt98* model = (CfMoveEvt98*)mActor->mSubObj98;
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
    return ((CfMoveEvt98*)mActor->mSubObj98)->vf40(mField20);
}

// Move-effect update driver. While the bound event (+0x3F60) runs and the
// actor sits low enough, keeps the linked effect (npc 0x16) at the neck joint
// just above the event height; otherwise releases it. Then applies the
// event's percentage drain (status 0xe8 scales it, the camera player is
// clamped to 1 and raises event 0x82), fires presentEffect, and ticks the
// presentation timer and the effect cooldown.
void cf::CfObjectImplMove::repositionEffect() {
    cf::CActParamAnimGame* evt = mActor->mTarget[0];
    if (evt == nullptr) {
        return;
    }
    if (0.0f == gmScene->getFrameDelta()) {
        return;
    }
    bool release = true;
    f32 t = evt->field4F8;
    if (t > 0.0f && evt->field4AC != 8) {
        mActor->CActorParam_UnkVirtualFunc17();
        cf::CfObjectMove& sub = *mActor;
        if ((sub.unk64 & 2) != 0 &&
            ((gmGameFlags & 0x2000000) | (gmGameFlags & 0x400)) == 0 && t > 0.6f) {
            t = evt->field4FC;
            if (t - ((ml::CVec3*)sub.CfObject_getPosVector())->y < 2.0f) {
                ml::CVec3* src = dispatchObjectFunc23();
                ml::CVec3 pos;
                pos.x = src->x;
                pos.y = src->y;
                pos.z = src->z;
                ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
                if (mtx == nullptr) {
                    CfMoveEvt98* model = (CfMoveEvt98*)mDriver->mSubObj98;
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
                f32 height = evt->field4FC;
                pos.y = 0.01f + height;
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
    if ((evt->field4EC & 0x10000) != 0) {
        if (mActor->CActorParam_isBattleLocked() == 0) {
            s16 rate = evt->field532;
            f32 drain = mActor->CActorParam_getDamageScale();
            drain = drain * rate / 100.0f;
            bool clamped = false;
            if ((mActor->unk64 & 2) != 0) {
                if ((gmGameFlags & 0x200) != 0) {
                    drain = 0.0f;
                } else {
                    if (mActor->CBattleState_isStatusActive(0xe8) != 0 &&
                        evt->field532 < 100) {
                        drain *= 1.0f - mActor->CBattleState_findStatusEntry(0xe8)->unk10 / 100.0f;
                    }
                    if (static_cast<cf::CfObjectMove*>(mActor) !=
                        cf::CfGameManager::getPlayerContainerForCam()) {
                        if (mActor->CActorParam_getHp() - 1.0f <= drain) {
                            drain = mActor->CActorParam_getHp() - 1.0f;
                        }
                    } else if (mActor->CActorParam_getHp() <= drain) {
                        clamped = true;
                        drain = mActor->CActorParam_getHp();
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
                    mActor->CActorParam_setHp(0.0f);
                } else {
                    mActor->CActorParam_addHp(-drain);
                }
                if (mActor->CActorParam_isBattleLocked() != 0 || clamped) {
                    mActor->unk3374 |= 0x2000000;
                    SysWinLog_GateOwner((cf::CfObjectActor*)mActor);
                }
            }
        } else if (evt->field532 >= 100 &&
                   static_cast<cf::CfObjectMove*>(mActor) ==
                       cf::CfGameManager::getPlayerContainerForCam()) {
            mActor->unk3374 |= 0x2000000;
            if (cf::CBattleManager::getInstance() != nullptr) {
                cf::PartyGaugeSetClamped(&cf::CBattleManager::getInstance()->unk194, 0);
            }
        }
    }
    if (mField24 <= 0.0f && (evt->field4EC & 0x400000) != 0 && evt->field3C4 < -0.01f &&
        ((gmGameFlags & 0x2000000) | (gmGameFlags & 0x400)) == 0 && evt->field4AC != 8) {
        presentEffect();
    }
    if (mField24 > 0.0f) {
        mField24 = mField24 - gmScene->getFrameDelta();
        if (mField24 < 0.0f) {
            mField24 = 0.0f;
        }
    }
    if ((mDriver->field_0x6C & 0x10000) != 0 && sMoveImplEffectCooldown > 0) {
        sMoveImplEffectCooldown--;
    }
}

// Battle-entry hook: when the incoming id matches the bound actor's battle
// id (+0x3F60), fire the vf64 entry virtual and hand the actor to the battle
// manager's party-chain helper.
void cf::CfObjectImplMove::onBattleEntry(void* src) {
    cf::CfObjectActor* actor = mActor;
    if (actor != 0 && src == actor->mTarget[0]) {
        dispatchObjectFunc48();
        cf::CBattleManager::getInstance()->evalBattleTarget(mActor);
    }
}

void cf::CfObjectImplMove::driveRequest(void* src, CfMoveParam* param) {
    // Move-request driver: gate on the driver's id, then resolve the move
    // object from the request mode, reposition it for the 0x65/0x66 event
    // pair, and finally attach partner objects / fire the count effect.
    // The driver/mode are re-read from memory at each use (retail reloads
    // 0x14(r28) / 0xa(r29)), so no locals are cached across calls.
    if (src != mDriver->mTarget[0]) {
        return;
    }
    CfMoveEventObj* evt = (CfMoveEventObj*)mDriver->mSubObj98;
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
        obj = (CfMoveEffObj*)mDriver->CfObjectMove_loadResourceById(param->field_0xC);
    }
    if (obj == nullptr) {
        return;
    }
    if (param->field_0xA == 0 && param->field_0xC >= 0x65 && param->field_0xC <= 0x66) {
        // Reposition: start from the driver's position, prefer the
        // translation of its world matrix when present, and hand the result
        // to the move object's slot 0x9C.
        ml::CMat34* mtx = (ml::CMat34*)mDriver->CfObject_getSubPosWord();
        ml::CVec3* ac = (ml::CVec3*)mDriver->CfObject_getPosVector();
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
    bindPartnerO_((cf::CfObjectEff*)obj, mDriver, NULL);
    obj->vfn194(bit7);
    if (mDriver->mSubObj98 != 0) {
        setChild34Sc_(obj, &mDriver->mSubObj98->mScale);
    }
    bool keep = type7 == 1 || type7 == 4 || type7 == 5 || type7 == 6 || type7 == 0x85 || type7 == 0x86;
    if (keep) {
        setTargetObj_((cf::CfObjectEff*)obj, (cf::CfObjectModel*)findObjectById((int)mActor->CActorParam_getBattleStats()->unk4));
    }
    if (type7 == 2 || type7 == 5 || type7 == 0x85) {
        if (mDriver->mField6F8[0] != 0) {
            bindPartnerO_((cf::CfObjectEff*)obj, NULL, mDriver->mField6F8[0]->vfuncA8());
        }
    } else if (type7 == 3 || type7 == 6 || type7 == 0x86) {
        if (mDriver->mField6F8[1] != 0) {
            bindPartnerO_((cf::CfObjectEff*)obj, NULL, mDriver->mField6F8[1]->vfuncA8());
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
void cf::CfObjectImplMove::dispatchRequest(void* src, const CfMoveReqParam* param) {
    if (src != mDriver->mTarget[0]) {
        return;
    }
    // Case bodies follow the retail jump-table emission order.
    // Residual: retail re-reads mDriver after every partner-slot check
    // (+0x6f8/+0x6fc) before the following call; the check expression is
    // not the call receiver (case 7 calls through the entry load).
    switch (param->field_A) {
    case 0:
    case 0x13:
        groundProbeA((CfMoveContact*)param);
        break;
    case 1:
        groundProbeB((CfMoveContact*)param);
        break;
    case 0x17: {
        // Only the first player's own driver plays the jingle.
        if (mDriver != cf::CfGameManager::getPlayer(0)) {
            return;
        }
        int snd = 0xd0;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            snd = atoi(&param->field_1C[0]);
        }
        if (sMoveImplEffectCooldown != 0) {
            return;
        }
        u32 handle = mDriver->field_0x74;
        f32 vol = ((CScn*)gmScene)->getFadeColor()->a;
        CfSoundMan_PlayActorParam(0, snd, (u8*)(uintptr_t)handle,
            1.0f - vol, 30.0f);
        break;
    }
    case 2: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        if (mDriver->mField6F8[0] != 0 && mDriver->CfObjectMove_isEffectSlotUsed(0xa) == 0) {
            mDriver->CfObjectMove_attachEffectSlot(0xa, 0, digit, 0, 0);
        }
        if (mDriver->mField6F8[1] != 0 && mDriver->CfObjectMove_isEffectSlotUsed(0xb) == 0) {
            mDriver->CfObjectMove_attachEffectSlot(0xb, 0, digit, 0, 0);
        }
        break;
    }
    case 3: {
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            atoi(&param->field_1C[0]);
        }
        if (mDriver->mField6F8[0] != 0) {
            mDriver->CfObjectMove_transferSlotBits(0xa);
            mDriver->CfObjectMove_transferSlotBits(0xc);
            mDriver->CfObjectMove_transferSlotBits(0xe);
        }
        if (mDriver->mField6F8[1] != 0) {
            mDriver->CfObjectMove_transferSlotBits(0xb);
            mDriver->CfObjectMove_transferSlotBits(0xd);
            mDriver->CfObjectMove_transferSlotBits(0xf);
        }
        // When the actor's 0x3f28 state halfword is 1, raise command 0x27 too.
        if (mActor->unk8C_3 == 1) {
            mDriver->CfObjectMove_transferSlotBits(0x27);
        }
        break;
    }
    case 4: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        if (mDriver->mField6F8[0] != 0) {
            mDriver->CfObjectMove_attachEffectSlot(0xc, 0, digit, 0, 0);
        }
        if (mDriver->mField6F8[1] != 0) {
            mDriver->CfObjectMove_attachEffectSlot(0xd, 0, digit, 0, 0);
        }
        break;
    }
    case 5: {
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            atoi(&param->field_1C[0]);
        }
        if (mDriver->mField6F8[0] != 0) {
            mDriver->CfObjectMove_transferSlotBits(0xc);
        }
        if (mDriver->mField6F8[1] != 0) {
            mDriver->CfObjectMove_transferSlotBits(0xd);
        }
        break;
    }
    case 6: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        f32 val = param->field_C_f;
        if (mDriver->mField6F8[0] != 0) {
            if (val != 0.0f) {
                mDriver->CfObjectMove_attachEffectSlot(0xe, 0, digit, 0, 0);
            }
            if (val == 2.0f) {
                mDriver->CfObjectMove_transferSlotBits(0xa);
            }
        }
        if (mDriver->mField6F8[1] != 0) {
            if (val != 0.0f) {
                mDriver->CfObjectMove_attachEffectSlot(0xf, 0, digit, 0, 0);
            }
            if (val == 2.0f) {
                mDriver->CfObjectMove_transferSlotBits(0xb);
            }
        }
        break;
    }
    case 7: {
        f32 val = param->field_C_f;
        if (mDriver->mField6F8[0] != 0) {
            mDriver->CfObjectMove_transferSlotBits(0xe);
            if (val == 2.0f) {
                mDriver->CfObjectMove_attachEffectSlot(0xa, 0, -1, 0, 0);
            }
        }
        if (mDriver->mField6F8[1] != 0) {
            mDriver->CfObjectMove_transferSlotBits(0xf);
            if (val == 2.0f) {
                mDriver->CfObjectMove_attachEffectSlot(0xb, 0, -1, 0, 0);
            }
        }
        break;
    }
    case 8: {
        u32 aid = (u32)findObjectById((int)mActor->CActorParam_getBattleStats()->unk4);
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x15, aid, digit, 0, param->field_B);
        break;
    }
    case 9: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x16, 0, digit, 0, param->field_B);
        break;
    }
    case 0xa: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x17, 0, digit, 0, param->field_B);
        break;
    }
    case 0xb: {
        u32 aid = (u32)findObjectById((int)mActor->CActorParam_getBattleStats()->unk4);
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x18, aid, digit, 0, param->field_B);
        break;
    }
    case 0xc: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x19, 0, digit, 0, param->field_B);
        break;
    }
    case 0xf:
        mDriver->CfObjectMove_setEffectSlotBit(0x19);
        break;
    case 0xd: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x1a, 0, digit, 0, param->field_B);
        break;
    }
    case 0xe: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x1b, 0, digit, 0, param->field_B);
        break;
    }
    case 0x15: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x26, 0, digit, 0, param->field_B);
        break;
    }
    case 0x16: {
        // Skipped while the battle chain timer runs.
        if (cf::CBattleManager::getInstance() != nullptr &&
            cf::CBattleManager::getInstance()->unk20C8.unk0 != 0) {
            break;
        }
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x27, 0, digit, 0, param->field_B);
        break;
    }
    case 0x18: {
        int digit = -1;
        if ((u8)(param->field_1C[0] - 0x30) <= 9) {
            digit = atoi(&param->field_1C[0]);
        }
        mDriver->CfObjectMove_attachEffectSlot(0x2b, 0, digit, 0, param->field_B);
        break;
    }
    }
}


// Sound trigger: when the event comes from the bound anim target (and no
// presentation cooldown runs), play the parameter block's sound at the named
// bone, at the actor, or relayed through the driver, scaled by the percent
// volume and the scene's master fade.
void cf::CfObjectImplMove::driveMoveSounds(void* src, CfMoveSndParam* param) {
    cf::CfObjectMove* drv = mDriver;
    if (src != drv->mTarget[0]) {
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
    if (param->boneName[0] != '\0' && drv->mSubObj98 != 0) {
        bone = ((CfMoveEvt98*)drv->mSubObj98)->findBone(param->boneName);
    }
    u32 linked;
    switch ((u32)param->mode) {
    default:
        return;
    case 2: {
        mDriver->relaySubB0Slot54(param->soundId, param->relayId, 0,
            0.01f * param->volume * (1.0f - ((CScn*)gmScene)->getFadeColor()->a), range);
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
            0.01f * param->volume * (1.0f - ((CScn*)gmScene)->getFadeColor()->a), range);
    } else {
        u8* handle = (u8*)mDriver->field_0x74;
        CfSoundMan_PlayActorParam(linked, param->soundId, handle,
            0.01f * param->volume * (1.0f - ((CScn*)gmScene)->getFadeColor()->a), range);
    }
}

// Camera-shake trigger: when the bound move event object exists, measure the
// distance between the actor's target position and the scene pose position;
// if it is within the threshold (param override, or base constant x event
// scale), fade a shake scale from 1 down to 0 across the threshold band and
// fire the camera shake with the parameter block's vectors scaled by it.
void cf::CfObjectImplMove::triggerCamShake(void* src, CfMoveCd460Arg* param) {
    CfMoveEvt60* evt = (CfMoveEvt60*)mActor->mSubObj98;
    if (evt == nullptr) {
        return;
    }

    CfMoveCd460Pose* pose = (CfMoveCd460Pose*)gmScene->findCamera(-1);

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
        CfMoveEvt60* cur = (CfMoveEvt60*)mActor->mSubObj98;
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
    cf::CfObjectMove* inner = mDriver;
    if (src == inner->mTarget[0]) {
        CfObjectMove_setRegionAttached(inner, region);
    }
}

// Move-state transition driver (shared entry): gates on the bound move id,
// toggles the 0x1000 state bits on the driver sub-object, runs the
// chainId==2 stats-entry presentation chain, executes the per-kind body, then
// forwards the transition to the partner actor linked at mActionSrcHandle.
void cf::CfObjectImplMove::driveTransition(void* src, u32 kind, u32, u32 chainId, u32 extraParam) {
    if (src != mDriver->mTarget[0]) {
        return;
    }
    if (mDriver->checkStateFlags8(0x1000) != 0 && kind != 3) {
        mDriver->clearStateFlags8(0x1000);
        if (mDriver->checkStateFlags(1) != 0) {
            mDriver->setStateBitFlag(1);
            mDriver->applyStateFlags(1);
        }
    }
    if (kind == 3) {
        mDriver->applyStateFlags(0x1000);
        mDriver->setStateBitFlag(4);
    }
    cf::CfObjectActor* actor = mActor;
    if (actor == nullptr) {
        return;
    }
    if (chainId == 2) {
        // Presentation chain: walk the actor's stats entry list; when a chained
        // item carries a live state halfword, raise it on this object.
        if (((CfMoveVf29CItem*)actor->CActorParam_UnkVirtualFunc130(0))->field_0x50 != nullptr) {
            if (((CfMoveVf29CItem*)((CfMoveVf29CItem*)actor->CActorParam_UnkVirtualFunc130(0))->field_0x50)->field_0x48 != 0) {
                gatePresent(
                    ((CfMoveVf29CItem*)((CfMoveVf29CItem*)actor->CActorParam_UnkVirtualFunc130(0))->field_0x50)->field_0x48);
            }
        }
        if ((((CfMoveVf29CItem*)actor->CActorParam_UnkVirtualFunc130(0))->field_0x78 & 0x400) != 0) {
            if (actor->CActorParam_getStatsSlot() == 0) {
                CfObjectImplMove::gateEventCmd((u32)((CfMoveVf29CItem*)((CfMoveVf29CItem*)actor->CActorParam_UnkVirtualFunc130(0))->field_0x50)->field_0x48);
            }
        }
        actor->CfObject_pushRefreshExtra(1.0f);
        if (kind == 2 || kind == 0x11) {
            if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x400)) {
                actor->CActorParam_resetStatsSlot();
            }
        } else {
            if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x400)) {
                if (kind == 0x2d) {
                    u32 prev = ((cf::CActorParam_UnkStruct1*)actor->CActorParam_getMoveRecord())->unk48;
                    if (((cf::CActorParam_UnkStruct1*)actor->CActorParam_UnkVirtualFunc131())->unk48 == prev) {
                        actor->CActorParam_reinitBattleStats();
                    }
                } else {
                    actor->CActorParam_reinitBattleStats();
                }
            }
        }
    }
    if (kind == 0x31) {
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() == nullptr) {
            actor->CActorParam_reinitBattleStats();
        } else if ((((CfMoveBM824*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj())
                        ->field_824 &
                       0x800) == 0) {
            actor->CActorParam_reinitBattleStats();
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
        mActor->CfObjectMove_attachEffectSlot(0, 0, -1, 0, 0);
        cf::CfObjectActor* ac1 = mActor;
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() != nullptr &&
            ((CfMoveBMId*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj())
                    ->field_0 == ac1->field_0x74 &&
            ac1->CBattleState_isStatusActive(0xf) == 0 &&
            ac1->CBattleState_isStatusActive(9) == 0 &&
            ac1->CBattleState_isStatusActive(0xc) == 0 &&
            ac1->CBattleState_isStatusActive(0xb) == 0 &&
            (((CfMoveBM824*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj())
                 ->field_824 &
                0x800) == 0) {
            ScMain_Reset((ScMain*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj());
        }
        cf::CfObjectActor* ac2 = mActor;
        cf::CActParamAnimGame* evt = ac2->mTarget[0];
        u32 t = (evt != nullptr) ? evt->field374 : 0;
        if (t >= 0xb) {
            t = (evt != nullptr) ? evt->field374 : 0;
            if (t <= 0xf) {
                t = (evt != nullptr) ? evt->field374 : 0;
                if (t == 0xf && ac2->unk8C_3 >= 0x9c5 &&
                    ac2->unk8C_3 <= 0x9c7) {
                    dispatchItemLoad(ac2, 0x10);
                    goto tail;
                }
                if (cf::CBattleManager::getInstance()->listHasValue((unsigned int)ac2) == 0) {
                    cf::CfObjectActor* ac3 = mActor;
                    if ((ac3->unk3374 & 8) == 0) {
                        u32 v1d = *ac3->CActorState::unk4->getStateData();
                        if (testActorStatus(ac3, &v1d, 0x1d) == 0) {
                            cf::CfObjectActor* ac4 = mActor;
                            u32 v8 = *ac4->CActorState::unk4->getStateData();
                            if (testActorStatus(ac4, &v8, 8) == 0) {
                                cf::CfObjectActor* ac5 = mActor;
                                ac5->setStateBitMask(0x200);
                                cf::CBattleManager::getInstance()->registerBattleActor(mActor);
                            }
                        }
                    }
                }
                mActor->CfObjectMove_transferSlotBits(0x100);
                dispatchItemLoad(mActor, 6);
                goto tail;
            }
        }
        t = (evt != nullptr) ? evt->field374 : 0;
        if (t == 4) {
            dispatchItemLoad(mActor, 0x17);
            goto tail;
        }
        t = (evt != nullptr) ? evt->field374 : 0;
        if (t == 5) {
            dispatchItemLoad(mActor, 0x15);
            goto tail;
        }
        t = (evt != nullptr) ? evt->field374 : 0;
        if (t == 1) {
            dispatchItemLoad(mActor, 0x11);
            goto tail;
        }
        t = (evt != nullptr) ? evt->field374 : 0;
        if (t == 0xa) {
            dispatchItemLoad(mActor, 0x10);
            goto tail;
        }
        {
            cf::CfObjectActor* ac6 = mActor;
            u32 v1 = *ac6->CActorState::unk4->getStateData();
            if (testActorStatus(ac6, &v1, 1) != 0) {
                goto tail;
            }
            cf::CfObjectActor* ac7 = mActor;
            u32 v2 = *ac7->CActorState::unk4->getStateData();
            if (testActorStatus(ac7, &v2, 2) != 0) {
                goto tail;
            }
            mActor->CfObjectMove_transferSlotBits(0x200);
            dispatchItemLoad(mActor, 3);
        }
        break;
    }
    case 7:
        dispatchItemLoad(mActor, 7);
        mActor->CfObjectMove_transferSlotBits(0x100);
        mActor->CfObjectMove_transferSlotBits(0x200);
        mActor->setStateBitMask(4);
        cf::CBattleManager::getInstance()->registerBattleActor(mActor);
        break;
    case 0x1f:
        dispatchItemLoad(mActor, 0x1f);
        break;
    case 8: {
        // Full teardown: clear counters, reset the move buffer state and hand
        // the actor back to the battle/voice managers.
        dispatchItemLoad(mActor, 8);
        mActor->CfObjectMove_attachEffectSlot(0, 0, -1, 0, 0);
        mActor->CfObjectMove_attachEffectSlot(2, 0, -1, 0, 0);
        mActor->CfObjectMove_transferSlotBits(0x200);
        mActor->CfObjectMove_transferSlotBits(0x100);
        cf::CfObjectActor* a4 = mActor;
        a4->ring.queue.count = 0;
        a4->ring.queue.head = 0;
        rebindHandler(0);
        cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
        CCharVoiceMan_FlushPendingActorVoice(mActor);
        break;
    }
    case 0x10:
        dispatchItemLoad(mActor, 0x10);
        mActor->CfObjectMove_attachEffectSlot(0, 0, -1, 0, 0);
        break;
    case 0x16:
        mActor->clearStateWord4();
        mActor->CfObjectMove_attachEffectSlot(0, 0, -1, 0, 0);
        mActor->CfObjectMove_attachEffectSlot(2, 0, -1, 0, 0);
        dispatchItemLoad(mActor, 0x16);
        break;
    case 0x15:
        mActor->clearStateWord4();
        dispatchItemLoad(mActor, 0x15);
        break;
    case 0x18:
        dispatchItemLoad(mActor, 0x18);
        break;
    case 0x19: {
        // Release the presentation handler set unless either flag-word bit 30
        // pair is live, in which case refresh vision first.
        mActor->clearStateWord4();
        cf::CfObjectActor* a9 = mActor;
        cf::CActParamAnimGame* e9 = a9->mTarget[0];
        if ((a9->unk64 & 2) == 0 || (e9->field4EC & 2) == 0) {
            setAnimCount(e9, 0xb);
            dispatchItemLoad(mActor, 0x19);
        }
        mActor->CBattleState_clearStatusId(0x10);
        mActor->CBattleState_clearStatusId(0xef);
        mActor->CBattleState_clearStatusId(0xf0);
        mActor->CBattleState_clearStatusId(0xf1);
        break;
    }
    case 0x1a: {
        mActor->clearStateWord4();
        cf::CfObjectActor* aa = mActor;
        cf::CActParamAnimGame* ea = aa->mTarget[0];
        if ((aa->unk64 & 2) == 0 || (ea->field4EC & 2) == 0) {
            setAnimCount(ea, 0xb);
            dispatchItemLoad(mActor, 0x1a);
        }
        mActor->CBattleState_clearStatusId(0x10);
        mActor->CBattleState_clearStatusId(0xf);
        mActor->CBattleState_clearStatusId(0xef);
        mActor->CBattleState_clearStatusId(0xf0);
        mActor->CBattleState_clearStatusId(0xf1);
        break;
    }
    case 0x1c:
    case 0x31: {
        // Reset body: clear both request words and the embedded handlers,
        // then re-arm the move buffer bookkeeping.
        setAnimCount(mActor->mTarget[0],
            0xb);
        mActor->CfObjectMove_attachEffectSlot(0, 0, -1, 0, 0);
        mActor->CfObjectMove_attachEffectSlot(1, 0, -1, 0, 0);
        mActor->CfObjectMove_attachEffectSlot(2, 0, -1, 0, 0);
        mActor->clearStateWord4();
        cf::CfObjectActor* ab = mActor;
        ab->ring.queue.count = 0;
        ab->ring.queue.head = 0;
        dispatchItemLoad(mActor, 0x1c);
        mActor->unkB18 = 0;
        mActor->ring.unk4 &= ~0x10;
        break;
    }
    case 0x1d:
        mActor->CActorState::unk4->clearStateFlags8(0x200000);
        mActor->CActorState::unk4->clearStateFlags8(0x400000);
        dispatchItemLoad(mActor, 0x1d);
        break;
    case 9:
    case 0xa:
    case 0xb: {
        // Knockback-strength scaling: the registered probe gates the float
        // dance driven by the slot-0x218 signed halfword.
        mActor->CfObjectMove_attachEffectSlot(0, 0, -1, 0, 0);
        cf::CBattleManager::getInstance()->initBattleActorState(mActor, extraParam);
        if (mActor->CActorParam_getBattleStats()->unk48 >= 0x10) {
            dispatchItemLoad(mActor, 0xa);
        } else if (mActor->CActorParam_getBattleStats()->unk48 >= 7) {
            dispatchItemLoad(mActor, 0xb);
        } else {
            dispatchItemLoad(mActor, 9);
        }
        cf::CfObjectActor* aT = mActor;
        u32 v9 = *aT->CActorState::unk4->getStateData();
        if (testActorStatus(aT, &v9, 9) == 0) {
            f32 val = ((CfVf218Result*)mActor->CActorParam_UnkVirtualFunc97())->field_28;
            if (val > 0.0f) {
                mActor->CfObject_pushRefreshExtra(1.0f + val / 100.0f);
            } else {
                mActor->CfObject_pushRefreshExtra(1.0f /
                    (1.0f + (-val / 100.0f)));
            }
            if (mActor->CfObject_readRefreshValue() == 0.0f) {
                mActor->CfObject_pushRefreshExtra(1.0f);
            }
        }
        break;
    }
    case 0xd:
    case 0xe: {
        cf::CfObjectActor* ad = mActor;
        u32 v802 = *ad->CActorState::unk4->getStateData();
        if (testActorStatus(ad, &v802, 0x802) != 0) {
            dispatchItemLoad(mActor, 0xe);
            mActor->setStateBitMask(0x100);
            goto tail;
        }
        cf::CfObjectActor* ae = mActor;
        u32 v805 = *ae->CActorState::unk4->getStateData();
        if (testActorStatus(ae, &v805, 0x805) != 0) {
            mActor->setStateBitMask(0x100);
        }
        dispatchItemLoad(mActor, 0xd);
        break;
    }
    case 0x12: {
        cf::CfObjectActor* af = mActor;
        u32 v802 = *af->CActorState::unk4->getStateData();
        if (testActorStatus(af, &v802, 0x802) != 0) {
            mActor->setStateBitMask(0x100);
        }
        dispatchItemLoad(mActor, 0x12);
        break;
    }
    case 0x13: {
        cf::CfObjectActor* ag = mActor;
        u32 v802 = *ag->CActorState::unk4->getStateData();
        if (testActorStatus(ag, &v802, 0x802) != 0) {
            mActor->setStateBitMask(0x100);
        }
        dispatchItemLoad(mActor, 0x13);
        break;
    }
    case 0x14: {
        cf::CfObjectActor* ah = mActor;
        u32 v802 = *ah->CActorState::unk4->getStateData();
        if (testActorStatus(ah, &v802, 0x802) != 0) {
            mActor->setStateBitMask(0x100);
        }
        dispatchItemLoad(mActor, 0x14);
        break;
    }
    default:
        break;
    }
tail:
    // Partner forward: when this actor links a partner (mActionSrcHandle), swap
    // the bound move objects through slot 0x110 and replay the transition on
    // the partner actor; otherwise clear the link.
    {
        cf::CfObjectActor* aT2 = mActor;
        if (aT2->mActionSrcHandle != 0) {
            cf::CfObjectActor* other =
                (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((int)aT2->mActionSrcHandle));
            if (other != nullptr && other->mTarget[0] != 0) {
                void* moved = ((CfBoundObj*)aT2->CfObject_getCurrentTarget())->field_0x18;
                ((CfBoundObj*)other->CfObject_getCurrentTarget())->field_0x18 = moved;
                u32 xfer = aT2->CfObjectActor_getActionSrcId();
                other->CfObjectMove_setTargetC4Arg(xfer);
                cf::CActParamAnimGame* oEvt = other->mTarget[0];
                cf::CActParamAnimGame* sEvt = aT2->mTarget[0];
                setAnimCount(oEvt, (sEvt != nullptr) ? sEvt->field374 : 0);
                other->setAnimModeArgs(kind, 0, -1, 1);
                aT2->CfObjectActor_clearActionSrcId();
            } else {
                aT2->mActionSrcHandle = 0;
            }
        }
    }
}

// Enum-list effect sweep: wake both field_04 channels, build a filtered enum
// list (type 0x20) bound to this object's vf48 handle, then re-position each
// listed effect at the shared constant vector and hand the list head to
// vf70 before tearing the holder down.
void cf::CfObjectImplMove::sweepReposition() {
    mActor->CActorState::unk4->clearStateFlags8(0x400000);
    mActor->CActorState::unk4->clearStateFlags8(0x800000);
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x20, 0);
    ml::CVec3* pos = dispatchObjectFunc23();
    holder.get()->sortEntriesByDistance(pos);
    // The count is re-read through get__16CfEnumListHolderFv on every use (retail makes
    // a fresh call each time).
    if (holder.get()->mObjList.mCount != 0) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            void* entry =
                MapFx_ResolveOwner(holder.get()->getObjectAt(i));
            mActor->CActorParam_addHate(entry, 0.0f, 0.0f,
                0.0f);
        }
    }
    rebindHandler(holder.get()->findFirstCleanObjectId());
    resolveActorRef();
}

// Move-state reset driver: probes the actor's stats-entry chain (up to three
// calls, each gated on the chained item's +0x50 pointer / +0x48 halfword) to
// raise the presentation virtual or the MoveImplGateEventCmd event dispatch, then
// releases the embedded handlers (0xf via slot 0x20, 0x100 via slot 0x30),
// clears the move state bits and resets the driver bookkeeping fields.
void cf::CfObjectImplMove::resetStateDriver() {
    CfMoveVf29CItem* item = (CfMoveVf29CItem*)mActor->CActorParam_UnkVirtualFunc130(0);
    if (item->field_0x50 != nullptr) {
        CfMoveVf29CItem* item2 = (CfMoveVf29CItem*)mActor->CActorParam_UnkVirtualFunc130(0);
        if (((CfMoveVf29CItem*)item2->field_0x50)->field_0x48 != 0) {
            // Chained item's state halfword is live: forward it as an event id.
            CfMoveVf29CItem* item3 = (CfMoveVf29CItem*)mActor->CActorParam_UnkVirtualFunc130(0);
            gatePresent(((CfMoveVf29CItem*)item3->field_0x50)->field_0x48);
        }
    }
    item = (CfMoveVf29CItem*)mActor->CActorParam_UnkVirtualFunc130(0);
    if ((item->field_0x78 & 0x400) != 0) {
        // Only when the actor's 0x2a8 probe is empty, re-raise the event.
        if (mActor->CActorParam_getStatsSlot() == 0) {
            CfMoveVf29CItem* item4 = (CfMoveVf29CItem*)mActor->CActorParam_UnkVirtualFunc130(0);
            CfObjectImplMove::gateEventCmd(((CfMoveVf29CItem*)item4->field_0x50)->field_0x48);
        }
    }
    // Release the embedded handler for ids 0xf (slot 0x20) and 0x100
    // (slot 0x30); retail uses lwzu onto actor+8 for each dispatch.
    mActor->CBattleState_clearStatusId(0xf);
    mActor->CBattleState_clearEntriesByMask(0x100);
    mActor->CActorState::unk4->clearStateFlags8(0x00400000);
    mActor->CActorState::unk4->clearStateFlags8(0x00800000);
    mActor->CObjectParam_signalActionEnd(0);
    dispatchItemLoad(mActor, 0x08000000);
    dispatchItemLoad(mActor, 0x10000000);
    mActor->unkB18 = 0;
    mActor->ring.unk4 &= ~0x10;
    cf::CAIAction& mst = *mActor;
    mst.unkAFC = 1;
    mst.ring.unk0 = 1;
    aiActionClearBlockADC(&mst);
    cf::CfObjectActor* actor = mActor;
    actor->ring.queue.count = 0;
    actor->ring.queue.head = 0;
    mActor->CActorParam_reinitBattleStats();
}

void cf::CfObjectImplMove::resolveActorRef() {
    // Virtual dispatch on the sub-object embedded at +0x3e9c of the actor
    // object (vtable slot 0x4c), then chain the result through
    // findObjectById (actor id lookup) into MapFx_ResolveOwner.
    MapFx_ResolveOwner(findObjectById(
        (int)mActor->CObjectParam_getSelfObjectId()));
}

// Handler rebind: validate the actor against two registered handlers (ids
// 0xa/0xb), bail under the game manager presentation mask, then - unless the
// embedded handler is already bound to id - rebind it via CCharVoiceMan_EnqueueRebindVoice,
// refresh the handler slots, and forward the id to vf84.
void cf::CfObjectImplMove::rebindHandler(u32 id) {
    // Retail reloads mActor (actor) from memory before every use.
    cf::CfObjectActor* actor = mActor;
    u32 valA = *actor->CActorState::unk4->getStateData();
    if (testActorStatus(actor, &valA, 0xa) != 0) {
        return;
    }
    actor = mActor;
    u32 valB = *actor->CActorState::unk4->getStateData();
    if (testActorStatus(actor, &valB, 0xb) != 0) {
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        return;
    }
    u32 bound = mActor->CObjectParam_getSelfObjectId();
    if (bound == id) {
        return;
    }
    CCharVoiceMan_EnqueueRebindVoice(mActor, mActor->CObjectParam_getSelfObjectId(), id);
    mActor->CObjectParam_signalActionEnd(id);
    if (id != 0) {
        mActor->setStateBitMask(4);
    }
    syncBattleRoster(id);
}

// Battle roster sync: wake both field_04 sub-object channels (0x40/0x80),
// resolve this object's actor via the id lookup chain, then copy the battle
// state's per-slot handles into the actor's stats entry list.
void cf::CfObjectImplMove::syncBattleRoster(u32) {
    mActor->CActorState::unk4->clearStateFlags8(0x400000);
    mActor->CActorState::unk4->clearStateFlags8(0x800000);
    // The embedded handler probe result feeds straight into the actor-id lookup.
    if (findObjectById((int)mActor->CObjectParam_getSelfObjectId()) == 0) {
        return;
    }
    void* bmRes = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (bmRes == nullptr) {
        return;
    }
    cf::CfObjectActor* found = (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((int)((CfMoveBMId*)bmRes)->field_0));
    if (found != mActor) {
        return;
    }
    int count = 0;
    CfMoveBattleState* state =
        (CfMoveBattleState*)found->CActorParam_getBattleStats()->unk50;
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
        CfMoveVf29CItem* item = (CfMoveVf29CItem*)found->CActorParam_UnkVirtualFunc130(i);
        item->field_0x4 = (void*)mActor->CObjectParam_getSelfObjectId();
    }
}

// Rebind the driver sub-object: store the request word at +0x04, resolve the
// source object via func_800BBC0C into +0x14, then derive the actor pointer
// back from it (source - 0x3e9c) when its slot-0x200 probe succeeds.
void cf::CfObjectImplMove::bindDriver(CfObject* obj) {
    u8* param = (u8*)obj;
    mObject = obj;
    cf::CfObjectMove* src = func_800BBC0C(param);
    mDriver = src;
    if (src->CfObjectMove_hasActorScale() != 0) {
        if (param != 0) {
            param -= 0x3e9c;
        }
        mActor = (cf::CfObjectActor*)param;
    } else {
        mActor = 0;
    }
}

// Move-start dispatcher: when the driver flag word bit 0x4 is clear or the
// global presentation word has bit 0x40000 set, start with enable=0 instead of
// 1; then, if an event object is bound, push the resulting active state into
// its slot-0x88 callback.
void cf::CfObjectImplMove::startDispatch() {
    if ((mDriver->unk64 & 4) != 0 && (gmGameFlags & 0x40000) == 0) {
        toggleObjectMask8(0x100, 1);
        if (mDriver->mSubObj98 == 0) {
            return;
        }
        if (hasAnyFlags(0x200) != 0) {
            ((CfMoveEventObj*)mDriver->mSubObj98)->vfn88(1);
        } else {
            ((CfMoveEventObj*)mDriver->mSubObj98)->vfn88(hasAnyFlags(0x100));
        }
    } else {
        toggleObjectMask8(0x100, 0);
        if (mDriver->mSubObj98 == 0) {
            return;
        }
        if (hasAnyFlags(0x200) != 0) {
            ((CfMoveEventObj*)mDriver->mSubObj98)->vfn88(1);
        } else {
            ((CfMoveEventObj*)mDriver->mSubObj98)->vfn88(hasAnyFlags(0x100));
        }
    }
}

// Effect-state sync: run the driver's mode query (vf30), bail when no event
// object is bound, then forward the resolved state to the event object's
// slot 0x88 - a literal 1 when vf40(0x200) reports active, otherwise the
// result of the fallback query vf40(0x100).
void cf::CfObjectImplMove::syncEffectState(bool param) {
    toggleObjectMask8(0x100, param);
    if (mDriver->mSubObj98 == 0) {
        return;
    }
    if (hasAnyFlags(0x200) != 0) {
        ((CfMoveEventObj*)mDriver->mSubObj98)->vfn88(1);
    } else {
        u32 state = hasAnyFlags(0x100);
        ((CfMoveEventObj*)mDriver->mSubObj98)->vfn88(state);
    }
}

// When the +0x18 actor and its +0x3F2C flag are present, run the vfE4 and
// vf14 virtuals (retail dispatches 0xE4 first, then 0x14).
void cf::CfObjectImplMove::runEffectVirtuals(u32 arg) {
    if (mActor == 0)
        return;
    struct Actor3F2CView {
        u8 _pad00[0x3F2C];
        nw4r::g3d::ResFileData* field_3F2C;  // 0x3F2C loaded model ResFile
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
    if (mDriver->mSubObj98 == nullptr) {
        return;
    }
    ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
    // No live joint: fall back to the event's stored result object.
    if (mtx == nullptr) {
        CfMoveEvt98* fb = (CfMoveEvt98*)mDriver->mSubObj98;
        if ((fb->field_0x7A4 & 0x40000000) != 0) {
            mtx = (ml::CMat34*)fb->field_0x14AC;
        }
    }
    if (mtx == nullptr) {
        return;
    }
    ml::CVec3 vec = mtx->getTranslation();
    vec.y = mActor->mTarget[0]
                ->field4FC + 0.01f;

    cf::CfObjectMove* sub = mDriver;
    cf::CActParamAnimGame* e60 =
        ((cf::CfObjectMove*)sub)->mTarget[0];
    u32 flag = 0;      // set when the shake counter is positive
    u32 kind = 0x2e;   // default effect id
    u32 sndId = 0xd9;  // default impact sound
    if (e60->field3C4 > -4.0f ||
        e60->field4F8 < 0.9f) {
        // Move window expired: fixed tier plus a shake trigger while the
        // global presentation counter runs.
        kind = 0x2d;
        sndId = 0xd8;
        if (sMoveImplEffectCooldown > 0) {
            flag = 1;
        }
    } else if ((sub->field_0x6C & 0x10000) != 0) {
        sMoveImplEffectCooldown = 0x3c;
    }
    cf::CfObjectEff* mgr =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(kind));
    mgr->CfObject_setMoveTargetVec(&vec);
    CfMoveEvt98* evp = (CfMoveEvt98*)mDriver->mSubObj98;
    f32 epos[4] = {evp->field_760, evp->field_764, evp->field_768,
        lbl_eu_80666C64};
    setChildV40__(mgr, epos);
    if (flag == 0) {
        f32 vol = ((CScn*)gmScene)->getFadeColor()->a;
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
    if (mDriver->mSubObj98 == 0) {
        return;
    }
    if (mDriver->mTarget[0] == 0) {
        return;
    }
    if ((mDriver->mTarget[0]->field0C & 2) == 0) {
        return;
    }

    // World-space transform of the contact point (matrix from the driver or
    // the shared presentation matrix + 0x48).
    void* mtx;
    if ((s8)param->field_1C == 0) {
        mtx = (u8*)simGetLeafActData((void*)mDriver->mSubObj98) + 0x48;
    } else {
        mtx = mDriver->CfObject_findNodeMatrix((const char*)&param->field_1C);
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
    ml::CVec3 nrm;
    ScnRes_CopyEntryMid(&nrm, 0);

    // Only assigned on the early path; the orientation block below reads the
    // stack slot stale on the tier-selection path (matches retail).
    f32 timer98;
    if (mDriver->mTarget[0]->field4F8 > 0.0f) {
        if (mDriver->mTarget[0]->field4AC == 8) {
            return;
        }
        if (param->field_0xA == 0x13 &&
            mDriver->mTarget[0]->field4F8 >= 0.1f) {
            presentEffect();
            return;
        }
        if (!(mDriver->mTarget[0]->field4F8 <= 0.6f)) {
            return;
        }
        // Early presentation path: attach effect 0x15 at the contact point
        // and fire the fixed 0xce sound chain.
        timer98 = 0.01f +
                  mDriver->mTarget[0]->field4FC;
        cf::CfObjectEff* mgr =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(0x15));
        mgr->CfObject_setMoveTargetVec(&world);
        CfMoveEvt98* evt = (CfMoveEvt98*)mDriver->mSubObj98;
        f32 epos[4] = {evt->field_760, evt->field_764, evt->field_768,
            lbl_eu_80666C64};
        setChildV40__(mgr, epos);
        if (sMoveImplEffectCooldown != 0) {
            return;
        }
        f32 vol = ((CScn*)gmScene)->getFadeColor()->a;
        u32 handle = mDriver->field_0x74;
        CfSoundMan_PlayActorParam(0, 0xce, (u8*)(uintptr_t)handle,
            0.3f * (1.0f - vol), 30.0f);
        return;
    }

    // Tier selection: map (request mode byte, move state) to an effect id
    // (effId, -1 = skip) and a sound id (sndId, -1 = none).
    int effId = -1;
    u32 sndId = (u32)-1;
    u32 state = mDriver->mTarget[0]->field4AC;
    u8 sel = param->field_0xA;
    if (sel == 0) {
        if (state == 4) {
            sndId = state + 0xc9;
            effId = 0x17;
        } else if (state == 5) {
            sndId = 0xcf;
            effId = 0x18;
            if ((mDriver->unk64 & 2) != 0 &&
            mDriver->unk8C_3 == 6) {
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
        if (mDriver->mTarget[0]->field39C < -6.0f) {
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
        (mDriver->mTarget[0]->field4EC & 0x01000000) == 0) {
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
        cf::CActParamAnimGame* mv = mDriver->mTarget[0];
        f32 ang = 0.5f * mv->field444;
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
        mgr->CfObject_setRotVec(reinterpret_cast<const ml::CVec3*>(angs));
        CfMoveEvt98* evt2 = (CfMoveEvt98*)mDriver->mSubObj98;
        f32 epos2[4] = {evt2->field_760, evt2->field_764, evt2->field_768,
            lbl_eu_80666C64};
        setChildV40__(mgr, epos2);
    }

    // Tail: tiered impact sound.
    if ((int)sndId >= 0 && sMoveImplEffectCooldown == 0) {
        f32 vol = ((CScn*)gmScene)->getFadeColor()->a;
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
    cf::CfObjectMove* drv = mDriver;
    if (drv->mSubObj98 == 0)
        return;
    if (drv->mTarget[0] == 0)
        return;
    if ((drv->mTarget[0]->field0C & 2) == 0)
        return;

    // Contact point -> world space: driver matrix (slot 0x120) or the shared
    // presentation matrix + 0x48.
    void* mtx;
    if ((s8)param->field_1C != 0) {
        mtx = drv->CfObject_findNodeMatrix((const char*)&param->field_1C);
    } else {
        mtx = (u8*)simGetLeafActData((void*)drv->mSubObj98) + 0x48;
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
    ml::CVec3 nrm;
    ScnRes_CopyEntryMid(&nrm, 0);

    f32 scale =
        ((CfMoveEvt60*)mDriver->mSubObj98)->field_2E8;   // f26
    f32 timer = mDriver->mTarget[0]->field4F8;
    // NOTE: retail only initializes t on the short-timer path; the long path
    // reads the stack slot stale and adds its offsets to garbage.
    f32 t;
    u32 sndId;
    if (timer > 0.0f) {
        if (timer > 0.6f)
            return;
        t = 0.01f +
            mDriver->mTarget[0]->field4FC;
        cf::CfObjectEff* mgr =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(0x2d));
        if (mgr == nullptr)
            return;
        mgr->CfObject_setMoveTargetVec(&world);
        f32 epos[4];
        epos[0] = ((CfMoveEvt98*)mDriver->mSubObj98)->field_760;
        epos[1] = ((CfMoveEvt98*)mDriver->mSubObj98)->field_764;
        epos[2] = ((CfMoveEvt98*)mDriver->mSubObj98)->field_768;
        epos[3] = 1.0f;
        setChildV40__(mgr, epos);
        if ((mDriver->unk64 & 0x10) != 0) {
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
        u32 state = mDriver->mTarget[0]->field4AC;
        int effId = 0x2b;
        if (state == 4)
            effId = 0x29;
        else if (state == 5)
            effId = 0x32;
        else if (state == 6)
            effId = 0x18;
        effId++;
        if (effId >= 0 && state != 1 &&
            (mDriver->mTarget[0]->field4EC &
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
                      mDriver->mTarget[0]->field444;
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
            mgr->CfObject_setRotVec(reinterpret_cast<const ml::CVec3*>(angs));
            f32 epos[4];
            epos[0] = ((CfMoveEvt98*)mDriver->mSubObj98)->field_760;
            epos[1] = ((CfMoveEvt98*)mDriver->mSubObj98)->field_764;
            epos[2] = ((CfMoveEvt98*)mDriver->mSubObj98)->field_768;
            epos[3] = 1.0f;
            setChildV40__(mgr, epos);
            if ((mDriver->unk64 & 0x10) != 0) {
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
    f32 vol = ((CScn*)gmScene)->getFadeColor()->a;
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
