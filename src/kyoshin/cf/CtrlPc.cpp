// kyoshin/cf/CtrlPc: the pad controllers cf::CtrlPc, cf::CtrlRemote and
// cf::CtrlPad (CtrlPc.hpp). This TU emits the CtrlPad and CtrlPc vtables and
// the pad-bit queries CtrlRemote's vtable shares with CtrlPad.
//
// NOTE: this file was rebuilt from session transcripts after an accidental
// clobber. Functions marked REBUILD-STUB are compilable placeholders whose
// original drafts must be re-derived; their bodies may regress prior
// non-target matches.
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp" // getCfObjectPc
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/code_800F42AC.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CUIBattleManager.hpp" // MapFx_ResolveOwner

// Imports from code_800F42AC.cpp (TU-local, as in the other callers).
void* findObjectById(int id);

// Default pad-config masks CtrlPad's ctor copies into sPadMasks (US .data
// 0x80527C08).
static u32 sPadMaskDefaults[30] = {
    0x0, 0x0, 0x10, 0x20, 0x10, 0x8,
    0x8, 0x1000, 0x1, 0x2, 0x0, 0x4,
    0x1, 0x2, 0x20, 0x8, 0x800, 0x0,
    0x800, 0x800, 0x80, 0x600, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

// Retail 0x80097274. The CtrlRemote base is built with arg 0 (CtrlPad's own
// arg is unused), then the pad is cached and the default masks installed.
cf::CtrlPad::CtrlPad(void* owner, int arg) : CtrlRemote(owner, 0) {
    mPad = CfGameManager::getCurrentPad();
    for (int i = 0; i < 30; i++) {
        setPadConfigEntry(i, sPadMaskDefaults[i]);
    }
}

// Retail 0x8009734C (CtrlPc_UpdateLockOnAim): player auto-pad/aiming handler.
// Routes the pad state through the sub-objects, applies target-lock flags,
// and computes the facing angle toward the locked target.
void cf::CtrlPad::updateAim() {
    u32 v1, v2, v3;
    int lock;
    int unlock;
    int aimOn;
    int aimOff;
    cf::CfCam* gmSub;
    cf::CfObjectMove* vh;
    cf::CfObjectActor* p;

    cf::CfGameManager::getInstance();
    gmSub = cf::CfGameManager::getCameraDataBlock();
    cf::CfObjectSelectorData* g = Selector_GetInstance();
    vh = (cf::CfObjectMove*)findObjectById((int)g->mPrimary.mResult);
    p = player();
    v1 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v1, 1) != 0) {
        return;
    }
    p = player();
    v2 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v2, 2) != 0) {
        return;
    }
    lock = 0;
    unlock = 0;
    aimOn = 0;
    aimOff = 0;
    player()->mSubObj38->toggleObjectMask8(0x400, 1);
    if (isHeld(getPadConfigEntry(0x12))) {
        if (vh == 0 || isHeld(3)) {
            unlock = 1;
        } else if (isLongHeld(getPadConfigEntry(0x12))) {
            lock = 1;
        }
    } else if ((gmSub->field_0x04 & 0x10) != 0) {
        unlock = 1;
    }
    // Clear the lock-on request when its button is released.
    if (!isHeld(getPadConfigEntry(0x10))) {
        player()->mSubObj38->clearObjectMask8(0x2000);
    }
    if (unlock != 0) {
        player()->mSubObj38->toggleObjectMask8(0x2000, 1);
        if ((gmSub->field_0x04 & 0x10) != 0) {
            cfCam_andcUnk04(gmSub, 0x10);
            if (player()->mSubObj38->hasAnyFlags(0x400) == 0) {
                aimOff = 1;
            }
        }
    }
    if (lock != 0) {
        if ((gmSub->field_0x04 & 0x10) == 0) {
            if (player()->mSubObj38->hasAnyFlags(0x2000) == 0) {
                cfCam_setClear04(gmSub, 0x10, 1);
                aimOn = 1;
            }
        }
    }
    if ((gmSub->field_0x04 & 0x10) != 0) {
        gmSub->setLookatSrc(vh->CfObject_getPosVector());
    }
    if (isShortPressed(getPadConfigEntry(0x13))) {
        cfCam_setClear04(gmSub, 0x20, 1);
    }
    cfCam_setClear04(gmSub, 3, player()->mSubObj38->hasAnyFlags(0x400) == 0);
    if (isPressed(getPadConfigEntry(0x14))) {
        int on = player()->mSubObj38->hasAnyFlags(0x1000);
        if (on != 0) {
            aimOff = 1;
        }
        if (on == 0) {
            aimOn = 1;
        }
    }
    // Facing-angle sync: aim the player at the lock-on target.
    if (player()->mSubObj38->hasAnyFlags(0x1000) != 0) {
        if (vh != 0) {
            ml::CVec3* p1 = player()->CfObject_getPosVector();
            CVoicePos* p2 = (CVoicePos*)vh->CfObject_getPosVector();
            ml::CVec3 diff;
            diff.x = p2->f[0] - p1->x;
            diff.y = p2->f[1] - p1->y;
            diff.z = p2->f[2] - p1->z;
            ml::CVec3 d = diff;
            mField10 = 0.0245436926f * nw4r::math::Atan2FIdx(d.x, d.z);
        } else {
            aimOff = 1;
        }
    }
    p = player();
    v3 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v3, 3) != 0) {
        aimOff = 1;
        aimOn = 0;
    }
    if (aimOn != 0) {
        if (player()->mSubObj38->hasAnyFlags(0x1000) == 0) {
            player()->mSubObj38->toggleObjectMask8(0x1000, 1);
        }
    }
    if (aimOff != 0) {
        if (player()->mSubObj38->hasAnyFlags(0x1000) != 0) {
            player()->mSubObj38->clearObjectMask8(0x1000);
        }
    }
}

// Pad-flag bit queries over mField2C (retail 0x800978C0..0x80097974,
// `extrwi r3,r0,1,N` for N = 8..23), defined in bit order.
int cf::CtrlRemote::vfunc54() { return (mField2C >> 23) & 1; }
int cf::CtrlRemote::vfunc50() { return (mField2C >> 22) & 1; }
int cf::CtrlRemote::vfunc4C() { return (mField2C >> 21) & 1; }
int cf::CtrlRemote::vfunc48() { return (mField2C >> 20) & 1; }
int cf::CtrlRemote::vfunc44() { return (mField2C >> 19) & 1; }
int cf::CtrlRemote::vfunc40() { return (mField2C >> 18) & 1; }
int cf::CtrlRemote::vfuncBC() { return (mField2C >> 17) & 1; }
int cf::CtrlRemote::vfunc38() { return (mField2C >> 16) & 1; }
int cf::CtrlRemote::vfunc34() { return (mField2C >> 15) & 1; }
int cf::CtrlRemote::vfunc30() { return (mField2C >> 14) & 1; }
int cf::CtrlRemote::vfunc2C() { return (mField2C >> 13) & 1; }
int cf::CtrlRemote::vfunc28() { return (mField2C >> 12) & 1; }
int cf::CtrlRemote::vfunc24() { return (mField2C >> 11) & 1; }
int cf::CtrlRemote::vfunc20() { return (mField2C >> 10) & 1; }
int cf::CtrlRemote::vfunc1C() { return (mField2C >> 9) & 1; }
int cf::CtrlRemote::vfunc18() { return (mField2C >> 8) & 1; }

cf::CtrlPad::~CtrlPad() {}

// Retail 0x800979DC.
cf::CtrlPc::CtrlPc(void* owner, int arg)
    : CtrlAct(owner), mMovePc(this, owner), mPad(0), mField1D8(arg) {
    mPad = CfGameManager::getCurrentPad();
    if (owner != 0) {
        mPos7C = *static_cast<CfObject*>(owner)->CfObject_getPosVector();
    } else {
        mPos7C = ml::CVec3::zero;
    }
}

cf::CtrlPc::~CtrlPc() {
    mMovePc.releaseTaskReset();
}

// Retail CtrlPc_UpdatePadState (0x80097B0C): per-frame player pad-state maintenance.
// Probes actor-id flags via testActorStatus, feeds the battle manager, syncs
// the voice-owner interface and the target's flag word. Each probe result
// gets its own stack word (retail offsets 0x24 down to 0x08).
void cf::CtrlPc::updateInput() {
    cf::CfObjectPc* obj;
    cf::CfObjectActor* pl;
    int ok4;
    u32 v2, v1, v3, v4, v5, v6, v7, v8, v9;
    int dispatched;

    mField4 = 0;
    obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    // Global gate: either cutscene-ish bit set -> skip everything but the tail.
    if (((gmGameFlags & 0x02000000) | (gmGameFlags & 0x400)) != 0) {
        return;
    }
    dispatched = 0;
    pl = player();
    if (pl == 0) {
        goto probe100;
    }
    // Both probes must fail to pass (retail ORs the two results; the first
    // result stays live across the second fetch).
    v1 = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData();
    ok4 = testActorStatus(pl, &v1, 4);
    pl = player();
    v2 = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData();
    if ((ok4 | testActorStatus(pl, &v2, 3)) == 0) {
        goto probe100;
    }
    pl = player();
    v3 = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData();
    if (testActorStatus(pl, &v3, 0x4000) != 0 ||
        player()->CBattleState_isStatusActive(6) != 0 ||
        player()->CBattleState_isStatusActive(0xCD) != 0) {
        goto probe100;
    }
    v4 = *(u32*)((cf::CObjectState*)obj->CActorState::unk4)->getStateData();
    if (testActorStatus(obj, &v4, 0x803) == 0) {
        goto probe100;
    }
    v5 = *(u32*)((cf::CObjectState*)obj->CActorState::unk4)->getStateData();
    if (testActorStatus(obj, &v5, 0x800000) != 0) {
        goto probe100;
    }
    if (cf::CBattleManager::getInstance()->listHasValue((unsigned int)obj) == 0) {
        goto probe100;
    }
    player()->setStateBitMask(0x100);

probe100:
    if (player()->checkStateFlags(0x100) != 0) {
        v6 = *(u32*)((cf::CObjectState*)obj->CActorState::unk4)->getStateData();
        if (testActorStatus(obj, &v6, 0x803) != 0) {
            v7 = *(u32*)((cf::CObjectState*)obj->CActorState::unk4)->getStateData();
            if (testActorStatus(obj, &v7, 0x1F) == 0 && player()->CActorParam_isBattleLocked() == 0) {
                mField4 |= 4;
            }
        }
    }

    pl = player();
    if (pl->mTarget[0] != 0) {
        v8 = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData();
        if (testActorStatus(pl, &v8, 0x1A) != 0) {
            // Lock-on target: snapshot its y position once the flag is set.
            cf::CActParamAnimGame* t = player()->mTarget[0];
            if ((t->field4EC & 0x10) == 0) {
                t->field4EC |= 0x10;
                f32 y = player()->CfObject_getPosVector()->y;
                player()->mTarget[0]->field510 = y;
            }
        } else if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
            // Clear the lock-on bit when the target is stale (rlwinm
            // keep-range with wraparound == clearing one bit).
            cf::CActParamAnimGame* t = player()->mTarget[0];
            u32 f = t->field4EC;
            if ((f & 0x10) != 0 && ((t->field0C & 2) != 0 || (f & 2) != 0)) {
                t->field4EC &= ~0x10;
            }
        }
    }

    pl = player();
    if (pl != 0) {
        v9 = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData();
        if (testActorStatus(pl, &v9, 0x803) != 0) {
            decideAction();
            parseActEntry();
            handleMenuSelect();
            aimVoiceOwner();
            dispatched = 1;
            goto tail;
        }
    }
    mMovePc.topTickDispatch();
    mField10 = mFieldC;
    if (player()->CBattleState_isStatusActive(6) != 0 ||
        (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0)) {
        mField14 = lbl_eu_80666720;
    }
tail:
    updateBattleState();
    emptyHook();
    if (dispatched != 0) {
        mMovePc.func_8019A9C4();
    }
}

// Retail dispatchCtrlPcActions (0x80097F70): pad action dispatch for the player.
// Validates the pad-state, installs AI actions, and syncs the voice owner.
// Each actor-id probe result gets its own stack word (retail offsets
// 0x30 down to 0x08), so the temporaries are declared at function scope.
void cf::CtrlPc::decideAction() {
    u32 v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11;
    cf::CfObjectActor* p;
    cf::CfObjectPc* obj;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) != 0) {
        goto fail;
    }
    p = player();
    v1 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v1, 1) != 0) goto fail;
    p = player();
    v2 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v2, 8) != 0) goto fail;
    p = player();
    v3 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v3, 0x4000) != 0) goto fail;
    p = player();
    v4 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v4, 0x1D) != 0) goto fail;
    if (player()->CBattleState_isStatusActive(0xF) != 0 ||
        player()->CBattleState_isStatusActive(9) != 0) {
    fail:
        mField14 = lbl_eu_80666720;
        return;
    }

    obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (player()->checkStateFlags(0x200) != 0) {
        mField4 |= 8;
    } else if (player()->checkStateFlags(0x100) != 0 &&
               player()->CActorParam_isBattleLocked() == 0) {
        mField4 |= 4;
    }
    if (player()->CObjectParam_getSelfObjectId() == 0) {
        u32 src = CtrlPc_FindSyncSource(this);
        if (src != 0) {
            player()->CObjectParam_signalActionEnd(src);
        }
    }
    if (handleActKind() != 0) {
        return;
    }
    p = player();
    v5 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v5, 5) != 0) {
        mField14 = lbl_eu_80666720;
    } else {
        p = player();
        v6 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
        if (testActorStatus(p, &v6, 0x800) == 0) {
            cf::CfObjectPc* p3 = obj;
            v7 = *(u32*)((cf::CObjectState*)p3->CActorState::unk4)->getStateData();
            if (testActorStatus(p3, &v7, 0x802) != 0) {
                player()->setStateBitMask(0x200);
                return;
            }
            updateActMain();
        }
    }
    p = player();
    v8 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
    if (testActorStatus(p, &v8, 0x4000) != 0 ||
        player()->CBattleState_isStatusActive(6) != 0 ||
        player()->CBattleState_isStatusActive(0xCD) != 0) {
        mField14 = lbl_eu_80666720;
    }
    {
        // Any of the three actor-id probes set routes into the voice sync.
        p = player();
        v9 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
        if (testActorStatus(p, &v9, 3) == 0) {
            p = player();
            v10 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
            if (testActorStatus(p, &v10, 6) == 0) {
                p = player();
                v11 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
                if (testActorStatus(p, &v11, 0x806) == 0) {
                    return;
                }
            }
        }
    }
    if (player()->checkStateFlags(4) == 0) {
        return;
    }
    mField14 = lbl_eu_80666720;
    player()->CfObject_setMoveHeadAngle(mFieldC);
    player()->setAnimModeArgs(3, 0, -1, 1);
    player()->setStateBitFlag(4);
}

// Retail CtrlPc_HandleMenuSelect (0x80098434): post-action pad handler. Gated on
// CtrlPc_IsPadIdle; routes menu-select state into CtrlPc_InstallArtsAction/CtrlPc_DispatchPadAction.
void cf::CtrlPc::handleMenuSelect() {
    ArtsSelStateViewPc* sel;
    if (isPadIdle() == 0) {
        return;
    }
    Fd44State* h = reinterpret_cast<Fd44State*>(GetZealObjPtr());
    if (h != 0 && h->mFieldB8 == 4) {
        // Battle-menu open: gate the action on the pad bit mask.
        if ((getPad()->mPressedButtonFlags & getPadConfigEntry(0x16)) == 0) {
            return;
        }
        // Retail duplicates the whole attach sequence in each arm.
        switch (GetZealResult(h)) {
        case 2: {
            player()->CActorParam_accumulateTension(0x19);
            CtrlPc_DispatchPadAction(this, 5);
            void* hand = player()->CfObjectMove_loadResourceById(0x5f);
            if (hand != 0) {
                cf::CfObjectMove* tgt = reinterpret_cast<cf::CfObjectMove*>(player());
                if (player() != 0) {
                    tgt = &static_cast<cf::CfObjectMove&>(*player());
                }
                ((cf::CfObjectEff*)hand)->bindPartnerO_(tgt, NULL);
            }
            break;
        }
        case 1: {
            CtrlPc_DispatchPadAction(this, 5);
            void* hand = player()->CfObjectMove_loadResourceById(0x5f);
            if (hand != 0) {
                cf::CfObjectMove* tgt = reinterpret_cast<cf::CfObjectMove*>(player());
                if (player() != 0) {
                    tgt = &static_cast<cf::CfObjectMove&>(*player());
                }
                ((cf::CfObjectEff*)hand)->bindPartnerO_(tgt, NULL);
            }
            break;
        }
        }
        return;
    }
    sel = CMenuArtsSelect_getSelectState();
    if (sel == 0) {
        return;
    }
    if (sel->byte1 == -1) {
        return;
    }
    s8 b0 = sel->byte0;
    if (b0 == 1) {
        CtrlPc_InstallArtsAction(this, sel->byte1, sel->byte2);
        return;
    }
    if (b0 != 0) {
        return;
    }
    // Combo-window guard: while the pad id is 4 and the combo counter is in
    // [7,10], the dispatch below is suppressed. Each probe re-issues the
    // slot-0x298 virtual (retail calls it three times).
    if (player()->unk8C_3 == 4) {
        if (player()->CActorParam_getBattleStats()->unk48 != 0) {
            if ((s32)player()->CActorParam_getBattleStats()->unk48 >= 7) {
                if ((s32)player()->CActorParam_getBattleStats()->unk48 <= 0xA) {
                    return;
                }
            }
        }
    }
    CtrlPc_DispatchPadAction(this, sel->byte1);
}

// Retail CtrlPc_UpdateBattleState (0x8009864C): with a battle target, keep
// its state word (mField4EC) in sync: bit 2 while a battle or chain attack is
// running, bit 3 while the player is in action state 0x803 against a
// lockable target (mFieldC bit 1) and in neither state 0x19 nor 0x1A.
void cf::CtrlPc::updateBattleState() {
    cf::CfObjectActor* p;
    if (player()->mTarget[0] != 0) {
        u8 bs = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
        // Commuted second compare keeps retail's two cmplwi branches (avoids
        // subi/cmpli range-check fusion).
        int inBattle = (bs >= 1u && 0x18u >= bs) ? 1 : 0;
        if (inBattle != 0 ||
            cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) {
            player()->mTarget[0]->field4EC |= 4;
        } else {
            // rlwinm keep-range with wraparound == clearing a single bit.
            player()->mTarget[0]->field4EC &= ~4;
        }

        p = player();
        { u32 v = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData(); if (testActorStatus(p, &v, 0x803) == 0) goto clear; }
        p = player();
        if ((p->mTarget[0]->field0C & 2) == 0) goto clear;
        { u32 v = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData(); if (testActorStatus(p, &v, 0x19) != 0) goto clear; }
        p = player();
        { u32 v = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData(); if (testActorStatus(p, &v, 0x1A) != 0) goto clear; }
        player()->mTarget[0]->field4EC |= 8;
        return;
    clear:
        player()->mTarget[0]->field4EC &= ~8;
    }
}

// Retail 0x800987D4: 4-byte trivial hook.
void cf::CtrlPc::emptyHook() {}

// Retail CtrlPc_IsPadIdle (0x800987D8): idle/busy probe for the player pad
// handler. Returns 1 when the player is in a usable (non-busy) state, else 0.
int cf::CtrlPc::isPadIdle() {
    cf::CfObjectActor* pl;
    u32 battleState = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
    u32 chainActive;
    int inBattle = 0;
    if (battleState >= 1 && 0x18 >= battleState) {
        inBattle = 1;
    }
    chainActive = (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0);
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
        return 0;
    }
    cf::CfObjectMove* owner = reinterpret_cast<cf::CfObjectMove*>(player());
    if (player() != 0) {
        owner = &static_cast<cf::CfObjectMove&>(*player());
    }
    if ((void*)owner != (void*)cf::CfGameManager::getPlayer(0)) {
        return 0;
    }
    if (CMainMenu_GetInstancePtr() != 0) {
        return 0;
    }
    if (player()->mSubObj38->hasAnyFlags(0x400) != 0 && inBattle == 0 &&
        chainActive == 0) {
        return 0;
    }
    if (player()->mSubObj38->hasAnyFlags(0x40000) != 0) {
        return 0;
    }

    // The player must be in one of the controllable action states, not
    // stunned (battle status 0xF), and in neither action state 1 nor 2.
    // Each probe uses its own stack word (retail keeps them at distinct
    // offsets).
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 3) != 0) goto usable; }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 0xA) != 0) goto usable; }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 0xB) != 0) goto usable; }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 9) != 0) goto usable; }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 6) != 0) goto usable; }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 0x14) != 0) goto usable; }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 0x1F) != 0) goto usable; }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 0x12) != 0) goto usable; }
    return 0;
usable:
    if (player()->CBattleState_isStatusActive(0xF) != 0) {
        return 0;
    }
    pl = player();
    { u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData(); if (testActorStatus(pl, &v, 1) != 0) return 0; }
    pl = player();
    u32 v = *(u32*)((cf::CObjectState*)pl->CActorState::unk4)->getStateData();
    return testActorStatus(pl, &v, 2) == 0;
}

// Retail CtrlPc_InstallArtsAction (0x80098B6C): queue an arts action on the
// player's AI ring. The action's target comes from the enum-list selection
// (0: the player's current target, 1/2: an object enumeration); with no
// selection (-1) the action is untargeted. Finally the voice owner's sync
// source is cleared when it no longer points elsewhere.
void CtrlPc_InstallArtsAction(cf::CtrlPc* self, char arg1, char arg2) {
    cf::CAIActionSlot slot;

    u16 artsBase = self->player()->CActorParam_getArtsSet()->unk0;
    int artsIdx = arg1 + ((s16)artsBase * 8 + 0x11);
    u16 mask = cf::CBattleManager::getInstance()->unk20C8.field_0 != 0 ? 0x1800 : 0x804;

    if (arg2 != -1) {
        CfEnumListHolder holder;
        cf::CfObjEnumList* list = holder.get();
        list->mObjList.mCount = 0;
        list->mObjInfoCount = 0;
        if (arg2 == 0) {
            holder.get()->appendObjectById(self->player()->field_0x74);
        } else if (arg2 == 1) {
            holder.get()->startEnumObjects(0x100000, 0);
        } else if (arg2 == 2) {
            holder.get()->startEnumObjects(0x200000, 0);
        }
        slot.unk00 = holder.get()->findFirstCleanObjectId();
        slot.entry.b9 = artsIdx;
        slot.entry.b10 = 0x64;
        slot.unk12 = 0;
        slot.unk14 = 0.0f;
        slot.entry.flags = mask;
        slot.entry.b2 = 0x25;
    } else {
        slot.entry.b9 = artsIdx;
        slot.unk12 = 0;
        slot.unk14 = 0.0f;
        slot.entry.flags = mask;
        if (!(mask & 0x200)) {
            slot.entry.b2 = 6;
        } else {
            slot.entry.b2 = 0x25;
        }
    }

    void* src = MapFx_ResolveOwner(findObjectById((int)self->player()->CObjectParam_getSelfObjectId()));
    if (src == self->player() || self->player()->CfObjectActor_sharesMoveFlags((cf::CfObjectActor*)src) != 0) {
        self->player()->CObjectParam_signalActionEnd(0);
    }
    self->player()->ringPrepend(&slot);
}

// Retail CtrlPc_DispatchPadAction (0x80098D90): pad action dispatch for the
// player's AI action ring.
void CtrlPc_DispatchPadAction(cf::CtrlPc* ctrl, s8 arg) {
    if (arg == 5) {
        cf::CAIActionSlot slot;
        u16 mask = cf::CBattleManager::getInstance()->unk20C8.field_0 != 0 ? 0x1000 : 4;
        if (ctrl->player()->unk8C_3 == 4) {
            if ((s32)ctrl->player()->CActorParam_getBattleStats()->unk48 >= 7 &&
                (s32)ctrl->player()->CActorParam_getBattleStats()->unk48 <= 9) {
                u32 stat = ctrl->player()->CActorParam_getBattleStats()->unk48;
                if (ctrl->player()->mTarget[0] != 0) {
                    clrAnimEff(ctrl->player()->mTarget[0]);
                }
                slot.entry.b9 = stat - 1;
                slot.unk12 = 0;
                slot.unk14 = lbl_eu_80666720;
                slot.entry.flags = mask;
                if (!(mask & 0x200)) {
                    slot.entry.b2 = 6;
                } else {
                    slot.entry.b2 = 0x25;
                }
                ctrl->player()->ringPrepend(&slot);
            } else {
                slot.entry.b9 = 5;
                slot.unk12 = 0;
                slot.unk14 = lbl_eu_80666720;
                slot.entry.flags = mask;
                if (!(mask & 0x200)) {
                    slot.entry.b2 = 6;
                } else {
                    slot.entry.b2 = 0x25;
                }
                ctrl->player()->ringPrepend(&slot);
            }
        } else if (ctrl->player()->unk8C_3 == 7) {
            cf::CActorParam_UnkStruct1* stats = ctrl->player()->CActorParam_getBattleStats();
            stats->unk7C = 0;
            slot.entry.b9 = 5;
            slot.unk12 = 0;
            slot.unk14 = lbl_eu_80666720;
            slot.entry.flags = mask;
            if (!(mask & 0x200)) {
                slot.entry.b2 = 6;
            } else {
                slot.entry.b2 = 0x25;
            }
            ctrl->player()->ringPrepend(&slot);
        } else {
            slot.entry.b9 = 5;
            slot.unk12 = 0;
            slot.unk14 = lbl_eu_80666720;
            slot.entry.flags = mask;
            if (!(mask & 0x200)) {
                slot.entry.b2 = 6;
            } else {
                slot.entry.b2 = 0x25;
            }
            ctrl->player()->ringPrepend(&slot);
        }
    } else if (arg == 6) {
        cf::CBattleManager::getInstance()->mChain.TryActivateChain(0);
    } else if (arg == 1) {
        cf::CfObjectImplPc* pc = dynamic_cast<cf::CfObjectImplPc*>(ctrl->player()->mSubObj38);
        if (pc != 0) {
            pc->setField380(ctrl->player()->CObjectParam_getSelfObjectId());
            ctrl->player()->setAnimModeArgs(0x1B, 0, 0x63, 1);
        }
    }
}

// CfObjectImplPc's field-0x380 setter (vtable +0xF8). Retail emits this
// out-of-line definition here, between the CtrlPc bodies.
void cf::CfObjectImplPc::setField380(u32 value) {
    mField380 = value;
}

// Retail 0x80099060: enumerate battle objects within 10 units of the player
// and return the first one that is not battle-locked.
u32 CtrlPc_FindSyncSource(cf::CtrlPc* self) {
    f32 radius = 10.0f;
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x80000002, 0);
    holder.get()->filterInRange(self->player()->CfObject_getPosVector(), 0, radius);
    u32 id;
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        id = holder.get()->getObjectIdAt(i);
        if (((cf::CActorParam*)MapFx_ResolveOwner(findObjectById(id)))->CActorParam_isBattleLocked() == 0) {
            return id;
        }
    }
    return 0;
}

// Retail 0x80099178 (CtrlPad_QueryMoveBase): with the gate set, clear the
// caller's flag byte and aim the embedded CtrlMovePC at the target;
// otherwise run its seek query.
int cf::CtrlPc::computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate) {
    if (gate != 0) {
        *outFlag = 0;
        aimMoveTarget(&mMovePc, out, src, flag);
        return 1;
    }
    return moveBaseSeekTo(&mMovePc, out, outFlag, src, flag);
}

// Move-base delegates on the embedded CtrlMovePC (retail 0x800991C4..0x800991E0).
int cf::CtrlPc::aimAtTarget(ml::CVec3* out, const CVoicePos* pos) {
    return cachedMoveReq(&mMovePc, out, (void*)pos, 30.0f);
}
int cf::CtrlPc::faceTargetVec(ml::CVec3* out) {
    return moveBaseSway(&mMovePc, out);
}
int cf::CtrlPc::probeTargetReset(ml::CVec3* out, int flag) {
    return moveBaseRoute(&mMovePc, out, flag);
}
int cf::CtrlPc::checkBlockedProbe(ml::CVec3* out) {
    return moveBaseScnCmd(&mMovePc);
}

// Retail 0x800991E8 (CtrlPc_MatchArtsSelection): returns 1 when the player's
// arts selection is usable, syncing the active entry's arts flag byte from the
// matching row/column record.
int cf::CtrlPc::vfunc80() {
    if (player()->unk8C_3 == 7) {
        cf::CActorParam_UnkStruct1* rec = player()->CActorParam_getMoveRecord();
        cf::CAttackParam* arts = rec->unk50;
        if (rec->mFlagsArray[1].flags & 0x800) {
            if (hasAnyActiveSlot() == 0) {
                return 0;
            }
            int chain = findActiveEntryID(-1);
            if (chain == -1) {
                return 0;
            }
            for (int i = 1; i < 8; i++) {
                if (chain == player()->CActorParam_getArtsSet()->getArtsParamRC2(2, i)->unk40) {
                    rec->unk50 = player()->CActorParam_getArtsSet()->getArtsParamRC2(2, i);
                    mField18 = rec->unk50->unk76 + 7;
                    rec->unk48 = mField18;
                    int found = 0;
                    for (int row = 0; row <= 1; row++) {
                        for (int col = 0; col < 8; col++) {
                            cf::CArtsParam* p = player()->CActorParam_getArtsSet()->getArtsParamRC2(row, col);
                            if ((int)p->unk3C == 4) {
                                cf::CAttackParam* cur = rec->unk50;
                                if ((int)p->unk40 == (int)cur->unk40) {
                                    cur->setArtsFlagByte(p->getArtsFlagByte());
                                    found = 1;
                                    break;
                                }
                            }
                        }
                        if (found != 0) {
                            break;
                        }
                    }
                    return 1;
                }
            }
            return 0;
        } else {
            if ((rec->mFlagsArray[1].flags & 0x400) != 0 && (int)arts->unk3C == 4 &&
                arts->unk40 != 0 && getFirstFreeSlot() == -1) {
                return 0;
            }
        }
    }
    return 1;
}

void cf::CAttackParam::setArtsFlagByte(u8 val) { unk2A = val; }
int cf::CAttackParam::getArtsFlagByte() { return unk2A; }

// Retail CtrlPc_UpdatePadTriState: writes the tri-state pad state (-1/0/1)
// into mField24 and the player's move record, from the actor's move state
// (2 = combo window, 5 = chain-attack selection).
void cf::CtrlPc::vfunc84() {
    cf::CActorParam_UnkStruct1* rec = player()->CActorParam_getMoveRecord();
    cf::CAttackParam* arts = rec->unk50;
    u32 flags;
    if (player()->unk8C_3 == 2) {
        mField24 = -1;
        if ((rec->mFlagsArray[1].flags & 0x800) && (int)arts->unk77 == 0x10 && player()->unk1528 != 0) {
            rec->unk4C = mField24 = 1;
        }
    } else if (player()->unk8C_3 == 5) {
        flags = rec->mFlagsArray[1].flags;
        if (!(flags & 0x800) && (flags & 0x400)) {
            int type = arts->unk77;
            if (type == 0 || type == 2 || type == 3) {
                if (rec->unk4 == player()->field_0x74) {
                    rec->unk4C = mField24 = 1;
                } else {
                    rec->unk4C = mField24 = -1;
                }
            }
        }
    }
}

// Retail 0x800994C8: the dummy pad while the player's state holds 0x800 or
// the global cam flag 0x10000000 is up, else the pad cached by the ctor.
CPad* cf::CtrlPc::getActivePad() const {
    if (player()->mSubObj38->hasAnyFlags(0x800) != 0) {
        return CPadManager::getDummyPad();
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) != 0) {
        return CPadManager::getDummyPad();
    }
    return mPad;
}

// Retail 0x8009953C: the pad cached by the ctor.
CPad* cf::CtrlPc::getPad() { return mPad; }

// Retail 0x80099544.
int cf::CtrlPc::vfunc10() { return 1; }

// Pad-config mask tables (US .data 0x80527E98 standard, 0x80527F10 classic
// controller), indexed by pad action.
u32 sPadMasks[30] = {
    0x0, 0x20, 0x20, 0x20, 0x10, 0x0,
    0x8, 0x1000, 0x1, 0x2, 0x0, 0x4,
    0x1, 0x2, 0x20, 0x8, 0x800, 0x0,
    0x800, 0x800, 0x80, 0x400, 0x20, 0x80,
    0x1000, 0x10, 0x20, 0x8, 0xF, 0x0,
};
u32 sPadMasksClassic[30] = {
    0x0, 0x20, 0x20, 0x20, 0x10, 0x0,
    0x8, 0x6000000, 0x2000000, 0x4000000, 0x0, 0x4,
    0x1, 0x2, 0x20, 0x8, 0x81E0000, 0x0,
    0x8000000, 0x8000000, 0x800000, 0x800000, 0x400000, 0x1000000,
    0x10000000, 0x4, 0x2, 0x8, 0x0, 0x1E0000,
};

// Retail getPadConfigEntry: the classic-controller table when one is
// attached, else the standard table. Index stays in a saved register across
// the controller probe (retail keeps it in r31).
u32 getPadConfigEntry(int index) {
    u32 idx = (u32)index;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        return sPadMasksClassic[idx];
    }
    return sPadMasks[idx];
}

// Retail setPadConfigEntry: store into the standard table (CtrlPad's ctor
// installs its defaults through here).
void setPadConfigEntry(int index, u32 value) {
    sPadMasks[index] = value;
}
