// Auto-scaffolded catalog TU for kyoshin/cfsys/CfObjectImplWalker
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "monolib/scn/CScn.hpp"

#include "kyoshin/cfsys/CfObjectImplWalker.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectMoveApi.hpp" // CfObjectMove_setAnimModeArgs (owner decl)
#include <monolib/device/CDeviceVI.hpp>
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getCameraDataBlock (owner)
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"

// MWCC runtime helper (float -> unsigned conversion) used by retail call sites.
extern "C" u32 __cvt_fp2unsigned(double);
namespace cf {
    void* CfObjectImplWalker::Walker_InnerPtr68() { return (void*)((u8*)this + 0x68); }
    u32 CfObjectImplWalker::Walker_GetField380() { return field_380; }
}

// Resets the walker's battle hook state: notifies the battle manager that
// the owning actor joins a battle, runs the PC-side init, then clears the
// walker's own status fields (six u32s, a byte and a float).
void Walker_ResetBattleHook(cf::CfObjectImplWalker* self) {
    cf::CBattleManager::getInstance()->setPartyMaskFlag(1, 1);
    ObjPc_InitLink_5998(reinterpret_cast<cf::CfObjectImplPc*>(self));
    self->field_384 = 0;
    self->field_388 = 0;
    self->field_38C = 0;
    self->field_390 = 0;
    self->field_394 = 0;
    self->field_398 = 0;
    self->field_39C = 0;
    self->field_3A0 = lbl_eu_80666B84;
}

// Per-frame battle-object sync
// through the battle hooks, then walks the presentation/event flags to arm
// the battle-start/stop notifications, syncs the walker state hooks and
// dispatches the battle/talk notifications before the per-frame area update.
// (self fields: field_04, field_14, field_18, field_28)
void Walker_SyncBattleFrame(cf::CfObjectImplWalker* self) {
    if (self->field_18 != 0 &&
        self->field_18->mSub.m138()->field_0 != lbl_eu_80666B84) {
        self->field_18->mSub.m134(self->field_18->mSub.m138()->field_0);
        self->field_18->mSub.m1D4(
            self->field_18->mSub.m138()->field_0 * lbl_eu_80666B88);
    }
    if (self->field_04->vf74() != 0) {
        if (self->field_18 != 0) {
            self->vfDC();
            if (gmGameFlags & 0x800000) {
                getInstance__Q22cf13CfGameManagerFv();
                if (isGlobalCamFlagSet(0x1000000) == 0) {
                    self->field_18->mSub.m1AC(0, lbl_eu_804FC694);
                    dispatchItemLoad(self->field_18, 3);
                    gmGameFlags &= ~0x800000;
                }
            }
            if (gmGameFlags & 0x08000000) {
                getInstance__Q22cf13CfGameManagerFv();
                if (isGlobalCamFlagSet(0x1000000) == 0) {
                    self->field_18->mSub.m1AC(0, lbl_eu_804FC694);
                    dispatchItemLoad(self->field_18, 3);
                    gmGameFlags &= ~0x08000000;
                    UIWin_BuildFlagBufRec(2, 0, 0);
                }
            }
            self->vfD4();
            Walker_DispatchBattleSub(self);
            self->vfD8();
            cf::CfWalkBattleSub* cast = (cf::CfWalkBattleSub*)__dynamic_cast(
                self->field_18->mSub.m110(), 0,
                (const void*)&lbl_eu_80661C08,
                (const void*)&lbl_eu_80661C10, 0);
            if (cast != 0) {
                if (cast->vf4C() != 0) self->vf9C();
                if (cast->vf50() != 0) self->vf100();
                if (cast->vf54() != 0) self->vf104();
                if (gmGameFlags & 0x200000) Walker_FinishLeave(self);
            }
            MoveImplRepositionEffect(self);
        }
        if (self->field_14->field_90 != 0) {
            self->vfE4()->e10();
            updatePosition(self->field_28);
        }
    }
}

// Per-frame battle-state watcher for the walker's own battle object
// (retail labels L2DE0..L313C mirrored with gotos to keep the branch shape).
extern "C" void Walker_OnBattleChange(cf::CfObjectImplWalker* self) {
    ObjPc_BattleChangeDriver_5B00();
    if (gmPauseFlags & 0x00080000) return;

    f32 dist;

    // Gate: needs a bound battle object, the 0x800 state clear, and bit 0x80
    // in its flag word.
    if (self->field_18->field_3F60 == 0) goto L2DE0;
    if (getNullPtrC__Q22cf13CfGameManagerFv(0x800) != 0) goto L2DE0;
    if (!(((cf::CfWalkBfObj*)(uintptr_t)self->field_18->field_3F60)->field_4EC &
          0x80)) {
        goto L2DE0;
    }
    // If the bound battle object belongs to the player and area step 0x82
    // has not been taken yet, take it now.
    {
        void* playerObj = getPlayer__Q22cf13CfGameManagerFi(0);
        if (playerObj != 0) {
            playerObj = (void*)((char*)playerObj - 0x3e9c);
        }
        if ((void*)self->field_18 == playerObj) {
            if (getEventValue40__Q22cf13CfGameManagerFv(0x82) == 0) {
                setEventManagerValue__Q22cf13CfGameManagerFv(0x82, 1);
                queueEventId__Q22cf13CfGameManagerFv(0x82);
            }
        }
    }
L2DBC:
    if (cf::CBattleManager::getInstance() != 0) {
        cf::PartyGaugeSetClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>((u8*)cf::CBattleManager::getInstance() + 0x194), 0);
    }
    func_80084654__Q22cf13CfGameManagerFv(1);
L2DE0:
    // Move-value changed?
    if (self->field_18->vf12C() == 0.0f) return;

    {
        cf::CfWalkBattleObj* bo = self->field_18;
        u32 v = bo->field_04->b30()->field_0;
        if (testActorStatus(bo, &v, 0x1c) == 0) goto L30FC;
    }
    getInstance__Q22cf13CfGameManagerFv();
    if (isGlobalCamFlagSet(0x4000000) != 0) goto L2EA0;

    // Accumulate elapsed time against one target-frame window.
    self->field_3A0 = self->field_3A0 + Scn_GetFrameDelta(gmScene);
    {
        f64 frames = CDeviceVI::getTargetFramerate() * 0x3c;
        if ((f64)self->field_3A0 < frames) goto L2EA0;
    }
    func_80084654__Q22cf13CfGameManagerFv(0);
    self->field_3A0 = 0.0f;
L2EA0:
    // Track the battle manager's current target record; when the flag probe
    // is set and the record is live, a matching id disarms and exits early.
    {
        cf::CfWalkEA444* rec = (cf::CfWalkEA444*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        getInstance__Q22cf13CfGameManagerFv();
        if (isGlobalCamFlagSet(0x4000000) == 0) goto L2EE8;
        if (rec == 0) goto L2EE8;
        // Either record id matching our move sub-object handle disarms.
        if (rec->field_4 == self->field_18->mSub.field_74) goto L30FC;
        if (rec->field_0 == self->field_18->mSub.field_74) goto L30FC;
    }
L2EE8:
    {
    dist = *(f32*)self->field_18->vf234();
    CfEnumListHolder holder;
    {
        startEnumObjects(holder.get(), 0x20, 0x800);

        // Battle-start candidate gate: player-side battle object, no party
        // member fighting, non-empty enum list.
        cf::CfWalkBattleObj* bo = self->field_18;
        if ((uintptr_t)bo->field_3F60 == 0) goto L3030;
        if (((cf::CfWalkBfObj*)(uintptr_t)bo->field_3F60)->vf80(0) == 0)
            goto L3030;
        if (((cf::CfWalkBfObj*)(uintptr_t)bo->field_3F60)->field_4EC & 0x40)
            goto L3030;
        if (self->field_18->field_3374 & 0x20) goto L3030;
        getInstance__Q22cf13CfGameManagerFv();
        if (isGlobalCamFlagSet(0x200) != 0) goto L3030;
        {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            u32 count = 0;
            _reslist_node<cf::CfObjectActor*>* head = bm->mActorList3.mStartNodePtr;
            _reslist_node<cf::CfObjectActor*>* cur;
            for (cur = head->mNext; cur != head; cur = cur->mNext) {
                count++;
            }
            if (count != 0) goto L3030;
        }
        if (((cf::CfWalkEnumList*)holder.get())->field_620 == 0) goto L3030;

        // Start the battle: notify the battle hooks, arm the move
        // sub-object's fight command and close the manager call.
        ((cf::CfWalkBattleObjSync*)(uintptr_t)self->field_18)
            ->vf11C(1.0f);
        ((cf::CfWalkBattleObjSync*)(uintptr_t)self->field_18)->vf314();
        CfObjectMove_setAnimModeArgs((u8*)&self->field_18->mSub, 0x2f, 1, -1, 1);
        self->field_18->mSub.m08(0x200);
        handleFieldTransition__Q22cf13CfGameManagerFv();
        goto L313C;
    }
L3030:
    getInstance__Q22cf13CfGameManagerFv();
    if (isGlobalCamFlagSet(0x4000000) != 0) goto L30F0;
    startEnumObjects(holder.get(), 0x20, 0x1000);
    // Distance decayed past the threshold?
    if (!(dist > 5.0f)) goto L30F0;
    {
        CfWalkBMView* bm =
            (CfWalkBMView*)cf::CBattleManager::getInstance();
        if (bm->field_194 < 0x64) goto L30C4;
        if (((cf::CfWalkEnumList*)holder.get())->field_620 == 0) goto L30C4;
        // Count live battles on the second list; an empty chain or the
        // multi-battle flag disarms.
        bm = (CfWalkBMView*)cf::CBattleManager::getInstance();
        u32 count = 0;
        CfWalkChainNode* head = bm->field_28;
        CfWalkChainNode* cur;
        for (cur = head->next; cur != head; cur = cur->next) {
            count++;
        }
        if (count != 0 && !(self->field_18->field_3374 & 0x20)) goto L30CC;
    }
L30C4:
    func_80084654__Q22cf13CfGameManagerFv(0);
L30CC:
    // Battle-object flag word still armed?
    if (self->field_18->field_3F60 == 0) goto L30F0;
    if (!(((cf::CfWalkBfObj*)(uintptr_t)self->field_18->field_3F60)->field_4EC &
          0x40)) {
        goto L30F0;
    }
    func_80084654__Q22cf13CfGameManagerFv(0);
L30F0:;
    }
L30FC:
    // Re-run the 0x1c query; on a miss the timer resets.
    {
        cf::CfWalkBattleObj* bo2 = self->field_18;
        u32 v2 = bo2->field_04->b30()->field_0;
        if (testActorStatus(bo2, &v2, 0x1c) != 0) goto L313C;
        self->field_3A0 = 0.0f;
    }
L313C:
    return;
}

// Battle-entry/exit sync for the walker: arms the battle-entry notification
// when a talk source is idle (or the global actor is missing), runs the
// target-query checks, then either starts a new battle (enumerating the
// fight-capable actors, arming the walker hooks and the move sub-object) or
// forwards the pending battle-exit to the move sub-object / walker hooks.
extern "C" void Walker_DispatchTalkSrc(cf::CfObjectImplWalker* self) {
    u32 v1, v2, v3, v4, v5;
    if (gmGameFlags & 0x5000000) return;
    if (Scn_GetFrameDelta(gmScene) == 0.0f) return;
    u32 gid = ((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4;
    u32 gid0 = gid;
    cf::CfWalkTalkSrc* actor =
        (cf::CfWalkTalkSrc*)findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
    if (gid0 == 0) goto L3284;
    if (actor == 0 || actor->t160() == 0) goto L320C;
    if (!(actor->field_64 & 8) || actor->t16C() == 0.0f) goto L3234;
L320C:
    self->vf70(0);
    dispatchItemLoad(self->field_18, 0x800000);
    goto L3294;
L3234:
    {
        cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(actor);
        if (src != 0 && src->t164() == 0) {
            self->vf70(0);
            dispatchItemLoad(self->field_18, 0x800000);
        }
    }
    goto L3294;
L3284:
    // Retail keeps a redundant re-test of the same gid compare here; every
    // source shape tried so far either folds the test away or re-emits the
    // compare instead of reusing cr0 (net -4 bytes).
    if (gid != 0) goto L3294;
    dispatchItemLoad(self->field_18, 0x800000);
L3294:
    // Target-query gates: with no query hit the target is attackable and a
    // fresh battle can start; the middle block runs only when the walker's
    // own 0x802 query misses.
    {
        cf::CfWalkBattleObj* battleObj = self->field_18;
        v1 = battleObj->field_04->b30()->field_0;
        if (testActorStatus(battleObj, &v1, 0x802) != 0) goto L34E4;
        v2 = battleObj->field_04->b30()->field_0;
        if (testActorStatus(battleObj, &v2, 0x400000) != 0 && actor == 0) goto L3360;
        v3 = battleObj->field_04->b30()->field_0;
        if (testActorStatus(battleObj, &v3, 0x800000) != 0) goto L3360;
        if (actor == 0) goto L34E4;
        if (actor->field_64 & 0x4) goto L34E4;
        if (actor->field_64 & 0x2) goto L34E4;
    }
L3360:
    // New-battle path: enumerate fight-capable actors, feed the walker's
    // selector, then route the first hit to the battle-entry hook.
    {
        CfEnumListHolder holder;
        startEnumObjects(holder.get(), 0x80000002, 0);
        void* selector = self->vf48();
        sortEntriesByDistance(holder.get(), selector);
        if (((cf::CfWalkEnumList*)holder.get())->field_620 != 0) {
            void* item = getObjectIdAt(holder.get(), 0);
            if (Selector_IssueRequest((cf::CfObjectSelectorObj*)Selector_GetInstance(), 0x80000003, 0,
                              (u32)(uintptr_t)item) != 0) {
                self->vf70(((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
            } else {
                self->field_18->mSub.m08(0x200);
            }
        } else {
            cf::CfWalkBattleObj* battleObj = self->field_18;
            v4 = battleObj->field_04->b30()->field_0;
            if (testActorStatus(battleObj, &v4, 0x806) != 0) {
                CfObjectMove_setAnimModeArgs((u8*)&self->field_18->mSub, 0x31, 0, -1, 1);
            } else {
                cf::CfWalkBattleObj* battleObj2 = self->field_18;
                v5 = battleObj2->field_04->b30()->field_0;
                if (testActorStatus(battleObj2, &v5, 0x803) != 0) {
                    self->field_18->mSub.m08(0x200);
                }
            }
        }
    }
L34E4:
    // Battle-exit forwarding: when the target actor differs from the move
    // sub-object's current target, bounce the notification to the selector
    // or the move sub-object depending on the battle-manager state.
    {
        if (((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4 == 0) goto L3600;
        u32 gid2 = ((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4;
        if (gid2 == self->field_18->mSub.m4C()) goto end;
        if (isBattleStatusActive(&self->field_18->_pad08[0], 0x11) != 0) goto end;
        if (((cf::CfWalkField3ED4*)self->field_18->mSub.field_38)->vf40() == 0) {
            goto L35D8;
        }
        u8 b = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
        bool ok = (b >= 1 && b <= 0x18);
        if (ok) {
            if (self->field_18->vf298()->field_4 != 0) goto L35D8;
        }
        if (((CfWalkBMView*)cf::CBattleManager::getInstance())->field_20C8 == 0) goto end;
        if (self->field_18->vf298()->field_4 == 0) goto end;
    }
L35D8:
    self->vf70(((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
    goto end;
L3600:
    if (self->field_18->mSub.m4C() == 0) goto end;
    if (gmGameFlags & 0x1000000) goto end;
    {
        u32 m = self->field_18->mSub.m4C();
        if (Selector_IssueRequest((cf::CfObjectSelectorObj*)Selector_GetInstance(), 0x80000003, 0, m) != 0) {
            if (cf::CBattleManager::getInstance()->CheckUnk84Flag(1) != 0) {
                self->vf80();
            }
        } else {
            self->vf70(0);
            dispatchItemLoad(self->field_18, 0x800000);
        }
    }
end:
    return;
}

// Per-frame battle-state sync: asks the move sub-object's battle sub-object
// (dynamic-cast) which battle flags changed and forwards the notifications
// to the selector global, plus the walker's own state hook.
void Walker_DispatchBattleSub(cf::CfObjectImplWalker* self) {
    cf::CfWalkBattleObj* battleObj = self->field_18;
    void* cast = __dynamic_cast(battleObj->mSub.m110(), 0,
                                (const void*)&lbl_eu_80661C08,
                                (const void*)&lbl_eu_80661C10, 0);
    if (Scn_GetFrameDelta(gmScene) != lbl_eu_80666B84 && cast != 0) {
        cf::CfWalkBattleSub* sub = (cf::CfWalkBattleSub*)cast;
        if (sub->vf44() != 0) {
            ((cf::CfObjectSelectorObj*)Selector_GetInstance())->setTargetFlag04();
        }
        if (sub->vf48() != 0) {
            ((cf::CfObjectSelectorObj*)Selector_GetInstance())->setTargetFlag08();
        }
        if (sub->vf20() != 0) {
            Selector_FetchResult((cf::CfObjectSelectorObj*)Selector_GetInstance());
            self->vf70(0);
        }
        if (sub->vf18() != 0) {
            Selector_GetInstance();
            Selector_ReissueRequest();
        }
        if (sub->vf1C() != 0) {
            Selector_GetInstance();
            Selector_ReissueRequest();
        }
        sub->vf30();
        sub->vf34();
        sub->vf38();
        sub->vf3C();
        sub->vf40();
    }
}

// On a battle-id match on the own battle object, forwards to the walker's
// battle-entry hook and hands the battle object to the manager helper.
void Walker_ForwardBattleEntry(cf::CfObjectImplWalker* self, u32 battleId) {
    if (battleId == self->field_18->field_3F60) {
        self->vf64();
        evalBattleTarget(cf::CBattleManager::getInstance(), self->field_18);
    }
}

// Battle-object command dispatch (battle id must match the walker's own):
// routes sub-object commands (0x12 arts, 0x7 fight, 0x2/0x4 target queries)
// to the move sub-object / battle manager.
extern "C" void Walker_DispatchBattleCmd(cf::CfObjectImplWalker* self, u32 battleId, u32 cmd) {
    if (battleId != self->field_18->field_3F60) return;
    ObjPc_BattleEventDispatch_819C();
    switch (cmd) {
        case 0x12:
            self->field_18->mSub.m10(4);
            ((cf::CfObjectSelectorObj*)Selector_GetInstance())->setRequestParams( 0x80000003, 0, 0);
            break;
        case 0x7:
            self->field_18->mSub.m10(0x400);
            self->field_18->mSub.field_68 &= ~0x800;
            ((cf::CfObjectSelectorObj*)Selector_GetInstance())->setRequestParams( 0x80000004, 0x4002, 0);
            break;
        case 0x2: {
            cf::CfWalkBattleObj* bo = self->field_18;
            u32 v = bo->field_04->b30()->field_0;
            if (testActorStatus(bo, &v, 3) != 0) {
                registerBattleActor(cf::CBattleManager::getInstance(),
                              self->field_18);
            }
            break;
        }
        case 0x4: {
            cf::CfWalkBattleObj* bo = self->field_18;
            u32 v2 = bo->field_04->b30()->field_0;
            u32 v3;
            // Either target query hitting arms the battle-exit notification.
            if (testActorStatus(bo, &v2, 1) != 0) goto battle_exit;
            bo = self->field_18;
            v3 = bo->field_04->b30()->field_0;
            if (testActorStatus(bo, &v3, 2) == 0) goto battle_skip;
        battle_exit:
            dispatchItemLoad(self->field_18, 0xE);
            UIWin_ControlWindowLists(1, 0);
        battle_skip:
            self->field_18->mSub.m10(0x100);
            break;
        }
    }
}


// Party/battle-state update: mirrors the PC battle flags into the move
// sub-object, sweeps the party list feeding the move's fight state, and
// arms the area's battle-exit notification when nothing else is fighting.
void Walker_UpdatePartyBattle(cf::CfObjectImplWalker* self) {
    if (((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4 != 0) {
        self->vf80();
    }
    self->field_18->field_04->b20(0x400000);
    self->field_18->field_04->b20(0x800000);
    void* gm = cf::CfGameManager::getInstance()->getCameraDataBlock();
    if (gm != 0) {
        cfCam_setClear04(gm, 0x10, 1);
        if (Selector_GetInstance() != 0) {
            void* obj = findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
            if (obj != 0) {
                ((cf::CfWalkDynMgr*)gm)->vf2C(((cf::CfWalkObjAC*)obj)->vfAC());
            }
        }
    }
    // Sweep the party list, pushing each member into the move's fight state.
    CfEnumListHolder holder;
    startEnumObjects(holder.get(), 0x20, 1);
    for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
        void* obj = findObjectById((int)(uintptr_t)getObjectIdAt(
            holder.get(), i));
        if (obj != getPlayer__Q22cf13CfGameManagerFi(0)) {
            ((cf::CfWalkPlayerRec*)MapFx_ResolveOwner(obj))->mSub.m08(0x100);
        }
    }
    // With no battle running, arm the walker's battle-exit notification.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    _reslist_node<cf::CfObjectActor*>* cur;
    u32 count = 0;
    _reslist_node<cf::CfObjectActor*>* head = bm->mActorList3.mStartNodePtr;
    for (cur = head->mNext; cur != head; cur = cur->mNext, count++) {
    }
    if (count == 0) {
        void* r = ((cf::CfWalkBattleObjVtbl*)self->field_18)->vf2A4();
        if (!(((cf::CfWalkVf2A4Result*)r)->field_78 & 0xC00)) {
            // Retail zero-tests CtrlRemote_TouchBitByArg via the cntlzw/srwi boolean idiom.
#undef __cntlzw
            {
                u32 v = CtrlRemote_TouchBitByArg(0x335F);
                if (((u32)__cntlzw(v) >> 5) == 0) {
                    CUICfManager_queueFactoryMenu(1, lbl_eu_80666B8C);
                    bindIndexedEffect(0xC3, 0);
                }
            }
        }
    }
    ObjPc_BattleActorScan_86E8(self);
}

// Leaves the current battle: cancels the move sub-object's fight state,
// then runs the PC-side leave hook.
void Walker_LeaveBattle(cf::CfObjectImplWalker* self) {
    self->field_18->mSub.m10C(0);
    ObjPc_BattleStartReset_969C(self);
}

// Toggles the current target selection: resolves the actor from the global
// battle list (or from the move sub-object), then walks the enum list of
// battle actors and applies a sight-line clamp to the selected one.
void Walker_ToggleTargetSel(cf::CfObjectImplWalker* self) {
    void* v = findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
    if (v == 0) {
        v = findObjectById((int)self->field_18->mSub.m4C());
    }
    if (v == 0) return;
    cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)CfObjectMove_getSelfIfActive(v);
    if (mgr == 0) return;

    CfEnumListHolder holder;
    startEnumObjects(holder.get(), 0x300, 0);
    for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
        cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
            findObjectById((int)(uintptr_t)getObjectIdAt(holder.get(), i)));
        if (src == mgr) continue;
        if (src->field_64 & 0x10000) continue;
        if (src->t160() == 0) continue;
        CfObjectMove_setMoveSpeed(src, lbl_eu_80666BA4);
    }
}

// Battle-start gate for the walker: with no battle registered and the time
// outside the flagged cutscene windows, validates the actor/talk state and
// starts a battle (camera/art setup, party sight-line clamps) or runs the
// non-talk fallback for other actor kinds.
extern "C" void Walker_ExitBattleSweep(cf::CfObjectImplWalker* self) {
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
        Walker_ToggleTargetSel(self);
        return;
    }
    // Retail spills only the hours half to a callee-saved register; the
    // minutes half is masked inline into the add.
    u32 h = (u16)getControllerWordA33C__Q22cf13CfGameManagerFv();
    u32 t = (u16)getControllerWordA37C__Q22cf13CfGameManagerFv() + h * 60;
    if (t >= 0x167 && t <= 0x169) return;
    if (t >= 0x437 && t <= 0x439) return;
    if (getUnk80664658()->mFlags & 0x4000000) return;
    void* actor = findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
    if (actor == 0) {
        actor = findObjectById((int)self->field_18->mSub.m4C());
    }
    if (actor == 0) return;
    if (QstCnt_HasInstance_6B94() != 0) return;
    cf::CfWalkBattleFlags* bf =
        (cf::CfWalkBattleFlags*)(uintptr_t)self->field_18->field_3F60;
    if (bf != 0) {
        if (bf->field_530 & 1) return;
        // Either flag arming lets the battle start.
        if (!(bf->field_4EC & 0x8000) && !(bf->field_4EC & 0x2)) return;
    }
    // Talk-source gate: bit 3 of the actor flags selects the talk path
    // (retail computes the boolean via the cntlzw/srwi idiom).
    u32 f64 = ((cf::CfWalkActorObj*)actor)->field_64;
#undef __cntlzw
    if (((u32)__cntlzw((u32)__cntlzw(f64 & 8) >> 5) >> 5) != 0) {
        cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)CfObjectMove_getSelfIfActive(actor);
        if (mgr->vf228() == 9) return;
        if (mgr->vf174() < 1.0f) return;
        if (!(mgr->field_68 & 0x100000)) return;
        if (mgr->field_68 & 0x6000) return;
        if (Scn_IsDefaultScale((CScn*)gmScene) == 0) return;
        if (isAnyFieldFlagSet__Q22cf13CfGameManagerFv() != 0) return;
        mgr->t110();
        if (CtrlNpcIsActive() != 0) return;
        if (isQuestLogMenuActive() != 0) return;
        if (KizunagramIsCreated() != 0) return;
        if (CMenuTutorialList_IsActive() != 0) return;
        if (getInstance__11CSysWinBuffFv() != 0) return;
        cf::CfWalkMoveSub* msub = &self->field_18->mSub;
        cf::CfWalkBattleSubC4* bsub =
            (cf::CfWalkBattleSubC4*)((cf::CfWalkMoveSubDeep*)msub)->field_C4;
        if (!(bsub->field_4EC & 0x2)) {
            // Ground-probe the talk position; retail passes a fresh copy of
            // the sum vector to the probe (by-value temp).
            int blocked = 1;
            ml::CVec3 local(0.0f, 0.8f, 0.0f);
            ml::CVec3 pos = *(ml::CVec3*)msub->mAC();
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
        if (self->field_18->mSub.m0C(1) == 0) {
            UIWin_ControlWindowLists(1, 1);
        }
        MenuUpdate_SignalGlobalField64();
        mgr->t00(1);
        mgr->t48(self->field_18->mSub.field_74);
        cf::CfWalkBattleSubC4* sub = (cf::CfWalkBattleSubC4*)mgr->field_C4;
        if (sub != 0) {
            if (!(sub->field_270 & 0x400000)) {
                if (mgr->field_64 & 1) {
                    ((cf::CfObject*)mgr)->requestVoice(
                        0x1195, -1, 1.0f, 30.0f);
                } else {
                    // Retail converts the sdata2 constant through
                    // __cvt_fp2unsigned for the fourth argument.
                    CfObjectMove_relaySubB0Slot54(mgr, 0x65, 0,
                                  (u32)__cvt_fp2unsigned(80.0f),
                                  1.0f, 30.0f);
                }
            }
        }
        if (bf != 0) {
            bf->field_4EC |= 0x1000;
            self->field_18->mSub.m9C(
                &((cf::CfWalkSubC4_3B4*)((cf::CfWalkMoveSubDeep*)
                    &self->field_18->mSub)->field_C4)->field_3B4);
        }
        gmGameFlags |= 0x1000000;
        if (((cf::CfWalkActorObj*)actor)->field_C4 != 0) {
            self->field_18->mSub.m1AC((u32)actor, "JUhead");
        }
        // Clamp the sight-line of every other talk source in the area.
        {
            CfEnumListHolder holder;
            startEnumObjects(holder.get(), 0x300, 0);
            for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
                cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
                    findObjectById((int)(uintptr_t)getObjectIdAt(
                        holder.get(), i)));
                if (src != mgr) {
                    if (src->t160() != 0) {
                        CfObjectMove_setMoveSpeed(src, 20.0f);
                    }
                }
            }
            awardCount8F();
        }
        goto L4C30;
    }
    // Non-talk actor: route through the cast checks and the area hooks.
    if ((f64 & 0x4000) != 0 || (f64 & 0x8000) != 0) {
        cf::CfWalkCastFlags* cast = (cf::CfWalkCastFlags*)__dynamic_cast(
            actor, 0, (const void*)&lbl_eu_80661CB0,
            (const void*)&__RTTI__Q22cf8CfObject, 0);
        if (cast->field_91 == 0xc) return;
        if (cast->field_90 != 0) {
            getUnk80664658()->field_0x218 = actor;
            return;
        }
        if (isQuestLogMenuActive() != 0) return;
        if (KizunagramIsCreated() != 0) return;
        if (CMenuTutorialList_IsActive() != 0) return;
        if (getInstance__11CSysWinBuffFv() != 0) return;
        MenuUpdate_SignalGlobalField64();
        ((cf::CfWalkTalkSrc*)cast)->t00(1);
        gmGameFlags |= 0x1000000;
        {
            CfEnumListHolder holder;
            startEnumObjects(holder.get(), 0x300, 0);
            for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
                cf::CfWalkTalkSrc* talk =
                    (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById(
                        (int)(uintptr_t)getObjectIdAt(holder.get(), i)));
                if (talk->t160() != 0) {
                    CfObjectMove_setMoveSpeed(talk, 20.0f);
                }
            }
        }
        goto L4C30;
    }
    if (f64 & 0x100) return;
L4C30:
    UIWin_ClearTimer();
    self->field_18->mSub.m10(1);
    dispatchItemLoad(self->field_18, 1);
    self->field_18->vf230();
}

// Battle-actor sweep for the walker: scans the party list for a talk source
// in range and facing the player, dispatches its art/action hooks, then
// closes the battle with the move sub-object and clears the event flag.
extern "C" void Walker_SweepBattleActors(cf::CfObjectImplWalker* self) {
    {
        CfEnumListHolder holder;
        startEnumObjects(holder.get(), 0x200, 0);
        void* mAC = self->field_18->mSub.mAC();
        __ct__800FB044(holder.get(), 15.0f, mAC, 1);
        __ct__800FA9B4(holder.get(), gmScene, 1);
        cf::CfWalkRect4 rect;
        insetRectToView__5CViewFRQ22ml5CRectP5CView(
            &rect, Scn_SetCamIndex(gmScene, -1));
        // No user float locals here: retail hoists the int->float bias double
        // (lbl_eu_80666BA8) and the two comparison constants (B84, B8C) straight
        // into f29/f30/f31 in first-use order.
        s32 found = 0;
        for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
            cf::CfWalkEnumItem* item = (cf::CfWalkEnumItem*)getEntryAt(
                holder.get(), i);
            cf::CfWalkTalkSrc* src =
                (cf::CfWalkTalkSrc*)func_800BBC0C(item->field_04);
            if (gmGameFlags & 0x800000) goto L3ADC;
            if (item->field_18 & 0x70) goto L3ADC;
            s32 q = ((s32)(s16)rect.field_4) / 4;
            if (item->field_08 < (f32)q) goto L3ADC;
            if (item->field_08 > (f32)(q * 3)) goto L3ADC;
            if (found != 0) goto L3ADC;
            if (src->t16C() != 0.0f) goto L3ADC;
            if (src->vf174() != 1.0f) goto L3ADC;
            if (src->t160() == 0) goto L3ADC;
            if (src->field_C4 == 0) goto L3ADC;
            if (src->t164() == 0) goto L3ADC;
            if (src->field_98 == 0) goto L3ADC;
            if (Scn_IsDefaultScale((CScn*)gmScene) == 0) goto L3ADC;
            // Target found: run the target-query checks to decide the hook.
            cf::CfWalkBattleObj* bo = self->field_18;
            u32 v1 = bo->field_04->b30()->field_0;
            if (testActorStatus(bo, &v1, 3) != 0) goto L3B20;
            bo = self->field_18;
            u32 v2 = bo->field_04->b30()->field_0;
            if (testActorStatus(bo, &v2, 4) != 0) goto L3B20;
    L3ADC:
            if (src->t04(8) == 0) goto L3B48;
            UIWin_ShowTalkWindow((void*)(uintptr_t)src->field_74);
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
        // (retail dereferences field_3F60 without a null test).
        if (gmGameFlags & 0x800000) {
            void* bf = (void*)(uintptr_t)self->field_18->field_3F60;
            if ((((cf::CfWalkBattleState3F60*)bf)->field_0C & 0x40000000) ||
                (((cf::CfWalkBattleState3F60*)bf)->field_4EC & 0x40000000)) {
                goto L3C68;
            }
            UIWin_ControlWindowLists(1, 0);
            self->field_18->mSub.m1AC(0, "JUhead");
            dispatchItemLoad(self->field_18, 3);
            gmGameFlags &= ~0x800000;
            void* actor = findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
            if (actor == 0) goto L4070;
            ((cf::CfWalkTalkSrc*)actor)->t08(1);
            ((cf::CfWalkTalkSrc*)actor)->t10(3);
            ((cf::CfWalkTalkSrc*)actor)->t48(0);
            if (((cf::CfWalkActorObj*)actor)->field_64 & 8) {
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
                if (self->vf40(0x8000) != 0) {
                    if (Walker_StepBattleArts(self, self->field_384, 0) != 0) goto L4070;
                } else if (self->vf40(0x80000) != 0) {
                    if (Walker_AdvanceBattleStep(self, 0, 0) != 0) goto L4070;
                }
            }
            if (getQuestWindow() != 0) goto L4070;
            CfEnumListHolder holder;
            startEnumObjects(holder.get(), 0xa20, 0);
            for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
                void* obj = findObjectById((int)(uintptr_t)getObjectIdAt(
                    holder.get(), i));
                void* msub = self->field_18;
                if (msub != 0) {
                    msub = &((cf::CfWalkBattleObj*)msub)->mSub;
                }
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
            startEnumObjects(holder.get(), 0x300, 0);
            for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
                cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
                    findObjectById((int)(uintptr_t)getObjectIdAt(
                        holder.get(), i)));
                if (src->field_68 & 0x100000) {
                    CfObjectMove_setMoveSpeedGated(src, 20.0f);
                }
            }
            void* actor = findObjectById((int)self->field_18->mSub.m4C());
            if (actor != 0) {
                if (self->vf40(0x10000) != 0 ||
                    (gmGameFlags & 0x08000000)) {
                    self->vf34(0x10000);
                } else {
                        void* art = UIWin_BuildFlagBufBySlot(
                            ((cf::CfWalkTalkSrc*)actor)->field_8C);
                        if (art != 0) {
                            u32 t = ((cf::CfWalkArtRec*)art)->field_4;
                            bool isFC = (t == 0xfc || t == 0xfd);
                            if (isFC) {
                                UIWin_FlagBufCommit((CFlagBuffer*)art);
                                self->vf30(0x10000, 1);
                                goto L4070;
                            }
                            if (t == 0x2) {
                                if (UIWin_GetTimer() == 0) {
                                    UIWin_FlagBufCommit((CFlagBuffer*)art);
                                } else {
                                    UIWin_ThunkFlagBufReset(art);
                                }
                            }
                        } else {
                            void* art2 = UIWin_BuildFlagBufCanShow(
                                ((cf::CfWalkTalkSrc*)actor)->field_8C);
                            if (art2 != 0) {
                                if (UIWin_GetTimer() == 1) {
                                    UIWin_FlagBufReset(art2);
                                } else {
                                    UIWin_GetTimer();
                                }
                            }
                        }
                    }
                if (((cf::CfWalkActorObj*)actor)->field_64 & 8) {
                    cf::CfWalkTalkSrc* mgr =
                        (cf::CfWalkTalkSrc*)CfObjectMove_getSelfIfActive(actor);
                    if (mgr->vf22C() != 0) {
                        u32 v = mgr->vf22C();
                        CtrlRemote_SetSharedBit((u32)(uintptr_t)v + 0xa20, 1);
                        awardQuestFlags();
                    }
                    if (!(gmGameFlags & 0x08000000)) {
                        u16 v5 = self->field_18->mSub.field_8C;
                        if (v5 == 8) v5 = 3;
                        UIWin_BuildFlagBufRec(3, ((cf::CfWalkTalkSrc*)actor)->field_8C,
                                      v5);
                    }
                    CtrlObjectParam_SetWorkTailValue(mgr->field_8C);
                } else {
                    u32 f64 = ((cf::CfWalkActorObj*)actor)->field_64;
                    if ((f64 & 0x20000) != 0 || (f64 & 0x10000) != 0) {
                        UIWin_BuildFlagBufRec(5, ((cf::CfWalkTalkSrc*)actor)->field_8C,
                                      0);
                    }
                }
            }
            self->field_18->mSub.m1AC(0, "JUhead");
            dispatchItemLoad(self->field_18, 3);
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

int Walker_StepBattleArts(cf::CfObjectImplWalker* self, u32 battleId, u32 slot) {
    const char* tbl[3];
    for (int j = 0; j < 3; j++) {
        tbl[j] = sBattleArtsTalkFiles[j];
    }
    void* probe = Bdat_GetTable_AA34();
    if (battleId == 0) goto reset;
    if (self->field_388 == 3) goto reset;
    if (self->vf40(0x8000) == 0) {
        self->vf30(0x8000, 1);
        self->field_388 = 0;
        self->field_384 = battleId;
    }
    Bdat_GetTable_AA34();
    void* fp = getFP(tbl[self->field_388]);
    if (fp == 0) goto reset;
    if (probe == 0) goto reset;
    int rowCount = Bdat_GetMaxRow_B1EC(fp);
    switch (self->field_388) {
    case 0: {
        self->field_398 = slot;
        cf::CfWalkTalkSrc* obj =
            (cf::CfWalkTalkSrc*)findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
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
            u32 cKind = (u32)getBdatStringColumnValue(fp, "type", idx);
            if (*(const u8*)&cKind == battleId) {
                u32 cType = (u32)getBdatStringColumnValue(fp, "server", idx);
                u16 v = self->field_18->mSub.field_8C;
                if (v == 8) v = 3;
                if (v == *(const u8*)&cType) {
                    char* col3 =
                        (char*)getBdatStringColumnValue(fp, "message", idx);
                    UIWin_CreateTalkWin(self->field_18->mSub.field_74, col3, 1);
                    self->field_388++;
                    return 1;
                }
            }
        }
        goto reset;
    }
    case 1: {
        if (self->field_398 == 0) {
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
            startEnumObjects(holder.get(), mask, 0);
            self->field_394 = (u32)findFirstCleanObjectId(holder.get());
        }
        cf::CfWalkTalkSrc* talk =
            (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById((int)self->field_394));
        if (talk == 0) goto reset;
        u16 t8c = talk->field_8C;
        if (t8c == 8) t8c = 3;
        // Separate loop variable: the slot param dies in case 0, so retail
        // colors this counter freshly (r23) instead of extending the param.
        for (int row = 0; row < rowCount; row++) {
            int idx = row + 1;
            u32 cKind = (u32)getBdatStringColumnValue(fp, "type", idx);
            if (*(const u8*)&cKind == battleId) {
                u32 cType = (u32)getBdatStringColumnValue(fp, "server", idx);
                u16 v = self->field_18->mSub.field_8C;
                if (v == 8) v = 3;
                if (v == *(const u8*)&cType) {
                    u32 cFight = (u32)getBdatStringColumnValue(fp, "receiver", idx);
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
                        self->field_390 = 0;
                        u32 hit = (u32)CtrlRemote_TouchBitByArg(
                            (u32)UIWin_PackHiLo(0x280016, digit + 1));
                        u32 rem = (u32)rand();
                        f32 rate = (f32)(s32)hit;
                        if ((f32)(s32)(rem % 100) <
                            rate * 0.02f * 0.6f +
                                20.0f) {
                            self->field_390 = 1;
                        }
                        char* col5 = (char*)getBdatStringColumnValue(
                            fp, self->field_390 ? "high_receiver"
                                                : "low_receiver",
                            idx);
                        UIWin_CreateTalkWin(talk->field_74, col5, 1);
                        self->field_38C = idx;
                        self->field_388++;
                        cf::CfWalkMoveSub* msub = self->field_18 ? &self->field_18->mSub : 0;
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
    case 2: {
        if (self->field_390 == 0) goto reset;
        char* col = (char*)getBdatStringColumnValue(
            fp, "high_server", self->field_38C);
        UIWin_CreateTalkWin(self->field_18->mSub.field_74, col, 1);
        cf::CfWalkTalkSrc* talk =
            (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById((int)self->field_394));
        if (talk != 0) {
            self->field_18->mSub.m1AC((u32)talk, "JUhead");
        }
        self->field_388++;
        return 1;
    }
    default:
        break;
    }
reset:
    {
        cf::CfWalkTalkSrc* talk =
            (cf::CfWalkTalkSrc*)func_800BBC0C(findObjectById((int)self->field_394));
        if (talk != 0) {
            talk->t1AC(0, "JUhead");
            talk->t10(3);
        }
        cf::CfWalkTalkSrc* talk2 =
            (cf::CfWalkTalkSrc*)func_800BBC0C(
                findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4));
        if (talk2 != 0) {
            self->field_18->mSub.m1AC((u32)talk2, "JUhead");
        }
        self->field_384 = 0;
        self->field_388 = 0;
        self->field_38C = 0;
        self->field_390 = 0;
        self->field_398 = 0;
        self->vf34(0x8000);
        return 0;
    }
}

// Battle-state gate for the walker: refuses while any battle/event is
// registered or the target is in a flagged time window, then walks the
// talk-source state checks before starting a new battle (notifies the
// source, arms the walker hooks, sweeps the party for sight-line clamps,
// syncs the battle object and resets the walker's state word).
extern "C" void Walker_TryStartBattle(cf::CfObjectImplWalker* self) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    // Retail counts the chain with the list pointer kept live in a register
    // across the whole walk.
    u32 count = 0;
    _reslist_node<cf::CfObjectActor*>* cur = bm->mActorList1.mStartNodePtr->mNext;
    _reslist_node<cf::CfObjectActor*>* head = bm->mActorList1.mStartNodePtr;
    while (cur != head) {
        cur = cur->mNext;
        count++;
    }
    if (count != 0) return;
    if (gmGameFlags & 0x9048000) return;
    cf::CfWalkTalkSrc* actor =
        (cf::CfWalkTalkSrc*)findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
    if (actor == 0) return;
    if (QstCnt_HasInstance_6B94() != 0) return;
    // Retail spills only the hours half to a callee-saved register; the
    // minutes half is masked inline into the add.
    u32 h = (u16)getControllerWordA33C__Q22cf13CfGameManagerFv();
    u32 t = h * 60 + (u16)getControllerWordA37C__Q22cf13CfGameManagerFv();
    // WALL (MWCC_CASES "Range-test normalization"): retail keeps two
    // un-fused cmplwi pairs; the OR'd form keeps the SECOND range un-fused
    // (best observed). Separate statements fuse both.
    if ((t >= 0x167 && t <= 0x169) || (t >= 0x437 && t <= 0x439)) return;

    if (((cf::CfWalkActorObj*)actor)->field_64 & 8) {
        cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)CfObjectMove_getSelfIfActive(
            (void*)(uintptr_t)actor);
        if (mgr->vf228() != 2) return;
        if (mgr->vf174() < 1.0f) return;
        if (!(mgr->field_68 & 0x100000)) return;
        if (mgr->field_68 & 0x6000) return;
        if (mgr->t1C(0x1000) != 0) return;
        UIWin_ControlWindowLists(1, 1);
        if (isQuestLogMenuActive() != 0) return;
        if (KizunagramIsCreated() != 0) return;
        if (CMenuTutorialList_IsActive() != 0) return;
        if (getInstance__11CSysWinBuffFv() != 0) return;
        MenuUpdate_SignalGlobalField64();
        mgr->t00(1);
        mgr->t48(self->field_18->mSub.field_74);
        self->vf30(0x80000000, 1);
        gmGameFlags |= 0x90000000;
        self->field_18->mSub.m1AC((u32)(uintptr_t)actor, "JUhead");

        // Sweep the party list; clamp the sight-line of every talk source
        // except the one we are starting the battle with.
        CfEnumListHolder holder;
        startEnumObjects(holder.get(), 0x300, 0);
        for (u32 i = 0; i < ((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
            cf::CfWalkTalkSrc* src = (cf::CfWalkTalkSrc*)func_800BBC0C(
                findObjectById((int)(uintptr_t)getObjectIdAt(
                    holder.get(), i)));
            if (src == mgr) continue;
            if (src->t160() == 0) continue;
            CfObjectMove_setMoveSpeed(src, 20.0f);
        }
        dispatchItemLoad(self->field_18, 1);
        self->field_18->vf230();
        if (self->field_18->field_3F60 != 0) {
            ((cf::CfWalkBattleFlags*)(uintptr_t)self->field_18->field_3F60)
                ->field_4EC |= 0x1000;
            self->field_18->mSub.m9C(
                &((cf::CfWalkMoveSubDeep*)&self->field_18->mSub)
                    ->field_C4->field_3B4);
        }
        // Scan the 9-slot weapon/arts table; flag the entry-0x8F marker.
        u32 found = 0;
        u32* p = (u32*)CtrlObjectParam_GetSlotTableBase() + 1;
        for (u32 j = 0; j < 9; j++, p++) {
            if (*p != 0 &&
                Counter_TestBit((u8*)CtrlObjectParam_GetCharEntry((u16)*p) + 0x3534, 0x8f) != 0) {
                found = 1;
            }
        }
        if (found != 0) {
            BtlDmg_FilterNotifyDamage(self->field_18->mSub.field_74, 0x8f, 9);
        }
    }
    self->field_388 = 0;
}

// Enemy-side battle arts state machine: scans the fight-capable actor list
// for a free talk source, then advances the bdat-driven battle step counter
// (field_388) through its six states. Returns 1 when a step was taken.
extern "C" u32 __cvt_fp2unsigned(double);
int Walker_AdvanceBattleStep(cf::CfObjectImplWalker* self, u32 a, u32 b) {
    // Resolve the global actor and its talk-source manager.
    void* tbl98;
    cf::CfWalkTalkSrc* mgr = (cf::CfWalkTalkSrc*)CfObjectMove_getSelfIfActive(
        findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4));
    tbl98 = ::cf::CfBdat::spFldNpcListFileData;

    int found = 0;
    {
        CfEnumListHolder holder;
        startEnumObjects(holder.get(), 0x220, 0);
        for (u32 i = 0; i < (u32)((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
            cf::CfWalkTalkSrc* talk =
                (cf::CfWalkTalkSrc*)func_800BBC0C(
                    findObjectById((int)(uintptr_t)getObjectIdAt(
                        holder.get(), i)));
            // Skip entries bound to this walker's own move sub-object.
            cf::CfWalkBattleObj* bo = self->field_18;
            if (bo != 0) {
                bo = (cf::CfWalkBattleObj*)((char*)bo + 0x3e9c);
            }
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
            self->field_18->mSub.m1AC(0, "JUhead");
            dispatchItemLoad(self->field_18, 3);
            gmGameFlags &= ~0x1000000;
            self->field_388 = 5;
        }
    }

    switch ((int)self->field_388) {
    case 0:
        if (mgr->t1C(1) != 0) {
            // First contact: pick the intro line for the actor kind.
            char* strbase = "JUhead";
            char* p = (char*)getBdatStringColumnValue(
                tbl98, strbase + 0x4b,
                (int)mgr->field_8C);
            u8 kind = *(u8*)p;
            char* col = (char*)getBdatStringColumnValue(
                ::cf::CfBdat::spCurExTalkListFileData, "exc_talk1", kind);
            UIWin_ControlWindowLists(1, 1);
            self->field_394 = mgr->field_74;
            self->field_38C = kind;
            UIWin_CreateTalkWin(mgr->field_74, col, 1);
            // Retail converts the sdata2 constant through __cvt_fp2unsigned.
            CfObjectMove_relaySubB0Slot54(mgr, 0x65, 0,
                          (u32)__cvt_fp2unsigned(80.0f),
                          1.0f, 30.0f);
            self->field_388++;
        }
        break;
    case 1: {
        UIWin_CreateTalkWin(self->field_394, "<ex>", 1);
        u32 st = self->field_388;
        self->field_388 = st + 1;
        CfObjectMove_relaySubB0Slot58(mgr, 0x65, 0, st);
        break;
    }
    case 2:
        if (ItemEx_GetFlagByte() != 0) {
            UIWin_CreateTalkWin(self->field_394,
                          (char*)getBdatStringColumnValue(
                              ::cf::CfBdat::spCurExTalkListFileData, "exc_talk2",
                              self->field_38C),
                          1);
            CfObjectMove_relaySubB0Slot54(mgr, 0x66, 0,
                          (u32)__cvt_fp2unsigned(80.0f),
                          1.0f, 30.0f);
            self->field_388++;
        } else {
            UIWin_CreateTalkWin(self->field_394,
                          (char*)getBdatStringColumnValue(
                              ::cf::CfBdat::spCurExTalkListFileData, "exc_talk3",
                              self->field_38C),
                          1);
            self->field_388 = 5;
        }
        break;
    case 3: {
        // Queue the follow-up event with fixed flags (last arg on stack).
        char* ev = (char*)getBdatStringColumnValue(
            tbl98, "present", (int)mgr->field_8C);
        UIWin_CreateItemMulti(*(u16*)&ev, 0, 0, 0, 0, 1, 0, 1, 0);
        self->field_388++;
        break;
    }
    case 4:
        UIWin_CreateTalkWin(self->field_394,
                      (char*)getBdatStringColumnValue(
                          ::cf::CfBdat::spCurExTalkListFileData, "exc_talk3",
                          self->field_38C),
                      1);
        self->field_388++;
        break;
    case 5:
        // Reset every battle-step field and drop the local flag bit.
        self->field_384 = 0;
        self->field_388 = 0;
        self->field_38C = 0;
        self->field_390 = 0;
        self->field_394 = 0;
        self->field_398 = 0;
        self->vf34(0x80000);
        break;
    }
    return 1;
}

// Battle-start effect fanfare: clears every party member's pending battle
// state, notifies the battle manager, then walks the actor list rolling
// random gates to broadcast three area effects (0x44/0x45/0x02) plus a
// per-member command (0x36). The enum-list handle is re-fetched through
// get__16CfEnumListHolderFv on every use (retail keeps no cached pointer).
void Walker_FanfareBattleStart(cf::CfObjectImplWalker* self, u32 flag) {
    // Reset pass over the party records.
    {
        CfEnumListHolder holderA;
        startEnumObjects(holderA.get(), 0x20, 0);
        for (u32 i = 0; i < ((cf::CfWalkEnumList*)holderA.get())->field_620; i++) {
            cf::CfWalkPlayerRec* rec = (cf::CfWalkPlayerRec*)MapFx_ResolveOwner(
                getObjectAt(holderA.get(), (int)i));
            if (rec->f192() == 0) {
                rec->f191(1);
            }
        }
    }

    // Notify the battle manager of the battle start (variant depends on the
    // caller's flag), then sync the battle object.
    if (flag != 0) {
        func_800F3970(cf::CBattleManager::getInstance(), self->field_18,
                      0, 0, 0);
    } else {
        func_800F3970(cf::CBattleManager::getInstance(), self->field_18,
                      0, 1, 0);
    }
    CCharVoiceMan_EnqueueBattleBeginVoice(self->field_18);

    // Effect roll pass. Retail holds the three effect ids in callee-saved
    // registers across the whole loop.
    CfEnumListHolder holder;
    startEnumObjects(holder.get(), 0x20, 0);
    const u16 effA = 0x44;
    const u16 effB = 0x45;
    const u16 effC = 0x2;
    for (u32 i = 0; i < (u32)((cf::CfWalkEnumList*)holder.get())->field_620; i++) {
        cf::CfWalkPlayerRec* rec = (cf::CfWalkPlayerRec*)MapFx_ResolveOwner(
            getObjectAt(holder.get(), (int)i));
        if (rec->f162() == 0) continue;

        u32 val10;
        u32 valC;
        f32 val8;
        cf::CfWalkSpawnRec spawn;
        // The query helpers take the object returned by f162(), not the
        // record itself; retail re-calls f162() before every query.
        u32 sub = rec->f162();
        // Three gated effect broadcasts: two random-chance (0x20/0x21) and
        // one unconditional-query (0x33), then a forced command (0x36).
        // Each broadcast re-sweeps the whole party list (query id passed as
        // the broadcast id, not the effect id in the record).
        if (IdTable_QuerySumMaxFloat((void*)(uintptr_t)sub, 0x20, &val10, &valC, &val8) !=
                0 &&
            (s32)ml::math::mtRand(100) < (s32)valC) {
            memset(&spawn, 0, sizeof(cf::CfWalkSpawnRec));
            spawn.field_C = effA;
            spawn.field_10 = val10;
            spawn.field_20 = val8;
            for (u32 j = 0; j < (u32)((cf::CfWalkEnumList*)holder.get())->field_620; j++) {
                void* item = MapFx_ResolveOwner(
                    getObjectAt(holder.get(), (int)j));
                CBattleMan_FireActorEvent918(cf::CBattleManager::getInstance(), (BattleObjAccessor*)item,
                              (Func800EA9A8_Arg5*)&spawn, (void*)0x20);
            }
        }
        sub = rec->f162();
        if (IdTable_QuerySumMaxFloat((void*)(uintptr_t)sub, 0x21, &val10, &valC, &val8) !=
                0 &&
            (s32)ml::math::mtRand(100) < (s32)valC) {
            memset(&spawn, 0, sizeof(cf::CfWalkSpawnRec));
            spawn.field_C = effB;
            spawn.field_10 = val10;
            spawn.field_20 = val8;
            for (u32 j = 0; j < (u32)((cf::CfWalkEnumList*)holder.get())->field_620; j++) {
                void* item = MapFx_ResolveOwner(
                    getObjectAt(holder.get(), (int)j));
                CBattleMan_FireActorEvent918(cf::CBattleManager::getInstance(), (BattleObjAccessor*)item,
                              (Func800EA9A8_Arg5*)&spawn, (void*)0x21);
            }
        }
        sub = rec->f162();
        if (IdTable_QuerySumFloat((void*)(uintptr_t)sub, 0x33, &val10, &val8) != 0) {
            memset(&spawn, 0, sizeof(cf::CfWalkSpawnRec));
            spawn.field_C = effC;
            spawn.field_10 = val10;
            spawn.field_20 = val8;
            for (u32 j = 0; j < (u32)((cf::CfWalkEnumList*)holder.get())->field_620; j++) {
                void* item = MapFx_ResolveOwner(
                    getObjectAt(holder.get(), (int)j));
                CBattleMan_FireActorEvent918(cf::CBattleManager::getInstance(), (BattleObjAccessor*)item,
                              (Func800EA9A8_Arg5*)&spawn, (void*)0x33);
            }
        }
        sub = rec->f162();
        if (IdTable_GetSum((void*)(uintptr_t)sub, 0x36, &val10) != 0) {
            for (u32 j = 0; j < (u32)((cf::CfWalkEnumList*)holder.get())->field_620; j++) {
                cf::CfWalkPlayerRec* item = (cf::CfWalkPlayerRec*)MapFx_ResolveOwner(
                    getObjectAt(holder.get(), (int)j));
                item->f188(val10);
            }
        }
    }
}

// Target/party switch: if the move sub-object already tracks the given
// actor, only the non-battle fallback runs; otherwise retargets the move
// sub-object, guards on the global/self targets, and reports the change to
// the walker's own vtable hook.
// Equality wrapper: keeps the virtual-getter result in the first compare
// operand slot (retail cmpl order).
static inline bool WalkEq(u32 a, u32 b) { return a == b; }

void Walker_SwitchTargetParty(cf::CfObjectImplWalker* self, u32 arg) {
    if (!WalkEq(self->field_18->mSub.m4C(), arg)) {
        self->field_18->mSub.m50(arg);
        u32 g = ((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4;
        if (!WalkEq(self->field_18->mSub.m4C(), g)) {
            // Re-read the move sub-object's own battle id after the global gate.
            cf::CfWalkMoveSub& sub = self->field_18->mSub;
            u32 own = sub.field_74;
            if (!WalkEq(sub.m4C(), own)) {
                self->field_18->mSub.m08(4);
            }
        }
        if (arg == 0) {
            self->field_18->mSub.m10(1);
        }
        self->vf84(arg);
    } else {
        if (arg != 0) {
            self->field_18->field_04->b20(0x00800000);
        }
    }
}

// Battle-entry hook for the walker: refuses while any battle object is
// already registered, then validates the presentation flags and the player's
// battle state before binding the player's battle object into the walker.
extern "C" void Walker_BindBattleObj(cf::CfObjectImplWalker* self) {
    cf::CfWalkSub88* sub;
    cf::CfWalkActorObj* actor;
    // Count live battle objects; bail if any battle is already registered.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    _reslist_node<cf::CfObjectActor*>* cur;
    u32 count = 0;
    _reslist_node<cf::CfObjectActor*>* head = bm->mActorList1.mStartNodePtr;
    for (cur = head->mNext; cur != head; cur = cur->mNext, count++) {
    }
    if (count != 0) return;
    if (gmGameFlags & 0xD2C8004) return;
    if (UIWin_HasPendingUpdate(1) != 0) return;
    cf::CfWalkPlayerRec* rec = (cf::CfWalkPlayerRec*)MapFx_ResolveOwner(
        getPlayer__Q22cf13CfGameManagerFi(0));
    if (rec != 0) {
        if (rec->field_3F60 != 0 &&
            ((cf::CfWalkBattleFlags*)rec->field_3F60)->field_4EC & 0x140000) {
            return;
        }
        if (rec->vf2BC() != 0) return;
        if (gmGameFlags & 0x400000) return;
    }
    actor =
        (cf::CfWalkActorObj*)findObjectById((int)((cf::CfWalkGlobal*)Selector_GetInstance())->field_90E4);
    if (actor == 0) return;
    u32 flags = actor->field_64;
    if ((flags & 0x100) == 0) return;
    sub = (cf::CfWalkSub88*)actor->field_98;
    if (sub != 0) {
        sub->vf88(0);
    }
    CfObjectMove_setAnimModeArgs((u8*)actor, 0x21, 0, -1, 1);
    CfObjectTbox_ForwardToImpl(actor, 1);
    UIWin_ControlWindowLists(1, 0);
    gmGameFlags |= 0x200000;
    ((CfWalkGameMgr*)getInstance__Q22cf13CfGameManagerFv())->field_80 = actor->field_74;
    self->field_39C = 1;
}

// Battle-leave cleanup for the walker: refuses while battles/events run,
// validates the player battle state, then either aborts the leave (reset
// flags, detach) or commits it (play the exit voice, bump area sequence
// counters, clear the battle binding).
void Walker_FinishLeave(cf::CfObjectImplWalker* self) {
    if (gmGameFlags & 0x0D048000) return;
    if (UIWin_HasPendingUpdate(1) != 0) return;
    if (self->field_39C == 0) return;
    if ((gmGameFlags & 0x200000) == 0) return;
    cf::CfWalkActorObj* obj = (cf::CfWalkActorObj*)findObjectById(
        (int)(uintptr_t)((CfWalkGameMgr*)getInstance__Q22cf13CfGameManagerFv())->field_80);
    if (obj == nullptr) return;
    if (!(obj->field_64 & 0x100)) return;
    // Validate that the player really is out of battle before leaving.
    u32 ok = 1;
    cf::CfWalkPlayerRec* rec = (cf::CfWalkPlayerRec*)MapFx_ResolveOwner(
        getPlayer__Q22cf13CfGameManagerFi(0));
    if (rec == nullptr) {
        ok = 0;
    } else if (rec->vf2BC() != 0) {
        ok = 0;
    } else if (obj == nullptr) {
        ok = 0;
    } else if (gmGameFlags & 0x400000) {
        ok = 0;
    } else if (gmGameFlags & 0x4) {
        ok = 0;
    } else if (isSceneReadyForInput__Q22cf13CfGameManagerFv() == 0) {
        ok = 0;
    }
    if (ok == 0) {
        // Abort the leave: detach the battle sub-object and clear the binding.
        self->field_39C = 0;
        if (obj != nullptr && obj->field_98 != nullptr)
            simSetLeafAnimTag(obj->field_98, 0);
        gmGameFlags &= ~0x200000;
        ((CfWalkGameMgr*)getInstance__Q22cf13CfGameManagerFv())->field_80 = nullptr;
    } else {
        cf::CfWalkSubC4* sub = obj->field_C4;
        if (sub != nullptr) {
            // Named temp forces MWCC to load the float constant between the two
            // virtual calls, matching retail's instruction order.
            f32 dist = sub->vf14() - 1.0f;
            if (dist == sub->vf0C()) {
                CItem_openAreaEventBox(obj->field_734, obj->field_738);
                // Local pointer makes MWCC materialize the address with a
                // lis/addi pair instead of an SDA21 reference.
                char* str = &lbl_eu_80573E18;
                UIWin_CreateB4790Win((u32)str, 0);
                gmGameFlags &= ~0x200000;
                self->field_39C = 0;
                // Bump the area step counters for the leaving area.
                if (obj->field_734 == 2) {
                    u32 c = getEventValue40__Q22cf13CfGameManagerFv(0x6B) + 1;
                    setEventManagerValue__Q22cf13CfGameManagerFv(0x6B, c);
                    if (c == 10) {
                        queueEventId__Q22cf13CfGameManagerFv(0x6B);
                    } else if (c == 0x32) {
                        queueEventId__Q22cf13CfGameManagerFv(0x6C);
                    }
                }
                if (obj->field_734 == 3) {
                    u32 c = getEventValue40__Q22cf13CfGameManagerFv(0x6D) + 1;
                    setEventManagerValue__Q22cf13CfGameManagerFv(0x6D, c);
                    if (c == 1) {
                        queueEventId__Q22cf13CfGameManagerFv(0x6D);
                    } else if (c == 10) {
                        queueEventId__Q22cf13CfGameManagerFv(0x6E);
                    } else if (c == 0x32) {
                        queueEventId__Q22cf13CfGameManagerFv(0x6F);
                    }
                }
                if (obj->field_734 >= 2) {
                    u32 c = getEventValue40__Q22cf13CfGameManagerFv(0xBA) + 1;
                    setEventManagerValue__Q22cf13CfGameManagerFv(0xBA, c);
                    if (c == 0x3E8) {
                        queueEventId__Q22cf13CfGameManagerFv(0xBA);
                    }
                }
            }
        }
    }
}

void Walker_VtNoopF0(void) {}

extern "C" void* __dt__Q22cf18CfObjectImplWalkerFv(
    cf::CfObjectImplWalker* self, int deleteFlag) {
    if (self != nullptr && deleteFlag > 0) {
        operator delete(self);
    }
    return self;
}

void Walker_VtNoopA0(void) {}

void Walker_Adjust0C_6EC0(char* self) { ((void(*)(void*))ObjPc_NotifyVf10_6EC0)(self - 0xc); }

void Walker_Adjust0C_Dtor(char* self) { ((void(*)(void*))__dt__Q22cf18CfObjectImplWalkerFv)(self - 0xc); }

void Walker_Adjust10_FFA0(char* self) { ((void(*)(void*))CfObjectImplMoveClearLinkIfMatch)(self - 0x10); }

void Walker_Adjust10_Dtor(char* self) { ((void(*)(void*))__dt__Q22cf18CfObjectImplWalkerFv)(self - 0x10); }
