#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
// Auto-scaffolded catalog TU for kyoshin/cf/CtrlAct
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
// harness_catalog.hpp pulls CTaskGameEff.hpp -> CfObjectImplMove/Walker.hpp,
// whose C++-linkage typed __ct__16CfEnumListHolderFv / ScnRes_VertRayForward_E398 decls clash with the
// canonical extern "C" forms in CtrlMoveBase.hpp / CtrlPc.hpp. Hide them for
// this TU (our call sites use the canonical extern "C" ABI).
#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"

#include "kyoshin/cf/CtrlAct.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cf/CArtsSet.hpp"  // real cf::CAttackParam (vptr at +0x84; slot +0x0C/+0x14)
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"

// name-guess: retail lbl_eu_80573A20 (.bss, 0x10-byte f32[4]); indexed by
// the action parameter word as facing angles (dynamic init: deg2rad is extern).
f32 gCtrlActFacingAngles[4] = {
    ml::math::degToRad(90.0f), ml::math::degToRad(-90.0f), 0.0f, ml::math::degToRad(180.0f),
};

// name-guess: retail lbl_eu_80663EF8 (.sbss, 0x8-byte f32[2]); selected by
// action kinds 5/6 as facing angles.
f32 gCtrlActFacingAnglePair[2] = {
    ml::math::degToRad(170.0f),
    ml::math::degToRad(-170.0f),
};

// Retail getArtsGaugeMax__Q22cf12CAttackParamFv lives in this
// TU's absorbed split (CtrlAct.s @ 800D34CC), so its out-of-line definition
// stays here and dispatches through the real base virtuals.

// Target us-800d1bc4. CActInput/CtrlBase clear the input state and resolve
// the owner's move object (func_800BBC0C); CtrlAct zeroes the 0x2C position
// block, resolves the player via MapFx_ResolveOwner and clears the tail.
cf::CtrlAct::CtrlAct(CfObjectMove* owner) : CtrlBase(owner) {
    memset(&mPos30, 0, 0x2c);
    mPlayer = MapFx_ResolveOwner(owner);
    mField78 = 0;
    mField79 = 0;
    mField74 = 0;
    mField76 = 0;
    mField7A = 0;
    mField7B = 0;
    mField70 = 1.0f;
}

// Target us-800d1c98. Player-facing action drive: gate on the battle-manager
// range and the voice-owner state, resolve the action source (the player
// itself when the 0x10 control bit and the 0x3388 bit 4 latch are live),
// scan the battle list for the lowest probe height, then blend the anchor
// position, pick the clearance margin and drive the facing/positioning
// probes (tickTargetAct / scanPlayerTgt / atan2 aim).
// name-guess: turns the player to face along `dir`.
inline void cf::CtrlAct::turnTowards(const ml::CVec3& dir) {
    this->mFieldC = nw4r::math::Atan2Rad(dir.x, dir.z);
    this->mPlayer->CfObject_setMoveHeadAngle(this->mFieldC);
}
void cf::CtrlAct::updateActMain() {
    cf::CfObjectActor* src;
    if (!cf::CBattleManager::getInstance()->isChainActive() && 0.0f == this->mPlayer->CfObject_getMoveSpeedRate()) {
        this->mField14 = 0.0f;
        return;
    }
    // The source is player 0 for up to 30 updates after a latch, else the
    // object this actor is aimed at.
    int srcFlag = 1;
    if (this->mField74 & 0x10) {
        this->mField7A += 1;
        if (this->mPlayer->ring.testFlag(0x10) && this->mField7A <= 30) {
            src = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            srcFlag = 0;
        } else {
            src = MapFx_ResolveOwner(findObjectById(this->mPlayer->CObjectParam_getSelfObjectId()));
            this->mField74 &= ~0x10;
            this->mField7A = 0;
        }
    } else {
        src = MapFx_ResolveOwner(findObjectById(this->mPlayer->CObjectParam_getSelfObjectId()));
    }
    if (src == 0) {
        return;
    }
    int stuckFlag = 0;
    if (this->mPlayer->hasActorStatus(0x4000) || this->mPlayer->hasActorStatus(0xa) ||
        this->mPlayer->CBattleState_isStatusActive(6) != 0 || this->mPlayer->CBattleState_isStatusActive(0xcd) != 0) {
        stuckFlag = 1;
    }
    if (this->mPlayer->CActorParam_isBattleLocked() == 0 && this->mPlayer->CfObject_getMoveFactor()) {
        // How near to get: the shortest reach among the queued actions.
        f32 radius;
        f32 height;
        height = 999.0f;
        radius = src->mColi.mExtent.x;
        if (srcFlag != 0) {
            if (this->mPlayer->ring.queue.mSize != 0) {
                for (int i = 0; i < (int)this->mPlayer->ring.queue.mSize; i++) {
                    cf::CAIActionSlot& e = this->mPlayer->ring.queue[i];
                    if (e.unk18 != 0) {
                        if (e.entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_3) {
                            float* h = this->mPlayer->CActorParam_UnkVirtualFunc75();
                            if (height > h[0]) {
                                height = this->mPlayer->CActorParam_UnkVirtualFunc75()[0];
                            }
                        } else {
                            f32 h = e.unk18->unk60;
                            if (height > h) {
                                height = h;
                            }
                        }
                    } else {
                        u8 kind = e.entry.b9;
                        if ((u8)(kind + 0xcb) <= 2 || kind == cf::CAIActionEntry::AI_ACTION_TYPE_59) {
                            f32 h = CfCmd_GetThreshold();
                            if (height > h) {
                                height = CfCmd_GetThreshold();
                            }
                        }
                    }
                }
            } else {
                float* v = this->mPlayer->CActorParam_UnkVirtualFunc79();
                if (v[0]) {
                    height = this->mPlayer->CActorParam_UnkVirtualFunc79()[0];
                } else {
                    height = this->mPlayer->CActorParam_UnkVirtualFunc75()[0];
                }
            }
            if (height == 999.0f) {
                float* v = this->mPlayer->CActorParam_UnkVirtualFunc79();
                if (v[0]) {
                    height = this->mPlayer->CActorParam_UnkVirtualFunc79()[0];
                } else {
                    height = this->mPlayer->CActorParam_UnkVirtualFunc75()[0];
                }
            }
            if (height < 0.0f) {
                height = this->mPlayer->CActorParam_UnkVirtualFunc75()[0];
            }
        } else {
            if (static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(1)) == this->mPlayer) {
                height = 2.0f;
            } else {
                height = 3.5f;
            }
        }
        // The player's head (or position), lowered halfway to its feet.
        nw4r::math::MTX34* head = this->mPlayer->CfObject_getPosSample(0x64);
        ml::CVec3 pos = head != 0 ? ml::CVec3(head->_03, head->_13, head->_23) : *this->mPlayer->CfObject_getPosVector();
        pos.y -= (pos.y - this->mPlayer->CfObject_getPosVector()->y) / 2.0f;
        f32 dy = pos.y - this->mPlayer->CfObject_getPosVector()->y;
        if (dy) {
            height = nw4r::math::FSqrt(dy * dy + height * height);
        }
        ml::CVec3 d = *src->CfObject_getPosVector() - pos;
        f32 distance = PSVECMag(d);
        f32 margin;
        f32 reach = height + radius;
        bool restart = true;
        if (this->mField74 & 0x8000) {
            margin = distance - 0.7f * reach;
            if (this->mField76-- <= 0) {
                this->mField74 &= ~0x8000;
                this->mField76 = 0;
            }
            restart = false;
        } else {
            margin = distance - 0.9f * reach;
        }
        if (cf::CBattleManager::getInstance()->isChainActive() && 3.0f < distance) {
            if (cf::CBattleManager::isOutOfChain(this->mPlayer)) {
                margin = 9999.0f;
            } else {
                margin = 0.0f;
            }
        }
        if (margin > 0.0f) {
            if (!this->mPlayer->hasActorStatus(0x1000)) {
                if (src->mColi.QuerySpecDispatch(*this->mPlayer->CfObject_getPosVector(), 0, 1) != 0) {
                    this->mField14 = 0.0f;
                } else {
                    if (margin < 0.1f) {
                        margin = 0.1f;
                    } else if (margin > 1.0f) {
                        margin = 1.0f;
                    }
                    if (this->mPlayer->isKind(2)) {
                        this->mField14 = 0.81f * margin;
                    } else if (this->mFlags58.mBit14) {
                        f32 ratio;
                        if (this->mFlags58.mBit13) {
                            ratio = 12.0f / *this->mPlayer->CfObject_getMoveRateScale() * this->mPlayer->CActorParam_getScale();
                        } else {
                            ratio = 18.0f / *this->mPlayer->CfObject_getMoveRateScale() * this->mPlayer->CActorParam_getScale();
                        }
                        if (ratio < 0.1) {
                            ratio = 0.1f;
                        }
                        this->mField14 = ratio;
                        this->mField70 = ratio;
                    } else {
                        // Slow walkers speed up gradually while still far away.
                        if (*this->mPlayer->CfObject_getMoveRateScale() * this->mPlayer->CActorParam_getScale() < 34.0f &&
                            distance >= 10.0f + height + radius) {
                            f32 ratio = 34.0f / *this->mPlayer->CfObject_getMoveRateScale() * this->mPlayer->CActorParam_getScale();
                            if (ratio < 0.1) {
                                ratio = 0.1f;
                            }
                            this->mField70 += 0.1f * (ratio - this->mField70);
                            margin = this->mField70;
                        }
                        this->mField70 = margin;
                        this->mField14 = margin;
                    }
                    if (restart) {
                        this->mField74 |= 0x8000;
                        this->mField76 = 30;
                    }
                }
            } else {
                this->mField14 = 0.0f;
            }
        } else {
            this->mField74 &= ~0x8000;
            this->mField76 = 30;
            this->mField14 = 0.0f;
        }
        if (this->mField74 & 0x2000) {
            this->mField14 = 0.0f;
        }
        if ((this->mPlayer->unk3374 & 0x800) == 0) {
            if (this->mPlayer->checkStateFlags(4) != 0 || this->mPlayer->hasActorStatus(0x806) || getMoveRate() == 0.0f) {
                if (!this->mPlayer->hasActorStatus(0x1f) && this->mPlayer->checkStateFlags(0x800) == 0) {
                    turnTowards(*src->CfObject_getPosVector() - *this->mPlayer->CfObject_getPosVector());
                }
            } else if (this->mPlayer->unk64 & 2) {
                tickTargetAct(src->CfObject_getPosVector(), src, stuckFlag);
            } else {
                scanPlayerTgt(src->CfObject_getPosVector());
            }
        }
    }
    this->mField14 = getMoveRate() * this->mPlayer->CActorParam_UnkVirtualFunc106();
    if (stuckFlag != 0) {
        this->mField14 = 0.0f;
    } else if (this->mField14 && (this->mPlayer->unk64 & 4)) {
        isMoveBlocked();
    }
}

// Target us-800d27e4. Player-facing action dispatch: gate on the voice-owner
// state (v01) and the 0x1000 control word; when both pass, resolve the
// action source from the voice handle, forward it to the voice-owner slot
// 0x1AC, and re-aim the owner at the resolved source unless the battle
// target is in a reserved state-page range (0x21..0x2A). The second
// 0x1000 gate then marks the owner with v02(1) + dispatchItemLoad.
void cf::CtrlAct::aimVoiceOwner() {
    if (this->mPlayer->checkStateFlags(1) == 0) {
        return;
    }
    if (this->mPlayer->hasActorStatus(0x1000)) {
        return;
    }
    cf::CfObjectMove* target = static_cast<cf::CfObjectMove*>(findObjectById(this->mPlayer->CObjectParam_getSelfObjectId()));
    if (target != 0) {
        this->mPlayer->CfObjectModel_bindModelTo(static_cast<cf::CfObjectActor*>(target), "JUhead");
        if (this->mPlayer->mTarget[0] != 0) {
            int page = this->mPlayer->mTarget[0]->getAnimModelId();
            if (page < 0x21 || 0x2a < page) {
                ml::CVec3 d = *target->CfObject_getPosVector() - *this->mPlayer->CfObject_getPosVector();
                this->mPlayer->CfObject_setMoveHeadAngle(nw4r::math::Atan2Rad(d.x, d.z));
                this->mPlayer->setAnimModeArgs(3, 0, -1, 1);
            }
        }
    }
    if (this->mPlayer->hasActorStatus(0x1000)) {
        return;
    }
    this->mPlayer->setStateBitFlag(1);
    this->mPlayer->dispatchItemLoad(1);
}

// Target us-800d29f4. Per-frame action driver for the controlled actor.
// Gate phase: usable-gate virtual (slot 0x2BC), control word 0x2000, the
// action-container id probes 15/9 and the 0x805 command gate feeding the
// voice-height probe into aiActionUpdateEntriesDelta. Then a cascade of testActorStatus
// command gates - any match (or a non-empty battle ring) runs the body. The
// body fetches a 0x20-byte action entry via aiFetchAction and either rebuilds
// the +0x2A4 action-state block or dispatches the entry's kind byte through a
// 25-way switch; the no-entry path re-checks the current state instead.
void cf::CtrlAct::parseActEntry() {
    // NOTE: no cached mPlayer local - retail reloads 0x5c(r30) at every use.
    // Typed virtuals keep retail's register flow (no temp-register copies).
    if (this->mPlayer->CActorParam_isBattleLocked() != 0) {
        return;
    }
    if (this->mPlayer->unk3374 & 0x2000) {
        return;
    }

    if (this->mPlayer->CBattleState_isStatusActive(0xf) == 0 &&
        this->mPlayer->CBattleState_isStatusActive(9) == 0) {
        u32 cmd805 = *(this->mPlayer->CActorState::unk4)->getStateData();
        if (testActorStatus(this->mPlayer, &cmd805, 0x805) == 0) {
            f32 h = this->mPlayer->CfObject_getMoveSpeedRate();
            if (h != 0.0f) {
                if (gmScene->getFrameDelta() != 0.0f) {
                    f32 scale = gmScene->getFrameDelta();
                    f32 h2 = this->mPlayer->CfObject_getMoveSpeedRate();
                    this->mPlayer->updateEntriesDelta(h2 * scale / 30.0f);
                }
            }
        }
    }

    // Command gate cascade: evaluated sequentially like retail - any match
    // runs the body; otherwise only a non-empty battle ring does.
    // Branch-only cascade like retail (no materialized bool): any match
    // breaks to the body; falling through all gates with an empty ring
    // returns.
    {
        // Retail pins mPlayer in r29 across this whole cascade.
        cf::CfObjectActor* p = this->mPlayer;
        u32 gate9 = *(p->CActorState::unk4)->getStateData();
        if (testActorStatus(p, &gate9, 9) == 0) {
            u32 gateA = *(p->CActorState::unk4)->getStateData();
            if (testActorStatus(p, &gateA, 0xa) == 0) {
                u32 gateB = *(p->CActorState::unk4)->getStateData();
                if (testActorStatus(p, &gateB, 0xb) == 0) {
                    u32 gate6 = *(p->CActorState::unk4)->getStateData();
                    if (testActorStatus(p, &gate6, 6) == 0) {
                        u32 gate806 = *(p->CActorState::unk4)->getStateData();
                        if (testActorStatus(p, &gate806, 0x806) == 0) {
                            u32 gate14 = *(p->CActorState::unk4)->getStateData();
                            if (testActorStatus(p, &gate14, 0x14) == 0) {
                                u32 gate1F = *(p->CActorState::unk4)->getStateData();
                                if (testActorStatus(p, &gate1F, 0x1f) == 0 &&
                                    p->ring.queue.mSize == 0) {
                                    return;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    cf::CAIActionSlot entry;
    // Retail constructs (and never reads) a second action record here.
    cf::CAIActionEntry unusedEntry;

    if (this->mPlayer->fetchAction(&entry) == 0) {
        // No fresh entry: re-validate the current action state.
        if (!(entry.entry.flags & 0x20)) {
            // L_3460: compare the owner's id probe against the stale entry.
            if (this->mPlayer->CObjectParam_getSelfObjectId() != (int)entry.unk00) {
                if (entry.entry.flags & 0x400) {
                    this->mPlayer->mSubObj38->rebindHandler(entry.unk00);
                }
            }
            return;
        }
        u32 st = entry.unk1C;
        if ((st - 4 <= 2 || st == 0xa)) {
            // L_3370: cancel the action.
            this->mPlayer->trailer.entry.flags &= ~0x20;
            entry.unk18->unk7C = 0.0f;
            this->mPlayer->setAnimModeArgs(0x31, 0, -1, 1);
            this->mPlayer->clearTrailer();
        } else if (st == 2) {
            // L_33B8: restart via command gates 0x806/0x10/0x18.
            u32 c1 = *(this->mPlayer->CActorState::unk4)->getStateData();
            if (testActorStatus(this->mPlayer, &c1, 0x806) == 0 &&
                this->mPlayer->CBattleState_isStatusActive(0x10) == 0) {
                u32 c2 = *(this->mPlayer->CActorState::unk4)->getStateData();
                if (testActorStatus(this->mPlayer, &c2, 0x18) == 0) {
                    this->mPlayer->setAnimModeArgs(0x11, 0, -1, 1);
                }
            }
        }
        return;
    }

    if (entry.entry.flags & 0x20) {
        if (entry.unk1C == 2) {
            return;
        }
        // Rebuild the +0x2A4 action-state block from the entry.
        cf::CActorParam_UnkStruct1* sub = this->mPlayer->CActorParam_getMoveRecord();
        sub->init();
        sub->unk4 = entry.unk00;
        sub->unk50 = entry.unk18;

        cf::CAttackParam* ap = sub->unk50;
        if (this->mPlayer->unk64 & 2) {
            if (entry.entry.b9 >= cf::CAIActionEntry::AI_ACTION_TYPE_5 &&
                entry.entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_12) {
                sub->unk48 = ap->unk76 + 7;
                sub->mFlagsArray[1].flags |= 0x40000800;
            } else {
                sub->unk48 = ap->unk76 + 0x10;
                if ((this->mPlayer->unk64 & 4) && ap->unk42 == 1) {
                    sub->mFlagsArray[1].flags |= 0x40000800;
                } else {
                    sub->mFlagsArray[1].flags |= 0x40000400;
                }
            }
        } else {
            sub->unk48 = ap->unk76 + 0x10;
            if ((this->mPlayer->unk64 & 4) && ap->unk42 == 1) {
                sub->mFlagsArray[1].flags |= 0x40000800;
            } else {
                sub->mFlagsArray[1].flags |= 0x40000400;
            }
        }
        if (ap->unk78 & 0x8000) {
            this->mPlayer->CfObjectMove_setTargetC4Arg(1);
        }
        u32 g806 = *(this->mPlayer->CActorState::unk4)->getStateData();
        if (testActorStatus(this->mPlayer, &g806, 0x806) == 0) {
            this->mPlayer->setAnimModeArgs(0x11, 0, -1, 1);
            cf::CAttackParam* eo = entry.unk18;
            eo->unk7C = eo->unk2C;
            cf::CBattleManager::getInstance()->CBattleMan_TickVision(this->mPlayer, sub);
        }
        return;
    }

    if (entry.entry.b9 > cf::CAIActionEntry::AI_ACTION_TYPE_88) {
        return;
    }
    switch (entry.entry.b9) {
    case cf::CAIActionEntry::AI_ACTION_TYPE_0:
    case cf::CAIActionEntry::AI_ACTION_TYPE_1:
        this->dispatchEntry(&entry);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_2:
    case cf::CAIActionEntry::AI_ACTION_TYPE_3:
        this->runArtsAttack(&entry);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_4:
        MapFx_ResolveOwner(findObjectById((int)entry.unk00));
        this->mPlayer->setAnimModeArgs(0x1b, 0, 4, 1);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_5: {
        cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById((int)entry.unk00));
        this->mPlayer->setAnimModeArgs(0x1b, 0, 1, 1);
        CCharVoiceMan_EnqueueCtrlActVoiceA(this->mPlayer, src);
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_6: {
        cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById((int)entry.unk00));
        this->mPlayer->setAnimModeArgs(0x1b, 0, 0, 1);
        CCharVoiceMan_EnqueueCtrlActVoiceB(this->mPlayer, src);
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_7: {
        cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById((int)entry.unk00));
        this->mPlayer->setAnimModeArgs(0x1b, 0, 2, 1);
        CCharVoiceMan_EnqueueCtrlActVoiceC(this->mPlayer, src);
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_8:
        this->mPlayer->dispatchItemLoad(0x80);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_SETUP_TIMER, 0);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_9:
        this->mPlayer->dispatchItemLoad(0xc0);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_PROGRESS_PHASE, entry.entry.b9);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_10:
        this->mPlayer->dispatchItemLoad(0x100);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_ROTATE_POSE, 0);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_11:
        this->mPlayer->dispatchItemLoad(0x140);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_ROTATE_POSE, 5);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_12:
        this->mPlayer->dispatchItemLoad(0x180);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_ROTATE_POSE, 0xa);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_13:
        this->mPlayer->dispatchItemLoad(0x1c0);
        if (this->mPlayer->CBattleState_isStatusActive(0xb) != 0) {
            ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_MOVE_CASE4, 0);
        } else {
            ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_STORE_PARAM, 0);
        }
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_14:
        this->mPlayer->dispatchItemLoad(0x200);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_TEST_AIM_WOBBLE, 0);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_15:
        this->mPlayer->dispatchItemLoad(0x240);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_STEP_MOTION, 0);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_16:
        this->mPlayer->dispatchItemLoad(0x280);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_LOAD_ACTION_SRC, 0);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_17:
        this->mPlayer->dispatchItemLoad(0x2c0);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_CLEAR_STATE, 0);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_18:
        this->mPlayer->dispatchItemLoad(0x300);
        ctrlActSetupActionKind(CtrlActFlags::CTRL_ACT_KIND_DECAY_TIMER, 0);
        break;
    case cf::CAIActionEntry::AI_ACTION_TYPE_19: {
        void* t = MapFx_ResolveOwner(findObjectById((int)entry.unk00));
        if (t != NULL) {
            ((cf::CfObjectActor*)t)->ring.unk4 |= 8;
        }
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_20: {
        cf::CBattleStateEntry req;
        memset(&req, 0, sizeof(req));
        req.unk20 = 60.0f;
        req.unk0C = 0x111;
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->runBattleEvent(this->mPlayer, &req, 0);
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_21: {
        cf::CBattleStateEntry req;
        memset(&req, 0, sizeof(req));
        req.unk20 = 60.0f;
        req.unk0C = 0x112;
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        bm->runBattleEvent(this->mPlayer, &req, 0);
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_22: {
        cf::CArtsSet* base = this->mPlayer->CActorParam_getArtsSet();
        cf::CAttackParam* p = base->getArtsParamByIdx(entry.unk12);
        p->unk80 = p->getArtsGaugeMax();
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_23: {
        if ((this->mPlayer->unk64 & 4) == 0) {
            break;
        }
        cf::CfObjectEne* obj = getEffOwner__(this->mPlayer);
        cf::CPartsChangeMan* o2 = CPartsChange_GetActorTable();
        if (o2->FindActorById(obj->field_0x45c0) != NULL) {
            ((CtrlActChainObj*)o2)->mFieldA0 |= 2;
        }
        break;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_24: {
        if ((this->mPlayer->unk64 & 4) == 0) {
            break;
        }
        void* bm = cf::CBattleManager::getInstance();
        (*(&((cf::CBattleManager*)bm)->mChain)).TryActivateChain(this->mPlayer);
        break;
    }
    default:
        break;
    }
}

// Attack-param gauge-max getter (slot +0x14): scale the base arts power by
// rate. Calls the +0x0C virtual on itself (retail r12 ABI dispatch). The
// (f32)(int) product conversion emits MWCC's 2^52 trick
// (lis 0x4330 / xoris / lfd / fsubs) for the signed int -> float cast.
float cf::CAttackParam::getArtsGaugeMax() {
    int prod = unk6C[4] * (getArtsFlagByte() - 1);
    float fprod = (float)prod;
    return unk30 * (1.0f - (fprod / 100.0f));
}

// Target us-800d3544. Attack-action setup: gate on the player and source
// state words, then fill the player's +0x2A4 action block from the argument
// (attack index, actor id, kind flags 0x54/0x55 select the 0x78 flag bits).
// (gate helper experiments reverted: direct calls reproduce retail's
// stack-slot order)
int cf::CtrlAct::dispatchEntry(cf::CAIActionSlot* entry) {
    // this->mPlayer is re-read at every use site (no cached local) so the
    // compiler reloads it per block like the retail code; the casts only
    // select real virtual dispatch through the cf::CfObjectActor interface.
    cf::CActorParam_UnkStruct1* sub = this->mPlayer->CActorParam_getMoveRecord();
    sub->unk4 = entry->unk00;
    int kind = 0;
    cf::CfObjectActor* p;
    u8 b = entry->entry.b9;
    s16 atkIndex = entry->unk12;
    if (b == cf::CAIActionEntry::AI_ACTION_TYPE_2 ||
        b == cf::CAIActionEntry::AI_ACTION_TYPE_3 || (u8)(b + 0xac) <= 1) {
        kind = b;
    }
    int ok = 1;
    {
        p = this->mPlayer;
        u32 local14;
        if (testActorStatus(p,
                          (u32*)(local14 = *(u32*)p->cf::CActorState::unk4->getStateData(), &local14),
                          9)
            == 0) {
            p = this->mPlayer;
            u32 local10;
            if (testActorStatus(p,
                              (u32*)(local10 = *(u32*)p->cf::CActorState::unk4->getStateData(),
                                     &local10),
                              6)
                == 0) {
                p = this->mPlayer;
                u32 localC;
                if (testActorStatus(p,
                                  (u32*)(localC = *(u32*)p->cf::CActorState::unk4->getStateData(),
                                         &localC),
                                  0x12)
                    == 0) {
                    return 0;
                }
            }
        }
    }
    cf::CfObjectActor* src =
        MapFx_ResolveOwner(findObjectById((int)entry->unk00));
    if (src == NULL) {
        return 0;
    }
    if (src->CActorParam_isBattleLocked() != 0) {
        return 0;
    }
    u32 local8 = *src->cf::CActorState::unk4->getStateData();
    if (testActorStatus(src, &local8, 0x100000) == 0) {
        return 0;
    }
    if (src == this->mPlayer) {
        this->mPlayer->CObjectParam_signalActionEnd(0);
        return 0;
    }
    if (atkIndex >= 0) {
        this->mField4 |= 2;
        cf::CAttackSet* base = this->mPlayer->CActorParam_getArtsSlotIds();
        cf::CAttackParam* atk = base->getAtkParam(atkIndex);
        cf::CActorParam_UnkStruct1* state = this->mPlayer->CActorParam_getMoveRecord();
        state->init();
        state->unk50 = entry->unk18;
        state->unk4 = entry->unk00;
        int atkCount = atk->unk76 + 1;
        this->mField18 = atkCount;
        state->unk48 = atkCount;
        // kind selects extra bits in the 0x78 flag word: base 0x40000200,
        // 0x54 -> |0x42000000, 0x55 -> |0x41000000 (retail constants).
        state->mFlagsArray[1].flags |= 0x40000200;
        if (kind == cf::CAIActionEntry::AI_ACTION_TYPE_84) {
            state->mFlagsArray[1].flags |= 0x42000000;
        } else if (kind == cf::CAIActionEntry::AI_ACTION_TYPE_85) {
            state->mFlagsArray[1].flags |= 0x41000000;
        }
    } else {
        ok = 0;
    }
    return ok == 1;
}

// Target us-800d384c. Attack-action request: gate on the arts-param record,
// the action source and the battle-manager state, then fill the player's
// +0x2A4 action block from the argument (count from the arts-param, kind bits
// into the 0x78 flag word). The block is snapshotted to the stack while the
// arts container and battle state are probed, restored, and the facing
// virtuals run before the block is committed.
int cf::CtrlAct::runArtsAttack(cf::CAIActionSlot* entry) {
    s16 atkIndex = entry->unk12;
    cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById((int)entry->unk00));
    int arts = getArtsSlotByFlatIdx(this->mPlayer->CActorParam_getArtsSet(), atkIndex);
    cf::CAttackParam* atk = this->mPlayer->CActorParam_getArtsSet()->getArtsParamByIdx(atkIndex);
    if (arts == 0) {
        return 0;
    }
    if (src == 0) {
        return 0;
    }
    if (!src->hasActorStatus(0x100000)) {
        return 0;
    }
    if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() != 0) {
        if ((cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj()->field_824 & 0x100000) == 0
            && cf::CBattleManager::getInstance()->mVision.installVisionStateCallback(this->mPlayer) != 0) {
            return 0;
        }
    }
    cf::CActorParam_UnkStruct1* sub = this->mPlayer->CActorParam_getMoveRecord();
    cf::CVisionSub* vs = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (vs != 0 && vs->field_00 == this->mPlayer->field_0x74) {
        // battle target matches: keep the existing block
    } else if ((sub->mFlagsArray[1].flags & 0x08000000) == 0) {
        // fresh state block
        sub->init();
    }
    sub->unk50 = entry->unk18;
    sub->unk4 = entry->unk00;
    if ((this->mPlayer->unk64 & 2) &&
        cf::CAIActionEntry::AI_ACTION_TYPE_5 <= entry->entry.b9 &&
        entry->entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_12) {
        int count = atk->unk76 + 7;
        this->mField18 = count;
        sub->unk48 = count;
        sub->mFlagsArray[1].flags |= 0x40000800;
    } else {
        int count = atk->unk76 + 0x10;
        this->mField18 = count;
        sub->unk48 = count;
        if ((this->mPlayer->unk64 & 4) && (s32)atk->unk42 == 1) {
            sub->mFlagsArray[1].flags |= 0x40000800;
        } else {
            sub->mFlagsArray[1].flags |= 0x40000400;
        }
    }
    // Snapshot the block while probing the arts container and battle state.
    cf::CActorParam_UnkStruct1 snapshot(*sub);
    if (this->mPlayer->CBattleState_isStatusActive(0xeb) != 0) {
        this->mPlayer->CBattleState_clearStatusId(0xeb);
        return 1;
    }
    if (isBattleEventKind3(atk->unk48) != 0) {
        if (this->mPlayer->unk1528 != 0) {
            u8 v = (((cf::CBattleManager*)cf::CBattleManager::getInstance())->mChain.mHead.field_2);
            bool chaining = cf::CHAIN_STATE_LINK_SCAN <= v && v <= cf::CHAIN_STATE_RELINK_18;
            if (!chaining &&
                (this->mPlayer->trailer.entry.flags & 0x1000) == 0) {
                if (this->mPlayer->unk1528 == atk->unk48) {
                    this->mPlayer->CBattleState_clearStatusId(this->mPlayer->unk1528);
                    return 1;
                }
            } else {
                cf::CBattleState& state = *this->mPlayer;
                if (this->mPlayer->unk1528 == 0xea && (s32)atk->unk48 == 0xea) {
                    state.CBattleState_clearStatusId(this->mPlayer->unk1528);
                    return 1;
                }
            }
            this->mPlayer->CBattleState_clearStatusId(this->mPlayer->unk1528);
        }
    }
    *sub = snapshot;
    if (this->vfunc80() == 0) {
        return 0;
    }
    this->vfunc84();
    this->mField4 |= 2;
    return 1;
}

int cf::CtrlAct::handleActKind() {
    // Positive-condition wrap (MWCC_CASES §798): retail lays the guard as
    // beq -> shared tail and the body inline; the early-return form inverts
    // the first branch.
    if (this->mFlags58.mKind != CtrlActFlags::CTRL_ACT_KIND_NONE) {
    // NOTE: retail materializes this mask with lis -> the real value is
    // 0x04000000, not 0x400.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) {
        this->mField14 = 0.0f;
        return 1;
    }
    if (this->mPlayer->CfObject_getMoveSpeedRate()
        == 0.0f) {
        this->mField14 = 0.0f;
        return 1;
    }
    if (this->mPlayer->hasActorStatus(0x1000)) {
        return 0;
    }
    if (this->mPlayer->checkStateFlags(4) != 0) {
        return 0;
    }
    this->mField74 &= 0xEC3F;
    if (this->mField74 & 0x2000) {
        this->mField14 = 0.0f;
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return 0;
    }
    // Kinds 1-7 and 10 run their own handler, 8 clears the state block and 9
    // decays the action timer (resetting on expiry).
    switch (this->mFlags58.mKind) {
    case CtrlActFlags::CTRL_ACT_KIND_SETUP_TIMER:
        setupActTimer();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_PROGRESS_PHASE:
        progressPhase();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_ROTATE_POSE:
        rotateActPose();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_STORE_PARAM:
        ctrlActState4Handler();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_MOVE_CASE4:
        ctrlActHandleCase4Move();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_TEST_AIM_WOBBLE:
        testAimWobble();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_STEP_MOTION:
        stepActMotion();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_LOAD_ACTION_SRC:
        loadActionSrc();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_CLEAR_STATE:
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        break;
    case CtrlActFlags::CTRL_ACT_KIND_DECAY_TIMER: {
        if (!this->mPlayer->hasActorStatus(0x807)) {
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
        } else {
            this->mField74 |= 0x10;
            this->mField7A = 0;
            f32 dt = gmScene->getFrameDelta();
            this->mField54 = this->mField54 + 0.033333335f * dt;
            if (this->mField54 >= 2.0f) {
                memset(&this->mPos30, 0, 0x2c);
                this->mPlayer->requestItemLoad(0x40);
            }
        }
        return 0;
    }
    default:
        break;
    }
    // Common post-dispatch: measure the squared distance from the recorded
    // anchor to the player; when the scaled height probe says the action is
    // close (kinds 4/0xA exempt), clear the state block and give up.
    bool stuck = isStuck();
    this->mPos3C = *this->mPlayer->CfObject_getPosVector();
    if (stuck) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return 0;
    }
    // Facing-clearance gate: 0x3F00 bit 1 picks the height-clearance probe,
    // otherwise the facing-clearance probe; either failure clears the state.
    u32 flags = this->mPlayer->unk64;
    if (flags & 2) {
        if (testHeightGap(0) != 0) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
        }
    } else {
        if (isMoveBlocked() != 0) {
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
        }
    }
    {
        if (!this->mPlayer->hasActorStatus(0x4000)
            && this->mPlayer->CBattleState_isStatusActive(6) == 0
            && this->mPlayer->CBattleState_isStatusActive(0xcd) == 0) {
            // arts container clear
        } else {
            this->mField14 = 0.0f;
        }
    }
    return 1;
}
return 0;
}


// name-guess: heading from the recorded position to the player.
inline f32 cf::CtrlAct::getPlayerHeading() {
    ml::CVec3 d = *this->mPlayer->CfObject_getPosVector() - this->mPos30;
    return nw4r::math::Atan2Rad(d.x, d.z);
}
// name-guess: snapshots the pose the timed action works from.
inline void cf::CtrlAct::startTimedPose(cf::CfObjectActor* src, f32 timer, f32 range) {
    this->mPos30 = *src->CfObject_getPosVector();
    this->mField48 = src->CfObject_getMoveHeadAngle();
    this->mField54 = timer;
    this->mField50 = range;
    ml::CVec3 d = *this->mPlayer->CfObject_getPosVector() - this->mPos30;
    this->mField4C = nw4r::math::Atan2Rad(d.x, d.z);
}
// name-guess: the owner's move rate, or 0 without a move object.
inline f32 cf::CtrlAct::getOwnerMoveRate() {
    if (this->mField28 != 0) {
        return *this->mField28->CfObject_getMoveRateScale();
    }
    return 0.0f;
}
// name-guess: the share of the move rate this action moves at.
inline f32 cf::CtrlAct::getMoveRatio() {
    return this->mField14;
}
// name-guess: whether the player's heading is within `half` of the recorded
// facing turned by `offset`.
inline bool cf::CtrlAct::isPlayerHeadingNear(f32 offset, f32 half) {
    ml::CVec3 d = *this->mPlayer->CfObject_getPosVector() - this->mPos30;
    f32 heading = nw4r::math::Atan2Rad(d.x, d.z);
    f32 facing = this->mField48 + offset;
    while (ml::pi <= facing) facing -= ml::tau;
    while (facing < -ml::pi) facing += ml::tau;
    f32 delta = heading - facing;
    while (ml::pi <= delta) delta -= ml::tau;
    while (delta < -ml::pi) delta += ml::tau;
    if ((-half <= delta && delta <= 0.0f) || (0.0f <= delta && delta <= half)) {
        return true;
    }
    return false;
}
// name-guess: the actor this action is about.
inline cf::CfObjectActor* cf::CtrlAct::getActionSource() {
    cf::CfObjectActor* owner = MapFx_ResolveOwner(findObjectById(this->mPlayer->CObjectParam_getSelfObjectId()));
    if (owner != 0) {
        return owner;
    }
    return 0;
}
// name-guess: whether a unit step along `dir` leads off the ground.
inline bool cf::CtrlAct::isStepUnsafe(const ml::CVec3& dir) {
    ml::CVec3 step = dir * 1.0f;
    ml::CVec3 pos = *this->mPlayer->CfObject_getPosVector() + step;
    if (this->probeTargetReset(&pos, 1) == 0) {
        ml::CVec3 probe = pos + ml::CVec3(0.0f, 1.0f, 0.0f);
        bool missing = true;
        if (ScnRes_VertRayForward_E398(&probe, 0x4a05, 0, 0, -3.0f, ScnRes_slopeCos45) != 0) {
            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                missing = false;
            }
        }
        if (missing) {
            return true;
        }
    }
    return false;
}
// name-guess: whether the player can't be put at `pos`.
inline bool cf::CtrlAct::isSpotUnsafe(ml::CVec3& pos) {
    if (this->checkBlockedProbe() != 0) {
        ml::CVec3 probe = pos + ml::CVec3(0.0f, 1.0f, 0.0f);
        bool missing = true;
        if (ScnRes_VertRayForward_E398(&probe, 0x44a05, 0, 0, -3.0f, ScnRes_slopeCos45) != 0) {
            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                missing = false;
            }
        }
        if (missing) {
            return true;
        }
        if (this->probeTargetReset(&pos, 1) != 0) {
            return false;
        }
        return true;
    }
    return false;
}
// name-guess: whether the owner has hardly moved since the last update.
inline bool cf::CtrlAct::isStuck() {
    bool stuck = false;
    ml::CVec3 d = *this->mPlayer->CfObject_getPosVector() - this->mPos3C;
    f32 moved = d.lenSq();
    f32 limit = 0.009259259f * getOwnerMoveRate() * getMoveRatio();
    limit *= 0.5f;
    limit *= limit;
    u32 kind = this->mFlags58.mKind;
    if (kind != CtrlActFlags::CTRL_ACT_KIND_STORE_PARAM &&
        kind != CtrlActFlags::CTRL_ACT_KIND_MOVE_CASE4 && moved < limit) {
        stuck = true;
    }
    return stuck;
}
void cf::CtrlAct::setupActTimer() {
    if (!this->mPlayer->hasActorStatus(0x807)) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    cf::CfObjectActor* src = getActionSource();
    if (src == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    switch (this->mFlags58.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP: {
        if (this->mPlayer->isKind(2)) {
            this->mField14 = 0.5f;
        } else {
            this->mField14 = 1.0f;
        }
        // 20 to 40 thirtieths of a second, 50 to 100 degrees.
        f32 range;
        f32 t = (f32)(int)ml::math::mtRand(0x65) / 100.0f;
        f32 timer = 20.0f * (1.0f + t) / 30.0f;
        f32 t2 = (f32)(int)ml::math::mtRand(0x65);
        range = (50.0f + 50.0f * t2 / 100.0f) * ml::deg2rad;
        startTimedPose(src, timer, range);
        aimNearestFoe();
        this->mFlags58.mPhase = this->mFlags58.mPhase + 1;
    }
    // fallthrough
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE:
        this->mField54 -= 0.033333335f * gmScene->getFrameDelta();
        if (this->mField54 <= 0.0f) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
        } else {
            testFacingGap(src);
            f32 delta = getPlayerHeading() - this->mField4C;
            if (delta < 0.0f) {
                delta *= -1.0f;
            }
            if (delta > this->mField50) {
                this->mField14 = 0.0f;
                memset(&this->mPos30, 0, 0x2c);
                this->mPlayer->requestItemLoad(0x40);
            }
        }
        break;
    }
}

// Target us-800d481c. Action-phase update: gate on the player state, resolve
// the action source, then run the phase: phase 0 positions the action at the
// source (voice position snapshot, timer from the attack param, aim at the
// source, angle-state latch + phase+1); phase 1 decays the action timer and
// refreshes the facing helper. Timer expiry resets the 0x30 state block.
void cf::CtrlAct::progressPhase() {
    if (!this->mPlayer->hasActorStatus(0x807)) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    cf::CfObjectActor* src = getActionSource();
    if (src == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    switch (this->mFlags58.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP: {
        if (this->mPlayer->isKind(2)) {
            this->mField14 = 0.25f;
        } else {
            this->mField14 = 0.5f;
        }
        f32 speed = 0.2777778f * getOwnerMoveRate() * getMoveRatio();
        f32 timer = (f32)(u32)this->mFlags58.mParam / speed;
        startTimedPose(src, timer, 0.0f);
        this->mFlags58.mAngleState = 3;
        this->mFlags58.mPhase = this->mFlags58.mPhase + 1;
    }
    // fallthrough
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE:
        this->mField54 -= 0.033333335f * gmScene->getFrameDelta();
        if (this->mField54 <= 0.0f) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
        } else {
            testFacingGap(src);
        }
        break;
    }
}

// Target us-800d4ae4. Charge-action placement update: gate on the player
// state, resolve the action source, then phase 0 places the action at a spot
// offset from the source toward the player by the mParam-scaled direction,
// rotated by a mtRand-driven angle, and latches the timer/facing; phase 1
// (only when mParam==0) bails out when the source gets too close to either
// the player or the stored anchor. The common tail walks the action toward
// the player while the timer is live and re-aims via vf26 + ground probe.
void cf::CtrlAct::rotateActPose() {
    if (!this->mPlayer->hasActorStatus(0x807)) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    cf::CfObjectActor* src = getActionSource();
    if (src == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    switch (this->mFlags58.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP: {
        // Goal: mParam units from the source towards the player, turned by up
        // to 10 degrees either way.
        ml::CVec3 dir = *this->mPlayer->CfObject_getPosVector() - *src->CfObject_getPosVector();
        dir.normalizeSub();
        nw4r::math::VEC3Scale(dir, dir, this->mFlags58.mParam);
        f32 rnd = (f32)((int)ml::math::mtRand(0xc9) - 0x64);
        f32 angle = 10.0f * rnd / 100.0f * ml::deg2rad;
        ml::CMat33 rot;
        rot.setRotY(angle);
        dir = rot * dir;
        this->mPos30 = *src->CfObject_getPosVector() + dir;
        ml::CVec3 move = this->mPos30 - *this->mPlayer->CfObject_getPosVector();
        f32 distance = PSVECMag(move);
        if (this->mPlayer->isKind(2)) {
            this->mField14 = 0.5f;
        } else {
            this->mField14 = 1.0f;
        }
        f32 speed = 0.2777778f * getOwnerMoveRate() * getMoveRatio();
        this->mField54 = distance / speed;
        f32 heading = nw4r::math::Atan2Rad(move.x, move.z);
        this->mFlags58.mPhase = this->mFlags58.mPhase + 1;
        this->mFieldC = heading;
        this->mField10 = heading;
    }
    // fallthrough
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE: {
        if (this->mFlags58.mParam == 0) {
            // Stop once the player has reached the source.
            ml::CVec3 toSrc = *src->CfObject_getPosVector() - *this->mPlayer->CfObject_getPosVector();
            f32 distance = PSVECMag(toSrc);
            ml::CVec3 moved = *src->CfObject_getPosVector() - this->mPos3C;
            if (distance < PSVECMag(moved)) {
                f32* extent = this->mPlayer->CActorParam_UnkVirtualFunc75();
                f32 reach = extent[0] + src->mColi.mExtent.x;
                if (distance < 0.9f * reach) {
                    this->mField14 = 0.0f;
                    memset(&this->mPos30, 0, 0x2c);
                    this->mPlayer->requestItemLoad(0x40);
                    return;
                }
            }
        }
        ml::CVec3 dir = this->mPos30 - *this->mPlayer->CfObject_getPosVector();
        dir.normalizeSub();
        this->mField54 -= 0.033333335f * gmScene->getFrameDelta();
        if (this->mField54 <= 0.0f) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            return;
        }
        if (isStepUnsafe(dir)) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            return;
        }
        f32 heading = nw4r::math::Atan2Rad(dir.x, dir.z);
        this->mFieldC = heading;
        this->mField10 = heading;
        break;
    }
    }
}

// Target us-800d531c. Battle-facing action update: when the 0x807 control
// gate passes and a voice source resolves, decay the action timer and, while
// it is live, aim at the resolved source's position through the vf24/vf23
// slots and store the facing angle. Falling out of the timer or failing the
// vf24 probe resets the 0x30 state block.

void cf::CtrlAct::ctrlActState4Handler() {
    ml::CVec3 vec1c;
    ml::CVec3 vec10;
    f32 x8;
    cf::CfObjectActor* player = ((cf::CfObjectActor*)this->mPlayer);
    {
        u32 local = *(player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &local, 0x807) == 0) {
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            return;
        }
    }
    cf::CfObjectActor* t = MapFx_ResolveOwner(findObjectById(((cf::CfObjectActor*)this->mPlayer)->CObjectParam_getSelfObjectId()));
    cf::CfObjectActor* other;
    if (t != 0) {
        other = t;
    } else {
        other = 0;
    }
    if (other == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    f32 dt = gmScene->getFrameDelta();
    this->mField54 -= 0.033333335f * dt;
    if (this->mField54 > 0.0f) {
        CVoicePos* p2 =
            (CVoicePos*)other->CfObject_getPosVector();
        if (this->aimAtTarget(&vec1c, p2) != 0) {
            u8 x8;
            this->computeAimVec(&vec10, &x8, &vec1c, 1, 0);
            f32 az = vec10.z;
            f32 ax = vec10.x;
            f32 ang = nw4r::math::Atan2FIdx(ax, az);
            f32 v = 0.024543693f * ang;
            this->mField14 = 0.5f;
            this->mFieldC = v;
            this->mField10 = v;
            return;
        }
    }
    this->mField14 = 0.0f;
    memset(&this->mPos30, 0, 0x2c);
    this->mPlayer->requestItemLoad(0x40);
}



int cf::CtrlAct::aimAtTarget(ml::CVec3* out, const CVoicePos* pos) { return 0; }

int cf::CtrlAct::computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src, int flag, int gate) { return 0; }

// Target us-800d54dc. Looming-action update (kind 5): gate on the player
// state, resolve the action source, then run the phase: phase 0 positions
// the action at the source (voice position snapshot, fixed timer, aim at
// the source, phase+1); phase 1 decays the timer and, while live, checks
// the heading delta against the source-facing reference offset by the two
// wobble bands (D88 then D8C) - being inside either band ends the action,
// otherwise the shared facing helper re-aims.
void cf::CtrlAct::testAimWobble() {
    if (!this->mPlayer->hasActorStatus(0x807)) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    cf::CfObjectActor* src = getActionSource();
    if (src == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    switch (this->mFlags58.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP:
        // Fixed-duration setup: snapshot the source position/facing, set the
        // timer from the constants, pick the facing direction, then fall into
        // the phase-1 decay.
        {
            if (this->mPlayer->isKind(2)) {
                this->mField14 = 0.5f;
            } else {
                this->mField14 = 1.0f;
            }
            startTimedPose(src, 10.0f, 0.0f);
            snapFacingAng();
            this->mFlags58.mPhase = this->mFlags58.mPhase + 1;
            // fallthrough
        }
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE: {
        f32 dt = gmScene->getFrameDelta();
        this->mField54 -= 0.033333335f * dt;
        if (this->mField54 <= 0.0f) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            break;
        }
        if (isPlayerHeadingNear(90.0f * ml::deg2rad, 20.0f * ml::deg2rad)) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            break;
        }
        if (isPlayerHeadingNear(-90.0f * ml::deg2rad, 20.0f * ml::deg2rad)) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            break;
        }
        testFacingGap(src);
        break;
    }
    default:
        break;
    }
}

void cf::CtrlAct::stepActMotion() {
    if (!this->mPlayer->hasActorStatus(0x807)) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    cf::CfObjectActor* src = getActionSource();
    if (src == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    switch (this->mFlags58.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP:
        // Fixed-duration setup: snapshot the source position/facing, set the
        // timer from the constants, pick the facing direction, then fall into
        // the phase-1 decay.
        {
            if (this->mPlayer->isKind(2)) {
                this->mField14 = 0.5f;
            } else {
                this->mField14 = 1.0f;
            }
            startTimedPose(src, 10.0f, 0.0f);
            snapFacingAng();
            this->mFlags58.mPhase = this->mFlags58.mPhase + 1;
            // fallthrough
        }
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE: {
        f32 dt = gmScene->getFrameDelta();
        this->mField54 -= 0.033333335f * dt;
        if (this->mField54 <= 0.0f) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            break;
        }
        if (isPlayerHeadingNear(180.0f * ml::deg2rad, 30.0f * ml::deg2rad)) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
        } else {
            testFacingGap(src);
        }
        break;
    }
    default:
        break;
    }
}

void cf::CtrlAct::loadActionSrc() {
    if (!this->mPlayer->hasActorStatus(0x807)) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    cf::CfObjectActor* src = getActionSource();
    if (src == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    // The spot right behind the source, clear of both bodies.
    f32 angle = src->CfObject_getMoveHeadAngle();
    ml::CVec3 offset(0.0f, 0.0f, -1.0f);
    ml::CMat33 rot;
    rot.setRotY(angle);
    offset = rot * offset;
    f32* extent = this->mPlayer->CActorParam_UnkVirtualFunc75();
    f32 reach = 0.9f * (extent[0] + src->mColi.mExtent.x);
    nw4r::math::VEC3Scale(offset, offset, reach);
    ml::CVec3 pos = *src->CfObject_getPosVector() + offset;
    if (isSpotUnsafe(pos)) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return;
    }
    this->mPlayer->CfObject_setMoveTargetVec(&pos);
    this->mPlayer->CfObject_setMoveYaw(angle);
    memset(&this->mPos30, 0, 0x2c);
    this->mPlayer->requestItemLoad(0x40);
}

// Target us-800d61d8. Idle-facing update: when the 0x807 control gate is
// clear, reset the 0x30 state block; otherwise decay the action timer and
// re-aim at the current facing target while the timer is live (vf25 probe),
// with the aim/fx state value written from either the success or failure
// path.
void cf::CtrlAct::ctrlActHandleCase4Move() {
    cf::CfObjectActor* player = ((cf::CfObjectActor*)this->mPlayer);
    u32 id = *(player->CActorState::unk4)->getStateData();
    u32 local = id;
    if (testActorStatus(player, &local, 0x807) == 0) {
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
    } else {
        f32 next = this->mField54 - 0.033333335f * gmScene->getFrameDelta();
        this->mField54 = next;
        if (next > 0.0f) {
            ml::CVec3 vec;
            if (this->faceTargetVec(&vec) != 0) {
                f32 az = vec.z;
                f32 ax = vec.x;
                f32 ang = nw4r::math::Atan2FIdx(ax, az);
                f32 v = 0.024543693f * ang;
                this->mField14 = 0.5f;
                this->mFieldC = v;
                this->mField10 = v;
            } else {
                this->mField14 = 0.0f;
            }
        } else {
            memset(&this->mPos30, 0, 0x2c);
            this->mPlayer->requestItemLoad(0x40);
            this->mField14 = 0.0f;
        }
    }
}

int cf::CtrlAct::faceTargetVec(ml::CVec3* out) { return 0; }

void cf::CtrlAct::clearState30() {
    memset(&mPos30, 0, 0x2C);
    mPlayer->requestItemLoad(0x40);
}

u32 cf::CtrlAct::vfunc14() {
    unsigned long v = *(unsigned long*)&mFlags58;
    return !((v >> 15) & 1);
}

// Target us-800d635c. Action setup: clear the 0x30 state block, record the
// action kind + 0x8000 flag, snapshot the player position into 0x3C-0x44
// (y offset by a constant), then apply the kind-specific parameter:
// kind 3 stores the raw parameter, kinds 4/0xA set the timer constant, and
// kind 2 maps the parameter through the 0x28..0x2C ladder.
void cf::CtrlAct::ctrlActSetupActionKind(u32 kindParam, int param2) {
    memset(&this->mPos30, 0, 0x2c);
    this->mFlags58.mKind = kindParam;
    this->mFlags58.mBit15 = 1;
    this->mPos3C.x = this->mPlayer->CfObject_getPosVector()->x;
    this->mPos3C.y = this->mPlayer->CfObject_getPosVector()->y - 999.0f;
    this->mPos3C.z = this->mPlayer->CfObject_getPosVector()->z;
    // Kind dispatch: retail lowers this as two equality-cascade switches
    // over cached register subjects (kind, then param2).
    // Retail lowers both ladders as switch-style compare cascades with the
    // case bodies grouped after the full test sequence.
    switch (this->mFlags58.mKind) {
    case CtrlActFlags::CTRL_ACT_KIND_ROTATE_POSE:
        this->mFlags58.mParam = param2;
        break;
    case CtrlActFlags::CTRL_ACT_KIND_STORE_PARAM:
    case CtrlActFlags::CTRL_ACT_KIND_MOVE_CASE4:
        this->mField54 = 2.0f;
        break;
    case CtrlActFlags::CTRL_ACT_KIND_PROGRESS_PHASE:
        switch (param2) {
        case 0x28:
            this->mFlags58.mParam = 5;
            break;
        case 0x29:
            this->mFlags58.mParam = 0xa;
            break;
        case 0x2a:
            this->mFlags58.mParam = 0xf;
            break;
        case 0x2b:
            this->mFlags58.mParam = 0x14;
            break;
        case 0x2c:
            this->mFlags58.mParam = 0x19;
            break;
        default:
            this->mFlags58.mParam = 5;
            break;
        }
        break;
    default:
        break;
    }
}

void cf::CtrlAct::updateData70() {
    u16 temp = mField74;
    f32 v = 1.0f;  // 1.0f (SDA2 float pool)
    mField78 = 0;
    mField7B = 0;
    mField70 = v;
    mField7A = 0;
    mField79 = 0;
    mField76 = 0;
    mField74 = temp & 0x2000;
}

// Target us-800d6514. Facing picker: when the player's 0x3F00 bit 1 is set,
// scan three enum-list candidates for the actors nearest to the player (via
// the voice positions), aim at the nearer of the first two and latch the turn
// direction into mAngleState (wrapped into (-pi, pi]); otherwise - or with no
// candidates - pick a random turn.
void cf::CtrlAct::aimNearestFoe() {
    if (this->mPlayer->isKind(2)) {
        cf::CfObjectActor* foes[2] = {0, 0};
        f32 distances[2] = {0.0f, 0.0f};
        ml::CVec3 offsets[2];
        u32 masks[3] = {0x10, 0x100000, 0x200000};
        u8 count = 0;
        for (int i = 0; i < 3; i++) {
            cf::CfObjectActor* foe = 0;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(masks[i], 0);
            int id = holder.get()->findFirstCleanObjectId();
            if (id != 0) {
                foe = static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(findObjectById(id)));
            }
            if (foe != 0 && foe != this->mPlayer) {
                foes[count] = foe;
                offsets[count] = *foe->CfObject_getPosVector() - *this->mPlayer->CfObject_getPosVector();
                distances[count] = PSVECMag(offsets[count]);
                count++;
            }
        }
        if (count == 0) {
            if (ml::math::mtRand(2) != 0) {
                this->mFlags58.mAngleState = 0;
            } else {
                this->mFlags58.mAngleState = 1;
            }
            return;
        }
        int nearest = 0;
        if (count == 2 && distances[0] > distances[1]) {
            nearest = 1;
        }
        ml::CVec3 d = this->mPos30 - *this->mPlayer->CfObject_getPosVector();
        f32 heading = nw4r::math::Atan2Rad(d.x, d.z);
        f32 delta = heading - nw4r::math::Atan2Rad(offsets[nearest].x, offsets[nearest].z);
        while (ml::pi <= delta) delta -= ml::tau;
        while (delta < -ml::pi) delta += ml::tau;
        if (delta >= 0.0f) {
            this->mFlags58.mAngleState = 0;
        } else {
            this->mFlags58.mAngleState = 1;
        }
    } else if (ml::math::mtRand(2) != 0) {
        this->mFlags58.mAngleState = 0;
    } else {
        this->mFlags58.mAngleState = 1;
    }
}

// Target us-800d6850. Facing-angle update: derive the facing delta from the
// player position vs the 0x30 position block, then pick the facing-state
// table (kind 6/5) for the 0x48 base angle, wrap both deltas into (-pi, pi]
// and latch the chosen delta's sign into the 0x58 angle-state bits.
static inline f32 absAngle(f32 x) {
    if (x < 0.0f) {
        x *= -1.0f;
    }
    return x;
}
static inline f32 wrapAngle(f32 x) {
    while (ml::pi <= x) x -= ml::tau;
    while (x < -ml::pi) x += ml::tau;
    return x;
}
// Turns to whichever of the two candidate angles is nearer.
void cf::CtrlAct::snapFacingAng() {
    ml::CVec3 d = *this->mPlayer->CfObject_getPosVector() - this->mPos30;
    f32 heading = nw4r::math::Atan2Rad(d.x, d.z);
    u32 kind = this->mFlags58.mKind;
    f32 a, b;
    if (kind == CtrlActFlags::CTRL_ACT_KIND_STEP_MOTION) {
        a = this->mField48 + gCtrlActFacingAnglePair[0];
        b = this->mField48 + gCtrlActFacingAnglePair[1];
    } else if (kind == CtrlActFlags::CTRL_ACT_KIND_TEST_AIM_WOBBLE) {
        a = this->mField48 + gCtrlActFacingAngles[0];
        b = this->mField48 + gCtrlActFacingAngles[1];
    }
    a = wrapAngle(a);
    b = wrapAngle(b);
    a = heading - a;
    a = wrapAngle(a);
    b = heading - b;
    b = wrapAngle(b);
    f32 delta = absAngle(a) < absAngle(b) ? a : b;
    if (delta >= 0.0f) {
        this->mFlags58.mAngleState = 0;
    } else {
        this->mFlags58.mAngleState = 1;
    }
}

int cf::CtrlAct::testFacingGap(cf::CfObjectActor* src) {
    // Facing helper shared by the action handlers. Re-aims the target angle
    // at the action source, wraps the heading into (-pi, pi], latches the
    // heading-band flags into the 0x04 word, then projects a unit circle
    // along the facing and probes the collision height before deciding
    // whether the action state must be cleared (return 0) or kept (1).
    // Retail indexes the facing table with flag-word bits 18-19
    // (rlwinm rX, rX, 10, 28, 29) - the upper half of mParam.
    f32 facingBand = gCtrlActFacingAngles[this->mFlags58.mAngleState];
    ml::CVec3 toSrc = *src->CfObject_getPosVector() - *this->mPlayer->CfObject_getPosVector();
    this->mField10 = nw4r::math::Atan2Rad(toSrc.x, toSrc.z);
    ml::CVec3 toGoal = this->mPos30 - *this->mPlayer->CfObject_getPosVector();
    f32 diffHeadingRad = nw4r::math::Atan2Rad(toGoal.x, toGoal.z);
    f32 relHeadingRad = diffHeadingRad + facingBand;
    while (ml::pi <= relHeadingRad) relHeadingRad -= ml::tau;
    while (relHeadingRad < -ml::pi) relHeadingRad += ml::tau;
    this->mFieldC = relHeadingRad;
    bool behind, ahead, left, right;
    f32 degrees = facingBand * ml::rad2deg;
    right = false;
    if (degrees > 35.0f && degrees < 140.0f) right = true;
    left = false;
    if (degrees < -35.0f && degrees > -140.0f) left = true;
    ahead = false;
    if (degrees >= -35.0f && degrees <= 35.0f) ahead = true;
    behind = false;
    if (degrees >= 140.0f || degrees <= -140.0f) behind = true;
    if (right) {
        this->mField4 |= 0x800;
    } else {
        this->mField4 &= ~0x800;
    }
    if (left) {
        this->mField4 |= 0x400;
    } else {
        this->mField4 &= ~0x400;
    }
    if (ahead) {
        this->mField4 |= 0x2000;
    } else {
        this->mField4 &= ~0x2000;
    }
    if (behind) {
        this->mField4 |= 0x1000;
    } else {
        this->mField4 &= ~0x1000;
    }
    if (right || left) {
        this->mFlags58.mBit13 = 1;
    } else {
        this->mFlags58.mBit13 = 0;
    }
    f32 facing = this->mFieldC;
    this->mFlags58.mBit14 = 1;
    ml::CVec3 dir(0.0f, 0.0f, 1.0f);
    ml::CMat33 rot;
    rot.setRotY(facing);
    dir = rot * dir;
    if (isStepUnsafe(dir)) {
        this->mField14 = 0.0f;
        memset(&this->mPos30, 0, 0x2c);
        this->mPlayer->requestItemLoad(0x40);
        return 0;
    }
    return 1;
}

int cf::CtrlAct::checkBlockedProbe() { return 0; }

int cf::CtrlAct::probeTargetReset(ml::CVec3* out, int flag) { return 0; }

// Target us-800d6fd0. Facing-clearance probe: gate on the player's 0x3374
// bit 15 and a live battle target, project a unit circle along mFieldC at the
// player position, and scan the collision results for the highest point below
// the probe - if the tallest hit leaves a gap wider than the threshold the
// facing is clear (return 0).
int cf::CtrlAct::isMoveBlocked() {
    if ((this->mPlayer->unk3374 & 0x10000) != 0) {
        cf::CActParamAnimGame* target = this->mPlayer->mTarget[0];
        if (target != 0 && target->field4F8 > 0.0f) {
            f32 cos = nw4r::math::CosRad(this->mFieldC);
            f32 sin = nw4r::math::SinRad(this->mFieldC);
            ml::CVec3 pos = *this->mPlayer->CfObject_getPosVector() + ml::CVec3(sin, 0.0f, cos);
            if (ScnRes_VertRayForward_E398(&pos, 0x4a11, 0, 1, 4.0f, ScnRes_slopeCos45) != 0) {
                // Highest walkable entry under the next step.
                int best = -1;
                f32 bestY = -1e+06f;
                for (u32 i = 0; i < (u32)ScnRes_GetEntryCount_E4AC(); i++) {
                    if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(i))->y >= 0.0f &&
                        bestY < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                        bestY = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                        best = i;
                    }
                }
                if (best >= 0 && ScnRes_EntryFlagThunk_E5A4(0x40000, best) != 0) {
                    // Next entry below it: a drop of more than 0.1 doesn't block.
                    f32 low = bestY - 100.0f;
                    for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
                        if (best != i && bestY > ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y &&
                            low < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                            low = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                        }
                    }
                    if (bestY - low > 0.1f) {
                        return 0;
                    }
                }
            }
        }
    } else {
        return 0;
    }
    this->mField14 = 0.0f;
    return 1;
}

// Target us-800d7208. Height-clearance check for the facing direction:
// probe a unit circle along mFieldC at the player position, find the highest
// collision hit; depending on its height vs the player, gate on 0x40000/0x20000
// flags and the target's 0x4EC bit 8, and latch the result into mField74.
int cf::CtrlAct::testHeightGap(int flag) {
    this->mField74 &= 0xfff1;
    cf::CActParamAnimGame* target = this->mPlayer->mTarget[0];
    if (target != 0) {
        f32 cos = nw4r::math::CosRad(this->mFieldC);
        f32 y;
        f32 z;
        z = this->mPlayer->CfObject_getPosVector()->z + 0.8f * cos;
        y = this->mPlayer->CfObject_getPosVector()->y + 2.0f;
        f32 sin = nw4r::math::SinRad(this->mFieldC);
        ml::CVec3 local(this->mPlayer->CfObject_getPosVector()->x + 0.8f * sin, y, z);
        if (ScnRes_VertRayForward_E398(&local, 0x4a05, 0, 1, -13.0f,
                          ScnRes_slopeCos45) != 0) {
            f32 bestY = -1e+06f;
            int best = -1;
            // Retail scans with an unsigned counter here.
            for (u32 i = 0; i < (u32)ScnRes_GetEntryCount_E4AC(); i++) {
                if (bestY < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                    bestY = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    best = i;
                }
            }
            if (best >= 0) {
                if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(best))->y < 0.0f) {
                    f32 py = this->mPlayer->CfObject_getPosVector()->y;
                    if (bestY <= py) {
                        return 1;
                    }
                }
                this->mField74 |= 2;
                if (ScnRes_EntryFlagThunk_E5A4(0x40000, best) != 0) {
                    f32 low = bestY - 100.0f;
                    for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
                        if (best != i && bestY > ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y
                            && low < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                            low = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                        }
                    }
                    if (bestY - low > target->field508) {
                        this->mField74 |= 8;
                        return 1;
                    }
                }
            }
            if (ScnRes_EntryFlagThunk_E5A4(0x20000, best) != 0) {
                if ((target->field4EC & 0x100) == 0) {
                    this->mField74 |= 4;
                    return 1;
                }
            }
        } else {
            return 1;
        }
    }
    return 0;
}

// (stub removed: real tickTargetAct defined below)

// Target us-800d74c0. Voice/battle-target action: when the caller flag is
// set the action state is cleared; otherwise the 0x40/0x180 control bits run
// the probe-countdown and distance checks, the 0x200 bit runs the two-step
// facing loop (segment probe + vf26 walk), and the 0x40-clear branch
// resolves the facing from the player's base-facing angle. The common tail
// decrements the mParam countdown or re-aims through vf23.
void cf::CtrlAct::tickTargetAct(ml::CVec3* pos, cf::CfObjectActor* src, int flag) {
    ml::CVec3* target = pos;
    u16 level;
    bool missed;
    bool blocked;
    if (flag != 0) {
        this->mField74 &= 0xf83f;
        this->mField7B = 0;
    } else if (this->mField74 & 0x40) {
        // Heading for a detour point.
        target = &this->mPos60;
        if (this->mField74 & 0x180) {
            this->mField7B++;
            if (this->mField7B >= 30 && (this->mField7B & 0xf) == 15) {
                if (sEneColiProbe->sweepSegNodes(&this->mPlayer->mColi, &(this->mPos60 + ml::CVec3(0.0f, 0.5f, 0.0f)), 0, 0) != 0) {
                    this->mField7B = 120;
                }
            }
            if (this->mField7B >= 120) {
                this->mField74 &= 0xfc3f;
                this->mField7B = 0;
            } else {
                ml::CVec3 d;
                nw4r::math::VEC3Sub(d, *this->mPlayer->CfObject_getPosVector(), this->mPos60);
                if (this->mField74 & 0x80) {
                    if (d.x * d.x + d.z * d.z <= 2.25f) {
                        this->mField7B = 0;
                        this->mField74 |= 0x200;
                        this->mField74 &= ~0x80;
                    }
                } else {
                    if (d.x * d.x + d.z * d.z <= 2.25f) {
                        this->mField7B = 0;
                        this->mField74 &= 0xfc3f;
                    }
                }
            }
        }
        if (this->mField74 & 0x200) {
            // Try a second point to either side of the first.
            level = src->mColi.mLevel;
            src->mColi.mLevel = 1;
            missed = true;
            for (int i = 0; i < 2; i++) {
                f32 side = (i & 1) ? 1.0f : -1.0f;
                f32 angle = side * (0.5f * ml::quarterpi * (this->mField7B & 1) + ml::quarterpi) + this->mField6C;
                ml::CVec3 dir(nw4r::math::SinRad(angle), 0.0f, nw4r::math::CosRad(angle));
                ml::CVec3 from(this->mPlayer->CfObject_getPosVector()->x, 1.0f + this->mPlayer->CfObject_getPosVector()->y,
                               this->mPlayer->CfObject_getPosVector()->z);
                ml::CVec3 to = from + dir * 5.0f;
                if (sEneColiProbe->walkSegment(&this->mPlayer->mColi, &from, &to, 0, 0, 0) == 0 &&
                    this->probeTargetReset(&to, 1) != 0) {
                    this->mField74 &= ~0x200;
                    this->mField74 |= 0x100;
                    this->mField7B = 0;
                    this->mPos60 = to;
                    missed = false;
                    break;
                }
            }
            src->mColi.mLevel = level;
            if (missed) {
                this->mField7B++;
                if (this->mField7B >= 2) {
                    this->mField7B = 0;
                    this->mField74 &= 0xfc3f;
                }
                ml::CVec3 d;
                nw4r::math::VEC3Sub(d, *this->mPlayer->CfObject_getPosVector(), this->mPos60);
                if (d.x * d.x + d.z * d.z <= 0.25f) {
                    target = pos;
                }
            }
        }
    } else {
        // Not on a detour: look ahead for something in the way.
        level = src->mColi.mLevel;
        src->mColi.mLevel = 1;
        ml::CVec3 dir(nw4r::math::SinRad(this->mPlayer->CfObject_getMoveHeadAngle()), 0.0f,
                      nw4r::math::CosRad(this->mPlayer->CfObject_getMoveHeadAngle()));
        ml::CVec3 from(this->mPlayer->CfObject_getPosVector()->x, 1.0f + this->mPlayer->CfObject_getPosVector()->y,
                       this->mPlayer->CfObject_getPosVector()->z);
        blocked = false;
        if (sEneColiProbe->walkSegment(&this->mPlayer->mColi, &from, &(from + dir * 2.0f), 0, 0, 0) != 0) {
            blocked = true;
        } else {
            f32 length = (this->mField74 & 0x400) ? 1.2f : 1.6f;
            from.y += 0.5f;
            if (sEneColiProbe->walkQuery(&this->mPlayer->mColi, &(from + dir * length), 0, 0, 0, 0.5f) != 0) {
                blocked = true;
            } else if (this->mField74 & 0x400) {
                this->mField74 &= ~0x400;
            } else {
                this->mField74 |= 0x400;
            }
        }
        if (blocked) {
            if (this->mField7B++ >= 30) {
                this->mField7B = 0;
                this->mField6C = this->mPlayer->CfObject_getMoveHeadAngle();
                f32 angle = this->mField6C + ml::pi;
                ml::CVec3 back(nw4r::math::SinRad(angle), 0.0f, nw4r::math::CosRad(angle));
                this->mPos60 = *this->mPlayer->CfObject_getPosVector() + back * 3.0f;
                if (this->probeTargetReset(&this->mPos60, 1) != 0) {
                    this->mField74 |= 0xc0;
                    target = &this->mPos60;
                }
            }
        } else {
            this->mField7B = 0;
        }
        src->mColi.mLevel = level;
    }
    if (this->mField74 & 0x1000) {
        // Waiting next to the target.
        this->mField14 = 0.0f;
        if ((int)this->mFlags58.mWait - 1 <= 0) {
            this->mField74 &= ~0x1000;
        } else {
            this->mFlags58.mWait--;
        }
        return;
    }
    ml::CVec3 aim;
    u8 near;
    if (this->computeAimVec(&aim, &near, target, 1, 0) != 0) {
        f32 heading = nw4r::math::Atan2Rad(aim.x, aim.z);
        this->mFieldC = heading;
        if (testHeightGap(0) != 0) {
            if (this->mField74 & 8) {
                this->mFieldC = heading;
                this->mField14 = 0.0f;
                this->mField79 = 0;
            } else if (!(this->mField74 & 2)) {
                if ((s8)this->mField79++ >= 40) {
                    this->mField79 = 45;
                    this->mFieldC = heading;
                    this->mField14 = 0.0f;
                }
            }
        } else {
            this->mField79 = 0;
        }
        if (near != 0) {
            if (this->mField14) {
            f32 dx = pos->x - this->mPlayer->CfObject_getPosVector()->x;
            f32 dz = pos->z - this->mPlayer->CfObject_getPosVector()->z;
            if (dx * dx + dz * dz <= 2.0f * this->mPlayer->mColi.mExtent.x) {
                this->mFlags58.mWait = 60;
                this->mField74 |= 0x1000;
                this->mField14 = 0.0f;
            }
        }
        }
        this->mField10 = this->mFieldC;
    } else {
        this->mField79 = 0;
        f32 heading = nw4r::math::Atan2Rad(aim.x, aim.z);
        this->mFieldC = heading;
        if (testHeightGap(0) != 0) {
            this->mFieldC = heading;
            this->mField14 = 0.0f;
        }
        if (this->mField14) {
            f32 dx = pos->x - this->mPlayer->CfObject_getPosVector()->x;
            f32 dz = pos->z - this->mPlayer->CfObject_getPosVector()->z;
            if (dx * dx + dz * dz <= 2.0f * this->mPlayer->mColi.mExtent.x) {
                this->mFlags58.mWait = 60;
                this->mField74 |= 0x1000;
                this->mField14 = 0.0f;
            }
        }
        this->mField10 = this->mFieldC;
    }
}

// name-guess: whether the scene blocks the segment. Retail builds the end points
// as temporaries bound to reference parameters.
static inline int isSegmentBlocked(const ml::CVec3& from, const ml::CVec3& to, u32 mask) {
    return ScnRes_SegQueryForward_E348(&from, &to, mask, 0, 0);
}

void cf::CtrlAct::scanPlayerTgt(ml::CVec3* pos) {
    bool probing = false;
    ml::CVec3 aim;
    u8 aimFlag;
    if ((this->mPlayer->unk3374 & 0x100) != 0) {
        // Every 120 updates, look for a wall between the player and the target.
        probing = true;
        if ((s8)this->mField78-- <= 0) {
            this->mField78 = 120;
            if (isSegmentBlocked(*this->mPlayer->CfObject_getPosVector() + ml::CVec3(0.0f, 1.5f, 0.0f),
                                 *pos + ml::CVec3(0.0f, 1.5f, 0.0f), 0x44a11) != 0) {
                this->mField74 &= ~1;
            } else {
                this->mField74 |= 1;
            }
        }
    }
    if (this->mField74 & 1) {
        this->mField74 &= ~0x20;
        this->computeAimVec(&aim, &aimFlag, pos, 1, 1);
    } else if (this->computeAimVec(&aim, &aimFlag, pos, 1, 0) == 0) {
        this->mField74 |= 0x20;
        if (!probing) {
            f32 cos = nw4r::math::CosRad(this->mFieldC);
            f32 y;
            f32 z;
            z = this->mPlayer->CfObject_getPosVector()->z + 0.5f * cos;
            y = this->mPlayer->CfObject_getPosVector()->y + 2.0f;
            f32 sin = nw4r::math::SinRad(this->mFieldC);
            ml::CVec3 ahead(this->mPlayer->CfObject_getPosVector()->x + 0.5f * sin, y, z);
            if (ScnRes_VertRayForward_E398(&ahead, 0x4a11, 0, 0, -13.0f, ScnRes_slopeCos45) == 0) {
                this->mField14 = 0.0f;
            } else if (this->mField74 & 0x800) {
                this->mField14 = 0.0f;
                if (this->mPlayer->mTarget[0] != 0 && !(this->mPlayer->mTarget[0]->field4EC & 0x80000000)) {
                    this->mField7B += 1;
                } else {
                    this->mField7B += 2;
                }
                if (this->mField7B >= 60) {
                    this->mField7B = 0;
                    this->mField74 &= ~0x800;
                }
            } else {
                if (this->mPlayer->mTarget[0] != 0 && (this->mPlayer->mTarget[0]->field4EC & 0x80000000)) {
                    this->mField7B += 1;
                    if (this->mField7B >= 15) {
                        this->mField7B = 0;
                        this->mField74 |= 0x800;
                    }
                } else {
                    this->mField7B = 0;
                }
            }
        }
        f32 dx = pos->x - this->mPlayer->CfObject_getPosVector()->x;
        f32 dz = pos->z - this->mPlayer->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= this->mPlayer->mColi.mExtent.x * this->mPlayer->mColi.mExtent.x) {
            this->mField14 = 0.0f;
        }
    } else {
        this->mField74 &= ~0x820;
        this->mField7B = 0;
    }
    turnTowards(aim);
}


