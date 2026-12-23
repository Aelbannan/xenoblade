// Auto-scaffolded catalog TU for kyoshin/cfsys/CfObjectImplPc
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cfsys/CfObjectImplPc.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/code_8028130C.hpp"

#include "monolib/util/MemManager.hpp"
#include <string.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene (CScn*)
#include "monolib/scn/CScn.hpp"        // CScn::getFrameDelta
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// TU-local C-ABI import (moved out of CfObjectImplPc.hpp so that header stays
// co-includable with kyoshin/cf/object/CfObjectMove.hpp). Only this TU uses it.
extern "C" {

}

// mDriver / mActor seen through this TU's views. Retail has one driver and
// one actor class behind these members; the per-TU views are not unified yet,
// so each use goes through a cast (no caching: retail reloads the member per
// use).

// 0xE4 and feeds its result + sub-fields into CCharEffect::init, binds the +0x28
// holder to the battle object's +0x3E9C sub-object, and when the +0x70 token
// formats with entry id 7, allocates + constructs a CPcEffect07 whose +4
// pointer becomes field_378. Finally resets the battle object's idle flag
// word (vtable 0x27C result) and notifies the +0x3E9C sub-object (vtable
// 0x20C) when the battle id at +0x3F28 is 1.
void cf::CfObjectImplPc::initFields()
{
    CfObjectImplMove::initFields();
    getCharEffect()->init(mDriver, mActor);
    mVoice.attachOwner(static_cast<cf::CfObjectMove*>(mActor));
    u32 out14;
    u32 out10;
    u32 outC;
    u32 out8;
    Tok_Unpack(mDriver->mTarget70, &out14, &out10, &outC, &out8);
    if (out10 == 7) {
        mField378 = new (CfRes_getHeapHandle())
            cf::CPcEffect07(static_cast<cf::CfObjectActor*>(mDriver));
    }
    if (mActor->unk8C_3 == 1) {
        cf::CArtsSet* p = mActor->CActorParam_getArtsSet();
        p->unk0 = 0;
        mActor->CfObjectMove_transferSlotBits(0x27);
    }
}

void cf::CfObjectImplPc::resetFull()
{
    if (mField378 != 0) {
        delete mField378;
        mField378 = 0;
    }
    CfObjectImplMove::resetFull();
}

// Battle-state change driver: dispatches on the battle id (+0x3F28), fires
// arts commands through the +0x08 container, replays missing per-battle
// setup effects from a copied handler table, then runs the big flag ladder
// (0x1c/0x1d/0x1a/0x19/0x4000000) selecting between the landing-reset and
// raise paths, and finally recounts via ObjPc_BattleActorRecount_A294.
void cf::CfObjectImplPc::onBattleChange()
{
    CfObjectImplMove::onBattleChange();
    // Characters whose arts depend on the battle state.
    u16 id = mActor->unk8C_3;
    if (id == 1) {
        if (mActor->CBattleState_isStatusActive(0xea)) {
            if (mActor->CActorParam_UnkVirtualFunc51() < 1.0f) {
                mActor->CBattleState_clearStatusId(0xea);
            }
        }
    } else if (id == 2) {
        // Alone on the party side with nobody in list 3.
        if ((int)cf::CBattleManager::getInstance()->mActorList2.size() == 1 &&
            (int)cf::CBattleManager::getInstance()->mActorList3.size() == 0) {
            if (mActor->CBattleState_isStatusActive(0xeb)) {
                mActor->CBattleState_clearStatusId(0xeb);
            }
        }
    } else if (id == 5) {
        if (mActor->CActorParam_UnkVirtualFunc51() >= 1.0f &&
            !mActor->CBattleState_isStatusActive(0xf1) && mActor->hasActorStatus(6)) {
            cf::CAIActionSlot slot;
            slot.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_6;
            slot.unk12 = 0;
            slot.unk14 = 0.0f;
            slot.entry.flags = 0;
            slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
            mActor->ringPrepend(&slot);
        }
        if ((int)cf::CBattleManager::getInstance()->mActorList2.size() == 1 &&
            (int)cf::CBattleManager::getInstance()->mActorList3.size() == 0) {
            if (mActor->CBattleState_isStatusActive(0xef)) {
                mActor->CBattleState_clearStatusId(0xef);
            }
        }
    } else if (id == 7) {
        if (mActor->CActorParam_UnkVirtualFunc51() >= 1.0f && mActor->hasActorStatus(6) &&
            !mActor->CBattleState_isStatusActive(0x10a)) {
            mActor->clearHeldStatus();
            cf::CBattleManager::getInstance()->clearEventNotify(mActor, 0x10a);
        } else if (mActor->CActorParam_UnkVirtualFunc51() < 1.0f) {
            if (mActor->CBattleState_isStatusActive(0x10a)) {
                cf::CBattleManager::getInstance()->clearActorStatus(mActor, 0x10a);
            }
        }
        // Count how many of the three player slots requested each slot effect,
        // and clear the statuses of those nobody requested.
        int counts[6] = {0, 0, 0, 0, 0, 0};
        u32 statusIds[6] = {0x125, 0x126, 0x127, 0x128, 0x129, 0x12A};
        for (int i = 0; i < 3; i++) {
            switch (getSlotEffectId(i)) {
            case 6:
                counts[0]++;
                break;
            case 4:
                counts[1]++;
                break;
            case 7:
                counts[2]++;
                break;
            case 8:
                counts[3]++;
                break;
            case 9:
                counts[4]++;
                break;
            case 5:
                counts[5]++;
                break;
            }
        }
        for (int i = 0; i < 6; i++) {
            if (counts[i] == 0 && mActor->CBattleState_isStatusActive(statusIds[i])) {
                cf::CBattleManager::getInstance()->clearActorStatus(mActor, statusIds[i]);
            }
        }
    }
    if (mActor->CActorParam_getDamageScale() != 0.0f) {
        if (mActor->hasActorStatus(0x1c)) {
            mActor->CActorParam_UnkVirtualFunc104();
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) == 0 &&
                findObjB48ById(0x9c5)) {
                CfEnumListHolder h58;
                h58.get()->startEnumObjects(0x20, 0x800);
                if (h58.get()->mObjList.mCount == 0) {
                    // No other actors queued: drop every player into the
                    // battle-start state.
                    cf::CfGameManager::beginGameOver(0);
                    for (int i = 0; i < 3; i++) {
                        cf::CfObjectActor* pl =
                            MapFx_ResolveOwner((u8*)cf::CfGameManager::getPlayer(i));
                        if (pl != 0 && !pl->hasActorStatus(0x1c)) {
                            pl->setAnimModeArgs(5, 0, -1, 1);
                        }
                    }
                    // Retail leaves h58's scope straight to the recount
                    // (dtor, then b to the tail): the one jump that skips
                    // the revive gates below. An inlined helper with a
                    // return reorders the holder dtor actions in extab.
                    goto L_recount;
                }
            }
            // Revive gates: no queued actors, the actor is not player 0,
            // its paired object reports a live target, and player 0 is in
            // status 0x802 or 0x1d with neither scene flag set.
            if (cf::CBattleManager::getInstance()->mActorList3.size() == 0 &&
                mActor != cf::CfGameManager::getPlayer(0) &&
                mActor->mTarget[0] != 0 && mActor->mTarget[0]->calcAnimBlendWeight(0) != 0) {
                if ((MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0))->hasActorStatus(0x802) ||
                     MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0))->hasActorStatus(0x1d)) &&
                    !cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) &&
                    !cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x200)) {
                    CfEnumListHolder h50;
                    h50.get()->startEnumObjects(0x20, 0x1000);
                    if (h50.get()->mObjList.mCount != 0) {
                        mActor->CActorParam_addHp(1.0f);
                        mActor->CActorParam_initStatusCounter();
                        mActor->setAnimModeArgs(0x2f, 1, -1, 1);
                        mActor->setStateBitMask(0x200);
                    }
                }
            }
        } else if (mActor->CActorParam_getHp() <= 0.0f && !mActor->hasActorStatus(0x1c) &&
                   !mActor->hasActorStatus(0x1d) && !mActor->hasActorStatus(0x1a) &&
                   !mActor->hasActorStatus(0x19)) {
            // Out of HP and not down yet.
            if (mActor->hasActorStatus(0x04000000)) {
                mActor->setAnimModeArgs(5, 0, -1, 1);
                if (mActor->mTarget[0] == 0) {
                    mActor->dispatchItemLoad(0x1c);
                }
                return;
            }
            mActor->dispatchItemLoad(0x04000000);
            if (mActor->CActorParam_getStatusTable() != 0) {
                if (mActor->CActorParam_getStatusTable()->TestBit(0x65) == 0) {
                    mActor->CActorParam_resetTensionState(0);
                }
            }
            // Everybody else in tension state 4 loses it, down to half a stage.
            CfEnumListHolder all;
            all.get()->startEnumObjects(0x20, 0);
            for (u32 i = 0; i < all.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* other = MapFx_ResolveOwner(all.get()->getObjectAt(i));
                if (other != mActor && other->CActorParam_getStatusCount() == 4) {
                    other->CActorParam_resetTensionState(1);
                    s32 length = other->CActorParam_getTensionGauge()->getStageLength();
                    other->CActorParam_raiseTensionValue(length / 2);
                }
            }
            mActor->setAnimModeArgs(5, 0, -1, 1);
            // The two actors of a running vision keep their gauges and stay
            // registered with the battle.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) || vision == 0 ||
                (vision->field_04 != mActor->field_0x74 && vision->field_00 != mActor->field_0x74)) {
                mActor->CActorParam_resetGaugesAndRefresh();
                mActor->CActorParam_refreshBattleAction();
                mActor->CActorParam_clearGauge();
                mActor->CActorParam_clearSecondGauge();
                cf::CBattleManager::getInstance()->spreadChainArtsHits(mActor, 0, 0);
                cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
                CfEnumListHolder party;
                party.get()->startEnumObjects(0x20, 0x800);
                s32 value;
                f32 rate;
                if (mActor->CActorParam_getStatusTable() != 0) {
                    if (mActor->CActorParam_getStatusTable()->GetSum(0x48, &value)) {
                        for (u32 i = 0; i < party.get()->mObjList.mCount; i++) {
                            cf::CfObjectActor* other = MapFx_ResolveOwner(party.get()->getObjectAt(i));
                            s32 percent = value * cf::CBattleManager::getInstance()->calcBattleDamage(0, other, 0);
                            other->CActorParam_UnkVirtualFunc36(0.01f * percent);
                        }
                    }
                }
                for (u32 i = 0; i < party.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* other = MapFx_ResolveOwner(party.get()->getObjectAt(i));
                    if (other->CActorParam_getStatusTable() == 0) {
                        continue;
                    }
                    cf::CBattleStateEntry eff;
                    if (other->CActorParam_getStatusTable()->QuerySumFloat(5, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.unk10 = value;
                        eff.unk20 = rate;
                        eff.unk0C = 0x58;
                        cf::CBattleManager::getInstance()->fireActorEvent918(other, &eff, 5);
                    }
                    if (other->CActorParam_getStatusTable()->QuerySumFloat(8, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.unk10 = value;
                        eff.unk20 = rate;
                        eff.unk0C = 0x58;
                        cf::CBattleManager::getInstance()->fireActorEvent918(other, &eff, 0);
                        eff.unk0C = 0x5b;
                        cf::CBattleManager::getInstance()->fireActorEvent918(other, &eff, 8);
                    }
                    if (other->CActorParam_getStatusTable()->QuerySumFloat(0x18, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.unk10 = value;
                        eff.unk20 = rate;
                        eff.unk0C = 0x5d;
                        cf::CBattleManager::getInstance()->fireActorEvent918(other, &eff, 0x18);
                    }
                    if (other->CActorParam_getStatusTable()->QuerySumFloat(0x9a, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.unk10 = value;
                        eff.unk20 = rate;
                        eff.unk0C = 0x59;
                        cf::CBattleManager::getInstance()->fireActorEvent918(other, &eff, 0x9a);
                    }
                    if (other->CActorParam_getStatusTable()->GetSum(0x62, &value)) {
                        if (party.get()->mObjList.mCount == 1) {
                            cf::CBattleManager::getInstance()->unk194.addClamped(value);
                        }
                    }
                }
            }
        }
    }
L_recount:
    battleActorRecount();
    if (mField378 != 0) {
        mField378->tick();
    }
}

// Battle-start/target-sync dispatcher: after the global scenario gates,
// resolves the current action target (own sub-object id or the enumerated
// battle list), notifies it via vtable 0x70 / 0x2C4, then runs the
// testActorStatus flag ladder (0x803 / 0x400000 / 0x800000) that selects
// between list sync, player-target sync, and full reset paths.
void cf::CfObjectImplPc::sweepMoveEffects()
{
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        return;
    }
    if (gmScene->getFrameDelta() == 0.0f) {
        return;
    }
    // NOTE: field_18 is deliberately never cached in a local - retail
    // reloads it (lwz 0x18(r31)) at every use and consumes the embedded
    // mSub via update-form loads.
    if (mActor->CObjectParam_getSelfObjectId() != 0) {
        // Current target invalid: fall back to the actor behind its id.
        // Sync proceeds silently only when the actor exists, its validity
        // word (slot 0x160) is set, and either its state machine is idle
        // (v2BC == 0) or its +0x3F00 bit 30 is set; otherwise re-arm the
        // 0x800000 flag via the fallback path below.
        cf::CfObjectActor* obj = MapFx_ResolveOwner((u8*)findObjectById((int)mActor->CObjectParam_getSelfObjectId()));
        if (obj == 0 || obj->CfObject_checkSubReady() == 0 ||
            (obj->CActorParam_isBattleLocked() != 0 && (obj->unk64 & 2) == 0)) {
            // vtable offset 0x70 (declared index 26).
            rebindHandler(0);
            mActor->dispatchItemLoad(0x800000);
        }
    } else if (mActor->CObjectParam_getSelfObjectId() == 0) {
        mActor->dispatchItemLoad(0x800000);
    }

    // Flag ladder: 0x803 must pass; 0x400000 short-circuits past 0x800000.
    // Each check keeps its own id local (retail uses a distinct stack slot
    // per store) and re-reads field_18 into a callee-saved local per use.
    if (mActor->hasActorStatus(0x803) == 0) {
        return;
    }
    if (mActor->hasActorStatus(0x400000) == 0) {
        if (mActor->hasActorStatus(0x800000) == 0) {
            return;
        }
    }

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x80000002, 0);
    ml::CVec3* startPos = dispatchObjectFunc23();
    holder.get()->sortEntriesByDistance(startPos);
    if (holder.get()->mObjList.mCount != 0) {
        // Non-empty list: reset iteration (holder passed directly), publish
        // the result via vtable 0x70, and forward entry 0's actor to 0x2C4.
        rebindHandler(holder.get()->findFirstCleanObjectId());
        // Back up from the embedded CfObjectMove entry to the owning actor.
        cf::CfObjectActor* target =
            static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(holder.get()->getObjectAt(0)));
        mActor->CActorParam_addHate(target, 0.0f, 0.0f,
                              0.0f);
    } else {
        // Empty list: chase the player's current target instead.
        cf::CfObjectPc* player = getCfObjectPc(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* tgt = MapFx_ResolveOwner((u8*)findObjectById((int)player->CObjectParam_getSelfObjectId()));
        if (tgt != 0 && tgt->CActorParam_isBattleLocked() == 0 &&
            tgt->hasActorStatus(0x100000) != 0) {
            rebindHandler(player->CObjectParam_getSelfObjectId());
            if (mActor->hasActorStatus(0x806) == 0) {
                mActor->clearTrailer();
            }
        } else {
            // Shared tail: 0x806 picks a full state reset + target bounce,
            // otherwise 0x803 replays the landing dispatch.
            if (mActor->hasActorStatus(0x806) != 0) {
                mActor->ring.queue.clear();
                mActor->clearTrailer();
                mActor->setAnimModeArgs(0x31, 0, -1, 1);
            } else if (mActor->hasActorStatus(0x803) != 0) {
                mActor->setStateBitMask(0x200);
            }
        }
    }
}

void cf::CfObjectImplPc::execCallback(CScnItemModelNw4r* model)
{
    if (mField378 != 0 && mActor->field_0x90 != 0) {
        mField378->update();
    }
    CfObjectImplMove::execCallback(model);
}

// Arts-command feedback: when the battle-id gate passes and the 0x400000
// battle flag is clear, dispatch the command id (0xEA..0xF2 -> action ids)
// to the battle object's +0x3E9C sub-object (vtable 0x20C), then forward the
// original args to gateEventCmd__Q22cf16CfObjectImplMoveFUl.
void cf::CfObjectImplPc::actParamNop0(CActParamAnim* parent, int arg3, int arg4)
{
    if (parent != 0 && parent != mActor->mTarget[0]) {
        return;
    }
    const char* name = 0;
    int slot = 0;
    cf::CfObjectPc* pc = getCfObjectPc(mActor);
    switch (arg3) {
    case 0:
        switch (arg4) {
        case 0:
            slot = 0;
            name = pc->getBdatNameCol11(0);
            break;
        case 1:
            slot = 1;
            name = pc->getBdatNameCol11(1);
            break;
        }
        if (strcmp(name, "") == 0) {
            name = 0;
        }
        if (name != 0) {
            pc->CfObject_rearmAnimSlot(name, slot);
            pc->_714 = 1;
        }
        break;
    case 1:
        switch (arg4) {
        case 0:
            slot = 0;
            name = pc->getBdatNameCol7(0);
            break;
        case 1:
            slot = 1;
            name = pc->getBdatNameCol7(1);
            break;
        }
        if (strcmp(name, "") == 0) {
            name = 0;
        }
        if (name != 0) {
            pc->CfObject_rearmAnimSlot(name, slot);
            pc->_714 = 0;
        }
        break;
    }
}

// Starts the effect a motion asks for: a free one (mode 0), a battle one
// (mode 2) or one loaded from the actor's resources (mode 1), and ties it to
// the hand model the motion or the effect type names. Mode 1 also aims the
// effect at the target of the running move.
void cf::CfObjectImplPc::driveRequest(CActParamAnim* src, const CfMoveParam* moveParam)
{
    IEffectAct* partner = 0;
    cf::CfObjectActor* actor = mActor;
    u8 type = moveParam->field_0xE & 0x7F;    // effect type
    u8 lock = (moveParam->field_0xE >> 7) & 1; // passed to setEffLockFg_

    bool left = type == 2 || type == 5 || type == 0x85;
    bool right = type == 3 || type == 6 || type == 0x86;
    CScnItemModel* model = 0;
    if (src == actor->mTarget[1] || left) {
        model = actor->mField6F8[0];
    } else if (src == actor->mTarget[2] || right) {
        model = actor->mField6F8[1];
    }
    if (model != 0) {
        partner = model->vfuncA8();
    }

    if (moveParam->field_0xA == 0) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(moveParam->field_0xC));
        if (eff != 0) {
            eff->bindPartnerO_(actor, partner);
            eff->setEffLockFg_(lock);
            if (mDriver->mSubObj98 != 0) {
                eff->setChild34Sc_(&mDriver->mSubObj98->mScale);
            }
        }
    } else if (moveParam->field_0xA == 2) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createBattleActor(moveParam->field_0xC, 0));
        if (eff != 0) {
            eff->bindPartnerO_(actor, partner);
            eff->setEffLockFg_(lock);
            if (mDriver->mSubObj98 != 0) {
                eff->setChild34Sc_(&mDriver->mSubObj98->mScale);
            }
        }
    } else if (moveParam->field_0xA == 1) {
        cf::CfObjectEff* eff = 0;
        if (type == 1) {
            cf::CActorParam_UnkStruct1* stats = mActor->CActorParam_getStatsEntry(mActor->CActorParam_getStatsSlot());
            if ((stats != 0 && ((stats->mFlagsArray[0].flags & 0x1) || (stats->mFlagsArray[1].flags & 0x100))) ||
                (stats == 0 && actor->unk8C_3 == 6 && moveParam->field_0xC == 0x6B)) {
                eff = actor->CfObjectMove_loadResourceById(moveParam->field_0xC);
                if (eff != 0) {
                    eff->bindPartnerO_(actor, partner);
                    eff->setEffLockFg_(lock);
                    if (mDriver->mSubObj98 != 0) {
                        eff->setChild34Sc_(&mDriver->mSubObj98->mScale);
                    }
                }
            }
        } else {
            eff = actor->CfObjectMove_loadResourceById(moveParam->field_0xC);
            if (eff != 0) {
                eff->bindPartnerO_(actor, partner);
                eff->setEffLockFg_(lock);
                if (mDriver->mSubObj98 != 0) {
                    eff->setChild34Sc_(&mDriver->mSubObj98->mScale);
                }
            }
        }
        if (eff != 0) {
            cf::CActorParam_UnkStruct1* stats = mActor->CActorParam_getBattleStats();
            cf::CfObjectActor* target = 0;
            if (stats->isMainTargetListed()) {
                target = MapFx_ResolveOwner(findObjectById((int)mActor->CActorParam_getBattleStats()->unk4));
            } else {
                for (int i = 0; i < 16; i++) {
                    if (stats->unk8[i] != 0) {
                        target = MapFx_ResolveOwner(findObjectById((int)stats->unk8[i]));
                        break;
                    }
                }
            }
            // Only these effect types follow the target.
            if (!((type >= 4 && type <= 6) || (type >= 0x85 && type <= 0x86) || type == 1)) {
                target = 0;
            }
            if (target != 0) {
                eff->setTargetObj_(target);
                if (target->mSubObj98 != 0) {
                    eff->setChild34Sc_(&target->mSubObj98->mScale);
                }
            }
            eff->setEffLockFg_(lock);
        }
    }
}

// Mode-0x12 battle command (event record +0x1C): every command first
// drops the 0x200 state bit, then runs its handler; each early exit
// returns to dispatchRequest's shared tail.

// Battle event command dispatcher (request mode 0x12): after the scenario
// token gate, dispatches on the ASCII command name in the event record
// (+0x1C) against the battle-command string literals. Each
// command drives a different mix of actor refresh (MapFx_ResolveOwner of
// findObjectById over field_3E5C), battle-manager notifications, arts
// queries and status-effect structs. Every exit shares one tail that
// replays the landing sound for battle state 4.
void cf::CfObjectImplPc::dispatchRequest(CActParamAnim* src, const CfMoveReqParam* reqParam)
{
    CfObjectImplMove::dispatchRequest(src, reqParam);
    if (src != mDriver->mTarget[0]) {
        return;
    }
    if (reqParam->field_A == CfMoveReqParam::CF_MOVE_REQUEST_MODE_PC_DISPATCH_COMMAND) {
        do {
            // Fired for every mode-0x12 event regardless of which command matches.
            cf::CfObjectActor* actor = mActor;
            actor->setStateBitFlag(0xFFFFFDFF);

            if (strcmp(reqParam->field_1C, "INPUT") == 0) {
                // Self-target guard: the embedded sub-object must not be player 0.
                if (mActor == cf::CfGameManager::getPlayer(0)) {
                    break;
                }
                // State machine must sit in states 7..9 and no cancel flags set.
                cf::CActorParam_UnkStruct1* res = mActor->CActorParam_getBattleStats();
                if ((s32)mActor->CActorParam_getBattleStats()->unk48 < 7) {
                    break;
                }
                if ((s32)mActor->CActorParam_getBattleStats()->unk48 > 9) {
                    break;
                }
                if ((res->mFlagsArray[0].flags & 0x62) != 0) {
                    break;
                }
                static_cast<cf::CtrlPc*>(mActor->CfObject_getCurrentTarget())->dispatchPadAction(5);
                break;
            }

            if (strcmp(reqParam->field_1C, "ENCO") == 0) {
                cf::CfObjectActor* res = MapFx_ResolveOwner(findObjectById((int)actor->trailer.unk00));
                if (res == 0) {
                    return;
                }
                if ((res->unk64 & 2) == 0) {
                    return;
                }
                if (res->CActorParam_getStatusCount() >= 2) {
                    break;
                }
                if (res->CActorParam_getStatusCount() == 0) {
                    res->CActorParam_initStatusCounter();
                } else {
                    res->CActorParam_resetTensionState(2);
                    s32 length = res->CActorParam_getTensionGauge()->getStageLength();
                    res->CActorParam_raiseTensionValue(length / 2);
                }
                cf::CBattleManager::getInstance()->func_800F3970(mActor, res, 6, 0);
                cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                       res->unk8C_3, 0x14);
                if (res->hasActorStatus(6) || res->hasActorStatus(9)) {
                    res->setAnimModeArgs(0x1b, 0, 6, 1);
                }
                if (mActor->CActorParam_getStatusTable() == 0) {
                    break;
                }
                s32 value;
                // Character 1 also hands the target statuses 0x5f and 0x58-0x5a.
                if (mActor->unk8C_3 == 1 && res->CActorParam_getStatusTable() != 0) {
                    f32 effF;
                    if (res->CActorParam_getStatusTable()->QuerySumFloat(0x2f, &value, &effF)) {
                        cf::CBattleStateEntry eff;
                        memset(&eff, 0, sizeof(eff));
                        eff.unk0C = 0x5f;
                        eff.unk10 = value;
                        eff.unk20 = effF;
                        eff.unk2E = 0x2e;
                        cf::CBattleManager::getInstance()->fireActorEvent918(res, &eff, 0x2e);
                        eff.unk0C = 0x58;
                        cf::CBattleManager::getInstance()->fireActorEvent918(res, &eff, 0);
                        eff.unk0C = 0x59;
                        cf::CBattleManager::getInstance()->fireActorEvent918(res, &eff, 0);
                        eff.unk0C = 0x5a;
                        cf::CBattleManager::getInstance()->fireActorEvent918(res, &eff, 0);
                    }
                }
                if (mActor->unk8C_3 == 0xb) {
                    res->CActorParam_setTensionPoints(100.0f);
                }
                if (mActor->CActorParam_getStatusTable()->GetSum(0x43, &value)) {
                    if (res->CActorParam_isBattleLocked() == 0) {
                        // Heal by a percentage of the maximum, scaled by the battle rate.
                        s32 amount = value * (res->CActorParam_getDamageScale() / 100.0f);
                        amount *= cf::CBattleManager::getInstance()->calcBattleDamage(0, res, 0);
                        res->CActorParam_addHp(amount);
                    }
                }
                if (mActor->CActorParam_getStatusTable()->GetSum(0x60, &value)) {
                    cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3, res->unk8C_3, value);
                }
                break;
            }

            if (strcmp(reqParam->field_1C, "AWAKE") == 0) {
                // Like +7 but drives the arts container with ids 9 / 0xb and
                // notifies with kind 7 (no duplicated call, no query ladder).
                cf::CfObjectActor* res = MapFx_ResolveOwner(findObjectById((int)actor->trailer.unk00));
                if (res == 0) {
                    return;
                }
                if ((res->unk64 & 2) == 0) {
                    return;
                }
                res->CfObjectActor_clearStatusPair();
                res->CBattleState_clearStatusId(9);
                res->CBattleState_clearStatusId(0xb);
                if (res->CActorParam_getStatusCount() == 0) {
                    res->CActorParam_initStatusCounter();
                } else {
                    cf::CBattleManager::getInstance()->func_800F3970(mActor, res, 7, 0);
                }
                cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                       res->unk8C_3, 0x14);
                break;
            }

            if (strcmp(reqParam->field_1C, "HELP") == 0) {
                // Same shape as +0xC minus the arts dispatch, slot 0x5AC.
                cf::CfObjectActor* res = MapFx_ResolveOwner(findObjectById((int)actor->trailer.unk00));
                if (res == 0) {
                    return;
                }
                if ((res->unk64 & 2) == 0) {
                    return;
                }
                res->CfObjectActor_flushStatusPair();
                if (res->CActorParam_getStatusCount() == 0) {
                    res->CActorParam_initStatusCounter();
                } else {
                    cf::CBattleManager::getInstance()->func_800F3970(mActor, res, 7, 0);
                }
                cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                       res->unk8C_3, 0x14);
                break;
            }

            if (strcmp(reqParam->field_1C, "REVIVE") == 0) {
                // Fixed-damage command: 100 HP scaled down by the 0x7a query,
                // pushed into the party gauge block at CBattleManager+0x194.
                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
                    return;
                }
                cf::CfObjectActor* res = MapFx_ResolveOwner(findObjectById((int)actor->trailer.unk00));
                if (res == 0) {
                    return;
                }
                if ((res->unk64 & 2) == 0) {
                    return;
                }
                if (!res->hasActorStatus(0x1c)) {
                    return;
                }
                res->setAnimModeArgs(0x2f, 1, -1, 1);
                s32 dmg = 100;
                if (mActor->CActorParam_getStatusTable() != 0) {
                    s32 o18;
                    if (mActor->CActorParam_getStatusTable()->GetSum(0x7a, &o18)) {
                        dmg = 100 - o18;
                    }
                }
                cf::CBattleManager::getInstance()->unk194.addClamped(-dmg);
                cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                       res->unk8C_3, 0x14);
                CCharVoiceMan_EnqueueGaugeResultVoice(mActor, res);
                SysWinLog_TickCounter23();
                break;
            }

            if (strcmp(reqParam->field_1C, "REVIVE_ME") == 0) {
                break;
            }

            if (strcmp(reqParam->field_1C, "REVIVE_END") == 0) {
                // Chain-gauge accumulation over all three players.
                if ((mActor->unk3374 & 0x02000000) != 0) {
                    return;
                }
                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
                    return;
                }
                f32 total = 0.15f;
                if (mActor->CBattleState_isStatusActive(0xc4)) {
                    cf::CBattleStateEntry* p = mActor->CBattleState_findStatusEntry(0xc4);
                    total = 0.01f * (f32)p->unk10 + total;
                }
                if (mActor->CActorParam_getStatusTable() != 0) {
                    for (s32 i = 0; i < 3; i++) {
                        cf::CfObjectActor* player = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
                        if (player != 0) {
                            s32 w49;
                            if (player->CActorParam_getStatusTable()->GetSum(0x49, &w49)) {
                                total += w49 / 100.0f;
                            }
                        }
                    }
                }
                mActor->CActorParam_addHp(total * mActor->CActorParam_getDamageScale());
                break;
            }

            if (strcmp(reqParam->field_1C, "FISHING") == 0) {
                // Summon command: resolve the summonable via RTTI, refresh its
                // gauge display, then pick a handler from the copied entry table
                // indexed by the current battle id.
                cf::CfObjectImplPc* dc = dynamic_cast<cf::CfObjectImplPc*>(
                    (cf::CfObjectImpl*)mActor->mSubObj38);
                if (dc == 0) {
                    return;
                }
                cf::CfObjectActor* obj = MapFx_ResolveOwner((u8*)findObjectById((int)dc->getField380()));
                if (obj == 0) {
                    break;
                }
                if (obj->CBattleState_isStatusActive(0x116) == 0) {
                    obj->CActorParam_addHp(-1.0f);
                }
                if (mActor->field_0x74 == 0) {
                    obj->CObjectParam_signalActionEnd(mActor->field_0x74);
                    obj->CActorParam_addHate(mActor, 10.0f,
                               0.0f, 0.0f);
                }
                if (cf::CBattleManager::getInstance()->listHasValue(obj) == 0) {
                    obj->setStateBitMask(0x100);
                }
                u32 tbl[9] = {0, 0x3D, 0x3D, 0x3D, 0x3D, 0x3D, 0x3D, 0x49, 0x43};
                if (mActor->unk8C_3 > 8) {
                    break;
                }
                cf::CfObjectMove* tgt = obj;
                bindIndexedEffect(tbl[mActor->unk8C_3], tgt);
                break;
            }
        } while (0);
    }
    // Shared tail: when the event targets the player's own battle object in
    // mode 0x12 with command +1 while battle state is 4, replay the landing
    // sound through the resolved actor info record.
    if (mActor != cf::CfGameManager::getPlayer(0)) {
        return;
    }
    if (reqParam->field_A != CfMoveReqParam::CF_MOVE_REQUEST_MODE_PC_DISPATCH_COMMAND) {
        return;
    }
    if (strcmp(reqParam->field_1C, "INPUT") != 0) {
        return;
    }
    if (mActor->unk8C_3 != 4) {
        return;
    }
    cf::CActorParam_UnkStruct1* res = mActor->CActorParam_getBattleStats();
    cf::CAttackParam* sub = res->unk50;
    cf::CtrlObjectParamArtsBlock* info = CtrlObjectParam_GetCharEntry(mActor->unk8C_3)->equip.getStats(5);
    if (info->field_1C != 0) {
        return;
    }
    if ((res->mFlagsArray[1].flags & 0x800) == 0) {
        return;
    }
    if ((s32)sub->unk76 >= 3) {
        return;
    }
    if ((res->mFlagsArray[0].flags & 0x62) != 0) {
        return;
    }
    CUICfManager_queueFactoryMenu(4, 1.0f);
}

// Player side of the move-state transition: queues state 0x1B instead when a
// chain-0x2F transition finds the 0x200000 bit set, keeps the two attached
// parts in step with the body, runs the shared driver, then does the
// player-only work of the new state.
void cf::CfObjectImplPc::driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extraParam)
{
    cf::CfObjectMove& move = *mActor;
    if (src != move.mTarget[0]) {
        return;
    }
    if (chainId == 0x2f) {
        if (move.checkStateFlags(0x200000) != 0) {
            mActor->setStateBitFlag(0x200000);
            mActor->setAnimModeArgs(0x1b, 0, 6, 1);
            return;
        }
    }

    // Read before the shared driver can change it; gates state 0x1E below.
    int flagged = mActor->hasActorStatus(0x1a);

    // Attached parts: same anim chain and slot as the body; a part in another
    // move state is moved over first.
    if (mActor->mTarget[1] != 0) {
        mActor->mTarget[1]->field4B4 = mActor->mTarget[0]->getAnimChain();
        startAnimSlot(mActor->mTarget[1], kind, 0, mActor->mTarget[0]->field4C8, 0);
        if (mActor->mTarget[1]->field374 != mActor->mTarget[0]->field374) {
            mActor->mTarget[1]->setAnimCount(mActor->mTarget[0]->field374);
            mActor->mTarget[1]->field4B4 = mActor->mTarget[0]->getAnimChain();
            startAnimSlot(mActor->mTarget[1], kind, 0, mActor->mTarget[0]->field4C8, 0);
        }
    }
    if (mActor->mTarget[2] != 0) {
        mActor->mTarget[2]->field4B4 = mActor->mTarget[0]->getAnimChain();
        startAnimSlot(mActor->mTarget[2], kind, 0, mActor->mTarget[0]->field4C8, 0);
        if (mActor->mTarget[2]->field374 != mActor->mTarget[0]->field374) {
            mActor->mTarget[2]->setAnimCount(mActor->mTarget[0]->field374);
            mActor->mTarget[2]->field4B4 = mActor->mTarget[0]->getAnimChain();
            startAnimSlot(mActor->mTarget[2], kind, 0, mActor->mTarget[0]->field4C8, 0);
        }
    }

    CfObjectImplMove::driveTransition(src, kind, arg2, chainId, extraParam);
    switch (kind) {
    case 1:
        // States 0xC-0xE of characters 2 and 5 last as long as their status.
        if (mActor->getMoveState() == 0xc) {
            switch (mActor->unk8C_3) {
            case 2:
                if (mActor->CBattleState_isStatusActive(0xeb) == 0) {
                    mActor->setAnimModeArgs(0x31, 0, -1, 1);
                }
                break;
            case 5:
                if (mActor->CBattleState_isStatusActive(0xef) == 0) {
                    mActor->setAnimModeArgs(0x31, 0, -1, 1);
                }
                break;
            }
        } else if (mActor->getMoveState() == 0xd) {
            switch (mActor->unk8C_3) {
            case 5:
                if (mActor->CBattleState_isStatusActive(0xf0) == 0) {
                    mActor->setAnimModeArgs(0x31, 0, -1, 1);
                }
                break;
            }
        } else if (mActor->getMoveState() == 0xe) {
            switch (mActor->unk8C_3) {
            case 5:
                if (mActor->CBattleState_isStatusActive(0xf1) == 0) {
                    mActor->setAnimModeArgs(0x31, 0, -1, 1);
                }
                break;
            }
        }
        break;
    case 27:
        mChainPick.reset();
        break;
    case 2:
    case 5:
    case 7:
    case 11:
    case 49:
        CfSoundMan_StopSlotByMode(0, 0x1bb, 0);
        break;
    case 17:
        cf::CfSoundMan::playActorSound(0, 0x1bb, 0, 0, 1.0f);
        break;
    case 6:
        if (mActor->mTarget[0] != 0 && (mActor->mTarget[0]->field4EC & 2) == 0) {
            mActor->dispatchItemLoad(4);
            CCharVoiceMan_EnqueuePcActionVoice(MapFx_ResolveOwner(mDriver));
        }
        break;
    case 29:
        cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0x14, 0);
        break;
    case 30:
        // Unless status 0x1A was set: tension stage 4 falls to the middle of
        // stage 3, stage 1 to 0; any other stage notifies 0x13.
        if (flagged == 0) {
            if (mActor->CActorParam_getStatusCount() == 4) {
                mActor->CActorParam_resetTensionState(3);
                s32 length = mActor->CActorParam_getTensionGauge()->getStageLength();
                mActor->CActorParam_raiseTensionValue(length / 2);
            } else if (mActor->CActorParam_getStatusCount() == 1) {
                mActor->CActorParam_resetTensionState(0);
            } else {
                cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0x13, 0);
            }
        }
        break;
    }
}

// Battle-actor scan: raises/clears the battle flags, enumerates actors into a
// scoped list notifying each via vtable 0x2C4, then syncs the battle object's
// action target id (vtable 0x4C/0x50 on the +0x3E9C sub-object) against the
// enumerated list or the player's current target. Early exits skip the tail
// (ObjPc_BattleStartEffects_891C + vtable 0x80); retail relies on leftover registers for the
// "return" value, hence void.
void cf::CfObjectImplPc::sweepReposition()
{
    mActor->CActorState::unk4->clearStateFlags8(0x400000);
    mActor->CActorState::unk4->clearStateFlags8(0x800000);
    u32 listId;
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x80000002, 0);
        ml::CVec3* startPos = dispatchObjectFunc23();
        holder.get()->sortEntriesByDistance(startPos);
        // Unrotated in retail (init; b cond; body; incr; cond) - kept as a plain
        // while since MWCC emits identical bytes either way.
        u32 i = 0;
        while (i < holder.get()->mObjList.mCount) {
            cf::CfObjectActor* obj = MapFx_ResolveOwner(
                holder.get()->getObjectAt(i));
            mActor->CActorParam_addHate(obj, 0.0f, 0.0f, 0.0f);
            i++;
        }
        listId = holder.get()->findFirstCleanObjectId();
    }
    if (mActor->CObjectParam_getSelfObjectId() == 0) {
        mActor->CObjectParam_signalActionEnd(listId);
        if (mActor->CObjectParam_getSelfObjectId() == 0) {
            cf::CfObjectActor* pobj = MapFx_ResolveOwner(
                (u8*)findObjectById((int)getCfObjectPc(cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId()));
            if (pobj == 0 || pobj->hasActorStatus(0x100000) == 0) {
                return;
            }
            mActor->CObjectParam_signalActionEnd(pobj->field_0x74);
            mActor->CActorParam_addHate(pobj, 0.0f, 0.0f, 0.0f);
        }
    }
    battleStartEffects();
    resolveActorRef();
}

// Statuses the player starts a battle with, once per battle (status 0x80000000
// marks it done). Arts 0xae-0xb0 come first, then the equipment effects of the
// status table: one group rolls its chance against mtRand(100), the other is
// certain but needs a target three or more levels above the player.
void cf::CfObjectImplPc::battleStartEffects()
{
    if (mActor->hasActorStatus(0x80000000)) {
        return;
    }
    mActor->dispatchItemLoad(0x80000000);

    // The current target, or else the selector's pick.
    cf::CfObjectActor* target = MapFx_ResolveOwner(findObjectById(mActor->CObjectParam_getSelfObjectId()));
    if (target == 0) {
        target = MapFx_ResolveOwner(findObjectById(Selector_GetInstance()->mPrimary.mResult));
    }
    if (target == 0) {
        return;
    }

    if (mActor->CBattleState_isStatusActive(0xae)) {
        cf::CBattleStateEntry* entry = mActor->CBattleState_findStatusEntry(0xae);
        mActor->CActorParam_accumulateTension(entry->unk10);
    }
    cf::CBattleStateEntry eff;
    if (mActor->CBattleState_isStatusActive(0xaf)) {
        cf::CBattleStateEntry* entry = mActor->CBattleState_findStatusEntry(0xaf);
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* player = mActor;
        eff.unk00 = player->field_0x74;
        eff.unk0C = 0x44;
        eff.unk10 = entry->unk10;
        eff.unk20 = 30.0f;
        eff.unk08 = 0x8000;
        cf::CBattleManager::getInstance()->func_800EC918(player, player, &eff, 0);
    }
    if (mActor->CBattleState_isStatusActive(0xb0)) {
        cf::CBattleStateEntry* entry = mActor->CBattleState_findStatusEntry(0xb0);
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* player = mActor;
        eff.unk00 = player->field_0x74;
        eff.unk0C = 0x45;
        eff.unk10 = entry->unk10;
        eff.unk20 = 30.0f;
        eff.unk08 = 0x8000;
        cf::CBattleManager::getInstance()->func_800EC918(player, player, &eff, 0);
    }
    if (mActor->CActorParam_getStatusTable() == 0) {
        return;
    }

    if (mActor->CActorParam_getStatusTable()->TestBit(6)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(6);
        if (value) {
            s32 chance = mActor->CActorParam_getStatusTable()->MaxValueC(6);
            if (chance) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(6);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x58;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 6);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0xe)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0xe);
        if (value) {
            s32 chance = mActor->CActorParam_getStatusTable()->MaxValueC(0xe);
            if (chance) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0xe);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5b;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0xe);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x12)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x12);
        if (value) {
            s32 chance = mActor->CActorParam_getStatusTable()->MaxValueC(0x12);
            if (chance) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x12);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5a;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x12);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x17)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x17);
        if (value) {
            s32 chance = mActor->CActorParam_getStatusTable()->MaxValueC(0x17);
            if (chance) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x17);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5d;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x17);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x1c)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x1c);
        if (value) {
            s32 chance = mActor->CActorParam_getStatusTable()->MaxValueC(0x1c);
            if (chance) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x1c);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5e;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x1c);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x26)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x26);
        if (value) {
            s32 chance = mActor->CActorParam_getStatusTable()->MaxValueC(0x26);
            if (chance) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x26);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5f;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x26);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x31)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x31);
        if (value) {
            s32 chance = mActor->CActorParam_getStatusTable()->MaxValueC(0x31);
            if (chance) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x31);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 2;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x31);
                }
            }
        }
    }

    if (mActor->CfObjectActor_sharesMoveFlags(target)) {
        return;
    }
    s32 targetLevel = target->CActorParam_getActorLevel();
    s32 level = mActor->CActorParam_getActorLevel();
    if (targetLevel - level < 3) {
        return;
    }

    if (mActor->CActorParam_getStatusTable()->TestBit(7)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(7);
        if (value) {
            if (mActor->CActorParam_getStatusTable()->MaxValueC(7)) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(7);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x58;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 7);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0xf)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0xf);
        if (value) {
            if (mActor->CActorParam_getStatusTable()->MaxValueC(0xf)) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0xf);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5b;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0xf);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x19)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x19);
        if (value) {
            if (mActor->CActorParam_getStatusTable()->MaxValueC(0x19)) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x19);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5d;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x19);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x9b)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x9b);
        if (value) {
            if (mActor->CActorParam_getStatusTable()->MaxValueC(0x9b)) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x9b);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x59;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x9b);
                }
            }
        }
    }
    if (mActor->CActorParam_getStatusTable()->TestBit(0x2e)) {
        s32 value = mActor->CActorParam_getStatusTable()->SumValues(0x2e);
        if (value) {
            if (mActor->CActorParam_getStatusTable()->MaxValueC(0x2e)) {
                f32 time = mActor->CActorParam_getStatusTable()->MaxValue10(0x2e);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.unk10 = value;
                    eff.unk20 = time;
                    eff.unk0C = 0x5f;
                    eff.unk2E = 0x2e;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0x2e);
                    eff.unk0C = 0x58;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0);
                    eff.unk0C = 0x59;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0);
                    eff.unk0C = 0x5a;
                    cf::CBattleManager::getInstance()->fireActorEvent918(mActor, &eff, 0);
                }
            }
        }
    }
}

// Player battle-start reset: dispatches arts command 0xEA through the +0x08
// container, syncs the action target from v2A4, then clears per-battle state
// (0x3E98 / 0x3380 flags / 0x3590-94), resets the +0x3E9C sub-object's
// target, and replays the landing scale when the state machine is idle.
void cf::CfObjectImplPc::resetStateDriver()
{
    if (mActor->CBattleState_isStatusActive(0xea) != 0) {
        mActor->CBattleState_clearStatusId(0xea);
    }
    if ((mActor->CActorParam_getStatsEntry(0))->unk50 != 0) {
        if ((mActor->CActorParam_getStatsEntry(0))->unk50->unk48 != 0) {
            // Named local forces retail's mr-copy of the fresh query result.
            cf::CActorParam_UnkStruct1* res = mActor->CActorParam_getStatsEntry(0);
            gatePresent(res->unk50->unk48);
        }
    }
    if (((mActor->CActorParam_getStatsEntry(0))->mFlagsArray[1].flags & 0x400) != 0) {
        // Target vanished while the retry flag is set: re-dispatch its id.
        if (mActor->CActorParam_getStatsSlot() == 0) {
            cf::CActorParam_UnkStruct1* res = mActor->CActorParam_getStatsEntry(0);
            CfObjectImplMove::gateEventCmd(res->unk50->unk48);
        }
    }
    mActor->CBattleState_clearStatusId(0xf);
    mActor->CBattleState_clearEntriesByMask(0x100);
    // Retail loads lis r4, 0x40 / 0x80 -> flag words 0x400000 / 0x800000.
    mActor->CActorState::unk4->clearStateFlags8(0x400000);
    mActor->CActorState::unk4->clearStateFlags8(0x800000);
    mActor->CObjectParam_signalActionEnd(0);

    // Zero held in a local: retail keeps it in r30 across the three stores.
    s32 cleared = 0;
    s32 enable = 1;
    mActor->unkB18 = cleared;
    mActor->ring.unk4 &= 0xFFEF;
    cf::CAIAction* blk = &static_cast<cf::CAIAction&>(*mActor);
    blk->unkAFC = enable;
    blk->ring.unk0 = enable;
    blk->clearTrailer();
    // One reload for both stores (retail shares the field_18 load here).
    cf::CAIAction& blk2 = *mActor;
    blk2.ring.queue.mSize = cleared;
    blk2.ring.queue.mFront = cleared;
    mActor->CActorParam_reinitBattleStats();
    if (mActor->unk8C_3 == 7) {
        dropPendingFx(0);
    }
    if (mActor->CActorParam_isBattleLocked() == 0) {
        // Landing/state change: rescale via the table entry selected by the
        // s16 offset, converted through MWCC's uint->double path.
        if (mActor->CActorParam_getStatusCount() == 4) {
            mActor->CActorParam_resetTensionState(3);
            mActor->CActorParam_raiseTensionValue(mActor->CActorParam_getTensionGauge()->getStageLength());
        } else if (mActor->CActorParam_getStatusCount() == 0) {
            mActor->CActorParam_resetTensionState(1);
            mActor->CActorParam_raiseTensionValue(mActor->CActorParam_getTensionGauge()->getStageLength());
        }
    }
}

// Event dispatch (ObjPc_EventDispatch_9A20): gate on the event id, run the arts-command
// path for ids 0xEA/0xF0/0x10A, then chain-gauge handling and the +0x290
// notification pipeline.
// Field accesses are deliberately not cached (no local id/obj copies): retail
// holds self in r30 and evt in r31 and reloads field_18 / field_0C per use.
void cf::CfObjectImplPc::dispatchStart(const cf::CBattleStateEntry* param)
{
    // Flat short-circuit form reproduces retail's single beq-skip of the
    // whole gate block: the +0x2E word is a 0 = run gate (retail branches to
    // the body when it is zero).
    if (isBattleEventKind1(param->unk0C) != 0 && (param->unk2E == 0 || (param->unk30 & 2) != 0)) {
            cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0x15, 0);
    }
    switch (param->unk0C) {
    case 0x10a:
        // slot 0x204: (id, 0, 0x61, 0, 0)
        mActor->CfObjectMove_attachEffectSlot(0x1a, 0, 0x61, 0, 0);
        break;
    }
    switch (param->unk0C) {
    case 0xea:
        mActor->relaySubB0Slot54(0x66, 0, 0, 1.0f, 30.0f);
        break;
    case 0xf0:
        mActor->relaySubB0Slot54(0x66, 0, 0, 1.0f, 30.0f);
        break;
    case 0x10a:
        mActor->relaySubB0Slot54(0x66, 0, 0, 1.0f, 30.0f);
        break;
    }
    if (cf::CBattleManager::getInstance()->mChain.HasMemberEntry(mActor) == 0) {
        switch (param->unk0C) {
        case 9:
        case 0xB:
        case 0xF:
        case 0x10:
            if (mActor->CActorParam_getStatusCount() == 4) {
                mActor->CActorParam_resetTensionState(3);
                s32 length = mActor->CActorParam_getTensionGauge()->getStageLength();
                mActor->CActorParam_raiseTensionValue(length / 2);
            } else if (mActor->CActorParam_getStatusCount() == 1) {
                mActor->CActorParam_resetTensionState(0);
            } else {
                cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0x11, 0);
            }
            break;
        }
    }
    // Chain-gauge accounting is independent of the chain-membership test:
    // retail's skip for "already in chain" lands on this block, not past it.
    s32 gauge;
    if (mActor->CActorParam_getStatusTable() != 0 && mActor->CActorParam_getStatusTable()->GetSum(0x63, &gauge) != 0 &&
        isBattleEventKind3(param->unk0C)) {
        cf::CBattleManager::getInstance()->unk194.addClamped(gauge);
    }
    CfObjectImplMove::dispatchStart(param);
}

// Arts-command event dispatch (called with the battle object's +0x3F60 gate
// live): forwards the command id to vtable 0x94, runs per-id handling on the
// battle object / its +0x3E9C sub-object, then refreshes the 0x66 entry for
// ids 0xEA/0xF0/0x10A and chains to CfObjectImplMove::dispatchEvent.
void cf::CfObjectImplPc::dispatchEvent(const cf::CBattleStateEntry* param)
{
    if (mActor->mTarget[0] == 0) {
        return;
    }
    gateEventCmd(param->unk0C);
    switch (param->unk0C) {
    case 0xea:
        // Battle start: clear the idle flag word via vtable 0x27C.
        if (mActor->unk8C_3 == 1) {
            cf::CArtsSet* set = mActor->CActorParam_getArtsSet();
            set->unk0 = 0;
        }
        break;
    case 0xeb: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.unk8C_3 == 2 && sub.mTarget[0]->field374 != 0xb) {
            sub.setAnimModeArgs(0x31, 0, -1, 1);
        }
        break;
    }
    case 0xef: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.unk8C_3 == 5) {
            s32 state = sub.mTarget[0]->field374;
            if (state != 0xb) {
                if (state == 0xc) {
                    sub.setAnimModeArgs(0x31, 0, -1, 1);
                } else {
                    sub.mTarget[0]->setAnimCount(0xb);
                }
            }
        }
        break;
    }
    case 0xf0: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.unk8C_3 == 5 && sub.mTarget[0]->field374 != 0xb) {
            sub.setAnimModeArgs(0x31, 0, -1, 1);
            CCharVoiceMan_EnqueuePcStateVoice(mActor);
        }
        break;
    }
    case 0xf1: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.unk8C_3 == 5 && sub.mTarget[0]->field374 != 0xb) {
            sub.setAnimModeArgs(0x31, 0, -1, 1);
        }
        break;
    }
    case 0xf8:
        if (mActor->CActorParam_isBattleLocked() == 0) {
            mActor->setAnimModeArgs(0x2f, 0, -1, 1);
            // Re-dispatch a synthetic 0x93 event (float payload swapped)
            // into the battle manager.
            cf::CBattleStateEntry copy = *param;
            copy.unk0C = 0x93;
            copy.unk20 = 15.0f;
            cf::CBattleManager::getInstance()->runBattleEvent(mActor, &copy, 0);
            // Skip when any actor holds a chain entry.
            if (cf::CBattleManager::getInstance()->mActorList3.size() == 0) {
                cf::CfObjectMove* mover = mActor;
                if (cf::CfGameManager::getPlayer(0) == mover) {
                    mActor->setStateBitMask(0x200);
                }
            }
        }
        break;
    case 0x10a:
        mActor->CActorParam_addArtsGauge(-10.0f);
        break;
    }
    switch (param->unk0C) {
    case 0xea:
        CfObjectMove_relaySubB0Slot58(&static_cast<cf::CfObjectMove&>(*mActor), 0x66, 0);
        break;
    case 0xf0:
        CfObjectMove_relaySubB0Slot58(&static_cast<cf::CfObjectMove&>(*mActor), 0x66, 0);
        break;
    case 0x10a:
        CfObjectMove_relaySubB0Slot58(&static_cast<cf::CfObjectMove&>(*mActor), 0x66, 0);
        break;
    }
    CfObjectImplMove::dispatchEvent(param);
}

// Arts command dispatch: promotes id 0xCF to 0xD0 while the battle object's
// +0x3374 bit-0x8000 flag is set, then asks isBattleStatusActive whether the arts
// container holds the id; when missing, bounces to the object's vtable[0x94].
void cf::CfObjectImplPc::gatePresent(u32 param)
{
    if (param == 0xcf && (mActor->unk3374 & 0x8000) != 0) {
        param = 0xd0;
    }
    if (mActor->CBattleState_isStatusActive((int)param) == 0) {
        gateEventCmd(param);
    }
}

// Arts command dispatch (jump table): when the 0x04000000 battle flag is clear,
// map the command ids 0xEA..0x10C onto action ids sent to the battle object's
// +0x3E9C sub-object (vtable 0x20C), then forward the args to gateEventCmd__Q22cf16CfObjectImplMoveFUl.
void cf::CfObjectImplPc::gateEventCmd(u32 param)
{
    // Retail loads lis r3, 0x400 -> the flag word passed is 0x04000000.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) {
        return;
    }
    switch (param) {
    case 0xee:
        mActor->CfObjectMove_transferSlotBits(0x15);
        break;
    case 0xed:
    case 0xf2:
    case 0xf3:
    case 0xf9:
    case 0xfa:
    case 0xfb:
    case 0xfc:
    case 0xfd:
    case 0xfe:
    case 0x100:
    case 0x101:
    case 0x102:
    case 0x106:
    case 0x10b:
    case 0x10c:
        mActor->CfObjectMove_transferSlotBits(0x16);
        break;
    case 0xf4:
        mActor->CfObjectMove_transferSlotBits(0x18);
        break;
    case 0xf5:
        mActor->CfObjectMove_transferSlotBits(0x17);
        break;
    case 0xef:
    case 0xf0:
    case 0xf1:
        mActor->CfObjectMove_transferSlotBits(0x19);
        break;
    case 0xf6:
    case 0x109:
    case 0x10a:
        mActor->CfObjectMove_transferSlotBits(0x1a);
        break;
    case 0xf7:
        mActor->CfObjectMove_transferSlotBits(0x1b);
        break;
    case 0xf8:
        mActor->CfObjectMove_transferSlotBits(0x16);
        break;
    case 0xea:
        mActor->CfObjectMove_transferSlotBits(0x27);
        break;
    }
    CfObjectImplMove::gateEventCmd(param);
}

void cf::CfObjectImplPc::syncBattleRoster(u32 id)
{
    cf::CfObjectActor* actor = mActor;
    if (actor->unkB18 != 0 && id != 0) {
        actor->unkB18 = id;
    }
    CfObjectImplMove::syncBattleRoster(id);
}

// Battle-actor recount: clears the +0x37C count, recounts actors whose
// +0x3E9C sub-object's action target (vtable 0x4C) matches the battle
// object's +0x3F10 id, and when the count grew, cancels/refreshes the
// actor's actions (vtable 0x210 / 0x208 / 0x204) and plays a sound if
// nothing was active. Returns 1 when the count grew, else 0.
int cf::CfObjectImplPc::battleActorRecount()
{
    u32 targetId;
    u32 v = 0;
    u32 prev = mField37C;
    u32 i;
    mField37C = 0;
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x80000000, 0x800);
    for (i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* obj = MapFx_ResolveOwner(
            holder.get()->getObjectAt(i));
        targetId = mActor->field_0x74;
        u32 res = obj->CObjectParam_getSelfObjectId();
        if (res == targetId) {
            mField37C++;
        }
    }
    if (mField37C > prev) {
        v = mActor->CfObjectMove_isEffectSlotUsed(0x11);
        mActor->CfObjectMove_setEffectSlotBit(0x11);
        mActor->CfObjectMove_attachEffectSlot(0x11, 0, -1, 0, 0);
        if (v == 0) {
            cf::CfSoundMan::playActorSound(0, 0x5c, 0, 0, 1.0f);
        }
        return 1;
    }
    if (mField37C == 0) {
        mActor->CfObjectMove_setEffectSlotBit(0x11);
    }
    return 0;
}

// Tail-calls the +0x378 sub-object's vtable[0x0C] when the sub-object
// exists, forwarding args 1, 3, 4, 5 (arg 2 is not forwarded).
void cf::CfObjectImplPc::forwardVf0C(int a, u32 b, int c, u16 d, u8 e)
{
    if (mField378 != 0) {
        mField378->createEffect(a, c, d, e);
    }
}

// Per-frame player update: runs startDispatch__Q22cf16CfObjectImplMoveFv, raises the battle object's
// +0x3F60 flag bit 0x400000, and while the +0x14 object is in state 8 past
// scenario 0x167, notifies the +0x98 sub-object with the string at +0x3B.
void cf::CfObjectImplPc::startDispatch()
{
    CfObjectImplMove::startDispatch();
    mActor->mTarget[0]->field0C.set(0x400000);
    if (mDriver->unk8C_3 == 8) {
        if (cf::CfGameManager::getQueuedFileEventCount() >= 0x167) {
            mDriver->mSubObj98->vfunc28("core", 0);
        }
    }
}
