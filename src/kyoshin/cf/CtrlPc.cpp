// kyoshin/cf/CtrlPc: cf::CtrlPc (CtrlPc.hpp), the pad controller of a party
// member. Its subclasses have their own files, CtrlPad.cpp and CtrlRemote.cpp.
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/harness_catalog.hpp"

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
#include "kyoshin/cf/CtrlPc.hpp"

// Retail 0x800979DC.
cf::CtrlPc::CtrlPc(CfObjectMove* owner, int arg)
    : CtrlAct(owner), mMovePc(this, owner), mPad(0), mField1D8(arg) {
    mPad = CfGameManager::getCurrentPad();
    if (owner != 0) {
        mPos7C = *owner->CfObject_getPosVector();
    } else {
        mPos7C = ml::CVec3::zero;
    }
}

cf::CtrlPc::~CtrlPc() {
    mMovePc.releaseTaskReset();
}

// Retail CtrlPc_UpdatePadState (0x80097B0C): per-frame player pad-state maintenance.
// Probes actor-id flags via testActorStatus, feeds the battle manager, syncs
// the voice-owner interface and the target's flag word. Each inlined
// hasActorStatus probe keeps its own stack word (retail offsets 0x24 down to
// 0x08).
void cf::CtrlPc::updateInput() {
    mField4 = 0;
    cf::CfObjectPc* obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    // Global gate: either cutscene-ish bit set -> skip everything.
    if (((gmGameFlags & 0x02000000) | (gmGameFlags & 0x400)) != 0) {
        return;
    }
    int dispatched = 0;
    // Both status probes are evaluated (retail ORs the two results).
    if (player() != 0 && (player()->hasActorStatus(3) | player()->hasActorStatus(4)) &&
        !player()->hasActorStatus(0x4000) &&
        player()->CBattleState_isStatusActive(6) == 0 &&
        player()->CBattleState_isStatusActive(0xCD) == 0 &&
        obj->hasActorStatus(0x803) && !obj->hasActorStatus(0x800000) &&
        cf::CBattleManager::getInstance()->listHasValue(obj) != 0) {
        player()->setStateBitMask(0x100);
    }

    if (player()->checkStateFlags(0x100) != 0 && obj->hasActorStatus(0x803) &&
        !obj->hasActorStatus(0x1F) && player()->CActorParam_isBattleLocked() == 0) {
        mField4 |= 4;
    }

    if (player()->mTarget[0] != 0) {
        if (player()->hasActorStatus(0x1A)) {
            // Lock-on target: snapshot its y position once the flag is set.
            cf::CActParamAnimGame* t = player()->mTarget[0];
            if ((t->getFlags4EC() & 0x10) == 0) {
                t->field4EC |= 0x10;
                f32 y = player()->CfObject_getPosVector()->y;
                player()->mTarget[0]->field510 = y;
            }
        } else if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
            // Clear the lock-on bit when the target is stale.
            if (player()->mTarget[0]->field4EC.test(0x10) &&
                (player()->mTarget[0]->field0C.test(2) || player()->mTarget[0]->field4EC.test(2))) {
                player()->mTarget[0]->field4EC.clear(0x10);
            }
        }
    }

    if (player() != 0 && player()->hasActorStatus(0x803)) {
        decideAction();
        parseActEntry();
        handleMenuSelect();
        aimVoiceOwner();
        dispatched = 1;
    } else {
        mMovePc.topTickDispatch();
        mField10 = mFieldC;
        if (player()->CBattleState_isStatusActive(6) != 0 ||
            cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
            mField14 = 0.0f;
        }
    }
    updateBattleState();
    emptyHook();
    if (dispatched != 0) {
        mMovePc.func_8019A9C4();
    }
}

// Retail dispatchCtrlPcActions (0x80097F70): pad action dispatch for the player.
// Validates the pad-state, installs AI actions, and syncs the voice owner.
// Each inlined hasActorStatus probe keeps its own stack word (retail offsets
// 0x30 down to 0x08).
void cf::CtrlPc::decideAction() {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) != 0 ||
        player()->hasActorStatus(1) || player()->hasActorStatus(8) ||
        player()->hasActorStatus(0x4000) || player()->hasActorStatus(0x1D) ||
        player()->CBattleState_isStatusActive(0xF) != 0 ||
        player()->CBattleState_isStatusActive(9) != 0) {
        mField14 = 0.0f;
        return;
    }

    cf::CfObjectPc* obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (player()->checkStateFlags(0x200) != 0) {
        mField4 |= 8;
    } else if (player()->checkStateFlags(0x100) != 0 &&
               player()->CActorParam_isBattleLocked() == 0) {
        mField4 |= 4;
    }
    if (player()->CObjectParam_getSelfObjectId() == 0) {
        u32 src = findSyncSource();
        if (src != 0) {
            player()->CObjectParam_signalActionEnd(src);
        }
    }
    if (handleActKind() != 0) {
        return;
    }
    if (player()->hasActorStatus(5)) {
        mField14 = 0.0f;
    } else if (!player()->hasActorStatus(0x800)) {
        if (obj->hasActorStatus(0x802)) {
            player()->setStateBitMask(0x200);
            return;
        }
        updateActMain();
    }
    if (player()->hasActorStatus(0x4000) ||
        player()->CBattleState_isStatusActive(6) != 0 ||
        player()->CBattleState_isStatusActive(0xCD) != 0) {
        mField14 = 0.0f;
    }
    // Any of the three status probes set routes into the voice sync.
    if ((player()->hasActorStatus(3) || player()->hasActorStatus(6) ||
         player()->hasActorStatus(0x806)) &&
        player()->checkStateFlags(4) != 0) {
        mField14 = 0.0f;
        player()->CfObject_setMoveHeadAngle(mFieldC);
        player()->setAnimModeArgs(3, 0, -1, 1);
        player()->setStateBitFlag(4);
    }
}

// Retail CtrlPc_HandleMenuSelect (0x80098434): post-action pad handler. Gated on
// CtrlPc_IsPadIdle; routes menu-select state into installArtsAction/dispatchPadAction.
void cf::CtrlPc::handleMenuSelect() {
    CArtsSelectState* sel;
    if (isPadIdle() == 0) {
        return;
    }
    CMenuZeal* h = GetZealObjPtr();
    if (h != 0 && h->mField_B8 == 4) {
        // Battle-menu open: gate the action on the pad bit mask.
        if ((getPad()->mPressedButtonFlags & getPadConfigEntry(0x16)) == 0) {
            return;
        }
        // Retail duplicates the whole attach sequence in each arm.
        switch (h->getZealResult()) {
        case 2: {
            player()->CActorParam_accumulateTension(0x19);
            dispatchPadAction(5);
            cf::CfObjectEff* hand = player()->CfObjectMove_loadResourceById(0x5f);
            if (hand != 0) {
                cf::CfObjectMove* tgt = player();
                hand->bindPartnerO_(tgt, NULL);
            }
            break;
        }
        case 1: {
            dispatchPadAction(5);
            cf::CfObjectEff* hand = player()->CfObjectMove_loadResourceById(0x5f);
            if (hand != 0) {
                cf::CfObjectMove* tgt = player();
                hand->bindPartnerO_(tgt, NULL);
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
    if (sel->mIndex == -1) {
        return;
    }
    s8 b0 = sel->mKind;
    if (b0 == 1) {
        installArtsAction(sel->mIndex, sel->mTarget);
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
    dispatchPadAction(sel->mIndex);
}

// Retail CtrlPc_UpdateBattleState (0x8009864C): with a battle target, keep
// its state word (mField4EC) in sync: bit 2 while a battle or chain attack is
// running, bit 3 while the player is in action state 0x803 against a
// lockable target (mFieldC bit 1) and in neither state 0x19 nor 0x1A.
void cf::CtrlPc::updateBattleState() {
    if (player()->mTarget[0] != 0) {
        if (cf::CBattleManager::getInstance()->mChain.isBattleType() ||
            cf::CBattleManager::getInstance()->unk20C8.isRunning()) {
            player()->mTarget[0]->field4EC |= 4;
        } else {
            player()->mTarget[0]->field4EC &= ~4;
        }

        if (player()->hasActorStatus(0x803) && player()->mTarget[0]->field0C.test(2) &&
            !player()->hasActorStatus(0x19) && !player()->hasActorStatus(0x1A)) {
            player()->mTarget[0]->field4EC |= 8;
        } else {
            player()->mTarget[0]->field4EC &= ~8;
        }
    }
}

// Retail 0x800987D4: 4-byte trivial hook.
void cf::CtrlPc::emptyHook() {}

// Retail CtrlPc_IsPadIdle (0x800987D8): idle/busy probe for the player pad
// handler. Returns 1 when the player is in a usable (non-busy) state, else 0.
int cf::CtrlPc::isPadIdle() {
    u32 battleState = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
    u32 chainActive;
    int inBattle = 0;
    if (battleState >= 1 && 0x18 >= battleState) {
        inBattle = 1;
    }
    chainActive = cf::CBattleManager::getInstance()->unk20C8.isRunning();
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
        return 0;
    }
    // Retail keeps the null-checked base conversion in its own two-definition
    // local (colours r28); the implicit conversion colours one register later.
    cf::CfObjectMove* owner = reinterpret_cast<cf::CfObjectMove*>(player());
    if (player() != 0) {
        owner = &static_cast<cf::CfObjectMove&>(*player());
    }
    if (owner != cf::CfGameManager::getPlayer(0)) {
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
    if (!player()->hasActorStatus(3) && !player()->hasActorStatus(0xA) &&
        !player()->hasActorStatus(0xB) && !player()->hasActorStatus(9) &&
        !player()->hasActorStatus(6) && !player()->hasActorStatus(0x14) &&
        !player()->hasActorStatus(0x1F) && !player()->hasActorStatus(0x12)) {
        return 0;
    }
    if (player()->CBattleState_isStatusActive(0xF) != 0) {
        return 0;
    }
    if (player()->hasActorStatus(1)) {
        return 0;
    }
    return !player()->hasActorStatus(2);
}

// Retail 0x80098B6C (installArtsAction): queue an arts action on the
// player's AI ring. The action's target comes from the enum-list selection
// (0: the player's current target, 1/2: an object enumeration); with no
// selection (-1) the action is untargeted. Finally the voice owner's sync
// source is cleared when it no longer points elsewhere.
void cf::CtrlPc::installArtsAction(char arg1, char arg2) {
    cf::CAIActionSlot slot;

    u16 artsBase = this->player()->CActorParam_getArtsSet()->unk0;
    int artsIdx = arg1 + ((s16)artsBase * 8 + 0x11);
    u16 mask = cf::CBattleManager::getInstance()->unk20C8.isRunning() ? 0x1800 : 0x804;

    if (arg2 != -1) {
        CfEnumListHolder holder;
        cf::CfObjEnumList* list = holder.get();
        list->mObjList.mCount = 0;
        list->mObjInfo.mCount = 0;
        if (arg2 == 0) {
            holder.get()->appendObjectById(this->player()->field_0x74);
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

    cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById((int)this->player()->CObjectParam_getSelfObjectId()));
    if (src == this->player() || this->player()->CfObjectActor_sharesMoveFlags(src) != 0) {
        this->player()->CObjectParam_signalActionEnd(0);
    }
    this->player()->ringPrepend(&slot);
}

// Retail 0x80098D90 (dispatchPadAction): pad action dispatch for the
// player's AI action ring.
void cf::CtrlPc::dispatchPadAction(s8 arg) {
    if (arg == 5) {
        cf::CAIActionSlot slot;
        u16 mask = cf::CBattleManager::getInstance()->unk20C8.isRunning() ? 0x1000 : 4;
        if (this->player()->unk8C_3 == 4) {
            if ((s32)this->player()->CActorParam_getBattleStats()->unk48 >= 7 &&
                (s32)this->player()->CActorParam_getBattleStats()->unk48 <= 9) {
                u32 stat = this->player()->CActorParam_getBattleStats()->unk48;
                if (this->player()->mTarget[0] != 0) {
                    this->player()->mTarget[0]->clrAnimEff();
                }
                slot.entry.b9 = stat - 1;
                slot.unk12 = 0;
                slot.unk14 = 0.0f;
                slot.entry.flags = mask;
                if (!(mask & 0x200)) {
                    slot.entry.b2 = 6;
                } else {
                    slot.entry.b2 = 0x25;
                }
                this->player()->ringPrepend(&slot);
            } else {
                slot.entry.b9 = 5;
                slot.unk12 = 0;
                slot.unk14 = 0.0f;
                slot.entry.flags = mask;
                if (!(mask & 0x200)) {
                    slot.entry.b2 = 6;
                } else {
                    slot.entry.b2 = 0x25;
                }
                this->player()->ringPrepend(&slot);
            }
        } else if (this->player()->unk8C_3 == 7) {
            cf::CActorParam_UnkStruct1* stats = this->player()->CActorParam_getBattleStats();
            stats->unk7C = 0;
            slot.entry.b9 = 5;
            slot.unk12 = 0;
            slot.unk14 = 0.0f;
            slot.entry.flags = mask;
            if (!(mask & 0x200)) {
                slot.entry.b2 = 6;
            } else {
                slot.entry.b2 = 0x25;
            }
            this->player()->ringPrepend(&slot);
        } else {
            slot.entry.b9 = 5;
            slot.unk12 = 0;
            slot.unk14 = 0.0f;
            slot.entry.flags = mask;
            if (!(mask & 0x200)) {
                slot.entry.b2 = 6;
            } else {
                slot.entry.b2 = 0x25;
            }
            this->player()->ringPrepend(&slot);
        }
    } else if (arg == 6) {
        cf::CBattleManager::getInstance()->mChain.TryActivateChain(0);
    } else if (arg == 1) {
        cf::CfObjectImplPc* pc = dynamic_cast<cf::CfObjectImplPc*>(this->player()->mSubObj38);
        if (pc != 0) {
            pc->setField380(this->player()->CObjectParam_getSelfObjectId());
            this->player()->setAnimModeArgs(0x1B, 0, 0x63, 1);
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
u32 cf::CtrlPc::findSyncSource() {
    f32 radius = 10.0f;
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x80000002, 0);
    holder.get()->filterInRange(this->player()->CfObject_getPosVector(), 0, radius);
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
        mMovePc.aimMove(out, src, flag);
        return 1;
    }
    return mMovePc.seekTo(out, outFlag, src, flag);
}

// Move-base delegates on the embedded CtrlMovePC (retail 0x800991C4..0x800991E0).
int cf::CtrlPc::aimAtTarget(ml::CVec3* out, const ml::CVec3* pos) {
    return mMovePc.requestCachedRoute(out, pos, 30.0f);
}
int cf::CtrlPc::faceTargetVec(ml::CVec3* out) {
    return mMovePc.swayMove(out);
}
int cf::CtrlPc::probeTargetReset(ml::CVec3* out, int flag) {
    return mMovePc.followRoute(out, flag);
}
int cf::CtrlPc::checkBlockedProbe() {
    return mMovePc.dispatchScnCmd();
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
                    cf::CAttackParam* cur;
                    for (int row = 0; row <= 1; row++) {
                        for (int col = 0; col < 8; col++) {
                            cf::CArtsParam* p = player()->CActorParam_getArtsSet()->getArtsParamRC2(row, col);
                            if ((int)p->unk3C == 4) {
                                cur = rec->unk50;
                                if ((int)cur->unk40 == (int)p->unk40) {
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

void cf::CAttackParam::setArtsFlagByte(int val) { unk2A = val; }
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
