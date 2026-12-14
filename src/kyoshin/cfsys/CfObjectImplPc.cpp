// Auto-scaffolded catalog TU for kyoshin/cfsys/CfObjectImplPc
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cfsys/CfObjectImplPc.hpp"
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

// .sdata2 0x40: battle float/double pool in retail order. Elv-style struct so
// MWCC cannot reorder by first use; the explicit pad word mirrors retail +0xC.
// (lbl_eu_80666BD8 owns the int->double bias; u32->double conversions still
// pool an anon duplicate after this struct -> drop_data_tail 0x40 in UNIT_RULES.)
struct Sdata2_ImplPc {
    float f_BC8;   // 1.0
    float f_BCC;   // 0.0
    float f_BD0;   // 0.01
    u32 pad_BD4;
    double d_BD8;  // 2^52 (int->double bias)
    double d_BE0;  // 2^52 + 2^31 (unsigned bias)
    float f_BE8;   // 100.0
    float f_BEC;   // 0.15
    float f_BF0;   // -1.0
    float f_BF4;   // 10.0
    float f_BF8;   // 30.0
    float f_BFC;   // 15.0
    float f_C00;   // -10.0
    float f_C04;   // trailing 0.0 pad
};
__declspec(section ".sdata2") __attribute__((aligned(8))) __attribute__((used)) const Sdata2_ImplPc sdata2_ImplPc = {
    1.0f, 0.0f, 0.01f, 0, 4503599627370496.0, 4503601774854144.0,
    100.0f, 0.15f, -1.0f, 10.0f, 30.0f, 15.0f, -10.0f, 0.0f
};

// 0xE4 and feeds its result + sub-fields into CharEffInit, binds the +0x28
// holder to the battle object's +0x3E9C sub-object, and when the +0x70 token
// formats with entry id 7, allocates + constructs a CPcEffect07 whose +4
// pointer becomes field_378. Finally resets the battle object's idle flag
// word (vtable 0x27C result) and notifies the +0x3E9C sub-object (vtable
// 0x20C) when the battle id at +0x3F28 is 1.
void cf::CfObjectImplPc::initFields()
{
    CfObjectImplMove::initFields();
    CharEffInit(getCharEffect(), mDriver, (u8*)mActor);
    attachOwner(&mVoice, static_cast<cf::CfObjectMove*>(mActor));
    u32 out14;
    u32 out10;
    u32 outC;
    u32 out8;
    Tok_Unpack(mDriver->mTarget70, &out14, &out10, &outC, &out8);
    if (out10 == 7) {
        u8* mem = (u8*)mtl::MemManager::allocate(0x64, CfRes_getHeapHandle());
        if (mem != 0) {
            cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(mDriver);
            mem = __ct__cf_CPcEffect07(mem, (u8*)actor);
        }
        if (mem != 0) {
            mem = (u8*)mem + 4;
        }
        mField378 = (cf::CfObjectImplPcSub*)mem;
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
        if (mField378 != 0) {
            mField378->vf08(1);
        }
        mField378 = 0;
    }
    CfObjectImplMove::resetFull();
}

// Second-call-site hack removed: __declspec(noinline) on ObjPc_BattleStartEffects_891C
// keeps the retail out-of-line `bl`.

// Result of CBattleMan_FetchVisionObj: two id words compared against the battle
// object's own id (+0x3F10).
struct CfObjectImplPcEA444 {
    u32 field_00;
    u32 field_04;
};

// 0x20-byte status-effect record built on the stack for aiRingPrepend.
struct CfObjectImplPcRec90 {
    u8 _pad00[0x06];
    u8 field_06;
    u8 _pad07[0x0D - 0x07];
    u8 field_0D;
    u16 field_10;
    u16 field_12;
    f32 field_14;
    u8 _pad18[0x20 - 0x18];
};

// Retail never caches field_18 across calls: every access reloads it
// (lwz 0x18(r30)). Textually expand every reference so MWCC allocates a
// fresh reload per use.

// Battle-state change driver: dispatches on the battle id (+0x3F28), fires
// arts commands through the +0x08 container, replays missing per-battle
// setup effects from a copied handler table, then runs the big flag ladder
// (0x1c/0x1d/0x1a/0x19/0x4000000) selecting between the landing-reset and
// raise paths, and finally recounts via ObjPc_BattleActorRecount_A294.
void cf::CfObjectImplPc::onBattleChange()
{
    CfObjectImplMove::onBattleChange();
    // Retail reads the battle id once and dispatches with an unsigned
    // equality chain (cmplwi), not a jump table.
    u16 mode = mActor->unk8C_3;
    if (mode == 1) {
        // Battle start: replay arts 0xea while the state word (slot 0x160)
        // is still below the idle threshold.
        if (mActor->CBattleState_isStatusActive(0xea)) {
            if (mActor->CActorParam_UnkVirtualFunc51() < 1.0f) {
                mActor->CBattleState_clearStatusId(0xea);
            }
        }
        goto L_tail;
    } else if (mode == 2) {
        // Solo battle: exactly one actor in the +0x28 list, none queued at
        // +0x48, then replay arts 0xeb.
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        cf::CfBattleChainNode* head = (cf::CfBattleChainNode*)&bm->mActorList2.mStartNodePtr;
        cf::CfBattleChainNode* p = head->mNext;
        int n = 0;
        while (p != head) {
            p = p->mNext;
            n++;
        }
        if (n != 1) {
            goto L_tail;
        }
        head = (cf::CfBattleChainNode*)&bm->mActorList3.mStartNodePtr;
        p = head->mNext;
        n = 0;
        while (p != head) {
            p = p->mNext;
            n++;
        }
        if (n != 0) {
            goto L_tail;
        }
        if (mActor->CBattleState_isStatusActive(0xeb)) {
            mActor->CBattleState_clearStatusId(0xeb);
        }
        goto L_tail;
    } else if (mode == 5) {
        // Multi battle: once the state word passes the threshold, register
        // the arts-0xf1 status record, gate the lists, replay arts 0xef,
        // then run the shared setup-effect table below.
        if (mActor->CActorParam_UnkVirtualFunc51() >= 1.0f) {
            if (mActor->CBattleState_isStatusActive(0xf1) == 0) {
                u32 id = *mActor->CActorState::unk4->getStateData();
                if (testActorStatus(mActor, &id, 6) != 0) {
                    CfObjectImplPcRec90 rec;
                    memset((u8*)&rec + 4, 0, 0xe);
                    memset(&rec, 0, sizeof(rec));
                    rec.field_06 = 6;
                    rec.field_0D = 6;
                    rec.field_10 = 0;
                    rec.field_12 = 0;
                    rec.field_14 = 0.0f;
                    aiRingPrepend(&static_cast<cf::CAIAction&>(*mActor), &rec);
                }
            }
        }
        {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            cf::CfBattleChainNode* head = (cf::CfBattleChainNode*)&bm->mActorList2.mStartNodePtr;
            cf::CfBattleChainNode* p = head->mNext;
            int n = 0;
            while (p != head) {
                p = p->mNext;
                n++;
            }
            if (n != 1) {
                goto L_tail;
            }
            head = (cf::CfBattleChainNode*)&bm->mActorList3.mStartNodePtr;
            p = head->mNext;
            n = 0;
            while (p != head) {
                p = p->mNext;
                n++;
            }
            if (n != 0) {
                goto L_tail;
            }
        }
        if (mActor->CBattleState_isStatusActive(0xef)) {
            mActor->CBattleState_clearStatusId(0xef);
        }
        goto L_table;
    } else if (mode == 7) {
        // Duel vs queue: when flag 6 is live and arts 0x10a is absent,
        // forward the arts container's pending flag and notify the manager;
        // otherwise only when the state word is still low does a present
        // 0x10a entry get reported.
        if (mActor->CActorParam_UnkVirtualFunc51() >= 1.0f) {
            u32 id = *mActor->CActorState::unk4->getStateData();
            if (testActorStatus(mActor, &id, 6) != 0 &&
                mActor->CBattleState_isStatusActive(0x10a) == 0) {
                if (mActor->unk1528 != 0) {
                    mActor->CBattleState_clearStatusId(mActor->unk1528);
                }
                cf::CBattleManager::getInstance()->clearEventNotify((u32)mActor, (u16)0x10a);
                goto L_table;
            }
        }
        if (mActor->CActorParam_UnkVirtualFunc51() < 1.0f) {
            if (mActor->CBattleState_isStatusActive(0x10a)) {
                cf::CBattleManager::getInstance()->clearActorStatus(mActor, (void*)0x10a);
            }
        }
        goto L_table;
    }

L_table:
{
    // Per-battle setup effects: copy the six handler ids, count how many of
    // the three player slots requested each one, and fire whatever nobody
    // requested through the arts container check.
    u32 ids[6] = {0x125, 0x126, 0x127, 0x128, 0x129, 0x12A};
    int counts[6] = {0, 0, 0, 0, 0, 0};
    for (u32 i = 0; i < 3; i++) {
        int v = getSlotEffectId(i);
        if (v == 6) {
            counts[0]++;
        } else if (v == 4) {
            counts[1]++;
        } else if (v == 7) {
            counts[2]++;
        } else if (v == 8) {
            counts[3]++;
        } else if (v == 9) {
            counts[4]++;
        } else if (v == 5) {
            counts[5]++;
        }
    }
    for (u32 j = 0; j < 6; j++) {
        if (counts[j] == 0) {
            if (mActor->CBattleState_isStatusActive((int)ids[j])) {
                cf::CBattleManager::getInstance()->clearActorStatus(mActor, (void*)ids[j]);
            }
        }
    }
}
L_tail:
    if (mActor->CActorParam_getDamageScale() == 0.0f) {
        goto L_end;
    }
    {
        u32 f1c = *mActor->CActorState::unk4->getStateData();
        if (testActorStatus(mActor, &f1c, 0x1c)) {
            mActor->CActorParam_UnkVirtualFunc104();
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) == 0) {
                if (findObjB48ById(0x9c5)) {
                    CfEnumListHolder h58;
                    h58.get()->startEnumObjects(0x20, 0x800);
                    if (h58.get()->mObjList.mCount != 0) {
                    } else {
                        // No other actors queued: drop every player into the
                        // battle-start state.
                        func_80084654__Q22cf13CfGameManagerFv(0);
                        for (u32 i = 0; i < 3; i++) {
                            cf::CfObjectActor* pl =
                                MapFx_ResolveOwner(
                                    (u8*)cf::CfGameManager::getPlayer(i));
                            if (pl != 0) {
                                u32 pid = *pl->CActorState::unk4->getStateData();
                                if (testActorStatus(pl, &pid, 0x1c) == 0) {
                                    pl->setAnimModeArgs(5, 0, -1, 1);
                                }
                            }
                        }
                        goto L_end;
                    }
                }
            }
            // Shared gates: no queued actors, embedded sub-object is not
            // player 0's, and the paired object reports a live target.
            {
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                cf::CfBattleChainNode* head = (cf::CfBattleChainNode*)&bm->mActorList3.mStartNodePtr;
                cf::CfBattleChainNode* p = head->mNext;
                int n = 0;
                while (p != head) {
                    p = p->mNext;
                    n++;
                }
                if (n != 0) {
                    goto L_end;
                }
            }
            cf::CfObjectMove* me = mActor;
            if ((void*)me == (void*)cf::CfGameManager::getPlayer(0)) {
                goto L_end;
            }
            if (mActor->mTarget[0] == 0) {
                goto L_end;
            }
            if (mActor->mTarget[0]->calcAnimBlendWeight(0) == 0) {
                goto L_end;
            }
            cf::CfObjectActor* act = MapFx_ResolveOwner((u8*)cf::CfGameManager::getPlayer(0));
            u32 aid = *act->CActorState::unk4->getStateData();
            if (testActorStatus(act, &aid, 0x802) == 0) {
                u32 aid2 = *act->CActorState::unk4->getStateData();
                if (testActorStatus(act, &aid2, 0x1d) == 0) {
                    goto L_end;
                }
            }
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) {
                goto L_end;
            }
            if (cf::CfGameManager::isGlobalCamFlagSet(0x02000000)) {
                goto L_end;
            }
            {
                CfEnumListHolder h50;
                h50.get()->startEnumObjects(0x20, 0x1000);
                if (h50.get()->mObjList.mCount != 0) {
                    mActor->CActorParam_addHp(1.0f);
                    mActor->CActorParam_initStatusCounter();
                    mActor->setAnimModeArgs(0x2f, 1, -1, 1);
                    mActor->setStateBitMask(0x200);
                }
            }
            goto L_end;
        }
        // 0x1c clear path: four more flags must pass before either the
        // raise or the reset branch runs.
        if (!(mActor->CActorParam_getHp() <= 0.0f)) {
            goto L_end;
        }
        u32 a = *mActor->CActorState::unk4->getStateData();
        if (testActorStatus(mActor, &a, 0x1c) == 0) {
            goto L_end;
        }
        u32 b = *mActor->CActorState::unk4->getStateData();
        if (testActorStatus(mActor, &b, 0x1d) == 0) {
            goto L_end;
        }
        u32 c = *mActor->CActorState::unk4->getStateData();
        if (testActorStatus(mActor, &c, 0x1a) == 0) {
            goto L_end;
        }
        u32 d = *mActor->CActorState::unk4->getStateData();
        if (testActorStatus(mActor, &d, 0x19) == 0) {
            goto L_end;
        }
        u32 e = *mActor->CActorState::unk4->getStateData();
        if (testActorStatus(mActor, &e, 0x04000000) == 0) {
            // Raise: push the battle-start state; when nothing is paired,
            // also arm the 0x1c flag for next time.
            mActor->setAnimModeArgs(5, 0, -1, 1);
            if (mActor->mTarget[0] == 0) {
                dispatchItemLoad(mActor, 0x1c);
            }
            return;
        }
        dispatchItemLoad(mActor, 0x04000000);
        {
            cf::CActorParamStatusTable* q = mActor->CActorParam_getStatusTable();
            if (q != 0) {
                q = mActor->CActorParam_getStatusTable();
                if (q != 0) {
                    if (Counter_TestBit(q, 0x65) == 0) {
                        mActor->CActorParam_resetTensionState(0);
                    }
                }
            }
        }
        {
            // Landing reset: enumerate actors, replay each idler's landing
            // scale, then rebase the chain gauge from the 0x48 query rate.
            CfEnumListHolder h48;
            h48.get()->startEnumObjects(0x20, 0);
            cf::CfObjEnumList* list = h48.get();
            for (u32 i = 0; i < list->mObjList.mCount; i++) {
                cf::CfObjectActor* o2 = MapFx_ResolveOwner(
                        h48.get()->getObjectAt(i));
                if (o2 != mActor && o2->CActorParam_getStatusCount() == 4) {
                    o2->CActorParam_resetTensionState(1);
                    CfMapItem* t = (CfMapItem*)o2->CActorParam_getTensionStatus();
                    o2->CActorParam_raiseTensionValue((s32)(t->field_10_f * t->data[t->field_02]) / 2);
                }
            }
            mActor->setAnimModeArgs(5, 0, -1, 1);
            CfObjectImplPcEA444* res = reinterpret_cast<CfObjectImplPcEA444*>(
                cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj());
            cf::CfGameManager::getInstance();
            bool runRest = false;
            if (cf::CfGameManager::isGlobalCamFlagSet(0x04000000) == 0 && res != 0) {
                u32 own = mActor->field_0x74;
                if (res->field_04 != own && res->field_00 != own) {
                    runRest = true;
                }
            }
            if (runRest) {
                cf::CfObjectActor* ob = mActor;
                ob->CActorParam_resetGaugesAndRefresh();
                ob->CActorParam_refreshBattleAction();
                ob->CActorParam_clearGauge();
                ob->CActorParam_clearSecondGauge();
                cf::CBattleManager::getInstance()->spreadChainArtsHits((cf::CfObjectActor*)ob, 0, 0);
                cf::CBattleManager::getInstance()->unregisterBattleActor(ob);
                CfEnumListHolder h40;
                h40.get()->startEnumObjects(0x20, 0x800);
                cf::CActorParamStatusTable* q = ob->CActorParam_getStatusTable();
                s32 w38 = 0;
                f32 fv34 = 0.0f;
                cf::CfObjectImplPcEffArg eff;
                if (q != 0) {
                    q = ob->CActorParam_getStatusTable();
                    if (q != 0) {
                        if (IdTable_GetSum(q, 0x48, &w38)) {
                            cf::CfObjEnumList* list2 = h40.get();
                            for (u32 i = 0; i < list2->mObjList.mCount; i++) {
                                cf::CfObjectActor* o2 =
                                    MapFx_ResolveOwner(h40.get()->getObjectAt(i));
                                calcBattleDamage(0, o2, 0);
                                // Rebase the stored gauge off the magic
                                // double bias, then rescale by BD0.
                                s32 amt =
                                    (s32)(((f64)(u32)w38 - sdata2_ImplPc.d_BE0));
                                o2->CActorParam_UnkVirtualFunc36(0.01f * (f32)amt);
                            }
                        }
                    }
                }
                for (u32 i = 0;
                     i < h40.get()->mObjList.mCount;
                     i++) {
                    cf::CfObjectActor* o2 =
                        MapFx_ResolveOwner(
                            h40.get()->getObjectAt(i));
                    if (o2->CActorParam_getStatusTable() == 0) {
                        continue;
                    }
                    if (o2->CActorParam_getStatusTable() == 0) {
                        continue;
                    }
                    if (IdTable_QuerySumFloat(o2->CActorParam_getStatusTable(), 5, &w38, &fv34)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.field_0C = 0x58;
                        eff.field_10 = w38;
                        eff.field_20 = fv34;
                        cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)o2, (Func800EA9A8_Arg5*)&eff, (void*)5);
                    }
                    if (IdTable_QuerySumFloat(o2->CActorParam_getStatusTable(), 8, &w38, &fv34)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.field_0C = 0x58;
                        eff.field_10 = w38;
                        eff.field_20 = fv34;
                        cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)o2, (Func800EA9A8_Arg5*)&eff, (void*)8);
                        eff.field_0C = 0x5b;
                        cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)o2, (Func800EA9A8_Arg5*)&eff, (void*)8);
                    }
                    if (IdTable_QuerySumFloat(o2->CActorParam_getStatusTable(), 0x18, &w38, &fv34)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.field_0C = 0x5d;
                        eff.field_10 = w38;
                        eff.field_20 = fv34;
                        cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)o2, (Func800EA9A8_Arg5*)&eff, (void*)0x18);
                    }
                    if (IdTable_QuerySumFloat(o2->CActorParam_getStatusTable(), 0x9a, &w38, &fv34)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.field_0C = 0x59;
                        eff.field_10 = w38;
                        eff.field_20 = fv34;
                        cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)o2, (Func800EA9A8_Arg5*)&eff, (void*)0x9a);
                    }
                    if (IdTable_GetSum(o2->CActorParam_getStatusTable(), 0x62, &w38)) {
                        if (h40.get()->mObjList.mCount
                            == 1) {
                            cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>(
                                &cf::CBattleManager::getInstance()->unk194),
                                (s32)w38);
                        }
                    }
                }
            }
        }
    }
L_end:
    battleActorRecount();
    if (mField378 != 0) {
        mField378->s14();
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
        if (obj != 0 && obj->CfObject_checkSubReady() != 0 &&
        (obj->CActorParam_isBattleLocked() == 0 || (obj->unk64 & 2) != 0)) {
        goto L_flags;
    }
        // vtable offset 0x70 (declared index 26).
        rebindHandler(0);
        dispatchItemLoad(mActor, 0x800000);
    } else {
        if (mActor->CObjectParam_getSelfObjectId() == 0) {
            dispatchItemLoad(mActor, 0x800000);
        }
    }

    // Flag ladder: 0x803 must pass; 0x400000 short-circuits past 0x800000.
    // Each check keeps its own id local (retail uses a distinct stack slot
    // per store) and re-reads field_18 into a callee-saved local per use.
L_flags:
    cf::CfObjectActor* battle;
    u32 f803;
    u32 f400;
    u32 f800;
    u32 f806a;
    u32 f806b;
    u32 f803b;
    battle = mActor;
    f803 = *battle->CActorState::unk4->getStateData();
    if (testActorStatus(battle, &f803, 0x803) == 0) {
        return;
    }
    battle = mActor;
    f400 = *battle->CActorState::unk4->getStateData();
    if (testActorStatus(battle, &f400, 0x400000) == 0) {
        battle = mActor;
        f800 = *battle->CActorState::unk4->getStateData();
        if (testActorStatus(battle, &f800, 0x800000) == 0) {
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
        u8* item = (u8*)holder.get()->getObjectAt(0);
        u8* target = item;
        if (target != 0) {
            target -= 0x3e9c;  // back up from the embedded mSub to the owner
        }
        mActor->CActorParam_addHate(target, 0.0f, 0.0f,
                              0.0f);
    } else {
        // Empty list: chase the player's current target instead.
        cf::CfObjectPc* player = getCfObjectPc(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* tgt = MapFx_ResolveOwner((u8*)findObjectById((int)player->CObjectParam_getSelfObjectId()));
        if (tgt != 0 && tgt->CActorParam_isBattleLocked() == 0) {
            u32 tid = *tgt->CActorState::unk4->getStateData();
            if (testActorStatus(tgt, &tid, 0x100000) != 0) {
                rebindHandler(player->CObjectParam_getSelfObjectId());
                battle = mActor;
                f806a = *battle->CActorState::unk4->getStateData();
                if (testActorStatus(battle, &f806a, 0x806) == 0) {
                    aiActionClearBlockADC(&static_cast<cf::CAIAction&>(*mActor));
                }
            } else {
                goto L_reset;
            }
        } else {
            // Shared tail: 0x806 picks a full state reset + target bounce,
            // otherwise 0x803 replays the landing dispatch.
L_reset:
            battle = mActor;
            f806b = *battle->CActorState::unk4->getStateData();
            if (testActorStatus(battle, &f806b, 0x806) != 0) {
                battle->ring.queue.count = 0;
                battle->ring.queue.head = 0;
                aiActionClearBlockADC(&static_cast<cf::CAIAction&>(*mActor));
                mActor->setAnimModeArgs(0x31, 0, -1, 1);
            } else {
                battle = mActor;
                f803b = *battle->CActorState::unk4->getStateData();
                if (testActorStatus(battle, &f803b, 0x803) != 0) {
                    mActor->setStateBitMask(0x200);
                }
            }
        }
    }
}

void cf::CfObjectImplPc::runEffectVirtuals(u32 arg)
{
    if (mField378 != 0 && mActor->field_0x90 != 0) {
        mField378->vf10();
    }
    CfObjectImplMove::runEffectVirtuals(arg);
}

// Arts-command feedback: when the battle-id gate passes and the 0x400000
// battle flag is clear, dispatch the command id (0xEA..0xF2 -> action ids)
// to the battle object's +0x3E9C sub-object (vtable 0x20C), then forward the
// original args to gateEventCmd__Q22cf16CfObjectImplMoveFUl.
void cf::CfObjectImplPc::actParamNop0(CModelDispParent* parent, int arg3, int arg4)
{
    if (parent != 0 && (u32)parent != (u32)mActor->mTarget[0]) {
        return;
    }
    cf::CfObjectPc* battleObj = getCfObjectPc(mActor);
    const char* name = 0;
    int flag = 0;
    switch (arg3) {
    case 0:
    {
        // Laid out to match retail's dispatch order: tests, default jump,
        // slot-0 body, jump, slot-1 body, then the shared name check.
        if (arg4 == 0) {
            flag = 0;
            name = battleObj->getBdatNameCol11(0);
        } else if (arg4 == 1) {
            flag = 1;
            name = battleObj->getBdatNameCol11(1);
        }
        if (strcmp(name, "") == 0) {
            name = 0;
        }
        if (name != 0) {
            battleObj->CfObject_rearmAnimSlot((u32)name, flag);
            battleObj->_714 = 1;
        }
        break;
    }
    case 1:
    {
        if (arg4 == 0) {
            flag = 0;
            name = battleObj->getBdatNameCol7(0);
        } else if (arg4 == 1) {
            flag = 1;
            name = battleObj->getBdatNameCol7(1);
        }
        if (strcmp(name, "") == 0) {
            name = 0;
        }
        if (name != 0) {
            battleObj->CfObject_rearmAnimSlot((u32)name, flag);
            battleObj->_714 = 0;
        }
        break;
    }
    }
}

// Battle effect dispatch (the player-side twin of CfObjectImplMove's
// move-request driver). Resolves a manager/effect object per the request
// mode byte (+0x0A), attaches it to the battle object's embedded sub-object
// with the child id from slot 0xA8, passes the event's bit-7 flag through
// slot 0x194 and mirrors the actor's +0x3F34 data block. Mode 1 resolves
// the manager via the battle object's slot 0x220 and re-resolves the action
// target through the slot-0x298 entry table.
void cf::CfObjectImplPc::driveRequest(void* src, CfMoveParam* moveParam)
{
    CfObjectImplPcEvt* param = (CfObjectImplPcEvt*)moveParam;
    u32 child = 0;

    // Carried through the whole call: starts as the battle object, is
    // advanced onto its embedded +0x3E9C sub-object when attached, and is
    // finally reassigned to the resolved action-target actor.
    cf::CfObjectActor* actor = mActor;

    u8 type7 = param->field_0E & 0x7F;    // low 7 bits: effect type
    u8 bit7 = (param->field_0E >> 7) & 1; // bit 7: flag passed to slot 0x194

    CScnItemModel* tgt = 0;
    if (type7 == 2 || type7 == 5 || type7 == 0x85 ||
        (u32)src == (u32)actor->mTarget[1]) {
        tgt = actor->mField6F8[0];
    } else if (type7 == 3 || type7 == 6 || type7 == 0x86 ||
               (u32)src == (u32)actor->mTarget[2]) {
        tgt = actor->mField6F8[1];
    }

    u8 mode = param->field_0A;
    if (mode == 0) {
        cf::CfObjectImplPcEffObj* mgr = (cf::CfObjectImplPcEffObj*)
            cf::CfGameManager::createNpcActor(param->field_0C);
        if (mgr == 0) {
            return;
        }
        bindPartnerO_((cf::CfObjectEff*)mgr, actor, (IEffectAct*)child);
        mgr->vf194(bit7);
        if (mDriver->mSubObj98 != 0) {
            setChild34Sc_(mgr, &mDriver->mSubObj98->mScale);
        }
    } else if (mode == 2) {
        cf::CfObjectImplPcEffObj* mgr = (cf::CfObjectImplPcEffObj*)
            cf::CfGameManager::createBattleActor(param->field_0C, 0);
        if (mgr == 0) {
            return;
        }
        bindPartnerO_((cf::CfObjectEff*)mgr, actor, (IEffectAct*)child);
        mgr->vf194(bit7);
        if (mDriver->mSubObj98 != 0) {
            setChild34Sc_(mgr, &mDriver->mSubObj98->mScale);
        }
    } else if (mode == 1) {
        cf::CfObjectImplPcEffObj* mgr = 0;
        if (type7 == 1) {
            mActor->CActorParam_getStatsSlot();
            cf::CActorParam_UnkStruct1* res = (cf::CActorParam_UnkStruct1*)mActor->CActorParam_UnkVirtualFunc130(0);
            // Dispatch when the target query flags an active/queued state,
            // or - with no query result - for the 0x6b event on battle 6.
            if (res != 0 && (((res->mFlagsArray[0].flags & 1) != 0) ||
                             ((res->mFlagsArray[1].flags & 0x80) != 0))) {
                mgr = (cf::CfObjectImplPcEffObj*)actor->CfObjectMove_loadResourceById(param->field_0C);
                if (mgr != 0) {
                    // Advance the carrier onto the embedded sub-object.
                    bindPartnerO_((cf::CfObjectEff*)mgr, actor, (IEffectAct*)child);
                    mgr->vf194(bit7);
                    if (mDriver->mSubObj98 != 0) {
                        setChild34Sc_(mgr, &mDriver->mSubObj98->mScale);
                    }
                }
            } else if (res == 0 && actor->unk8C_3 == 6 &&
                       param->field_0C == 0x6b) {
                mgr = (cf::CfObjectImplPcEffObj*)actor->CfObjectMove_loadResourceById(param->field_0C);
                if (mgr != 0) {
                    bindPartnerO_((cf::CfObjectEff*)mgr, actor, (IEffectAct*)child);
                    mgr->vf194(bit7);
                    if (mDriver->mSubObj98 != 0) {
                        setChild34Sc_(mgr, &mDriver->mSubObj98->mScale);
                    }
                }
            } else {
                return;
            }
        } else {
            mgr = (cf::CfObjectImplPcEffObj*)actor->CfObjectMove_loadResourceById(param->field_0C);
            if (mgr != 0) {
                bindPartnerO_((cf::CfObjectEff*)mgr, actor, (IEffectAct*)child);
                mgr->vf194(bit7);
                if (mDriver->mSubObj98 != 0) {
                    setChild34Sc_(mgr, &mDriver->mSubObj98->mScale);
                }
            }
        }
        if (mgr == 0) {
            return;
        }

        // Re-resolve the action target: an entry equal to the table's id
        // word wins outright; otherwise the first non-null entry is used.
        cf::CActorParam_UnkStruct1* list = mActor->CActorParam_getBattleStats();
        bool resolved = false;
        u32* p = list->unk8;
        for (u32 i = 0; i < 2 && !resolved; i++) {
            for (u32 j = 0; j < 8; j++) {
                if (p[j] == (u32)list->unk4) {
                    actor = MapFx_ResolveOwner((u8*)findObjectById((int)list->unk4));
                    resolved = true;
                    break;
                }
            }
            p += 8;
        }
        if (!resolved) {
            for (u32 i = 0; i < 16; i++) {
                if (list->unk8[i] != 0) {
                    actor = MapFx_ResolveOwner((u8*)findObjectById((int)list->unk8[i]));
                    break;
                }
            }
        }
        // Keep the actor only for effect types {1,4,5,6} / {0x85,0x86}
        // (mod-256 window tests, mirroring retail's addi/clrlwi pairs).
        if ((u8)(type7 + 0xFC) > 2) {
            if ((u8)(type7 + 0x7B) > 1) {
                if (type7 != 1) {
                    actor = 0;
                }
            }
        }
        if (actor != 0) {
            setTargetObj_((cf::CfObjectEff*)mgr, actor);
            if (actor->mSubObj98 != 0) {
                setChild34Sc_(mgr, &actor->mSubObj98->mScale);
            }
        }
        mgr->vf194(bit7);
    }
}

// Battle event command dispatcher (request mode 0x12): after the scenario
// token gate, dispatches on the ASCII command name in the event record
// (+0x1C) against the battle-command string literals. Each
// command drives a different mix of actor refresh (MapFx_ResolveOwner of
// findObjectById over field_3E5C), battle-manager notifications, arts
// queries and status-effect structs. Every exit shares one tail that
// replays the landing sound for battle state 4.
void cf::CfObjectImplPc::dispatchRequest(void* src, const CfMoveReqParam* reqParam)
{
    cf::CfObjectImplPcEvtCmd* evt = (cf::CfObjectImplPcEvtCmd*)reqParam;
    CfObjectImplMove::dispatchRequest(src, reqParam);
    if (src != mDriver->mTarget[0]) {
        return;
    }
    if (evt->field_0A != 0x12) {
        goto L_tail;
    }
    do {
        // Fired for every mode-0x12 event regardless of which command matches.
        mActor->setStateBitFlag(0xFFFFFDFF);
        const char* cmd = evt->cmd;

        if (strcmp(cmd, "INPUT") == 0) {
            // Self-target guard: the embedded sub-object must not be player 0.
            cf::CfObjectActor* owner = mActor;
            cf::CfObjectMove* me = owner;
            if ((void*)me == (void*)cf::CfGameManager::getPlayer(0)) {
                break;
            }
            // State machine must sit in states 7..9 and no cancel flags set.
            cf::CActorParam_UnkStruct1* res = mActor->CActorParam_getBattleStats();
            if (mActor->CActorParam_getBattleStats()->unk48 < 7) {
                break;
            }
            if (mActor->CActorParam_getBattleStats()->unk48 > 9) {
                break;
            }
            if ((res->mFlagsArray[0].flags & 0x62) != 0) {
                break;
            }
            CtrlPc_DispatchPadAction(mActor->CfObject_getCurrentTarget(), 5);
            break;
        }

        if (strcmp(cmd, "ENCO") == 0) {
            // Actor refresh; retail duplicates the F3970 notify (once in the
            // non-idle branch, once unconditionally).
            cf::CfObjectActor* res = MapFx_ResolveOwner((u8*)findObjectById(
                    (int)mActor->trailer.unk00));
            if (res == 0 || (res->unk64 & 0x40000000) == 0) {
                break;
            }
            if (res->CActorParam_getStatusCount() >= 2) {
                break;
            }
            if (res->CActorParam_getStatusCount() != 0) {
                cf::CBattleManager::getInstance()->func_800F3970(mActor, res, 6, 0);
            } else {
                res->CActorParam_initStatusCounter();
            }
            cf::CBattleManager::getInstance()->func_800F3970(mActor, res, 6, 0);
            cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                   res->unk8C_3, 0x14);
            u32 f6 = *res->CActorState::unk4->getStateData();
            bool hit = testActorStatus(res, &f6, 6) != 0;
            if (!hit) {
                u32 f9 = *res->CActorState::unk4->getStateData();
                hit = testActorStatus(res, &f9, 9) != 0;
            }
            if (hit) {
                res->setAnimModeArgs(0x1b, 0, 6, 1);
            }
            if (mActor->CActorParam_getStatusTable() == 0) {
                break;
            }
            // Battle 1: build the 0x34-byte status-effect request and fire it
            // four times with ids 0x5f/0x58/0x59/0x5a.
            if (mActor->unk8C_3 == 1 && res->CActorParam_getStatusTable() != 0 &&
                res->CActorParam_getStatusTable() != 0) {
                s32 effW;
                f32 effF;
                if (IdTable_QuerySumFloat(res->CActorParam_getStatusTable(), 0x2f, &effW, &effF)) {
                    cf::CfObjectImplPcEffArg eff;
                    memset(&eff, 0, sizeof(eff));
                    eff.field_0C = 0x5f;
                    eff.field_10 = effW;
                    eff.field_20 = effF;
                    eff.field_2E = 0x2e;
                    cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)res, (Func800EA9A8_Arg5*)&eff, (void*)0x2e);
                    eff.field_0C = 0x58;
                    cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)res, (Func800EA9A8_Arg5*)&eff, (void*)0);
                    eff.field_0C = 0x59;
                    cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)res, (Func800EA9A8_Arg5*)&eff, (void*)0);
                    eff.field_0C = 0x5a;
                    cf::CBattleManager::getInstance()->fireActorEvent918((BattleObjAccessor*)res, (Func800EA9A8_Arg5*)&eff, (void*)0);
                }
            }
            if (mActor->unk8C_3 == 0xb) {
                res->CActorParam_addArtsGauge(100.0f);
            }
            cf::CActorParamStatusTable* q43 = mActor->CActorParam_getStatusTable();
            s32 out43;
            if (q43 != 0 && IdTable_GetSum(q43, 0x43, &out43)) {
                if (res->CActorParam_isBattleLocked() == 0) {
                    // Damage amount scaled by the idle rate, then fed back
                    // through v11C after the D81A8 cancel.
                    s32 amt = (s32)((f64)out43 *
                                    (res->CActorParam_getDamageScale() / 100.0f));
                    calcBattleDamage(0, res, 0);
                    res->CActorParam_addHp((f32)((f64)amt * sdata2_ImplPc.d_BE0));
                }
            }
            s32 out60;
            if (IdTable_GetSum(mActor->CActorParam_getStatusTable(), 0x60, &out60)) {
                cf::CfGameManager::addTableValueWithClamp(
                    mActor->unk8C_3, res->unk8C_3, (u32)out60);
            }
            break;
        }

        if (strcmp(cmd, "AWAKE") == 0) {
            // Like +7 but drives the arts container with ids 9 / 0xb and
            // notifies with kind 7 (no duplicated call, no query ladder).
            cf::CfObjectActor* res = MapFx_ResolveOwner((u8*)findObjectById(
                    (int)mActor->trailer.unk00));
            if (res == 0 || (res->unk64 & 0x40000000) == 0) {
                break;
            }
            res->CfObjectActor_clearStatusPair();
            res->CBattleState_clearStatusId(9);
            res->CBattleState_clearStatusId(0xb);
            if (res->CActorParam_getStatusCount() != 0) {
                cf::CBattleManager::getInstance()->func_800F3970(mActor, res, 7, 0);
            } else {
                res->CActorParam_initStatusCounter();
            }
            cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                   res->unk8C_3, 0x14);
            break;
        }

        if (strcmp(cmd, "HELP") == 0) {
            // Same shape as +0xC minus the arts dispatch, slot 0x5AC.
            cf::CfObjectActor* res = MapFx_ResolveOwner((u8*)findObjectById(
                    (int)mActor->trailer.unk00));
            if (res == 0 || (res->unk64 & 0x40000000) == 0) {
                break;
            }
            res->CfObjectActor_flushStatusPair();
            if (res->CActorParam_getStatusCount() != 0) {
                cf::CBattleManager::getInstance()->func_800F3970(mActor, res, 7, 0);
            } else {
                res->CActorParam_initStatusCounter();
            }
            cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                   res->unk8C_3, 0x14);
            break;
        }

        if (strcmp(cmd, "REVIVE") == 0) {
            // Fixed-damage command: 100 HP scaled down by the 0x7a query,
            // pushed into the party gauge block at CBattleManager+0x194.
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
                break;
            }
            cf::CfObjectActor* res = MapFx_ResolveOwner((u8*)findObjectById(
                    (int)mActor->trailer.unk00));
            if (res == 0 || (res->unk64 & 0x40000000) == 0) {
                break;
            }
            u32 w = *res->CActorState::unk4->getStateData();
            if (testActorStatus(res, &w, 0x1c) == 0) {
                break;
            }
            res->setAnimModeArgs(0x2f, 1, -1, 1);
            s32 dmg = 100;
            cf::CActorParamStatusTable* q7a = mActor->CActorParam_getStatusTable();
            if (q7a != 0) {
                s32 o18;
                if (IdTable_GetSum(mActor->CActorParam_getStatusTable(), 0x7a, &o18)) {
                    dmg = 100 - o18;
                }
            }
            cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>(&cf::CBattleManager::getInstance()->unk194), -dmg);
            cf::CfGameManager::addTableValueWithClamp(mActor->unk8C_3,
                                                   res->unk8C_3, 0x14);
            CCharVoiceMan_EnqueueGaugeResultVoice(mActor, res);
            SysWinLog_TickCounter23();
            break;
        }

        if (strcmp(cmd, "REVIVE_ME") == 0) {
            break;
        }

        if (strcmp(cmd, "REVIVE_END") == 0) {
            // Chain-gauge accumulation over all three players.
            if ((mActor->unk3374 & 0x02000000) != 0) {
                break;
            }
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
                break;
            }
            f32 total = 0.15f;
            if (mActor->CBattleState_isStatusActive(0xc4)) {
                cf::CBattleStateEntry* p = mActor->CBattleState_findStatusEntry(0xc4);
                total = 0.01f * (f64)p->unk10 + total;
            }
            if (mActor->CActorParam_getStatusTable() != 0) {
                // Retail pins the rate divisor in a callee-saved FPR across
                // the whole player loop.
                f32 scale = 100.0f;
                for (s32 i = 0; i < 3; i++) {
                    cf::CfObjectActor* pl =
                        MapFx_ResolveOwner(
                            (u8*)cf::CfGameManager::getPlayer(i));
                    if (pl == 0) {
                        continue;
                    }
                    cf::CActorParamStatusTable* pq = pl->CActorParam_getStatusTable();
                    if (pq == 0) {
                        continue;
                    }
                    s32 w49;
                    if (IdTable_GetSum(pq, 0x49, &w49)) {
                        total += (f32)(((f64)w49 - sdata2_ImplPc.d_BE0) / scale);
                    }
                }
            }
            mActor->CActorParam_addHp(total * mActor->CActorParam_getDamageScale());
            break;
        }

        if (strcmp(cmd, "FISHING") == 0) {
            // Summon command: resolve the summonable via RTTI, refresh its
            // gauge display, then pick a handler from the copied entry table
            // indexed by the current battle id.
            cf::CfObjectImplPc* dc = dynamic_cast<cf::CfObjectImplPc*>(
                (cf::CfObjectImpl*)mActor->mSubObj38);
            if (dc == 0) {
                break;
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
                obj->CActorParam_addHate((u8*)mActor, 10.0f,
                           0.0f, 0.0f);
            }
            if (cf::CBattleManager::getInstance()->listHasValue((unsigned int)obj) == 0) {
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
        break;
    } while (0);
L_tail:
    // Shared tail: when the event targets the player's own battle object in
    // mode 0x12 with command +1 while battle state is 4, replay the landing
    // sound through the resolved actor info record.
    cf::CfObjectActor* owner = mActor;
    cf::CfObjectMove* me = owner;
    if ((void*)me != (void*)cf::CfGameManager::getPlayer(0)) {
        return;
    }
    if (evt->field_0A != 0x12) {
        return;
    }
    if (strcmp(evt->cmd, "INPUT") != 0) {
        return;
    }
    cf::CfObjectActor* bt = mActor;
    if (bt->unk8C_3 != 4) {
        return;
    }
    cf::CActorParam_UnkStruct1* res = bt->CActorParam_getBattleStats();
    bt = mActor;
    cf::CActorParam_UnkStruct2* sub = res->unk50;
    cf::CtrlObjectParamArtsBlock* info = CtrlObjectParam_GetCharEntry(bt->unk8C_3)->equip.getStats(5);
    if (info->field_1C != 0) {
        return;
    }
    if ((res->mFlagsArray[1].flags & 0x800) == 0) {
        return;
    }
    if (sub->field_76 >= 3) {
        return;
    }
    if ((res->mFlagsArray[0].flags & 0x62) != 0) {
        return;
    }
    CUICfManager_queueFactoryMenu(4, 1.0f);
}

// Player battle-event dispatcher: gates on the sender id matching the
// object's own battle id (+0x3F60), special-cases command 0x2F (arts
// confirm -> 0x1B state push), syncs the field_3F64/field_3F68 battle-id
// objects, forwards the event to driveTransition__Q22cf16CfObjectImplMoveFPvUlUlUlUl, then dispatches on the
// command byte (jump table over 0x00-0x31, mostly no-ops).
void cf::CfObjectImplPc::driveTransition(void* src, u32 a3, u32 a4, u32 a5, u32 a6)
{
    // Retail hoists the mSub address into a volatile reg before the gate
    // (addi r3, r9, 0x3E9C sits above the arg copies).
    cf::CfObjectMove& sub = *mActor;
    // Retail reloads field_18 per use; the gate shares one load (r9) for
    // both the +0x3F60 word and the mSub address.
    if ((u32)src != (u32)mActor->mTarget[0]) {
        return;
    }
    if (a5 == 0x2f) {
        // Flag word 0x200000 (retail: lis r4, 0x20).
        if (sub.checkStateFlags(0x200000) != 0) {
            mActor->setStateBitFlag(0x200000);
            mActor->setAnimModeArgs(0x1b, 0, 6, 1);
            return;
        }
    }

    // Flag ladder entry 0x1A; result gates case 30.
    u32 flagWord = *mActor->CActorState::unk4->getStateData();
    int flagged = testActorStatus(mActor, &flagWord, 0x1a);

    // Sync both battle-id objects against their source: refresh the cached
    // word and re-run the pairing; when the source moved to a new state,
    // reset through setAnimCount and pair again. field_18 is reloaded per
    // access (no cached pointers - retail holds none).
    if (mActor->mTarget[1] != 0) {
        mActor->mTarget[1]->field4B4 =
            mActor->mTarget[0]->getAnimChain();
        startAnimSlot(mActor->mTarget[1], a3,
                      0,
                      mActor->mTarget[0]
                          ->field4C8,
                      0);
        if (mActor->mTarget[0]->field374 !=
            mActor->mTarget[1]->field374) {
            setAnimCount(mActor->mTarget[1],
                          mActor->mTarget[0]
                              ->field374);
            mActor->mTarget[1]->field4B4 =
                mActor->mTarget[0]->getAnimChain();
            startAnimSlot(
                mActor->mTarget[1], a3, 0,
                mActor->mTarget[0]->field4C8,
                0);
        }
    }
    if (mActor->mTarget[2] != 0) {
        mActor->mTarget[2]->field4B4 =
            mActor->mTarget[0]->getAnimChain();
        startAnimSlot(mActor->mTarget[2], a3,
                      0,
                      mActor->mTarget[0]
                          ->field4C8,
                      0);
        if (mActor->mTarget[0]->field374 !=
            mActor->mTarget[2]->field374) {
            setAnimCount(mActor->mTarget[2],
                          mActor->mTarget[0]
                              ->field374);
            mActor->mTarget[2]->field4B4 =
                mActor->mTarget[0]->getAnimChain();
            startAnimSlot(
                mActor->mTarget[2], a3, 0,
                mActor->mTarget[0]->field4C8,
                0);
        }
    }

    CfObjectImplMove::driveTransition(src, a3, a4, a5, a6);
    // Jump table spans 0x00-0x31; unmapped commands fall through to return.
    if (a5 > 0x31) {
        return;
    }
    switch (a5) {
    // Every value 0x00-0x31 is listed so MWCC emits the full 50-entry jump
    // table seen in retail (unlisted ids would trim the table bounds).
    case 0:
    case 3:
    case 4:
    case 8:
    case 9:
    case 10:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 28:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
        break;
    case 1:
    {
        // Arts-state gate: only reacts when the paired battle object sits
        // in states 0xC/0xD/0xE and the battle phase matches. Bodies are
        // duplicated via gotos so MWCC keeps four separate BE12C sites
        // (retail does not tail-merge them).
        s32 st = mActor->mTarget[0] != 0
                     ? mActor->mTarget[0]
                           ->field374
                     : 0;
        if (st == 0xc) {
            goto L_st_c;
        }
        if (st == 0xd) {
            goto L_st_d;
        }
        if (st != 0xe) {
            goto L_case_end;
        }
        if (mActor->unk8C_3 == 5 &&
            mActor->CBattleState_isStatusActive(0xf1) == 0) {
            mActor->setAnimModeArgs(0x31, 0, -1, 1);
        }
        goto L_case_end;
    L_st_c:
        if (mActor->unk8C_3 == 2) {
            if (mActor->CBattleState_isStatusActive(0xeb) == 0) {
                mActor->setAnimModeArgs(0x31, 0, -1, 1);
            }
            goto L_case_end;
        }
        if (mActor->unk8C_3 == 5) {
            if (mActor->CBattleState_isStatusActive(0xef) == 0) {
                mActor->setAnimModeArgs(0x31, 0, -1, 1);
            }
        }
        goto L_case_end;
    L_st_d:
        if (mActor->unk8C_3 == 5 &&
            mActor->CBattleState_isStatusActive(0xf0) == 0) {
            mActor->setAnimModeArgs(0x31, 0, -1, 1);
        }
    L_case_end:
        break;
    }
    case 27:
        // Reset the per-battle action bookkeeping words.
        mField36C = 0;
        mField370 = 0;
        mField374 = 0;
        mField368 = 0;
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
        if (mActor->mTarget[0] != 0 &&
            (mActor->mTarget[0]->field4EC &
             0x40000000) == 0) {
            dispatchItemLoad(mActor, 4);
            CCharVoiceMan_EnqueuePcActionVoice(MapFx_ResolveOwner(mDriver));
        }
        break;
    case 29:
        cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0x14, 0);
        break;
    case 30:
        // Only fires when flag 0x1A was clear: replay landing scale for
        // state 4, drop to state 0 for state 1, otherwise notify 0x13.
        if (flagged == 0) {
            if (mActor->CActorParam_getStatusCount() == 4) {
                mActor->CActorParam_resetTensionState(3);
                CfMapItem* t = (CfMapItem*)mActor->CActorParam_getTensionStatus();
                // Scale byte selected by t's s16 offset, converted via
                // MWCC's implicit uint->double path, halved toward zero.
                                mActor->CActorParam_raiseTensionValue((s32)(t->field_10_f * t->data[t->field_02]) / 2);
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
            mActor->CActorParam_addHate((u8*)obj, 0.0f, 0.0f, 0.0f);
            i++;
        }
        listId = holder.get()->findFirstCleanObjectId();
    }
    if (mActor->CObjectParam_getSelfObjectId() == 0) {
        mActor->CObjectParam_signalActionEnd(listId);
        if (mActor->CObjectParam_getSelfObjectId() == 0) {
            cf::CfObjectActor* pobj = MapFx_ResolveOwner(
                (u8*)findObjectById((int)getCfObjectPc(cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId()));
            if (pobj == 0) {
                return;
            }
            u32 id = *pobj->CActorState::unk4->getStateData();
            if (testActorStatus((u8*)pobj, &id, 0x100000) == 0) {
                return;
            }
            mActor->CObjectParam_signalActionEnd(pobj->field_0x74);
            mActor->CActorParam_addHate((u8*)pobj, 0.0f, 0.0f, 0.0f);
        }
    }
    battleStartEffects();
    resolveActorRef();
}

// Player battle-start effect driver: gates on the 0x80000000 battle flag,
// resolves the current action-target actor (with a global-data fallback),
// then fires a series of status-effect requests driven by the battle
// object's +0x290 query object and the arts container entries 0xae/0xaf/0xb0.
// Two request families exist: the first six ids roll mtRand(100) against the
// query result, the last five fire unconditionally; the final 0x2e block
// chains three extra effect ids through the same buffer.
void cf::CfObjectImplPc::battleStartEffects()
{
    // Retail caches field_18 in r28 only for the opening flag gate, then
    // reloads it per use.
    cf::CfObjectActor* gate = mActor;
    u32 f80000000 = *gate->CActorState::unk4->getStateData();
    if (testActorStatus((u8*)gate, &f80000000, 0x80000000) != 0) {
        return;
    }
    dispatchItemLoad(mActor, 0x80000000);

    // Shared status-effect request buffer (retail keeps one 0x34-byte
    // stack record at sp+0xC and refills it with memset per request).
    // The query results are also shared locals so MWCC allocates single
    // callee-saved registers instead of a fresh slot per block.
    cf::CfObjectImplPcEffArg eff;
    int wA;
    int wB;
    f32 fv;

    // Resolve the current action target's actor; when missing, fall back to
    // the id stored in the global record returned by Selector_GetInstance.
    cf::CfObjectActor* actor = MapFx_ResolveOwner(
            (u8*)findObjectById((int)mActor->CObjectParam_getSelfObjectId()));
    if (actor == 0) {
        actor = MapFx_ResolveOwner((u8*)
            findObjectById(
                (int)Selector_GetInstance()->mPrimary.mResult));
        if (actor == 0) {
            return;
        }
    }

    // Arts entry 0xae present: forward its magnitude through slot 0x2F8.
    if (mActor->CBattleState_isStatusActive(0xae)) {
        u32 mag = mActor->CBattleState_findStatusEntry(0xae)->unk10;
        mActor->CActorParam_accumulateTension(mag);
    }

    // Arts entries 0xaf / 0xb0 each build a fresh 0x34-byte status-effect
    // request (battle id, flag word 0x8000, payload from the arts magnitude)
    // and dispatch it twice (source + target both set to the battle object).
    if (mActor->CBattleState_isStatusActive(0xaf)) {
        u32 mag = mActor->CBattleState_findStatusEntry(0xaf)->unk10;
        cf::CfObjectImplPcEffArg eff;
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* bt = mActor;
        eff.field_00 = bt->field_0x74;
        eff.field_0C = 0x44;
        eff.field_10 = mag;
        eff.field_20 = 30.0f;
        eff.field_08 = 0x8000;
        cf::CBattleManager* mgr = cf::CBattleManager::getInstance();
        mgr->func_800EC918(bt, bt, &eff, 0);
    }
    if (mActor->CBattleState_isStatusActive(0xb0)) {
        u32 mag = mActor->CBattleState_findStatusEntry(0xb0)->unk10;
        cf::CfObjectImplPcEffArg eff;
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* bt = mActor;
        eff.field_00 = bt->field_0x74;
        eff.field_0C = 0x45;
        eff.field_10 = mag;
        eff.field_20 = 30.0f;
        eff.field_08 = 0x8000;
        cf::CBattleManager* mgr = cf::CBattleManager::getInstance();
        mgr->func_800EC918(bt, bt, &eff, 0);
    }

    // First gated block: a null query object aborts the whole function.
    cf::CActorParamStatusTable* q = mActor->CActorParam_getStatusTable();
    if (q == 0) {
        return;
    }

    // Rolling blocks (ids 6/0xe/0x12/0x17/0x1c/0x26): every stage queries the
    // +0x290 object afresh, then mtRand(100) is rolled against the FDB8
    // result before firing the paired effect id.
#define PC891C_ROLL(id_, eff_)                                              \
    do {                                                                    \
        q = mActor->CActorParam_getStatusTable();                                        \
        if (q != 0 && Counter_TestBit(q, id_) != 0) {                         \
            wA = IdTable_SumValues(mActor->CActorParam_getStatusTable(), id_);               \
            if (wA != 0) {                                                  \
                wB = IdTable_MaxValueC(mActor->CActorParam_getStatusTable(), id_);           \
                if (wB != 0) {                                              \
                    fv = IdTable_MaxValue10(mActor->CActorParam_getStatusTable(), id_);       \
                    if (fv != 0.0f) {                            \
                        if ((s16)ml::math::mtRand(100) < (s16)wB) {         \
                            memset(&eff, 0, sizeof(eff));                   \
                            eff.field_10 = wA;                              \
                            eff.field_20 = fv;                              \
                            eff.field_0C = eff_;                            \
                            cf::CBattleManager* mgr =                       \
                                cf::CBattleManager::getInstance();          \
                            mgr->fireActorEvent918((BattleObjAccessor*)mActor, (Func800EA9A8_Arg5*)&eff, (void*)id_);                               \
                        }                                                   \
                    }                                                       \
                }                                                           \
            }                                                               \
        }                                                                   \
    } while (0)

    // Fixed blocks (ids 7/0xf/0x19/0x9b): same ladder but no random roll.
#define PC891C_FIXED(id_, eff_)                                             \
    do {                                                                    \
        q = mActor->CActorParam_getStatusTable();                                        \
        if (q != 0 && Counter_TestBit(q, id_) != 0) {                         \
            wA = IdTable_SumValues(mActor->CActorParam_getStatusTable(), id_);               \
            if (wA != 0 && IdTable_MaxValueC(mActor->CActorParam_getStatusTable(), id_) != 0) { \
                fv = IdTable_MaxValue10(mActor->CActorParam_getStatusTable(), id_);           \
                if (fv != 0.0f) {                                \
                    memset(&eff, 0, sizeof(eff));                           \
                    eff.field_10 = wA;                                      \
                    eff.field_20 = fv;                                      \
                    eff.field_0C = eff_;                                    \
                    cf::CBattleManager* mgr =                               \
                        cf::CBattleManager::getInstance();                  \
                    mgr->fireActorEvent918((BattleObjAccessor*)mActor, (Func800EA9A8_Arg5*)&eff, (void*)id_);       \
                }                                                           \
            }                                                               \
        }                                                                   \
    } while (0)

    PC891C_ROLL(6, 0x58);
    PC891C_ROLL(0xe, 0x5b);
    PC891C_ROLL(0x12, 0x5a);
    PC891C_ROLL(0x17, 0x5d);
    PC891C_ROLL(0x1c, 0x5e);
    PC891C_ROLL(0x26, 0x5f);

    // Block 0x31 swaps the two query results (FB10 lands at +0x1C, FDB8 is
    // the roll threshold) and overrides the effect id with 2.
    do {
        q = mActor->CActorParam_getStatusTable();
        if (q != 0 && Counter_TestBit(q, 0x31) != 0) {
            wB = IdTable_SumValues(mActor->CActorParam_getStatusTable(), 0x31);
            if (wB != 0) {
                wA = IdTable_MaxValueC(mActor->CActorParam_getStatusTable(), 0x31);
                if (wA != 0) {
                    fv = IdTable_MaxValue10(mActor->CActorParam_getStatusTable(), 0x31);
                    if (fv != 0.0f) {
                        if ((s16)ml::math::mtRand(100) < (s16)wA) {
                            memset(&eff, 0, sizeof(eff));
                            eff.field_10 = wB;
                            eff.field_20 = fv;
                            eff.field_0C = 2;
                            cf::CBattleManager* mgr =
                                cf::CBattleManager::getInstance();
                            mgr->fireActorEvent918((BattleObjAccessor*)mActor, (Func800EA9A8_Arg5*)&eff, (void*)0x31);
                        }
                    }
                }
            }
        }
    } while (0);

    // Slot 0x5C0 on the battle object consumes the resolved actor; a nonzero
    // result aborts. Then both the actor and the battle object report their
    // chain counts (slot 0x108); fewer than 3 apart also aborts.
    if (mActor->CfObjectActor_sharesMoveFlags(actor) != 0) {
        return;
    }
    u32 lvA = actor->CActorParam_getActorLevel();
    u32 lvB = mActor->CActorParam_getActorLevel();
    if ((int)(lvA - lvB) < 3) {
        return;
    }

    PC891C_FIXED(7, 0x58);
    PC891C_FIXED(0xf, 0x5b);
    PC891C_FIXED(0x19, 0x5d);
    PC891C_FIXED(0x9b, 0x59);

    // Final 0x2e block: like FIXED plus a kind byte at +0x3A, then the same
    // buffer replays effect ids 0x58/0x59/0x5a with kind 0.
    do {
        q = mActor->CActorParam_getStatusTable();
        if (q != 0 && Counter_TestBit(q, 0x2e) != 0) {
            wA = IdTable_SumValues(mActor->CActorParam_getStatusTable(), 0x2e);
            if (wA != 0 && IdTable_MaxValueC(mActor->CActorParam_getStatusTable(), 0x2e) != 0) {
                fv = IdTable_MaxValue10(mActor->CActorParam_getStatusTable(), 0x2e);
                if (fv != 0.0f) {
                    memset(&eff, 0, sizeof(eff));
                    eff.field_10 = wA;
                    eff.field_20 = fv;
                    eff.field_0C = 0x5f;
                    eff.field_2E = 0x2e;
                    cf::CBattleManager* mgr =
                        cf::CBattleManager::getInstance();
                    mgr->fireActorEvent918((BattleObjAccessor*)mActor, (Func800EA9A8_Arg5*)&eff, (void*)0x2e);
                    eff.field_0C = 0x58;
                    mgr = cf::CBattleManager::getInstance();
                    mgr->fireActorEvent918((BattleObjAccessor*)mActor, (Func800EA9A8_Arg5*)&eff, (void*)0);
                    eff.field_0C = 0x59;
                    mgr = cf::CBattleManager::getInstance();
                    mgr->fireActorEvent918((BattleObjAccessor*)mActor, (Func800EA9A8_Arg5*)&eff, (void*)0);
                    eff.field_0C = 0x5a;
                    mgr = cf::CBattleManager::getInstance();
                    mgr->fireActorEvent918((BattleObjAccessor*)mActor, (Func800EA9A8_Arg5*)&eff, (void*)0);
                }
            }
        }
    } while (0);
#undef PC891C_FIXED
#undef PC891C_ROLL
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
    if (((cf::CActorParam_UnkStruct1*)mActor->CActorParam_UnkVirtualFunc130(0))->unk50 != 0) {
        if (((cf::CActorParam_UnkStruct1*)mActor->CActorParam_UnkVirtualFunc130(0))->unk50->field_48 != 0) {
            // Named local forces retail's mr-copy of the fresh query result.
            cf::CActorParam_UnkStruct1* res = (cf::CActorParam_UnkStruct1*)mActor->CActorParam_UnkVirtualFunc130(0);
            gatePresent(res->unk50->field_48);
        }
    }
    if ((((cf::CActorParam_UnkStruct1*)mActor->CActorParam_UnkVirtualFunc130(0))->mFlagsArray[1].flags & 0x400) != 0) {
        // Target vanished while the retry flag is set: re-dispatch its id.
        if (mActor->CActorParam_getStatsSlot() == 0) {
            cf::CActorParam_UnkStruct1* res = (cf::CActorParam_UnkStruct1*)mActor->CActorParam_UnkVirtualFunc130(0);
            CfObjectImplMove::gateEventCmd(res->unk50->field_48);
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
    aiActionClearBlockADC(blk);
    // One reload for both stores (retail shares the field_18 load here).
    cf::CAIAction& blk2 = *mActor;
    blk2.ring.queue.count = cleared;
    blk2.ring.queue.head = cleared;
    mActor->CActorParam_reinitBattleStats();
    if (mActor->unk8C_3 == 7) {
        dropPendingFx(0);
    }
    if (mActor->CActorParam_isBattleLocked() == 0) {
        // Landing/state change: rescale via the table entry selected by the
        // s16 offset, converted through MWCC's uint->double path.
        if (mActor->CActorParam_getStatusCount() == 4) {
            mActor->CActorParam_resetTensionState(3);
            CfMapItem* t = (CfMapItem*)mActor->CActorParam_getTensionStatus();
            // Scale byte selected by t's s16 offset into the table at +0x04,
            // scaled by the entry's own factor and truncated (MWCC's 2^52
            // conversion bias is the compiler's own pooled double).
            s32 scaled = (s32)(t->field_10_f * t->data[t->field_02]);
            mActor->CActorParam_raiseTensionValue(scaled);
        } else if (mActor->CActorParam_getStatusCount() == 0) {
            mActor->CActorParam_resetTensionState(1);
            CfMapItem* t = (CfMapItem*)mActor->CActorParam_getTensionStatus();
            s32 scaled = (s32)(t->field_10_f * t->data[t->field_02]);
            mActor->CActorParam_raiseTensionValue(scaled);
        }
    }
}

// Event dispatch (ObjPc_EventDispatch_9A20): gate on the event id, run the arts-command
// path for ids 0xEA/0xF0/0x10A, then chain-gauge handling and the +0x290
// notification pipeline.
// Field accesses are deliberately not cached (no local id/obj copies): retail
// holds self in r30 and evt in r31 and reloads field_18 / field_0C per use.
void cf::CfObjectImplPc::dispatchStart(cf::CBattleStateEntry* param)
{
    CfObjectImplPcEvt* evt = (CfObjectImplPcEvt*)param;
    // Flat short-circuit form reproduces retail's single beq-skip of the
    // whole gate block: the +0x2E word is a 0 = run gate (retail branches to
    // the body when it is zero).
    if (isBattleEventKind1(evt->field_0C) != 0 && (evt->field_2E == 0 || (evt->field_30 & 2) != 0)) {
            cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0x15, 0);
    }
    if (evt->id() == 0x10a) {
        // slot 0x204: (id, 0, 0x61, 0, 0)
        mActor->CfObjectMove_attachEffectSlot(0x1a, 0, 0x61, 0, 0);
    }
    // Retail lowers this as a linear equality chain whose three identical
    // bodies are appended after the tests (KB §1379): express it as an
    // explicit goto-chain so MWCC keeps the bodies out-of-line.
    if (evt->id() == 0xea) {
        goto L_ea;
    }
    if (evt->id() == 0xf0) {
        goto L_f0;
    }
    if (evt->id() == 0x10a) {
        goto L_10a;
    }
    goto L_chainEnd;
L_ea:
    mActor->relaySubB0Slot54(0x66, 0, 0, 1.0f, 30.0f);
    goto L_chainEnd;
L_f0:
    mActor->relaySubB0Slot54(0x66, 0, 0, 1.0f, 30.0f);
    goto L_chainEnd;
L_10a:
    mActor->relaySubB0Slot54(0x66, 0, 0, 1.0f, 30.0f);
L_chainEnd:
    if (cf::CBattleManager::getInstance()->mChain.HasMemberEntry((cf::CfObjectActor*)mActor) == 0) {
        if ((u32)(evt->id() - 0xF) <= 1 || evt->id() == 9 || evt->id() == 0xB) {
            if (mActor->CActorParam_getStatusCount() == 4) {
                mActor->CActorParam_resetTensionState(3);
                CfMapItem* t = (CfMapItem*)mActor->CActorParam_getTensionStatus();
                // Scale byte selected by t's s16 offset, converted through
                // MWCC's implicit uint->double path (0x43300000 magic),
                // single-precision scale, fctiwz, halved toward zero.
                                s32 half = (s32)(t->field_10_f * t->data[t->field_02]) / 2;
                mActor->CActorParam_raiseTensionValue(half);
            } else if (mActor->CActorParam_getStatusCount() == 1) {
                mActor->CActorParam_resetTensionState(0);
            } else {
                cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0x11, 0);
            }
        }
    }
    // Chain-gauge accounting is independent of the chain-membership test:
    // retail's skip for "already in chain" lands on this block, not past it.
    s32 gauge;
    if (mActor->CActorParam_getStatusTable() != 0 && IdTable_GetSum(mActor->CActorParam_getStatusTable(), 0x63, &gauge) != 0 &&
        isBattleEventKind3(evt->field_0C)) {
        cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>(&cf::CBattleManager::getInstance()->unk194), gauge);
    }
    CfObjectImplMove::dispatchStart(param);
}

// Arts-command event dispatch (called with the battle object's +0x3F60 gate
// live): forwards the command id to vtable 0x94, runs per-id handling on the
// battle object / its +0x3E9C sub-object, then refreshes the 0x66 entry for
// ids 0xEA/0xF0/0x10A and chains to CfObjectImplMove::dispatchEvent.
void cf::CfObjectImplPc::dispatchEvent(cf::CBattleStateEntry* param)
{
    if (mActor->mTarget[0] == 0) {
        return;
    }
    gateEventCmd(param->unk0C);
    switch (param->unk0C) {
    case 0xea:
        // Battle start: clear the idle flag word via vtable 0x27C.
        if (mActor->unk8C_3 == 1) {
            mActor->CActorParam_getArtsSet()->unk0 = 0;
        }
        break;
    case 0xeb:
        if (mActor->unk8C_3 == 2 &&
            mActor->mTarget[0]->field374 != 0xb) {
            mActor->setAnimModeArgs(0x31, 0, -1, 1);
        }
        break;
    case 0xef: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.unk8C_3 == 5) {
            s32 state = sub.mTarget[0]->field374;
            if (state != 0xb) {
                if (state == 0xc) {
                    sub.setAnimModeArgs(0x31, 0, -1, 1);
                } else {
                    setAnimCount(sub.mTarget[0], 0xb);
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
                cf::CfObjectActor* obj = mActor;
                cf::CfObjectMove* me = obj;
                if (cf::CfGameManager::getPlayer(0) ==
                    reinterpret_cast<cf::CfObjectMove*>(me)) {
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

// Arts command dispatch (jump table): when the 0x400000 battle flag is clear,
// map the command id 0xEA..0xF2 onto action ids sent to the battle object's
// +0x3E9C sub-object (vtable 0x20C), then forward the args to gateEventCmd__Q22cf16CfObjectImplMoveFUl.
void cf::CfObjectImplPc::gateEventCmd(u32 param)
{
    // Retail loads lis r3, 0x400 -> the flag word passed is 0x04000000.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) {
        return;
    }
    switch (param - 0xea) {
    case 0:
        mActor->CfObjectMove_transferSlotBits(0x15);
        break;
    case 1:
        mActor->CfObjectMove_transferSlotBits(0x16);
        break;
    case 2:
        mActor->CfObjectMove_transferSlotBits(0x18);
        break;
    case 3:
        mActor->CfObjectMove_transferSlotBits(0x17);
        break;
    case 4:
        mActor->CfObjectMove_transferSlotBits(0x19);
        break;
    case 5:
        mActor->CfObjectMove_transferSlotBits(0x1a);
        break;
    case 6:
        mActor->CfObjectMove_transferSlotBits(0x1b);
        break;
    case 7:
        mActor->CfObjectMove_transferSlotBits(0x16);
        break;
    // Grouping 0x22 with case 8 raises the jump-table bounds to retail's
    // 35-entry table without emitting an extra block (an empty case would be
    // folded into default).
    case 8:
    case 0x22:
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
        mField378->vf0C(a, c, d, e);
    }
}

// Per-frame player update: runs startDispatch__Q22cf16CfObjectImplMoveFv, raises the battle object's
// +0x3F60 flag bit 0x400000, and while the +0x14 object is in state 8 past
// scenario 0x167, notifies the +0x98 sub-object with the string at +0x3B.
void cf::CfObjectImplPc::startDispatch()
{
    CfObjectImplMove::startDispatch();
    mActor->mTarget[0]->field0C |= 0x400000;
    if (mDriver->unk8C_3 == 8) {
        if ((u32)cf::CfGameManager::getQueuedFileEventCount() >= 0x167) {
            mDriver->mSubObj98->vfunc28("core", 0);
        }
    }
}
