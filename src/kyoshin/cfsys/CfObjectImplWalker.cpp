#include "monolib/core/CView.hpp"
// Auto-scaffolded catalog TU for kyoshin/cfsys/CfObjectImplWalker
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

#include "kyoshin/cfsys/CfObjectImplWalker.hpp"
#include "kyoshin/cf/CtrlBase.hpp"
#include "kyoshin/cf/CtrlNpc.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include <monolib/device/CDeviceVI.hpp>
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getCameraDataBlock (owner)
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CSysWinBuff.hpp"

// MWCC runtime helper (float -> unsigned conversion) used by retail call sites.
extern "C" u32 __cvt_fp2unsigned(double);

// Resets the walker's battle hook state: notifies the battle manager that
// the owning actor joins a battle, runs the PC-side init, then clears the
// walker's own status fields (six u32s, a byte and a float).
void cf::CfObjectImplWalker::initFields() {
    cf::CBattleManager::getInstance()->setPartyMaskFlag(1, 1);
    CfObjectImplPc::initFields();
    mField384 = 0;
    mField388 = BATTLE_ARTS_STEP_0;
    mField38C = 0;
    mField390 = 0;
    mField394 = 0;
    mField398 = 0;
    mField39C = 0;
    mField3A0 = lbl_eu_80666B84;
}

// Per-frame battle-object sync
// through the battle hooks, then walks the presentation/event flags to arm
// the battle-start/stop notifications, syncs the walker state hooks and
// dispatches the battle/talk notifications before the per-frame area update.
// (self fields: field_04, field_14, field_18, field_28)
void cf::CfObjectImplWalker::updateState() {
    if (mActor != 0 &&
        *mActor->CfObject_getMoveRateScale() != lbl_eu_80666B84) {
        // Plain casts here, not walkActor(): an inline call in the object
        // expression is evaluated before the argument, and retail reloads
        // mActor only after the nested m138 call.
        mActor->CfObject_setMoveValue(*mActor->CfObject_getMoveRateScale());
        mActor->CfObjectMove_recordMoveValue(
            *mActor->CfObject_getMoveRateScale() * lbl_eu_80666B88);
    }
    if (((cf::CfWalkField04*)mObject)->vf74() != 0) {
        if (mActor != 0) {
            noopDC();
            if (gmGameFlags & 0x800000) {
                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) == 0) {
                    mActor->CfObjectModel_bindModelTo(0, lbl_eu_804FC694);
                    dispatchItemLoad(mActor, 3);
                    gmGameFlags &= ~0x800000;
                }
            }
            if (gmGameFlags & 0x08000000) {
                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) == 0) {
                    mActor->CfObjectModel_bindModelTo(0, lbl_eu_804FC694);
                    dispatchItemLoad(mActor, 3);
                    gmGameFlags &= ~0x08000000;
                    UIWin_BuildFlagBufRec(2, 0, 0);
                }
            }
            onBattleChange();
            dispatchBattleSub();
            sweepMoveEffects();
            cf::CtrlBase* cast =
                dynamic_cast<cf::CtrlBase*>((CActInput*)mActor->CfObject_getCurrentTarget());
            if (cast != 0) {
                if (cast->vfunc4C() != 0) dispatchObjectFunc52();
                if (cast->vfunc50() != 0) tryStartBattle();
                if (cast->vfunc54() != 0) bindBattleObj();
                if (gmGameFlags & 0x200000) finishLeave();
            }
            CfObjectImplMove::repositionEffect();
        }
        if (mDriver->field_0x90 != 0) {
            getCharEffect()->update();
            updatePosition(&mVoice);
        }
    }
}

// Per-frame battle-state watcher for the walker's own battle object
// (retail labels L2DE0..L313C mirrored with gotos to keep the branch shape).
cf::CCharEffect* cf::CfObjectImplPc::getCharEffect() { return &mEffect; }

void cf::CfObjectImplWalker::onBattleChange() {
    CfObjectImplPc::onBattleChange();
    if (gmPauseFlags & 0x00080000) return;

    f32 dist;

    // Gate: needs a bound battle object, the 0x800 state clear, and bit 0x80
    // in its flag word.
    if (mActor->mTarget[0] == 0) goto L2DE0;
    if (cf::CfGameManager::getNullPtrC(0x800) != 0) goto L2DE0;
    if (!(mActor->mTarget[0]->field4EC &
          0x80)) {
        goto L2DE0;
    }
    // If the bound battle object belongs to the player and area step 0x82
    // has not been taken yet, take it now.
    {
        void* playerObj = cf::CfGameManager::getPlayer(0);
        if (playerObj != 0) {
            playerObj = (void*)((char*)playerObj - 0x3e9c);
        }
        if ((void*)mActor == playerObj) {
            if (cf::CfGameManager::getEventValue40(0x82) == 0) {
                cf::CfGameManager::setEventManagerValue(0x82, 1);
                cf::CfGameManager::queueEventId(0x82);
            }
        }
    }
L2DBC:
    if (cf::CBattleManager::getInstance() != 0) {
        cf::CBattleManager::getInstance()->unk194.setClamped(0);
    }
    cf::CfGameManager::beginGameOver(1);
L2DE0:
    // Move-value changed?
    if (mActor->CActorParam_getDamageScale() == 0.0f) return;

    {
        cf::CfObjectActor* bo = mActor;
        u32 v = *bo->CActorState::unk4->getStateData();
        if (testActorStatus(bo, &v, 0x1c) == 0) goto L30FC;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) goto L2EA0;

    // Accumulate elapsed time against one target-frame window.
    mField3A0 = mField3A0 + gmScene->getFrameDelta();
    {
        f32 frames = (f32)(CDeviceVI::getTargetFramerate() * 0x3c);
        if (!(mField3A0 >= frames)) goto L2EA0;
    }
    cf::CfGameManager::beginGameOver(0);
    mField3A0 = 0.0f;
L2EA0:
    // Track the battle manager's current target record; when the flag probe
    // is set and the record is live, a matching id disarms and exits early.
    {
        cf::CVisionSub* rec = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) goto L2EE8;
        if (rec == 0) goto L2EE8;
        // Either record id matching our move sub-object handle disarms.
        if (rec->field_04 == mActor->field_0x74) goto L30FC;
        if (rec->field_00 == mActor->field_0x74) goto L30FC;
    }
L2EE8:
    {
    dist = *mActor->CActorParam_UnkVirtualFunc104();
    CfEnumListHolder holder;
    {
        holder.get()->startEnumObjects(0x20, 0x800);

        // Battle-start candidate gate: player-side battle object, no party
        // member fighting, non-empty enum list.
        if (mActor->mTarget[0] == 0) goto L3030;
        if (mActor->mTarget[0]->calcAnimBlendWeight(0) == 0)
            goto L3030;
        if (mActor->mTarget[0]->field4EC & 0x100)
            goto L3030;
        if (mActor->unk3374 & 0x02000000) goto L3030;
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x200) != 0) goto L3030;
        {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            if (bm->mActorList3.size() != 0) goto L3030;
        }
        if (holder.get()->mObjList.mCount == 0) goto L3030;

        // Start the battle: notify the battle hooks, arm the move
        // sub-object's fight command and close the manager call.
        mActor->CActorParam_addHp(1.0f);
        mActor->CActorParam_initStatusCounter();
        mActor->setAnimModeArgs(0x2f, 1, -1, 1);
        mActor->setStateBitMask(0x200);
        cf::CfGameManager::handleFieldTransition();
        goto L313C;
    }
L3030:
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) goto L30F0;
    holder.get()->startEnumObjects(0x20, 0x1000);
    // Distance decayed past the threshold?
    if (!(dist > 5.0f)) goto L30F0;
    {
        CfWalkBMView* bm =
            (CfWalkBMView*)cf::CBattleManager::getInstance();
        if (bm->liveBattleCount < 0x64) goto L30C4;
        if (holder.get()->mObjList.mCount == 0) goto L30C4;
        // Count live battles on the second list; an empty chain or the
        // multi-battle flag disarms.
        if (cf::CBattleManager::getInstance()->mActorList2.size() != 0 &&
            !(mActor->unk3374 & 0x02000000)) goto L30CC;
    }
L30C4:
    cf::CfGameManager::beginGameOver(0);
L30CC:
    // Battle-object flag word still armed?
    if (mActor->mTarget[0] == 0) goto L30F0;
    if (!(mActor->mTarget[0]->field4EC &
          0x100)) {
        goto L30F0;
    }
    cf::CfGameManager::beginGameOver(0);
L30F0:;
    }
L30FC:
    // Re-run the 0x1c query; on a miss the timer resets.
    {
        cf::CfObjectActor* bo2 = mActor;
        u32 v2 = *bo2->CActorState::unk4->getStateData();
        if (testActorStatus(bo2, &v2, 0x1c) != 0) goto L313C;
        mField3A0 = 0.0f;
    }
L313C:
    return;
}

// Battle-entry/exit sync for the walker: arms the battle-entry notification
// when a talk source is idle (or the global actor is missing), runs the
// target-query checks, then either starts a new battle (enumerating the
// fight-capable actors, arming the walker hooks and the move sub-object) or
// forwards the pending battle-exit to the move sub-object / walker hooks.
void cf::CfObjectImplWalker::sweepMoveEffects() {
    u32 v1, v2, v3, v4, v5;
    if (gmGameFlags & 0x5000000) return;
    if (gmScene->getFrameDelta() == 0.0f) return;
    u32 gid = Selector_GetInstance()->mPrimary.mResult;
    u32 gid0 = gid;
    cf::CfWalkTalkSrc* actor =
        (cf::CfWalkTalkSrc*)findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
    if (gid0 == 0) goto L3284;
    if (actor == 0 || actor->t160() == 0) goto L320C;
    if (!(actor->flags & 8) || actor->t16C() == 0.0f) goto L3234;
L320C:
    rebindHandler(0);
    dispatchItemLoad(mActor, 0x800000);
    goto L3294;
L3234:
    {
        cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C((cf::CfObject*)actor);
        if (src != 0 && src->t164() == 0) {
            rebindHandler(0);
            dispatchItemLoad(mActor, 0x800000);
        }
    }
    goto L3294;
L3284:
    // Retail keeps a redundant re-test of the same gid compare here; every
    // source shape tried so far either folds the test away or re-emits the
    // compare instead of reusing cr0 (net -4 bytes).
    if (gid != 0) goto L3294;
    dispatchItemLoad(mActor, 0x800000);
L3294:
    // Target-query gates: with no query hit the target is attackable and a
    // fresh battle can start; the middle block runs only when the walker's
    // own 0x802 query misses.
    {
        cf::CfObjectActor* battleObj = mActor;
        v1 = *battleObj->CActorState::unk4->getStateData();
        if (testActorStatus(battleObj, &v1, 0x802) != 0) goto L34E4;
        v2 = *battleObj->CActorState::unk4->getStateData();
        if (testActorStatus(battleObj, &v2, 0x400000) != 0 && actor == 0) goto L3360;
        v3 = *battleObj->CActorState::unk4->getStateData();
        if (testActorStatus(battleObj, &v3, 0x800000) != 0) goto L3360;
        if (actor == 0) goto L34E4;
        if (actor->flags & 0x4) goto L34E4;
        if (actor->flags & 0x2) goto L34E4;
    }
L3360:
    // New-battle path: enumerate fight-capable actors, feed the walker's
    // selector, then route the first hit to the battle-entry hook.
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x80000002, 0);
        ml::CVec3* selector = dispatchObjectFunc23();
        holder.get()->sortEntriesByDistance(selector);
        if (holder.get()->mObjList.mCount != 0) {
            u32 item = holder.get()->getObjectIdAt(0);
            if (Selector_GetInstance()->issueRequest(0x80000003, 0,
                              item) != 0) {
                rebindHandler(Selector_GetInstance()->mPrimary.mResult);
            } else {
                mActor->setStateBitMask(0x200);
            }
        } else {
            cf::CfObjectActor* battleObj = mActor;
            v4 = *battleObj->CActorState::unk4->getStateData();
            if (testActorStatus(battleObj, &v4, 0x806) != 0) {
                mActor->setAnimModeArgs(0x31, 0, -1, 1);
            } else {
                cf::CfObjectActor* battleObj2 = mActor;
                v5 = *battleObj2->CActorState::unk4->getStateData();
                if (testActorStatus(battleObj2, &v5, 0x803) != 0) {
                    mActor->setStateBitMask(0x200);
                }
            }
        }
    }
L34E4:
    // Battle-exit forwarding: when the target actor differs from the move
    // sub-object's current target, bounce the notification to the selector
    // or the move sub-object depending on the battle-manager state.
    {
        if (Selector_GetInstance()->mPrimary.mResult == 0) goto L3600;
        u32 gid2 = Selector_GetInstance()->mPrimary.mResult;
        if (gid2 == mActor->CObjectParam_getSelfObjectId()) goto end;
        if (mActor->CBattleState_isStatusActive(0x11) != 0) goto end;
        if (((cf::CfWalkField3ED4*)mActor->mSubObj38)->vf40() == 0) {
            goto L35D8;
        }
        u8 b = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
        bool ok = (cf::CHAIN_STATE_LINK_SCAN <= b && b <= cf::CHAIN_STATE_RELINK_18);
        if (ok) {
            if (mActor->CActorParam_getBattleStats()->unk4 != 0) goto L35D8;
        }
        if (((CfWalkBMView*)cf::CBattleManager::getInstance())->field_20C8 == 0) goto end;
        if (mActor->CActorParam_getBattleStats()->unk4 == 0) goto end;
    }
L35D8:
    rebindHandler(Selector_GetInstance()->mPrimary.mResult);
    goto end;
L3600:
    if (mActor->CObjectParam_getSelfObjectId() == 0) goto end;
    if (gmGameFlags & 0x1000000) goto end;
    {
        u32 m = mActor->CObjectParam_getSelfObjectId();
        if (Selector_GetInstance()->issueRequest(0x80000003, 0, m) != 0) {
            if (cf::CBattleManager::getInstance()->CheckUnk84Flag(1) != 0) {
                resolveActorRef();
            }
        } else {
            rebindHandler(0);
            dispatchItemLoad(mActor, 0x800000);
        }
    }
end:
    return;
}

// Per-frame battle-state sync: asks the move sub-object's battle sub-object
// (dynamic-cast) which battle flags changed and forwards the notifications
// to the selector global, plus the walker's own state hook.
void cf::CfObjectImplWalker::dispatchBattleSub() {
    cf::CfObjectActor* battleObj = mActor;
    cf::CtrlBase* cast = dynamic_cast<cf::CtrlBase*>((CActInput*)battleObj->CfObject_getCurrentTarget());
    if (gmScene->getFrameDelta() != lbl_eu_80666B84 && cast != 0) {
        cf::CtrlBase* sub = cast;
        if (sub->vfunc44() != 0) {
            Selector_GetInstance()->setTargetFlag04();
        }
        if (sub->vfunc48() != 0) {
            Selector_GetInstance()->setTargetFlag08();
        }
        if (sub->vfunc20() != 0) {
            Selector_GetInstance()->fetchResult();
            rebindHandler(0);
        }
        if (sub->vfunc18() != 0) {
            Selector_GetInstance()->reissueRequest();
        }
        if (sub->vfunc1C() != 0) {
            Selector_GetInstance()->reissueRequest();
        }
        sub->vfunc30();
        sub->vfunc34();
        sub->vfunc38();
        sub->vfunc3C();
        sub->vfunc40();
    }
}

// On a battle-id match on the own battle object, forwards to the walker's
// battle-entry hook and hands the battle object to the manager helper.
void cf::CfObjectImplWalker::onBattleEntry(void* src) {
    if (src == mActor->mTarget[0]) {
        dispatchObjectFunc48();
        cf::CBattleManager::getInstance()->evalBattleTarget(mActor);
    }
}

// Battle-object command dispatch (battle id must match the walker's own):
// routes sub-object commands (0x12 arts, 0x7 fight, 0x2/0x4 target queries)
// to the move sub-object / battle manager.
void cf::CfObjectImplWalker::driveTransition(void* src, u32 cmd, u32 a4, u32 a5, u32 a6) {
    if (src != mActor->mTarget[0]) return;
    CfObjectImplPc::driveTransition(src, cmd, a4, a5, a6);
    switch (cmd) {
        case 0x12:
            mActor->setStateBitFlag(4);
            Selector_GetInstance()->setRequestParams( 0x80000003, 0, 0);
            break;
        case 0x7:
            mActor->setStateBitFlag(0x400);
            mActor->mFlags68 &= ~0x800;
            Selector_GetInstance()->setRequestParams( 0x80000004, 0x4002, 0);
            break;
        case 0x2: {
            cf::CfObjectActor* bo = mActor;
            u32 v = *bo->CActorState::unk4->getStateData();
            if (testActorStatus(bo, &v, 3) != 0) {
                cf::CBattleManager::getInstance()->registerBattleActor(mActor);
            }
            break;
        }
        case 0x4: {
            cf::CfObjectActor* bo = mActor;
            u32 v2 = *bo->CActorState::unk4->getStateData();
            u32 v3;
            // Either target query hitting arms the battle-exit notification.
            if (testActorStatus(bo, &v2, 1) != 0) goto battle_exit;
            bo = mActor;
            v3 = *bo->CActorState::unk4->getStateData();
            if (testActorStatus(bo, &v3, 2) == 0) goto battle_skip;
        battle_exit:
            dispatchItemLoad(mActor, 0xE);
            UIWin_ControlWindowLists(1, 0);
        battle_skip:
            mActor->setStateBitFlag(0x100);
            break;
        }
    }
}


// Party/battle-state update: mirrors the PC battle flags into the move
// sub-object, sweeps the party list feeding the move's fight state, and
// arms the area's battle-exit notification when nothing else is fighting.
void cf::CfObjectImplWalker::sweepReposition() {
    if (Selector_GetInstance()->mPrimary.mResult != 0) {
        resolveActorRef();
    }
    mActor->CActorState::unk4->clearStateFlags8(0x400000);
    mActor->CActorState::unk4->clearStateFlags8(0x800000);
    cf::CfCam* gm = cf::CfGameManager::getInstance()->getCameraDataBlock();
    if (gm != 0) {
        gm->setFlag(0x10, 1);
        if (Selector_GetInstance() != 0) {
            void* obj = findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
            if (obj != 0) {
                gm->setLookatSrc(static_cast<ml::CVec3*>(((cf::CfWalkObjAC*)obj)->vfAC()));
            }
        }
    }
    // Sweep the party list, pushing each member into the move's fight state.
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x20, 1);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        void* obj = findObjectById(holder.get()->getObjectIdAt(i));
        if (obj != cf::CfGameManager::getPlayer(0)) {
            ((cf::CfObjectActor*)MapFx_ResolveOwner(obj))->setStateBitMask(0x100);
        }
    }
    // With no battle running, arm the walker's battle-exit notification.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList3.size() == 0) {
        if (!(mActor->CActorParam_getMoveRecord()->mFlagsArray[1].flags & 0xC00)) {
            {
                bool off = CtrlRemote_TouchBitByArg(0x335F) == 0;
                if (!off) {
                    CUICfManager_queueFactoryMenu(1, lbl_eu_80666B8C);
                    bindIndexedEffect(0xC3, 0);
                }
            }
        }
    }
    CfObjectImplPc::sweepReposition();
}

// Leaves the current battle: cancels the move sub-object's fight state,
// then runs the PC-side leave hook.
void cf::CfObjectImplWalker::resetStateDriver() {
    mActor->CfObject_createMoveTarget(0);
    CfObjectImplPc::resetStateDriver();
}

// Toggles the current target selection: resolves the actor from the global
// battle list (or from the move sub-object), then walks the enum list of
// battle actors and applies a sight-line clamp to the selected one.
void cf::CfObjectImplWalker::toggleTargetSel() {
    void* v = findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
    if (v == 0) {
        v = findObjectById((int)mActor->CObjectParam_getSelfObjectId());
    }
    if (v == 0) return;
    cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)((cf::CfObjectMove*)v)->getSelfIfActive();
    if (mgr == 0) return;

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x300, 0);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
            findObjectById(holder.get()->getObjectIdAt(i)));
        if (src == mgr) continue;
        if (src->flags & 0x10000) continue;
        if (src->t160() == 0) continue;
        ((cf::CfObjectMove*)src)->setMoveSpeed(lbl_eu_80666BA4);
    }
}

// Point the move sub-object at its primary anim target's position (works on
// the CfObjectMove base, so the target is read through the base pointer).
static inline void faceMoveTarget(cf::CfObjectMove& move) {
    move.CfObject_setMoveTargetVec(&move.mTarget[0]->vec3B4());
}

// Battle-start gate for the walker: with no battle registered and the time
// outside the flagged cutscene windows, validates the actor/talk state and
// starts a battle (camera/art setup, party sight-line clamps) or runs the
// non-talk fallback for other actor kinds.
void cf::CfObjectImplWalker::dispatchObjectFunc52() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    // Count registered battles; retail keeps two independent reads of the
    // list head live in separate registers across the walk.
    u32 count = 0;
    _reslist_node<cf::CfObjectActor*>* head = bm->mActorList1.mStartNodePtr;
    _reslist_node<cf::CfObjectActor*>* cur = head->mNext;
    while (cur != bm->mActorList1.mStartNodePtr) {
        cur = cur->mNext;
        count++;
    }
    if (count != 0) return;
    if (gmGameFlags & 0x1000000) {
        toggleTargetSel();
        return;
    }
    // Retail spills only the hours half to a callee-saved register; the
    // minutes half is masked inline into the add.
    u32 h = (u16)cf::CfGameManager::getControllerWordA33C();
    u32 t = (u16)cf::CfGameManager::getControllerWordA37C() + h * 60;
    if (0x167 <= t && t <= 0x169) return;
    if (0x437 <= t && t <= 0x439) return;
    if (getUnk80664658()->mFlags & 0x4000000) return;
    void* actor = findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
    if (actor == 0) {
        actor = findObjectById((int)mActor->CObjectParam_getSelfObjectId());
    }
    if (actor == 0) return;
    if (QstCnt_HasInstance_6B94() != 0) return;
    cf::CActParamAnimGame* bf = mActor->mTarget[0];
    if (bf != 0) {
        if (bf->field530 & 1) return;
        // Either flag arming lets the battle start.
        if (!(bf->field4EC & 0x8000) && !(bf->field4EC & 0x2)) return;
    }
    // Talk-source gate: bit 3 of the actor flags selects the talk path
    // (retail computes the boolean via the cntlzw/srwi idiom).
    u32 f64 = ((cf::CfWalkActorObj*)actor)->flags;
#undef __cntlzw
    if (((u32)__cntlzw((u32)__cntlzw(f64 & 8) >> 5) >> 5) != 0) {
        cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)((cf::CfObjectMove*)actor)->getSelfIfActive();
        if (mgr->vf228() == 9) return;
        if (mgr->vf174() < 1.0f) return;
        if (!(mgr->flags2 & 0x100000)) return;
        if (mgr->flags2 & 0x6000) return;
        if (((CScn*)gmScene)->isFadeInDone() == 0) return;
        if (cf::CfGameManager::isAnyFieldFlagSet() != 0) return;
        if (static_cast<cf::CtrlNpc*>(mgr->t110())->isActive() != 0) return;
        if (isQuestLogMenuActive() != 0) return;
        if (KizunagramIsCreated() != 0) return;
        if (CMenuTutorialList_IsActive() != 0) return;
        if (CSysWinBuff::getInstance() != 0) return;
        cf::CfObjectMove& move = *mActor;
        cf::CActParamAnimGame* bsub = move.mTarget[0];
        if (!(bsub->field4EC & 0x2)) {
            // Ground-probe the talk position; retail passes a fresh copy of
            // the sum vector to the probe (by-value temp).
            int blocked = 1;
            ml::CVec3 local(0.0f, 0.8f, 0.0f);
            ml::CVec3 pos = *move.CfObject_getPosVector();
            ml::CVec3 sum = pos + local;
            ml::CVec3 arg = sum;
            if (ScnRes_VertRayForward_E398(&arg, 0x4a05, 0, 0, -6.0f,
                              0.0f) != 0) {
                if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                    blocked = 0;
                }
            }
            if (blocked != 0) return;
        }
        if (mActor->checkStateFlags(1) == 0) {
            UIWin_ControlWindowLists(1, 1);
        }
        MenuUpdate_SignalGlobalField64();
        mgr->t00(1);
        mgr->t48(mActor->field_0x74);
        cf::CfWalkBattleSubC4* sub = (cf::CfWalkBattleSubC4*)mgr->battleSubObject;
        if (sub != 0) {
            if (!(sub->flags & 0x400000)) {
                if (mgr->flags & 1) {
                    ((cf::CfObject*)mgr)->requestVoice(
                        0x1195, -1, 1.0f, 30.0f);
                } else {
                    // Retail converts the sdata2 constant through
                    // __cvt_fp2unsigned for the fourth argument.
                    ((cf::CfObjectMove*)mgr)->relaySubB0Slot54(0x65, 0,
                                  __cvt_fp2unsigned(80.0f),
                                  1.0f, 30.0f);
                }
            }
        }
        if (bf != 0) {
            bf->field4EC |= 0x1000;
            faceMoveTarget(*mActor);
        }
        gmGameFlags |= 0x1000000;
        if (((cf::CfWalkActorObj*)actor)->battleSubObject != 0) {
            mActor->CfObjectModel_bindModelTo((cf::CfObject*)actor, "JUhead");
        }
        // Clamp the sight-line of every other talk source in the area.
        {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x300, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
                    findObjectById(holder.get()->getObjectIdAt(i)));
                if (src != mgr) {
                    if (src->t160() != 0) {
                        ((cf::CfObjectMove*)src)->setMoveSpeed(20.0f);
                    }
                }
            }
            awardCount8F();
        }
        goto L4C30;
    }
    // Non-talk actor: route through the cast checks and the area hooks.
    if ((f64 & 0x4000) != 0 || (f64 & 0x8000) != 0) {
        cf::CfObjectPoint* point =
            dynamic_cast<cf::CfObjectPoint*>((cf::CfObject*)actor);
        if (point->getKind() == 0xc) return;
        if (point->mFlag90 != 0) {
            getUnk80664658()->field_0x218 = actor;
            return;
        }
        if (isQuestLogMenuActive() != 0) return;
        if (KizunagramIsCreated() != 0) return;
        if (CMenuTutorialList_IsActive() != 0) return;
        if (CSysWinBuff::getInstance() != 0) return;
        MenuUpdate_SignalGlobalField64();
        point->setStateBitMask(1);
        gmGameFlags |= 0x1000000;
        {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x300, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfWalkTalkSrc* talk =
                    (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById(
                        holder.get()->getObjectIdAt(i)));
                if (talk->t160() != 0) {
                    ((cf::CfObjectMove*)talk)->setMoveSpeed(20.0f);
                }
            }
        }
        goto L4C30;
    }
    if (f64 & 0x100) return;
L4C30:
    UIWin_ClearTimer();
    mActor->setStateBitFlag(1);
    dispatchItemLoad(mActor, 1);
    mActor->CActorParam_refreshBattleAction();
}

// Battle-actor sweep for the walker: scans the party list for a talk source
// in range and facing the player, dispatches its art/action hooks, then
// closes the battle with the move sub-object and clears the event flag.
void cf::CfObjectImplWalker::noopDC() {
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x200, 0);
        ml::CVec3* mAC = mActor->CfObject_getPosVector();
        holder.get()->filterInRange(mAC, 1, 15.0f);
        holder.get()->filterOnScreen(gmScene, 1);
        ml::CRect rect;
        CView::insetRectToView(rect, gmScene->getView(-1));
        // No user float locals here: retail hoists the int->float bias double
        // (lbl_eu_80666BA8) and the two comparison constants (B84, B8C) straight
        // into f29/f30/f31 in first-use order.
        s32 found = 0;
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* item = holder.get()->getEntryAt(i);
            cf::CfWalkTalkSrc* src =
                (cf::CfWalkTalkSrc*)func_800BBC0C(item->object);
            if (gmGameFlags & 0x800000) goto L3ADC;
            if (item->field_18 & 0x70) goto L3ADC;
            s32 q = ((s32)rect.mSize.x) / 4;
            if (item->mScreenPos.x < (f32)q) goto L3ADC;
            if (item->mScreenPos.x > (f32)(q * 3)) goto L3ADC;
            if (found != 0) goto L3ADC;
            if (src->t16C() != 0.0f) goto L3ADC;
            if (src->vf174() != 1.0f) goto L3ADC;
            if (src->t160() == 0) goto L3ADC;
            if (src->battleSubObject == 0) goto L3ADC;
            if (src->t164() == 0) goto L3ADC;
            if (src->subObject == 0) goto L3ADC;
            if (((CScn*)gmScene)->isFadeInDone() == 0) goto L3ADC;
            // Target found: run the target-query checks to decide the hook.
            cf::CfObjectActor* bo = mActor;
            u32 v1 = *bo->CActorState::unk4->getStateData();
            if (testActorStatus(bo, &v1, 3) != 0) goto L3B20;
            bo = mActor;
            u32 v2 = *bo->CActorState::unk4->getStateData();
            if (testActorStatus(bo, &v2, 4) != 0) goto L3B20;
    L3ADC:
            if (src->t04(8) == 0) goto L3B48;
            UIWin_ShowTalkWindow(src->objectHandle);
            src->t08(8);
            goto L3B48;
    L3B20:
            if (TalkWin_IsActive_CD24() != 0) goto L3B48;
            src->t00(8);
            found = 1;
    L3B48:
            ;
        }
    }
        // Battle-entry: with the event flag set and no active battle object,
        // bind the player actor into the move sub-object and clear the flag
        // (retail dereferences mTarget[0] without a null test).
        if (gmGameFlags & 0x800000) {
            cf::CActParamAnimGame* bf = mActor->mTarget[0];
            if ((bf->field0C & 0x40000000) || (bf->field4EC & 0x40000000)) {
                goto L3C68;
            }
            UIWin_ControlWindowLists(1, 0);
            mActor->CfObjectModel_bindModelTo(0, "JUhead");
            dispatchItemLoad(mActor, 3);
            gmGameFlags &= ~0x800000;
            void* actor = findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
            if (actor == 0) goto L4070;
            ((cf::CfWalkTalkSrc*)actor)->t08(1);
            ((cf::CfWalkTalkSrc*)actor)->t10(3);
            ((cf::CfWalkTalkSrc*)actor)->t48(0);
            if (((cf::CfWalkActorObj*)actor)->flags & 8) {
                ((cf::CfWalkTalkSrc*)actor)->t1AC(0, "JUhead");
            }
            goto L4070;
        }
    L3C68:
        // Party/action sweep: runs the pending battle-state transitions, then
        // the party-wide sight-line clamps before closing the battle.
        {
            u32 done = 0;
            if (UIWin_HasPendingUpdate(1) == 0) {
                if (hasAnyFlags(0x8000) != 0) {
                    if (stepBattleArts(mField384, 0) != 0) goto L4070;
                } else if (hasAnyFlags(0x80000) != 0) {
                    if (advanceBattleStep(0, 0) != 0) goto L4070;
                }
            }
            if (getQuestWindow() != 0) goto L4070;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0xa20, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                void* obj = findObjectById(holder.get()->getObjectIdAt(i));
                cf::CfObjectMove* msub = mActor;
                if (msub == obj) continue;
                cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)obj;
                if (src->t04(1) != 0) continue;
                if (src->t04(0x10) != 0) continue;
                if (src->t1C(1) == 0) continue;
                done = 1;
                goto L3DD4;
            }
        L3DD4:
            if (done != 0) goto L4064;
            if (UIWin_HasPendingUpdate(1) != 0) goto L4064;
            holder.get()->startEnumObjects(0x300, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
                    findObjectById(holder.get()->getObjectIdAt(i)));
                if (src->flags2 & 0x100000) {
                    ((cf::CfObjectMove*)src)->setMoveSpeedGated(20.0f);
                }
            }
            void* actor = findObjectById((int)mActor->CObjectParam_getSelfObjectId());
            if (actor != 0) {
                if (hasAnyFlags(0x10000) != 0 ||
                    (gmGameFlags & 0x08000000)) {
                    clearObjectMask8(0x10000);
                } else {
                        void* art = UIWin_BuildFlagBufBySlot(
                            ((cf::CfWalkTalkSrc*)actor)->objectId);
                        if (art != 0) {
                            u32 t = ((cf::CfWalkArtRec*)art)->field_4;
                            bool isFC = (t == 0xfc || t == 0xfd);
                            if (isFC) {
                                ((CFlagBuffer*)art)->commit();
                                toggleObjectMask8(0x10000, true);
                                goto L4070;
                            }
                            if (t == 0x2) {
                                if (UIWin_GetTimer() == 0) {
                                    ((CFlagBuffer*)art)->commit();
                                } else {
                                    ((CFlagBuffer*)art)->resetThunk();
                                }
                            }
                        } else {
                            void* art2 = UIWin_BuildFlagBufCanShow(
                                ((cf::CfWalkTalkSrc*)actor)->objectId);
                            if (art2 != 0) {
                                if (UIWin_GetTimer() == 1) {
                                    ((CFlagBuffer*)art2)->reset();
                                } else {
                                    UIWin_GetTimer();
                                }
                            }
                        }
                    }
                if (((cf::CfWalkActorObj*)actor)->flags & 8) {
                    cf::CfWalkTalkSrc* mgr =
                        (cf::CfWalkTalkSrc*)((cf::CfObjectMove*)actor)->getSelfIfActive();
                    if (mgr->vf22C() != 0) {
                        u32 v = mgr->vf22C();
                        CtrlRemote_SetSharedBit((u32)(uintptr_t)v + 0xa20, 1);
                        awardQuestFlags();
                    }
                    if (!(gmGameFlags & 0x08000000)) {
                        u16 v5 = mActor->unk8C_3;
                        if (v5 == 8) v5 = 3;
                        UIWin_BuildFlagBufRec(3, ((cf::CfWalkTalkSrc*)actor)->objectId,
                                      v5);
                    }
                    CtrlObjectParam_SetWorkTailValue(mgr->objectId);
                } else {
                    u32 f64 = ((cf::CfWalkActorObj*)actor)->flags;
                    if ((f64 & 0x20000) != 0 || (f64 & 0x10000) != 0) {
                        UIWin_BuildFlagBufRec(5, ((cf::CfWalkTalkSrc*)actor)->objectId,
                                      0);
                    }
                }
            }
            mActor->CfObjectModel_bindModelTo(0, "JUhead");
            dispatchItemLoad(mActor, 3);
            gmGameFlags &= ~0x800000;
    L4064:;
        }
L4070:
    return;
}

// Battle arts-state machine: uses the bdat table for the current battle
// state (field_388) to pick the next action row, then advances the state or
// resets the walker's battle fields. Returns 1 when a step was taken.
// Statement order mirrors retail so the callee-saved allocation matches
// (self=r26, battleId=r27, slot=r23, probe=r28, base=r25, fp=r31...).
// Retail .rodata table (.rodata+0x18): bdat file names for the three battle-arts slots; name-guess: pctalk_* relocs.
static const char* const sBattleArtsTalkFiles[3] = {
    "pctalk_01",
    "pctalk_02",
    "pctalk_02",
};

int cf::CfObjectImplWalker::stepBattleArts(u32 battleId, u32 slot) {
    const char* tbl[3];
    for (int j = 0; j < 3; j++) {
        tbl[j] = sBattleArtsTalkFiles[j];
    }
    void* probe = Bdat_GetTable_AA34();
    if (battleId == 0) goto reset;
    if (mField388 == BATTLE_ARTS_STEP_3) goto reset;
    if (hasAnyFlags(0x8000) == 0) {
        toggleObjectMask8(0x8000, true);
        mField388 = BATTLE_ARTS_STEP_0;
        mField384 = battleId;
    }
    Bdat_GetTable_AA34();
    void* fp = getFP(tbl[mField388]);
    if (fp == 0) goto reset;
    if (probe == 0) goto reset;
    int rowCount = Bdat_GetMaxRow_B1EC(fp);
    switch (mField388) {
    case BATTLE_ARTS_STEP_0: {
        mField398 = slot;
        cf::CfWalkTalkSrc* obj =
            (cf::CfWalkTalkSrc*)findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
        if (obj != NULL) {
            obj->t10(1);
        }
        // Retail keeps the row index in the probe register (r28) and the
        // 1-based column index in r29.
        for (int i = 0; i < rowCount; i++) {
            int idx = i + 1;
            // Column reads use the deref-of-storage idiom: binding the accessor
            // result to an address-taken u32 gives it a stack home, so the
            // first-byte test compiles to retail's stw/lbz round-trip.
            u32 cKind = getBdatStringColumnValue(fp, "type", idx);
            if (*(const u8*)&cKind == battleId) {
                u32 cType = getBdatStringColumnValue(fp, "server", idx);
                u16 v = mActor->unk8C_3;
                if (v == 8) v = 3;
                if (v == *(const u8*)&cType) {
                    char* col3 =
                        (char*)getBdatStringColumnValue(fp, "message", idx);
                    UIWin_CreateTalkWin(mActor->field_0x74, col3, 1);
                    mField388++;
                    return 1;
                }
            }
        }
        goto reset;
    }
    case BATTLE_ARTS_STEP_1: {
        if (mField398 == 0) {
            // Random flag mask: 86% chance of picking one of two enum-filter
            // bits, otherwise unfiltered.
            u32 mask;
            if ((u32)rand() % 100 < 0x56) {
                if ((u32)rand() & 1) {
                    mask = 0x100000;
                } else {
                    mask = 0x200000;
                }
            } else {
                mask = 0;
            }
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(mask, 0);
            mField394 = holder.get()->findFirstCleanObjectId();
        }
        cf::CfWalkTalkSrc* talk =
            (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById((int)mField394));
        if (talk == 0) goto reset;
        u16 t8c = talk->objectId;
        if (t8c == 8) t8c = 3;
        // Separate loop variable: the slot param dies in case 0, so retail
        // colors this counter freshly (r23) instead of extending the param.
        for (int row = 0; row < rowCount; row++) {
            int idx = row + 1;
            u32 cKind = getBdatStringColumnValue(fp, "type", idx);
            if (*(const u8*)&cKind == battleId) {
                u32 cType = getBdatStringColumnValue(fp, "server", idx);
                u16 v = mActor->unk8C_3;
                if (v == 8) v = 3;
                if (v == *(const u8*)&cType) {
                    u32 cFight = getBdatStringColumnValue(fp, "receiver", idx);
                    if (*(const u8*)&cFight == t8c) {
                        // This column is indexed beyond byte 0, so it stays a
                        // real pointer in a register (no round-trip).
                        char* pTime =
                            (char*)getBdatStringColumnValue(fp, "low_receiver", idx);
                        // "MM" style two-digit seconds field (colon marker).
                        s32 digit = (s8)pTime[9] - '0';
                        if ((u8)pTime[0xb] == ':') {
                            digit = (s8)pTime[0xa] + digit * 10 - '0';
                        }
                        mField390 = 0;
                        u32 hit = CtrlRemote_TouchBitByArg(
                            (u32)UIWin_PackHiLo(0x280016, digit + 1));
                        u32 rem = (u32)rand();
                        f32 rate = (f32)(s32)hit;
                        if ((f32)(s32)(rem % 100) <
                            rate * 0.02f * 0.6f +
                                20.0f) {
                            mField390 = 1;
                        }
                        char* col5 = (char*)getBdatStringColumnValue(
                            fp, mField390 ? "high_receiver"
                                                : "low_receiver",
                            idx);
                        UIWin_CreateTalkWin(talk->objectHandle, col5, 1);
                        mField38C = idx;
                        mField388++;
                        cf::CfObjectMove* msub = mActor;
                        talk->t1AC((u32)msub, "JUhead");
                        talk->t10(1);
                        awardCount91();
                        return 1;
                    }
                }
            }
        }
        goto reset;
    }
    case BATTLE_ARTS_STEP_2: {
        if (mField390 == 0) goto reset;
        char* col = (char*)getBdatStringColumnValue(
            fp, "high_server", mField38C);
        UIWin_CreateTalkWin(mActor->field_0x74, col, 1);
        cf::CfWalkTalkSrc* talk =
            (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById((int)mField394));
        if (talk != 0) {
            mActor->CfObjectModel_bindModelTo((cf::CfObject*)talk, "JUhead");
        }
        mField388++;
        return 1;
    }
    default:
        break;
    }
reset:
    {
        cf::CfWalkTalkSrc* talk =
            (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById((int)mField394));
        if (talk != 0) {
            talk->t1AC(0, "JUhead");
            talk->t10(3);
        }
        cf::CfWalkTalkSrc* talk2 =
            (cf::CfWalkTalkSrc*)func_800BBC0C(
                findObjectById((int)Selector_GetInstance()->mPrimary.mResult));
        if (talk2 != 0) {
            mActor->CfObjectModel_bindModelTo((cf::CfObject*)talk2, "JUhead");
        }
        mField384 = 0;
        mField388 = BATTLE_ARTS_STEP_0;
        mField38C = 0;
        mField390 = 0;
        mField398 = 0;
        clearObjectMask8(0x8000);
        return 0;
    }
}

// Battle-state gate for the walker: refuses while any battle/event is
// registered or the target is in a flagged time window, then walks the
// talk-source state checks before starting a new battle (notifies the
// source, arms the walker hooks, sweeps the party for sight-line clamps,
// syncs the battle object and resets the walker's state word).
void cf::CfObjectImplWalker::tryStartBattle() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList1.size() != 0) return;
    if (gmGameFlags & 0x9048000) return;
    cf::CfWalkTalkSrc* actor =
        (cf::CfWalkTalkSrc*)findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
    if (actor == 0) return;
    if (QstCnt_HasInstance_6B94() != 0) return;
    u16 h = cf::CfGameManager::getControllerWordA33C();
    u16 m = cf::CfGameManager::getControllerWordA37C();
    u32 t = (u32)m + (u32)h * 60;
    if ((0x167 <= t && t <= 0x169) || (0x437 <= t && t <= 0x439)) return;

    if (((cf::CfWalkActorObj*)actor)->flags & 8) {
        cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)((cf::CfObjectMove*)actor)->getSelfIfActive();
        if ((s32)mgr->vf228() != 2) return;
        if (mgr->vf174() < 1.0f) return;
        if (!(mgr->flags2 & 0x100000) || (mgr->flags2 & 0x6000)) return;
        if (mgr->t1C(0x1000) != 0) return;
        UIWin_ControlWindowLists(1, 1);
        if (isQuestLogMenuActive() != 0 ||
            KizunagramIsCreated() != 0 ||
            CMenuTutorialList_IsActive() != 0 ||
            CSysWinBuff::getInstance() != 0) return;
        MenuUpdate_SignalGlobalField64();
        mgr->t00(1);
        mgr->t48(mActor->field_0x74);
        toggleObjectMask8(0x00080000, true);
        gmGameFlags |= 0x09000000;
        mActor->CfObjectModel_bindModelTo((cf::CfObject*)actor, "JUhead");

        // Sweep the party list; clamp the sight-line of every talk source
        // except the one we are starting the battle with.
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x300, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
                findObjectById(holder.get()->getObjectIdAt(i)));
            if (src == mgr) continue;
            if (src->t160() == 0) continue;
            ((cf::CfObjectMove*)src)->setMoveSpeed(20.0f);
        }
        dispatchItemLoad(mActor, 1);
        mActor->CActorParam_refreshBattleAction();
        if (mActor->mTarget[0] != 0) {
            mActor->mTarget[0]->field4EC |= 0x1000;
            faceMoveTarget(*mActor);
        }
        // Scan the 9 party members (battle then reserve) for status 0x8F.
        int found = 0;
        int* base = CtrlObjectParam_GetSlotTableBase()->ids.arr1;
        for (int j = 0; j < 9; j++) {
            if (base[j] != 0 &&
                Counter_TestBit(&CtrlObjectParam_GetCharEntry((u16)base[j])->mStatusTable, 0x8f) != 0) {
                found = 1;
            }
        }
        if (found != 0) {
            BtlDmg_FilterNotifyDamage(mActor->field_0x74, 0x8f, 9);
        }
    }
    mField388 = BATTLE_ARTS_STEP_0;
}

// Enemy-side battle arts state machine: scans the fight-capable actor list
// for a free talk source, then advances the bdat-driven battle step counter
// (field_388) through its six states. Returns 1 when a step was taken.
extern "C" u32 __cvt_fp2unsigned(double);
int cf::CfObjectImplWalker::advanceBattleStep(u32 a, u32 b) {
    // Resolve the global actor and its talk-source manager.
    void* tbl98;
    cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)((cf::CfObjectMove*)findObjectById((int)Selector_GetInstance()->mPrimary.mResult))->getSelfIfActive();
    tbl98 = ::cf::CfBdat::spFldNpcListFileData;

    int found = 0;
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x220, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfWalkTalkSrc* talk =
                (cf::CfWalkTalkSrc*)func_800BBC0C(
                    findObjectById(holder.get()->getObjectIdAt(i)));
            // Skip entries bound to this walker's own move sub-object.
            cf::CfObjectMove* bo = mActor;
            if ((void*)bo == (void*)talk) {
                continue;
            }
            if (talk->t04(1) != 0 || talk->t1C(1) != 0) {
                found = 1;
                break;
            }
        }

        if (found == 0 || mgr == 0) {
            // No candidate: detach the move sub-object and reset to state 5.
            mActor->CfObjectModel_bindModelTo(0, "JUhead");
            dispatchItemLoad(mActor, 3);
            gmGameFlags &= ~0x1000000;
            mField388 = BATTLE_ARTS_STEP_5;
        }
    }

    switch ((int)mField388) {
    case BATTLE_ARTS_STEP_0:
        if (mgr->t1C(1) != 0) {
            // First contact: pick the intro line for the actor kind.
            char* strbase = "JUhead";
            char* p = (char*)getBdatStringColumnValue(
                tbl98, strbase + 0x4b,
                (int)mgr->objectId);
            u8 kind = *(u8*)p;
            char* col = (char*)getBdatStringColumnValue(
                ::cf::CfBdat::spCurExTalkListFileData, "exc_talk1", kind);
            UIWin_ControlWindowLists(1, 1);
            mField394 = mgr->objectHandle;
            mField38C = kind;
            UIWin_CreateTalkWin(mgr->objectHandle, col, 1);
            // Retail converts the sdata2 constant through __cvt_fp2unsigned.
            ((cf::CfObjectMove*)mgr)->relaySubB0Slot54(0x65, 0,
                          __cvt_fp2unsigned(80.0f),
                          1.0f, 30.0f);
            mField388++;
        }
        break;
    case BATTLE_ARTS_STEP_1: {
        UIWin_CreateTalkWin(mField394, "<ex>", 1);
        u32 st = mField388;
        mField388 = st + 1;
        CfObjectMove_relaySubB0Slot58(mgr, 0x65, 0, st);
        break;
    }
    case BATTLE_ARTS_STEP_2:
        if (ItemEx_GetFlagByte() != 0) {
            UIWin_CreateTalkWin(mField394,
                          (char*)getBdatStringColumnValue(
                              ::cf::CfBdat::spCurExTalkListFileData, "exc_talk2",
                              mField38C),
                          1);
            ((cf::CfObjectMove*)mgr)->relaySubB0Slot54(0x66, 0,
                          __cvt_fp2unsigned(80.0f),
                          1.0f, 30.0f);
            mField388++;
        } else {
            UIWin_CreateTalkWin(mField394,
                          (char*)getBdatStringColumnValue(
                              ::cf::CfBdat::spCurExTalkListFileData, "exc_talk3",
                              mField38C),
                          1);
            mField388 = BATTLE_ARTS_STEP_5;
        }
        break;
    case BATTLE_ARTS_STEP_3: {
        // Queue the follow-up event with fixed flags (last arg on stack).
        char* ev = (char*)getBdatStringColumnValue(
            tbl98, "present", (int)mgr->objectId);
        UIWin_CreateItemMulti(*(u16*)&ev, 0, 0, 0, 0, 1, 0, 1, 0);
        mField388++;
        break;
    }
    case BATTLE_ARTS_STEP_4:
        UIWin_CreateTalkWin(mField394,
                      (char*)getBdatStringColumnValue(
                          ::cf::CfBdat::spCurExTalkListFileData, "exc_talk3",
                          mField38C),
                      1);
        mField388++;
        break;
    case BATTLE_ARTS_STEP_5:
        // Reset every battle-step field and drop the local flag bit.
        mField384 = 0;
        mField388 = BATTLE_ARTS_STEP_0;
        mField38C = 0;
        mField390 = 0;
        mField394 = 0;
        mField398 = 0;
        clearObjectMask8(0x80000);
        break;
    }
    return 1;
}

// Battle-start effect fanfare: clears every party member's pending battle
// state, notifies the battle manager, then walks the actor list rolling
// random gates to broadcast three area effects (0x44/0x45/0x02) plus a
// per-member command (0x36). The enum-list handle is re-fetched through
// get__16CfEnumListHolderFv on every use (retail keeps no cached pointer).
void cf::CfObjectImplWalker::nopF0(u32 flag) {
    // Reset pass over the party records.
    {
        CfEnumListHolder holderA;
        holderA.get()->startEnumObjects(0x20, 0);
        for (u32 i = 0; i < holderA.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* rec = (cf::CfObjectActor*)MapFx_ResolveOwner(
                holderA.get()->getObjectAt((int)i));
            if (rec->CActorParam_getStatusCount() == 0) {
                rec->CActorParam_resetTensionState(1);
            }
        }
    }

    // Notify the battle manager of the battle start (variant depends on the
    // caller's flag), then sync the battle object.
    if (flag != 0) {
        cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 0, 0);
    } else {
        cf::CBattleManager::getInstance()->func_800F3970(mActor, 0, 1, 0);
    }
    CCharVoiceMan_EnqueueBattleBeginVoice(mActor);

    // Effect roll pass. Retail holds the three effect ids in callee-saved
    // registers across the whole loop.
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x20, 0);
    const u16 effA = 0x44;
    const u16 effB = 0x45;
    const u16 effC = 0x2;
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* rec = (cf::CfObjectActor*)MapFx_ResolveOwner(
            holder.get()->getObjectAt((int)i));
        if (rec->CActorParam_getStatusTable() == 0) continue;

        s32 val10;
        s32 valC;
        f32 val8;
        cf::CBattleStateEntry spawn;
        // The query helpers take the object returned by getStatusTable(), not the
        // record itself; retail re-calls getStatusTable() before every query.
        cf::CActorParamStatusTable* sub = rec->CActorParam_getStatusTable();
        // Three gated effect broadcasts: two random-chance (0x20/0x21) and
        // one unconditional-query (0x33), then a forced command (0x36).
        // Each broadcast re-sweeps the whole party list (query id passed as
        // the broadcast id, not the effect id in the record).
        if (IdTable_QuerySumMaxFloat(sub, 0x20, &val10, &valC, &val8) !=
                0 &&
            (s32)ml::math::mtRand(100) < valC) {
            memset(&spawn, 0, sizeof(cf::CBattleStateEntry));
            spawn.unk0C = effA;
            spawn.unk10 = val10;
            spawn.unk20 = val8;
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = MapFx_ResolveOwner(
                    holder.get()->getObjectAt((int)j));
                cf::CBattleManager::getInstance()->fireActorEvent918(item, &spawn, 0x20);
            }
        }
        sub = rec->CActorParam_getStatusTable();
        if (IdTable_QuerySumMaxFloat(sub, 0x21, &val10, &valC, &val8) !=
                0 &&
            (s32)ml::math::mtRand(100) < valC) {
            memset(&spawn, 0, sizeof(cf::CBattleStateEntry));
            spawn.unk0C = effB;
            spawn.unk10 = val10;
            spawn.unk20 = val8;
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = MapFx_ResolveOwner(
                    holder.get()->getObjectAt((int)j));
                cf::CBattleManager::getInstance()->fireActorEvent918(item, &spawn, 0x21);
            }
        }
        sub = rec->CActorParam_getStatusTable();
        if (IdTable_QuerySumFloat(sub, 0x33, &val10, &val8) != 0) {
            memset(&spawn, 0, sizeof(cf::CBattleStateEntry));
            spawn.unk0C = effC;
            spawn.unk10 = val10;
            spawn.unk20 = val8;
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = MapFx_ResolveOwner(
                    holder.get()->getObjectAt((int)j));
                cf::CBattleManager::getInstance()->fireActorEvent918(item, &spawn, 0x33);
            }
        }
        sub = rec->CActorParam_getStatusTable();
        if (IdTable_GetSum(sub, 0x36, &val10) != 0) {
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = (cf::CfObjectActor*)MapFx_ResolveOwner(
                    holder.get()->getObjectAt((int)j));
                item->CActorParam_accumulateTension(val10);
            }
        }
    }
}

// Target/party switch: if the move sub-object already tracks the given
// actor, only the non-battle fallback runs; otherwise retargets the move
// sub-object, guards on the global/self targets, and reports the change to
// the walker's own vtable hook.

void cf::CfObjectImplWalker::rebindHandler(u32 id) {
    u32 bound = mActor->CObjectParam_getSelfObjectId();
    if (bound != id) {
        mActor->CObjectParam_signalActionEnd(id);
        u32 g = Selector_GetInstance()->mPrimary.mResult;
        bound = mActor->CObjectParam_getSelfObjectId();
        if (bound != g) {
            // Re-read the move sub-object's own battle id after the global gate.
            cf::CfObjectMove& sub = *mActor;
            u32 own = sub.field_0x74;
            bound = sub.CObjectParam_getSelfObjectId();
            if (bound != own) {
                mActor->setStateBitMask(4);
            }
        }
        if (id == 0) {
            mActor->setStateBitFlag(1);
        }
        syncBattleRoster(id);
    } else {
        if (id != 0) {
            mActor->CActorState::unk4->clearStateFlags8(0x00800000);
        }
    }
}

// Battle-entry hook for the walker: refuses while any battle object is
// already registered, then validates the presentation flags and the player's
// battle state before binding the player's battle object into the walker.
void cf::CfObjectImplWalker::bindBattleObj() {
    cf::CfWalkSub88* sub;
    cf::CfWalkActorObj* actor;
    // Count live battle objects; bail if any battle is already registered.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList1.size() != 0) return;
    if (gmGameFlags & 0xD2C8004) return;
    if (UIWin_HasPendingUpdate(1) != 0) return;
    cf::CfObjectActor* rec = (cf::CfObjectActor*)MapFx_ResolveOwner(
        cf::CfGameManager::getPlayer(0));
    if (rec != 0) {
        if (rec->mTarget[0] != 0 &&
            rec->mTarget[0]->field4EC & 0x140000) {
            return;
        }
        if (rec->CActorParam_isBattleLocked() != 0) return;
        if (gmGameFlags & 0x400000) return;
    }
    actor =
        (cf::CfWalkActorObj*)findObjectById((int)Selector_GetInstance()->mPrimary.mResult);
    if (actor == 0) return;
    u32 flags = actor->flags;
    if ((flags & 0x100) == 0) return;
    sub = (cf::CfWalkSub88*)actor->subObject;
    if (sub != 0) {
        sub->vf88(0);
    }
    reinterpret_cast<cf::CfObjectMove*>(actor)->setAnimModeArgs(0x21, 0, -1, 1);
    reinterpret_cast<cf::CfObjectTbox*>(actor)->syncChildState(1);
    UIWin_ControlWindowLists(1, 0);
    gmGameFlags |= 0x200000;
    ((CfWalkGameMgr*)cf::CfGameManager::getInstance())->battleObjectHandle = actor->objectHandle;
    mField39C = 1;
}

// Battle-leave cleanup for the walker: refuses while battles/events run,
// validates the player battle state, then either aborts the leave (reset
// flags, detach) or commits it (play the exit voice, bump area sequence
// counters, clear the battle binding).
void cf::CfObjectImplWalker::finishLeave() {
    if ((gmGameFlags & 0x0D048000) || UIWin_HasPendingUpdate(1) != 0 || mField39C == 0) return;
    if ((gmGameFlags & 0x200000) == 0) return;
    cf::CfWalkActorObj* obj = (cf::CfWalkActorObj*)findObjectById(
        (int)(uintptr_t)((CfWalkGameMgr*)cf::CfGameManager::getInstance())->battleObjectHandle);
    if (obj == nullptr) return;
    if (!(obj->flags & 0x100)) return;
    // Validate that the player really is out of battle before leaving.
    u32 ok = 1;
    cf::CfObjectActor* rec = (cf::CfObjectActor*)MapFx_ResolveOwner(
        cf::CfGameManager::getPlayer(0));
    if (rec == nullptr || rec->CActorParam_isBattleLocked() != 0) {
        ok = 0;
    } else if (obj == nullptr) {
        ok = 0;
    } else if (gmGameFlags & 0x400000) {
        ok = 0;
    } else if (gmGameFlags & 0x4) {
        ok = 0;
    } else if (cf::CfGameManager::isSceneReadyForInput() == 0) {
        ok = 0;
    }
    if (ok == 0) {
        // Abort the leave: detach the battle sub-object and clear the binding.
        mField39C = 0;
        if (obj != nullptr && obj->subObject != nullptr)
            simSetLeafAnimTag((CScnItemModel*)obj->subObject, nullptr);
        gmGameFlags &= ~0x200000;
        ((CfWalkGameMgr*)cf::CfGameManager::getInstance())->battleObjectHandle = nullptr;
    } else {
        cf::CfWalkSubC4* sub = obj->battleSubObject;
        if (sub != nullptr) {
            // Named temp forces MWCC to load the float constant between the two
            // virtual calls, matching retail's instruction order.
            f32 dist = sub->vf14() - 1.0f;
            if (sub->vf0C() == dist) {
                CItem_openAreaEventBox(obj->areaId, obj->areaStep);
                UIWin_CreateB4790Win(&sItemFourBlock, 0);
                gmGameFlags &= ~0x200000;
                mField39C = 0;
                // Bump the area step counters for the leaving area.
                if (obj->areaId == 2) {
                    u32 c = cf::CfGameManager::getEventValue40(0x6B) + 1;
                    cf::CfGameManager::setEventManagerValue(0x6B, c);
                    if (c == 10) {
                        cf::CfGameManager::queueEventId(0x6B);
                    } else if (c == 0x32) {
                        cf::CfGameManager::queueEventId(0x6C);
                    }
                }
                if (obj->areaId == 3) {
                    u32 c = cf::CfGameManager::getEventValue40(0x6D) + 1;
                    cf::CfGameManager::setEventManagerValue(0x6D, c);
                    if (c == 1) {
                        cf::CfGameManager::queueEventId(0x6D);
                    } else if (c == 10) {
                        cf::CfGameManager::queueEventId(0x6E);
                    } else if (c == 0x32) {
                        cf::CfGameManager::queueEventId(0x6F);
                    }
                }
                if (obj->areaId >= 2) {
                    u32 c = cf::CfGameManager::getEventValue40(0xBA) + 1;
                    cf::CfGameManager::setEventManagerValue(0xBA, c);
                    if (c == 0x3E8) {
                        cf::CfGameManager::queueEventId(0xBA);
                    }
                }
            }
        }
    }
}

void cf::CfObjectImplWalker::nopF4() {}

cf::CfObjectImplWalker::~CfObjectImplWalker() {}
