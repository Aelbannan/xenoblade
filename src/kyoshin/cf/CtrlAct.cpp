// Auto-scaffolded catalog TU for kyoshin/cf/CtrlAct
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/object/CfObjectMoveApi.hpp"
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
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cf/CArtsSet.hpp"  // real cf::CAttackParam (vptr at +0x84; slot +0x0C/+0x14)
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// name-guess: retail lbl_eu_80573A20 (.bss, 0x10-byte f32[4]); written by
// sinit_800D79B4 and indexed by the action parameter word as facing angles.
f32 gCtrlActFacingAngles[4];

// name-guess: retail lbl_eu_80663EF8 (.sbss, 0x8-byte f32[2]); written by
// sinit_800D79B4 and selected by action kinds 5/6 as facing angles.
f32 gCtrlActFacingAnglePair[2];

// Retail getArtsGaugeMax__Q22cf12CAttackParamFv lives in this
// TU's absorbed split (CtrlAct.s @ 800D34CC), so its out-of-line definition
// stays here and dispatches through the real base virtuals.

// Target us-800d1bc4. CActInput/CtrlBase clear the input state and resolve
// the owner's move object (func_800BBC0C); CtrlAct zeroes the 0x2C position
// block, resolves the player via MapFx_ResolveOwner and clears the tail.
cf::CtrlAct::CtrlAct(void* owner) : CtrlBase(owner) {
    memset(&mPos30, 0, 0x2c);
    mPlayer = (CtrlActPlayerView*)MapFx_ResolveOwner(owner);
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
void cf::CtrlAct::updateActMain() {
    // Long-lived locals declared first so MWCC's saved-register coloring
    // matches retail: src->r31, r30->r30, r29->r29, this->r28 (param),
    // player-cache->r27. The gate flag below stays volatile (r0).
    CtrlActSrc* src;
    int srcFlag;
    int stuckFlag;
    // Battle-state gate: when the battle-manager range byte is outside
    // [1, 0x18], the action is only kept alive while the voice-owner height
    // probe reads exactly 0 (otherwise the source resolution below runs).
    {
        u8 rangeByte =
            (((cf::CBattleManager*)cf::CBattleManager::getInstance())->mChain.mHead.field_2);
        if ((1 <= rangeByte && rangeByte <= 0x18) == 0) {
            if (((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveSpeedRate() ==
                0.0f) {
                this->mField14 = 0.0f;
                return;
            }
        }
    }
    // Action-source resolution: the 0x10 control bit plus the player's
    // 0x3388 bit 4 latch make the source the player itself (r30=0), else the
    // source is resolved from the voice-owner handle and the latch cleared.
    // Retail initializes the flag register here (li r30,1 before the test).
    srcFlag = 1;
    if (this->mField74 & 0x10) {
        this->mField7A++;
        if ((this->mPlayer->mField3388 & 0x10) && (u8)this->mField7A <= 0x1e) {
            void* p = cf::CfGameManager::getPlayer(0);
            if (p != 0) {
                p = (u8*)p - 0x3E9C;
            }
            src = (CtrlActSrc*)p;
            srcFlag = 0;
        } else {
            src = (CtrlActSrc*)MapFx_ResolveOwner(
                findObjectById(((cf::CfObjectActor*)this->mPlayer)->CObjectParam_getSelfObjectId()));
            this->mField7A = 0;
            this->mField74 &= ~0x10;
        }
    } else {
        src = (CtrlActSrc*)MapFx_ResolveOwner(
            findObjectById(((cf::CfObjectActor*)this->mPlayer)->CObjectParam_getSelfObjectId()));
    }
    if (src == 0) {
        return;
    }
    stuckFlag = 0;
    // Probe the player state words; any failure latches r29 (the "stuck"
    // flag that clears the state value at the end). Retail re-caches the
    // player pointer into r27 at each testActorStatus probe site (lwz r27,
    // 0x5c(r28)) and uses a fresh this->mPlayer for the arts probes.
    {
        cf::CfObjectActor* player = ((cf::CfObjectActor*)this->mPlayer);
        u32 local18 = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &local18, 0x4000) != 0) {
            stuckFlag = 1;
        } else {
            cf::CfObjectActor* player2 = ((cf::CfObjectActor*)this->mPlayer);
            u32 local14 = *(u32*)((cf::CObjectState*)player2->CActorState::unk4)->getStateData();
            if (testActorStatus(player2, &local14, 0xa) != 0) {
                stuckFlag = 1;
            } else if (((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(6) != 0) {
                stuckFlag = 1;
            } else if (((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(0xcd) != 0) {
                stuckFlag = 1;
            }
        }
    }
    if (((cf::CfObjectActor*)this->mPlayer)->CActorParam_isBattleLocked() == 0
        && ((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveFactor() !=
               0.0f) {
        // Height picker: scan the battle list for the lowest probe height,
        // falling back to the player's own height probes; the source radius
        // is added on later. Declaration order steers the FPR colors to
        // match retail: radius->f31, height->f30, pf temp->f29, mag->f28,
        // margin->f27.
        f32 f31 = src->mField44D8;
        f32 f30 = 999.0f;
        f32 pf;
        f32 f27;
        if (srcFlag != 0) {
            if (this->mPlayer->mField3594 != 0) {
                // Retail reuses the source-flag register (r30) as the battle
                // list loop counter, so both roles share one variable here.
                for (srcFlag = 0; srcFlag < this->mPlayer->mField3594; srcFlag++) {
                    CtrlActBattleEntry* e =
                        (CtrlActBattleEntry*)((u8*)this->mPlayer->mField358C +
                            ((this->mPlayer->mField3590 + srcFlag) %
                             this->mPlayer->mField3598) *
                                0x20);
                    if (e->mField18 != 0) {
                        if (e->mFieldD == 3) {
                            float* h = this->mPlayer->table->method1C0(this->mPlayer);
                            if (f30 > h[0]) {
                                f30 = this->mPlayer->table->method1C0(this->mPlayer)[0];
                            }
                        } else {
                            f32 h =
                                ((CtrlActBattleEntryObj*)e->mField18)->mField60;
                            if (f30 > h) {
                                f30 = h;
                            }
                        }
                    } else {
                        u8 kind = e->mFieldD;
                        if ((u8)(kind + 0xcb) <= 2 || kind == 0x3b) {
                            f32 h = CfCmd_GetThreshold();
                            if (f30 > h) {
                                f30 = CfCmd_GetThreshold();
                            }
                        }
                    }
                }
            } else {
                float* v = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_UnkVirtualFunc79();
                if (v[0] != 0.0f) {
                    f30 = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_UnkVirtualFunc79()[0];
                } else {
                    f30 = this->mPlayer->table->method1C0(this->mPlayer)[0];
                }
            }
            if (f30 == 999.0f) {
                float* v = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_UnkVirtualFunc79();
                if (v[0] != 0.0f) {
                    f30 = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_UnkVirtualFunc79()[0];
                } else {
                    f30 = this->mPlayer->table->method1C0(this->mPlayer)[0];
                }
            }
            if (f30 < 0.0f) {
                f30 = this->mPlayer->table->method1C0(this->mPlayer)[0];
            }
        } else {
            void* p = cf::CfGameManager::getPlayer(1);
            if (p != 0) {
                p = (u8*)p - 0x3E9C;
            }
            if (p == (void*)this->mPlayer) {
                f30 = 2.0f;
            } else {
                f30 = 3.5f;
            }
        }
        // Anchor position: the 0x12C slot returns a position block when
        // present, else the player position; the y is then pulled toward the
        // player by the D0C blend so the facing math uses the offset origin.
        // pos40 holds the raw anchor, pos58 the blended copy (retail keeps
        // two stack slots at sp+0x40 and sp+0x58 with a copy between).
        ml::CVec3 pos40;
        ml::CVec3 pos58;
        CtrlActPosBlock* res =
            (CtrlActPosBlock*)((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosSample(0x64);
        if (res != 0) {
            pos40.x = res->mFieldC;
            pos40.y = res->mField1C;
            pos40.z = res->mField2C;
        } else {
            pos40 = *((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector();
        }
        pos58 = pos40;
        {
            ml::CVec3* p = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector();
            f32 dy = pos58.y - p->y;
            pos58.y = pos58.y - dy * 0.5f;
        }
        f32 f28 = pos58.y - ((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector()->y;
        if (f28 != 0.0f) {
            f32 mag2 = f28 * f28 + f30 * f30;
            f30 = nw4r::math::FSqrt(mag2);
        }
        // Distance from the (blended) anchor to the source; f27 is the
        // clearance margin = mag - scale * (height + radius).
        // Component-wise (no operator- temp): retail inlines the pair
        // subtract with psq_l/ps_sub, so no hidden return-slot local.
        ml::CVec3* spos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
        ml::CVec3 diff;
        diff.x = spos->x - pos58.x;
        diff.y = spos->y - pos58.y;
        diff.z = spos->z - pos58.z;
        ml::CVec3 magVec = diff;   // retail materializes a second slot
        f28 = PSVECMag((const Vec*)&magVec);   // f28 reused (retail fmr f28)
        if (this->mField74 & 0x8000) {
            s16 v = this->mField76;
            f27 = f28 - 0.7f * (f30 + f31);   // fnmsubs first
            this->mField76 = v - 1;
            if (v <= 0) {
                this->mField74 &= ~0x8000;
                this->mField76 = 0;
            }
            srcFlag = 0;
        } else {
            f27 = f28 - 0.9f * (f30 + f31);
        }
        // Battle-manager range gate again: while in range and the chain
        // start gate is open, f27 comes from the chain helper; then the
        // positive-f27 branch positions the action.
        {
            u8 rangeByte2 =
                (((cf::CBattleManager*)cf::CBattleManager::getInstance())->mChain.mHead.field_2);
            if ((1 <= rangeByte2 && rangeByte2 <= 0x18) != 0
                && 3.0f > f28) {
                int r = CChain_ValidateTarget(
                    &((cf::CBattleManager*)cf::CBattleManager::getInstance())->mChain,
                    this->mPlayer);
                // Retail lowers this via cntlzw/srwi: nonzero result picks
                // D1C, zero keeps CF8.
                f27 = (r != 0) ? 9999.0f : 0.0f;
            }
        }
        if (f27 <= 0.0f) {
            this->mField76 = 0x1e;
            this->mField74 &= ~0x8000;
            this->mField14 = 0.0f;
        } else {
            u32 local10 = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
            if (testActorStatus(this->mPlayer, &local10, 0x1000) != 0) {
                this->mField14 = 0.0f;
            } else {
                void* ppos = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector();
                if (ColiQuerySpecDispatch((u8*)src + 0x44A8, ppos, 0, 1) != 0) {
                    this->mField14 = 0.0f;
                } else {
                    if (f27 < 0.1f) {
                        f27 = 0.1f;
                    }
                    if (f27 > 1.0f) {
                        f27 = 1.0f;
                    }
                    if (((u32)__cntlzw(
                             (u32)__cntlzw(this->mPlayer->mField3F00 & 2) >>
                             5) >> 5) !=
                        0) {
                        this->mField14 = 0.81f * f27;
                    } else {
                        // mFlags58 bit 14/13 ladder: scale the player's
                        // height probe by the voice-owner 0x138 height and
                        // clamp, or blend the facing value into mField70.
                        if (this->mFlags58.mBit14) {
                            pf = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_getScale();
                            float* hv =
                                (float*)((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveRateScale();
                            f32 f1;
                            if (this->mFlags58.mBit13) {
                                f1 = 12.0f / hv[0] * pf;
                            } else {
                                f1 = 18.0f / hv[0] * pf;
                            }
                            if (f1 < 0.1) {
                                f1 = 0.1f;
                            }
                            this->mField14 = f1;
                            this->mField70 = f1;
                        } else {
                            // .L_800D2480: playerF0 is held in pf (f29)
                            // across the method138 call (retail fmr f29, f1).
                            pf = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_getScale();
                            float* hv2 =
                                (float*)((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveRateScale();
                            f32 f1 = hv2[0] * pf;
                            if (f1 >= 34.0f) {
                                this->mField70 = f27;
                                this->mField14 = f27;
                            } else {
                                f32 sum = 10.0f + f30 + f31;
                                if (f28 < sum) {
                                    f30 =
                                        ((cf::CfObjectActor*)this->mPlayer)->CActorParam_getScale();
                                    float* hv3 =
                                        (float*)((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveRateScale();
                                    f32 f1b = 34.0f / hv3[0] * f30;
                                    if (f1b < 0.1) {
                                        f1b = 0.1f;
                                    }
                                    f32 m70 = this->mField70;
                                    f27 = 0.1f * (f1b - m70) + m70;
                                    this->mField70 = f27;
                                }
                                this->mField70 = f27;
                                this->mField14 = f27;
                            }
                        }
                    }
                    // .L_800D253C: restart the 0x8000 countdown.
                    if (srcFlag != 0) {
                        this->mField76 = 0x1e;
                        this->mField74 |= 0x8000;
                    }
                }
            }
        }
    }
    // .L_800D2580: bit 13 clear forces the state value to 0.
    if (this->mField74 & 0x2000) {
        this->mField14 = 0.0f;
    }
    if ((this->mPlayer->mField3374 & 0x800) == 0) {
        int doAim = 0;
        if (((cf::CfObjectActor*)this->mPlayer)->checkStateFlags(4) == 0) {
            u32 localC = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
            if (testActorStatus(this->mPlayer, &localC, 0x806) == 0) {
                if (this->mField14 != 0.0f) {
                    doAim = 1;
                }
            }
        }
        if (doAim != 0) {
            if (this->mPlayer->mField3F00 & 2) {
                ml::CVec3* p = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
                tickTargetAct(this, (ml::CVec3*)p, src, stuckFlag);
            } else {
                ml::CVec3* p = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
                scanPlayerTgt(this, (ml::CVec3*)p);
            }
        } else {
            u32 local8 = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
            if (testActorStatus(this->mPlayer, &local8, 0x1f) == 0) {
                if (((cf::CfObjectActor*)this->mPlayer)->checkStateFlags(0x800) == 0) {
                    ml::CVec3* pp = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector();
                    ml::CVec3* sp = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
                    ml::CVec3 diff2;
                    nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff2,
                                        (const nw4r::math::VEC3*)sp,
                                        (const nw4r::math::VEC3*)pp);
                    ml::CVec3 d2 = diff2;
                    f32 ang = nw4r::math::Atan2FIdx(d2.x, d2.z);
                    this->mFieldC = 0.024543693f * ang;
                    ((cf::CfObjectActor*)this->mPlayer)->CfObject_setMoveHeadAngle(this->mFieldC);
                }
            }
        }
    }
    // .L_800D274C: decay the state value by the player's 0x23C scale; the
    // r29 "stuck" flag zeroes it, otherwise the 0x3F00 bit 2 path re-probes.
    {
        f32 cur = this->mField14;
        f32 scaled = cur * ((cf::CfObjectActor*)this->mPlayer)->CActorParam_UnkVirtualFunc106();
        this->mField14 = scaled;
        if (stuckFlag != 0) {
            this->mField14 = 0.0f;
        } else if (scaled != 0.0f) {
            if (this->mPlayer->mField3F00 & 4) {
                isMoveBlocked(this);
            }
        }
    }
}

// Target us-800d27e4. Player-facing action dispatch: gate on the voice-owner
// state (v01) and the 0x1000 control word; when both pass, resolve the
// action source from the voice handle, forward it to the voice-owner slot
// 0x1AC, and re-aim the owner at the resolved source unless the battle
// target is in a reserved state-page range (0x21..0x2A). The second
// 0x1000 gate then marks the owner with v02(1) + dispatchItemLoad.
void cf::CtrlAct::aimVoiceOwner() {
    // Initialized here so the interference range starts before the gate
    // blocks; the dead store itself is removed by the optimizer.
    CtrlActSrc* src = NULL;
    if (((cf::CfObjectActor*)this->mPlayer)->checkStateFlags(1) == 0) {
        return;
    }
    {
        cf::CfObjectActor* player = ((cf::CfObjectActor*)this->mPlayer);
        u32 localC = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &localC, 0x1000) != 0) {
            return;
        }
    }
    src = (CtrlActSrc*)findObjectById(
        ((cf::CfObjectActor*)this->mPlayer)->CObjectParam_getSelfObjectId());
    if (src != NULL) {
        // Normalize the handle: if it points at our own +0x3E9C owner
        // region, pass NULL. Retail emits a copy plus guarded de-bias,
        // then a re-bias null check; MWCC shapes this ternary closest.
        void* arg = (src != NULL) ? (void*)((u8*)src - 0x3E9C) : (void*)src;
        if (arg != NULL) {
            arg = (u8*)arg + 0x3E9C;
        }
        ((cf::CfObjectActor*)this->mPlayer)->CfObjectModel_bindModelTo((cf::CfObject*)arg, "JUhead");
        if (this->mPlayer->mField3F60 != 0) {
            int page = getAnimModelId(this->mPlayer->mField3F60);
            if (page < 0x21 || page > 0x2a) {
                ml::CVec3* p1 = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector();
                CVoicePos* p2 = (CVoicePos*)((cf::CfObjectMove*)src)->CfObject_getPosVector();
                ml::CVec3 diff;
                nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                                    (const nw4r::math::VEC3*)p2,
                                    (const nw4r::math::VEC3*)p1);
                ml::CVec3 d = diff;
                f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
                ((cf::CfObjectActor*)this->mPlayer)->CfObject_setMoveHeadAngle(0.024543693f * ang);
                CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 3, 0, -1, 1);
            }
        }
    }
    {
        cf::CfObjectActor* player = ((cf::CfObjectActor*)this->mPlayer);
        u32 local8 = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &local8, 0x1000) != 0) {
            return;
        }
    }
    ((cf::CfObjectActor*)this->mPlayer)->setStateBitFlag(1);
    dispatchItemLoad(this->mPlayer, 1);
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
    if (((cf::CfObjectActor*)this->mPlayer)->CActorParam_isBattleLocked() != 0) {
        return;
    }
    if (this->mPlayer->mField3374 & 0x2000) {
        return;
    }

    if (((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(0xf) == 0 &&
        ((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(9) == 0) {
        u32 cmd805 = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
        if (testActorStatus(this->mPlayer, &cmd805, 0x805) == 0) {
            f32 h = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveSpeedRate();
            if (h != 0.0f) {
                if (Scn_GetFrameDelta(gmScene) != 0.0f) {
                    f32 scale = Scn_GetFrameDelta(gmScene);
                    f32 h2 = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveSpeedRate();
                    aiActionUpdateEntriesDelta(&this->mPlayer->mField3380,
                                  h2 * scale / 30.0f);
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
        cf::CfObjectActor* p = ((cf::CfObjectActor*)this->mPlayer);
        u32 gate9 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
        if (testActorStatus(p, &gate9, 9) == 0) {
            u32 gateA = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
            if (testActorStatus(p, &gateA, 0xa) == 0) {
                u32 gateB = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
                if (testActorStatus(p, &gateB, 0xb) == 0) {
                    u32 gate6 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
                    if (testActorStatus(p, &gate6, 6) == 0) {
                        u32 gate806 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
                        if (testActorStatus(p, &gate806, 0x806) == 0) {
                            u32 gate14 = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
                            if (testActorStatus(p, &gate14, 0x14) == 0) {
                                u32 gate1F = *(u32*)((cf::CObjectState*)p->CActorState::unk4)->getStateData();
                                if (testActorStatus(p, &gate1F, 0x1f) == 0 &&
                                    ((CtrlActPlayerView*)p)->mField3594 == 0) {
                                    return;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    u8 buf4C[0xE];
    CtrlActActionEntry entry;
    u8 buf34[0xE];
    memset(buf4C, 0, sizeof(buf4C));
    memset(&entry, 0, sizeof(entry));
    memset(buf34, 0, sizeof(buf34));

    if (aiFetchAction(&this->mPlayer->mField3380, &entry) == 0) {
        // No fresh entry: re-validate the current action state.
        if (!(entry.mFlags10 & 0x20)) {
            // L_3460: compare the owner's id probe against the stale entry.
            if (((cf::CfObjectActor*)this->mPlayer)->CObjectParam_getSelfObjectId() != (int)entry.mField0) {
                if (entry.mFlags10 & 0x400) {
                    this->mPlayer->table->method70(
                        this->mPlayer->mField3ED4,
                        (void*)(uintptr_t)entry.mField0);
                }
            }
            return;
        }
        u32 st = entry.mState;
        if ((st - 4 <= 2 || st == 0xa)) {
            // L_3370: cancel the action.
            this->mPlayer->mField3E6C &= ~0x20;
            ((CtrlActEntryObj*)entry.mPtr18)->mField7C = 0.0f;
            CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 0x31, 0, -1, 1);
            aiActionClearBlockADC(&this->mPlayer->mField3380);
        } else if (st == 2) {
            // L_33B8: restart via command gates 0x806/0x10/0x18.
            u32 c1 = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
            if (testActorStatus(this->mPlayer, &c1, 0x806) == 0 &&
                ((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(0x10) == 0) {
                u32 c2 = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
                if (testActorStatus(this->mPlayer, &c2, 0x18) == 0) {
                    CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 0x11, 0, -1, 1);
                }
            }
        }
        return;
    }

    if (entry.mFlags10 & 0x20) {
        if (entry.mState == 2) {
            return;
        }
        // Rebuild the +0x2A4 action-state block from the entry.
        CtrlActSub2A4* sub = (CtrlActSub2A4*)((cf::CfObjectActor*)this->mPlayer)->CActorParam_getMoveRecord();
        sub->mField0 = 0;
        sub->mField4 = 0;
        sub->mField48 = 0;
        sub->mField4C = -1;
        sub->mField50 = 0;
        sub->mField54 = 0.0f;
        sub->mField58 = 0.0f;
        sub->mField5C = 0.0f;
        sub->mField60 = 0.0f;
        sub->mField64 = 0.0f;
        sub->mField7C = 0;
        sub->mField80 = 0;
        sub->mFieldB8 = 0;
        sub->mField68 = 0.0f;
        sub->mField6C = 0.0f;
        sub->mField70 = 0;
        sub->mField72 = 0;
        memset((u8*)sub + 8, 0, 0x40);
        memset(sub->_84, 0, sizeof(sub->_84));
        sub->mField74 = 0;
        sub->mField78 = 0;
        sub->mField4 = entry.mField0;
        sub->mField50 = entry.mPtr18;

        CtrlActAtkParam* ap = (CtrlActAtkParam*)sub->mField50;
        if (this->mPlayer->mField3F00 & 2) {
            if (entry.mKind >= 5 && entry.mKind <= 0xc) {
                sub->mField48 = ap->mField76 + 7;
                sub->mField78 |= 0x40000800;
            } else {
                sub->mField48 = ap->mField76 + 0x10;
                if ((this->mPlayer->mField3F00 & 4) && ap->mField42 == 1) {
                    sub->mField78 |= 0x40000800;
                } else {
                    sub->mField78 |= 0x40000400;
                }
            }
        } else {
            sub->mField48 = ap->mField76 + 0x10;
            if ((this->mPlayer->mField3F00 & 4) && ap->mField42 == 1) {
                sub->mField78 |= 0x40000800;
            } else {
                sub->mField78 |= 0x40000400;
            }
        }
        if (ap->mField78 & 0x8000) {
            ((cf::CfObjectActor*)this->mPlayer)->CfObjectMove_setTargetC4Arg(1);
        }
        u32 g806 = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
        if (testActorStatus(this->mPlayer, &g806, 0x806) == 0) {
            CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 0x11, 0, -1, 1);
            CtrlActEntryObj* eo = (CtrlActEntryObj*)entry.mPtr18;
            eo->mField7C = eo->mField2C;
            void* bm = cf::CBattleManager::getInstance();
            ((CtrlActBm2*)bm)->table->fn2C(bm, this->mPlayer, sub);
        }
        return;
    }

    if (entry.mKind > 0x58) {
        return;
    }
    switch (entry.mKind) {
    case 0:
    case 1:
        this->dispatchEntry(&entry);
        break;
    case 2:
    case 3:
        this->runArtsAttack(&entry);
        break;
    case 4:
        MapFx_ResolveOwner(findObjectById((int)entry.mField0));
        CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 0x1b, 0, 4, 1);
        break;
    case 5: {
        void* src = MapFx_ResolveOwner(findObjectById((int)entry.mField0));
        CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 0x1b, 0, 1, 1);
        CCharVoiceMan_EnqueueCtrlActVoiceA(this->mPlayer, src);
        break;
    }
    case 6: {
        void* src = MapFx_ResolveOwner(findObjectById((int)entry.mField0));
        CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 0x1b, 0, 0, 1);
        CCharVoiceMan_EnqueueCtrlActVoiceB(this->mPlayer, src);
        break;
    }
    case 7: {
        void* src = MapFx_ResolveOwner(findObjectById((int)entry.mField0));
        CfObjectMove_setAnimModeArgs((u8*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)), 0x1b, 0, 2, 1);
        CCharVoiceMan_EnqueueCtrlActVoiceC(this->mPlayer, src);
        break;
    }
    case 8:
        dispatchItemLoad(this->mPlayer, 0x80);
        ctrlActSetupActionKind(this, 1, 0);
        break;
    case 9:
        dispatchItemLoad(this->mPlayer, 0xc0);
        ctrlActSetupActionKind(this, 2, entry.mKind);
        break;
    case 10:
        dispatchItemLoad(this->mPlayer, 0x100);
        ctrlActSetupActionKind(this, 3, 0);
        break;
    case 11:
        dispatchItemLoad(this->mPlayer, 0x140);
        ctrlActSetupActionKind(this, 3, 5);
        break;
    case 12:
        dispatchItemLoad(this->mPlayer, 0x180);
        ctrlActSetupActionKind(this, 3, 0xa);
        break;
    case 13:
        dispatchItemLoad(this->mPlayer, 0x1c0);
        if (((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(0xb) != 0) {
            ctrlActSetupActionKind(this, 0xa, 0);
        } else {
            ctrlActSetupActionKind(this, 4, 0);
        }
        break;
    case 14:
        dispatchItemLoad(this->mPlayer, 0x200);
        ctrlActSetupActionKind(this, 5, 0);
        break;
    case 15:
        dispatchItemLoad(this->mPlayer, 0x240);
        ctrlActSetupActionKind(this, 6, 0);
        break;
    case 16:
        dispatchItemLoad(this->mPlayer, 0x280);
        ctrlActSetupActionKind(this, 7, 0);
        break;
    case 17:
        dispatchItemLoad(this->mPlayer, 0x2c0);
        ctrlActSetupActionKind(this, 8, 0);
        break;
    case 18:
        dispatchItemLoad(this->mPlayer, 0x300);
        ctrlActSetupActionKind(this, 9, 0);
        break;
    case 19: {
        void* t = MapFx_ResolveOwner(findObjectById((int)entry.mField0));
        if (t != NULL) {
            ((CtrlActSrc*)t)->mField3388 |= 8;
        }
        break;
    }
    case 20: {
        CtrlActFxReq req;
        memset(&req, 0, sizeof(req));
        req.mField20 = 60.0f;
        req.mIdC = 0x111;
        void* bm = cf::CBattleManager::getInstance();
        CBattleMan_RunBattleEvent((u32)bm, (u32)this->mPlayer, &req, (u32)0);
        break;
    }
    case 21: {
        CtrlActFxReq req;
        memset(&req, 0, sizeof(req));
        req.mField20 = 60.0f;
        req.mIdC = 0x112;
        void* bm = cf::CBattleManager::getInstance();
        CBattleMan_RunBattleEvent((u32)bm, (u32)this->mPlayer, &req, (u32)0);
        break;
    }
    case 22: {
        cf::CArtsSet* base = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_getArtsSet();
        cf::CAttackParam* p =
            (cf::CAttackParam*)base->getArtsParamByIdx(entry.mArtsIdx);
        p->unk80 = p->getArtsGaugeMax();
        break;
    }
    case 23: {
        if ((this->mPlayer->mField3F00 & 4) == 0) {
            break;
        }
        void* arg =
            (this->mPlayer != NULL) ? (void*)&static_cast<cf::CfObjectMove&>(*((cf::CfObjectActor*)this->mPlayer)) : NULL;
        CtrlActChainObj* obj = (CtrlActChainObj*)getEffOwner(arg);
        void* o2 = CPartsChange_GetActorTable();
        if (CPartsChange_FindActorById(o2, obj->mField45C0) != NULL) {
            ((CtrlActChainObj*)o2)->mFieldA0 |= 2;
        }
        break;
    }
    case 24: {
        if ((this->mPlayer->mField3F00 & 4) == 0) {
            break;
        }
        void* bm = cf::CBattleManager::getInstance();
        CChain_TryActivateChain(&((cf::CBattleManager*)bm)->mChain, (u32)this->mPlayer);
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
int cf::CtrlAct::dispatchEntry(CtrlActActionEntry* entry) {
    // this->mPlayer is re-read at every use site (no cached local) so the
    // compiler reloads it per block like the retail code; the casts only
    // select real virtual dispatch through the cf::CfObjectActor interface.
    CtrlActSub2A4* sub = (CtrlActSub2A4*)((cf::CfObjectActor*)this->mPlayer)->CActorParam_getMoveRecord();
    sub->mField4 = entry->mField0;
    int kind = 0;
    cf::CfObjectActor* p;
    u8 b = entry->mKind;
    s16 atkIndex = entry->mArtsIdx;
    if (b == 2 || b == 3 || (u8)(b + 0xac) <= 1) {
        kind = b;
    }
    int ok = 1;
    {
        p = ((cf::CfObjectActor*)this->mPlayer);
        u32 local14;
        if (testActorStatus(p,
                          (u32*)(local14 = *(u32*)((cf::CObjectState*)p->cf::CActorState::unk4)->getStateData(), &local14),
                          9)
            == 0) {
            p = ((cf::CfObjectActor*)this->mPlayer);
            u32 local10;
            if (testActorStatus(p,
                              (u32*)(local10 = *(u32*)((cf::CObjectState*)p->cf::CActorState::unk4)->getStateData(),
                                     &local10),
                              6)
                == 0) {
                p = ((cf::CfObjectActor*)this->mPlayer);
                u32 localC;
                if (testActorStatus(p,
                                  (u32*)(localC = *(u32*)((cf::CObjectState*)p->cf::CActorState::unk4)->getStateData(),
                                         &localC),
                                  0x12)
                    == 0) {
                    return 0;
                }
            }
        }
    }
    cf::CfObjectActor* src =
        (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((int)entry->mField0));
    if (src == NULL) {
        return 0;
    }
    if (src->CActorParam_isBattleLocked() != 0) {
        return 0;
    }
    u32 local8 = *(u32*)((cf::CObjectState*)src->cf::CActorState::unk4)->getStateData();
    if (testActorStatus(src, &local8, 0x100000) == 0) {
        return 0;
    }
    if (src == ((cf::CfObjectActor*)this->mPlayer)) {
        ((cf::CfObjectActor*)this->mPlayer)->CObjectParam_signalActionEnd(0);
        return 0;
    }
    if (atkIndex >= 0) {
        this->mField4 |= 2;
        void* base = ((cf::CfObjectActor*)this->mPlayer)->CActorParam_getArtsSlotIds();
        CtrlActAtkParam* atk =
            (CtrlActAtkParam*)getAtkParam(base, atkIndex);
        CtrlActSub2A4* state = (CtrlActSub2A4*)((cf::CfObjectActor*)this->mPlayer)->CActorParam_getMoveRecord();
        state->mField0 = 0;
        // Local pin: forces the single 0.0f load (fused with the
        // -1 in r0 as the sda21 base) to sit here like retail.
        f32 fCon = 0.0f;
        state->mField4 = 0;
        state->mField48 = 0;
        state->mField4C = -1;
        state->mField50 = 0;
        state->mField54 = fCon;
        state->mField58 = fCon;
        state->mField5C = fCon;
        state->mField60 = fCon;
        state->mField64 = fCon;
        state->mField7C = 0;
        state->mField80 = 0;
        state->mFieldB8 = 0;
        state->mField68 = fCon;
        state->mField6C = fCon;
        state->mField70 = 0;
        state->mField72 = 0;
        memset(&state->mField8, 0, 0x40);
        // _84 rides 2 bytes low in this decl (unnamed 0x82-0x83 pad not
        // modelled); [2] recovers the exact retail +0x84 base.
        memset(&state->_84[2], 0, 0x34);
        state->mField74 = 0;
        state->mField78 = 0;
        state->mField50 = entry->mPtr18;
        state->mField4 = entry->mField0;
        int atkCount = atk->mField76 + 1;
        this->mField18 = atkCount;
        state->mField48 = atkCount;
        // kind selects extra bits in the 0x78 flag word: base 0x40000200,
        // 0x54 -> |0x42000000, 0x55 -> |0x41000000 (retail constants).
        state->mField78 |= 0x40000200;
        if (kind == 0x54) {
            state->mField78 |= 0x42000000;
        } else if (kind == 0x55) {
            state->mField78 |= 0x41000000;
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
int cf::CtrlAct::runArtsAttack(CtrlActActionEntry* entry) {
    s16 atkIndex = entry->mArtsIdx;
    CtrlActSrc* src = (CtrlActSrc*)MapFx_ResolveOwner(findObjectById((int)entry->mField0));
    // Each arts-set lookup reloads this->mPlayer fresh (scoped locals):
    // retail issues two separate lwz 0x5c(r29) + slot-0x27C dispatches here,
    // so the player load must not be CSE'd across the two statements.
    int arts;
    {
        CtrlActPlayerView* p = this->mPlayer;
        arts = getArtsSlotByFlatIdx(((cf::CfObjectActor*)p)->CActorParam_getArtsSet(), atkIndex);
    }
    CtrlActAtkParam* atk;
    {
        CtrlActPlayerView* p2 = this->mPlayer;
        atk = (CtrlActAtkParam*)((cf::CfObjectActor*)p2)->CActorParam_getArtsSet()->getArtsParamByIdx(atkIndex);
    }
    if (arts == 0 || src == 0) {
        return 0;
    }
    {
        u32 local = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)src)->CActorState::unk4)->getStateData();
        if (testActorStatus(src, &local, 0x100000) == 0) {
            return 0;
        }
    }
    void* bm = cf::CBattleManager::getInstance();
    if (((cf::CBattleManager*)bm)->CBattleMan_FetchVisionObj() != 0) {
        cf::CVisionSub* bs = (cf::CVisionSub*)((cf::CBattleManager*)bm)->CBattleMan_FetchVisionObj();
        if ((bs->field_824 & 0x100000) == 0
            && installVisionStateCallback(&((CtrlActBattleSubView*)bs)->mField219C, this->mPlayer) != 0) {
            return 0;
        }
    }
    CtrlActSub2A4* sub = (CtrlActSub2A4*)((cf::CfObjectActor*)this->mPlayer)->CActorParam_getMoveRecord();
    bm = cf::CBattleManager::getInstance();
    if (((cf::CBattleManager*)bm)->CBattleMan_FetchVisionObj() != 0
        && ((cf::CVisionSub*)((cf::CBattleManager*)bm)->CBattleMan_FetchVisionObj())->field_00
               == this->mPlayer->mField3F10) {
        // battle target matches: keep the existing block
    } else if ((sub->mField78 & 0x10000000) == 0) {
        // fresh state block
        sub->mField0 = 0;
        // Local pin: forces the single 0.0f load (fused with the
        // -1 in r0 as the sda21 base) to sit here like retail.
        f32 fCon = 0.0f;
        sub->mField4 = 0;
        sub->mField48 = 0;
        sub->mField4C = -1;
        sub->mField50 = 0;
        sub->mField54 = fCon;
        sub->mField58 = fCon;
        sub->mField5C = fCon;
        sub->mField60 = fCon;
        sub->mField64 = fCon;
        sub->mField7C = 0;
        sub->mField80 = 0;
        sub->mFieldB8 = 0;
        sub->mField68 = fCon;
        sub->mField6C = fCon;
        sub->mField70 = 0;
        sub->mField72 = 0;
        memset((u8*)sub + 8, 0, 0x40);
        memset(&sub->_84[2], 0, 0x34);
        sub->mField74 = 0;
        sub->mField78 = 0;
    }
    sub->mField50 = entry->mPtr18;
    sub->mField4 = entry->mField0;
    if ((this->mPlayer->mField3F00 & 2) && entry->mKind >= 5
        && entry->mKind <= 0xc) {
        int count = atk->mField76 + 7;
        this->mField18 = count;
        sub->mField48 = count;
        sub->mField78 |= 0x40008000;
    } else {
        int count = atk->mField76 + 0x10;
        this->mField18 = count;
        sub->mField48 = count;
        if ((this->mPlayer->mField3F00 & 4) && atk->mField42 == 1) {
            sub->mField78 |= 0x40008000;
        } else {
            sub->mField78 |= 0x40004000;
        }
    }
    // Snapshot the block while probing the arts container and battle state.
    // Snapshot: written as explicit member-wise assignments (not a whole-
    // struct assign) because retail lowers the save/restore per member with
    // natural typed accesses (lha/lhz/lfs), which MWCC's block-move lowering
    // would never produce.
    // Snapshot the block while probing the arts container and battle state.
    // Snapshot: written as explicit member-wise assignments because MWCC's
    // whole-struct block-move lowering diverges from retail's spill shape.
    CtrlActSub2A4 snapshot;
    snapshot.mFieldB8 = sub->mFieldB8;
    snapshot.mField80 = sub->mField80;
    snapshot.mField7C = sub->mField7C;
    snapshot.mField78 = sub->mField78;
    snapshot.mField74 = sub->mField74;
    snapshot.mField72 = sub->mField72;
    snapshot.mField70 = sub->mField70;
    snapshot.mField6C = sub->mField6C;
    snapshot.mField68 = sub->mField68;
    snapshot.mField64 = sub->mField64;
    snapshot.mField60 = sub->mField60;
    snapshot.mField5C = sub->mField5C;
    snapshot.mField58 = sub->mField58;
    snapshot.mField54 = sub->mField54;
    snapshot.mField50 = sub->mField50;
    snapshot.mField4C = sub->mField4C;
    snapshot.mField48 = sub->mField48;
    snapshot.mField44 = sub->mField44;
    snapshot.mField40 = sub->mField40;
    snapshot.mField3C = sub->mField3C;
    snapshot.mField38 = sub->mField38;
    snapshot.mField34 = sub->mField34;
    snapshot.mField30 = sub->mField30;
    snapshot.mField2C = sub->mField2C;
    snapshot.mField28 = sub->mField28;
    snapshot.mField24 = sub->mField24;
    snapshot.mField20 = sub->mField20;
    snapshot.mField1C = sub->mField1C;
    snapshot.mField18 = sub->mField18;
    snapshot.mField14 = sub->mField14;
    snapshot.mField10 = sub->mField10;
    snapshot.mFieldC = sub->mFieldC;
    snapshot.mField8 = sub->mField8;
    snapshot.mField4 = sub->mField4;
    snapshot.mField0 = sub->mField0;
    if (((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(0xeb) != 0) {
        ((ArtsTable*)this->mPlayer->mField8)
            ->method20(&this->mPlayer->mField8, 0xeb);
        return 1;
    }
    if (isBattleEventKind3(atk->mField48) != 0) {
        if (this->mPlayer->mField1530 != 0) {
            u8 v = (((cf::CBattleManager*)cf::CBattleManager::getInstance())->mChain.mHead.field_2);
            if (v < 1 || v > 0x18) {
                if ((this->mPlayer->mField3E6C & 0x1000) == 0
                    && this->mPlayer->mField1530 == atk->mField48) {
                    ((ArtsTable*)this->mPlayer->mField8)->method20(
                        &this->mPlayer->mField8, this->mPlayer->mField1530);
                    return 1;
                }
            }
            if (this->mPlayer->mField1530 == 0xea
                && atk->mField48 == 0xea) {
                ((ArtsTable*)this->mPlayer->mField8)->method20(
                    &this->mPlayer->mField8, this->mPlayer->mField1530);
                return 1;
            }
            ((ArtsTable*)this->mPlayer->mField8)->method20(
                &this->mPlayer->mField8, this->mPlayer->mField1530);
        }
    }
    sub->mField0 = snapshot.mField0;
    sub->mField4 = snapshot.mField4;
    sub->mField8 = snapshot.mField8;
    sub->mFieldC = snapshot.mFieldC;
    sub->mField10 = snapshot.mField10;
    sub->mField14 = snapshot.mField14;
    sub->mField18 = snapshot.mField18;
    sub->mField1C = snapshot.mField1C;
    sub->mField20 = snapshot.mField20;
    sub->mField24 = snapshot.mField24;
    sub->mField28 = snapshot.mField28;
    sub->mField2C = snapshot.mField2C;
    sub->mField30 = snapshot.mField30;
    sub->mField34 = snapshot.mField34;
    sub->mField38 = snapshot.mField38;
    sub->mField3C = snapshot.mField3C;
    sub->mField40 = snapshot.mField40;
    sub->mField44 = snapshot.mField44;
    sub->mField48 = snapshot.mField48;
    sub->mField4C = snapshot.mField4C;
    sub->mField50 = snapshot.mField50;
    sub->mField54 = snapshot.mField54;
    sub->mField58 = snapshot.mField58;
    sub->mField5C = snapshot.mField5C;
    sub->mField60 = snapshot.mField60;
    sub->mField64 = snapshot.mField64;
    sub->mField68 = snapshot.mField68;
    sub->mField6C = snapshot.mField6C;
    sub->mField70 = snapshot.mField70;
    sub->mField72 = snapshot.mField72;
    sub->mField74 = snapshot.mField74;
    sub->mField78 = snapshot.mField78;
    sub->mField7C = snapshot.mField7C;
    sub->mField80 = snapshot.mField80;
    sub->mFieldB8 = snapshot.mFieldB8;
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
    if (this->mFlags58.mKind != 0) {
    // NOTE: retail materializes this mask with lis -> the real value is
    // 0x04000000, not 0x400.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) {
        this->mField14 = 0.0f;
        return 1;
    }
    if (((cf::CfObjectActor*)this->mPlayer)->CfObject_getMoveSpeedRate()
        == 0.0f) {
        this->mField14 = 0.0f;
        return 1;
    }
    {
        // Retail colors this gate's player cache into r30 (or r3,r30,r30
        // move before the call).
        cf::CfObjectActor* player = ((cf::CfObjectActor*)this->mPlayer);
        u32 local = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &local, 0x1000) != 0) {
            return 0;
        }
    }
    if (((cf::CfObjectActor*)this->mPlayer)->checkStateFlags(4) != 0) {
        return 0;
    }
    this->mField74 &= 0xEC3F;
    if (this->mField74 & 0x2000) {
        this->mField14 = 0.0f;
        memset(&this->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(this->mPlayer), 0x40);
        return 0;
    }
    // Action-kind dispatch: kinds 0-7 run their own handler, kind 8 clears
    // the state block, and kinds 9/0xA decay the action timer (resetting on
    // expiry).
    switch (this->mFlags58.mKind) {
    case 0:
        setupActTimer(this);
        break;
    case 1:
        progressPhase(this);
        break;
    case 2:
        rotateActPose(this);
        break;
    case 3:
        ctrlActState4Handler(this);
        break;
    case 4:
        ctrlActHandleCase4Move(this);
        break;
    case 5:
        testAimWobble(this);
        break;
    case 6:
        stepActMotion(this);
        break;
    case 7:
        loadActionSrc(this);
        break;
    case 8:
        memset(&this->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(this->mPlayer), 0x40);
        break;
    case 9:
    case 0xa: {
        u32 local = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
        if (testActorStatus(this->mPlayer, &local, 0x807) == 0) {
            memset(&this->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(this->mPlayer), 0x40);
        } else {
            this->mField7A = 0;
            this->mField74 |= 0x10;
            f32 dt = Scn_GetFrameDelta(gmScene);
            this->mField54 = this->mField54 + 0.033333335f * dt;
            if (this->mField54 >= 2.0f) {
                memset(&this->mPos30, 0, 0x2c);
                requestItemLoad(reinterpret_cast<CfMapItemLoader*>(this->mPlayer), 0x40);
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
    int close = 0;
    ml::CVec3* pos = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector();
    ml::CVec3 diff;
    nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                        (const nw4r::math::VEC3*)pos,
                        (const nw4r::math::VEC3*)&this->mField3C);
    ml::CVec3 d = diff;
    // Multiply order (x, z, y) is what makes MWCC emit retail's
    // paired-single ps_mul/ps_madd/ps_sum0 magnitude sequence.
    f32 mag2 = d.x * d.x + d.z * d.z + d.y * d.y;
    f32 f138;
    if (this->mField28 != 0) {
        f138 = *(f32*)this->mField28->CfObject_getMoveRateScale();
    } else {
        f138 = 0.0f;
    }
    f32 thresh = 0.009259259f * f138 * this->mField14 * 0.5f;
    thresh = thresh * thresh;
    u32 kind = this->mFlags58.mKind;
    if (kind != 4 && kind != 0xa && mag2 < thresh) {
        close = 1;
    }
    ml::CVec3* pos2 = ((cf::CfObjectActor*)this->mPlayer)->CfObject_getPosVector();
    this->mField3C = pos2->x;
    this->mField40 = pos2->y;
    this->mField44 = pos2->z;
    if (close != 0) {
        memset(&this->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(this->mPlayer), 0x40);
        return 0;
    }
    // Facing-clearance gate: 0x3F00 bit 1 picks the height-clearance probe,
    // otherwise the facing-clearance probe; either failure clears the state.
    u32 flags = this->mPlayer->mField3F00;
    if (flags & 2) {
        if (testHeightGap(this, 0) != 0) {
            this->mField14 = 0.0f;
            memset(&this->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(this->mPlayer), 0x40);
        }
    } else {
        if (isMoveBlocked(this) != 0) {
            memset(&this->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(this->mPlayer), 0x40);
        }
    }
    {
        u32 local = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)this->mPlayer)->CActorState::unk4)->getStateData();
        if (testActorStatus(this->mPlayer, &local, 0x4000) == 0
            && ((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(6) == 0
            && ((cf::CfObjectActor*)this->mPlayer)->CBattleState_isStatusActive(0xcd) == 0) {
            // arts container clear
        } else {
            this->mField14 = 0.0f;
        }
    }
    return 1;
}
return 0;
}


void setupActTimer(cf::CtrlAct* self) {
    // Saved-register coloring (retail): src->r31, s (param copy) ->r30,
    // gate player cache ->r29. Every access goes through the local copy so
    // the raw parameter itself is never colored; clear blocks deliberately
    // re-read s->mPlayer after memset (retail reloads 0x5c(r30) there).
    CtrlActSrc* src;
    cf::CtrlAct* s = self;
    cf::CfObjectActor* player = ((cf::CfObjectActor*)s->mPlayer);
    u32 local = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
    if (testActorStatus(player, &local, 0x807) == 0) {
        memset(&s->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(s->mPlayer), 0x40);
        return;
    }
    void* t = MapFx_ResolveOwner(
        findObjectById(((cf::CfObjectActor*)s->mPlayer)->CObjectParam_getSelfObjectId()));
    if (t != 0) {
        src = (CtrlActSrc*)t;
    } else {
        src = 0;
    }
    if (src == 0) {
        memset(&s->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(s->mPlayer), 0x40);
        return;
    }
    switch (s->mFlags58.mPhase) {
    case 0: {
        // Random-duration action setup: pick the aim/fx state from the
        // player's 0x3F00 bit 1, roll a timer in [D60/D44, 2*D60/D44) and a
        // facing magnitude, then snapshot the source position/facing.
        u32 flags = s->mPlayer->mField3F00;
        if (((u32)__cntlzw((u32)__cntlzw(flags & 2) >> 5) >> 5) != 0) {
            s->mField14 = 0.5f;
        } else {
            s->mField14 = 1.0f;
        }
        f32 t = (f32)(int)ml::math::mtRand(0x65) / 100.0f;
        f32 f30 = 20.0f * (1.0f + t) / 30.0f;
        f32 t2 = (f32)(int)ml::math::mtRand(0x65);
        // Retail order: cast, multiply, divide, add.
        f32 f31 =
            (50.0f + 50.0f * t2 / 100.0f) * ml::deg2rad;
        ml::CVec3* pos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
        s->mPos30 = *(ml::CVec3*)pos;
        s->mField48 = ((cf::CfObjectActor*)src)->CfObject_getMoveHeadAngle();
        s->mField54 = f30;
        s->mField50 = f31;
        ml::CVec3* ppos = ((cf::CfObjectActor*)s->mPlayer)->CfObject_getPosVector();
        ml::CVec3 diff;
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                            (const nw4r::math::VEC3*)ppos,
                            (const nw4r::math::VEC3*)&s->mPos30);
        ml::CVec3 d = diff;
        f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
        s->mField4C = 0.024543693f * ang;
        aimNearestFoe(s);
        s->mFlags58.mPhase = s->mFlags58.mPhase + 1;
        break;
    }
    case 1: {
        // Decay the action timer; while live, re-aim at the source and bail
        // out when the heading delta exceeds the facing magnitude.
        f32 dt = Scn_GetFrameDelta(gmScene);
        s->mField54 -= 0.033333335f * dt;
        if (s->mField54 <= 0.0f) {
            s->mField14 = 0.0f;
            memset(&s->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(s->mPlayer), 0x40);
        } else {
            testFacingGap(s, src);
            ml::CVec3* ppos = ((cf::CfObjectActor*)s->mPlayer)->CfObject_getPosVector();
            ml::CVec3 diff;
            nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                                (const nw4r::math::VEC3*)ppos,
                                (const nw4r::math::VEC3*)&s->mPos30);
            ml::CVec3 d = diff;
            f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
            f32 delta = 0.024543693f * ang - s->mField4C;
            if (delta < 0.0f) {
                delta *= -1.0f;
            }
            if (delta > s->mField50) {
                s->mField14 = 0.0f;
                memset(&s->mPos30, 0, 0x2c);
                requestItemLoad(reinterpret_cast<CfMapItemLoader*>(s->mPlayer), 0x40);
            }
        }
        break;
    }
    default:
        break;
    }
}

// Target us-800d481c. Action-phase update: gate on the player state, resolve
// the action source, then run the phase: phase 0 positions the action at the
// source (voice position snapshot, timer from the attack param, aim at the
// source, angle-state latch + phase+1); phase 1 decays the action timer and
// refreshes the facing helper. Timer expiry resets the 0x30 state block.
void progressPhase(cf::CtrlAct* self) {
    // Cached player pointer: MWCC keeps it in a saved register across the
    // state gate.
    cf::CfObjectActor* player = ((cf::CfObjectActor*)self->mPlayer);
    u32 local = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
    if (testActorStatus(player, &local, 0x807) == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    CtrlActSrc* src;
    void* t = MapFx_ResolveOwner(
        findObjectById(((cf::CfObjectActor*)self->mPlayer)->CObjectParam_getSelfObjectId()));
    if (t != 0) {
        src = (CtrlActSrc*)t;
    } else {
        src = 0;
    }
    if (src == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    if (self->mFlags58.mPhase == 0) {
        u32 flags = self->mPlayer->mField3F00;
        if (((u32)__cntlzw((u32)__cntlzw(flags & 2) >> 5) >> 5) != 0) {
            self->mField14 = 0.25f;
        } else {
            self->mField14 = 0.5f;
        }
        f32 f138;
        if (self->mField28 != 0) {
            f138 = *(f32*)self->mField28->CfObject_getMoveRateScale();
        } else {
            f138 = 0.0f;
        }
        f32 denom = 0.2777778f * f138 * self->mField14;
        // Cached zero spans the voice-owner calls (retail keeps it in an
        // FP reg across them).
        const f32 zero8 = lbl_eu_80666CF8;
        f32 timer = (f32)(u32)self->mFlags58.mParam / denom;
        ml::CVec3* pos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
        self->mPos30 = *(ml::CVec3*)pos;
        self->mField48 = ((cf::CfObjectActor*)src)->CfObject_getMoveHeadAngle();
        self->mField54 = timer;
        self->mField50 = zero8;
        ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        ml::CVec3 diff;
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                            (const nw4r::math::VEC3*)ppos,
                            (const nw4r::math::VEC3*)&self->mPos30);
        ml::CVec3 d = diff;
        f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
        self->mField4C = 0.024543693f * ang;
        self->mFlags58.mAngleState = 3;
        self->mFlags58.mPhase = self->mFlags58.mPhase + 1;
    } else if (self->mFlags58.mPhase == 1) {
        f32 dt = Scn_GetFrameDelta(gmScene);
        self->mField54 -= 0.033333335f * dt;
        if (self->mField54 <= 0.0f) {
            self->mField14 = 0.0f;
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        } else {
            testFacingGap(self, src);
        }
    }
}

// Target us-800d4ae4. Charge-action placement update: gate on the player
// state, resolve the action source, then phase 0 places the action at a spot
// offset from the source toward the player by the mParam-scaled direction,
// rotated by a mtRand-driven angle, and latches the timer/facing; phase 1
// (only when mParam==0) bails out when the source gets too close to either
// the player or the stored anchor. The common tail walks the action toward
// the player while the timer is live and re-aims via vf26 + ground probe.
void rotateActPose(cf::CtrlAct* self) {
    u32 local = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)self->mPlayer)->CActorState::unk4)->getStateData();
    if (testActorStatus(self->mPlayer, &local, 0x807) == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    // Voice/battle-list resolve of this actor's action source.
    void* t = MapFx_ResolveOwner(
        findObjectById(((cf::CfObjectActor*)self->mPlayer)->CObjectParam_getSelfObjectId()));
    CtrlActSrc* src;
    if (t != 0) {
        src = (CtrlActSrc*)t;
    } else {
        src = 0;
    }
    if (src == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    switch (self->mFlags58.mPhase) {
    case 0: {
        // Placement: walk from the source toward the player, scale by the
        // action parameter, rotate by a random angle and store as mPos30.
        ml::CVec3* sPos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
        ml::CVec3* pPos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        ml::CVec3 diff = *(ml::CVec3*)pPos - *(ml::CVec3*)sPos;
        ml::CVec3 dir = diff;
        if (dir.y * dir.y + dir.x * dir.x + dir.z * dir.z ==
            0.0f) {
            dir = ml::CVec3::zero;
        } else {
            PSVECNormalize((Vec*)&dir, (Vec*)&dir);
        }
        dir *= (f32)(u32)self->mFlags58.mParam;
        f32 rnd = (f32)((int)ml::math::mtRand(0xc9) - 0x64);
        f32 ang =
            10.0f * rnd / 100.0f * ml::deg2rad;
        f32 fs = nw4r::math::SinFIdx(40.743664f * ang);
        f32 fc = nw4r::math::CosFIdx(40.743664f * ang);
        CtrlActRotFrame frame;
        frame.mOffset.x = dir.x * fc + dir.z * fs;
        frame.mOffset.y = dir.y * 1.0f;
        frame.mOffset.z = dir.z * fc - dir.x * fs;
        frame.mAxisX.x = fc;
        frame.mAxisX.y = 0.0f;
        frame.mAxisX.z = -fs;
        frame.mAxisY.x = 0.0f;
        frame.mAxisY.y = 1.0f;
        frame.mAxisY.z = 0.0f;
        frame.mAxisZ.x = fs;
        frame.mAxisZ.y = 0.0f;
        frame.mAxisZ.z = fc;
        ml::CVec3* sPos2 = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
        self->mPos30 = *(ml::CVec3*)sPos2 + frame.mOffset;
        // Timer from the distance to the player and the sub-28 height.
        ml::CVec3* pPos2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        ml::CVec3 dmag = self->mPos30 - *(ml::CVec3*)pPos2;
        f32 dist = PSVECMag((const Vec*)&dmag);
        u32 flags = self->mPlayer->mField3F00;
        if (((u32)__cntlzw((u32)__cntlzw(flags & 2) >> 5) >> 5) != 0) {
            self->mField14 = 0.5f;
        } else {
            self->mField14 = 1.0f;
        }
        f32 h;
        if (self->mField28 != 0) {
            h = *(f32*)self->mField28->CfObject_getMoveRateScale();
        } else {
            h = 0.0f;
        }
        f32 denom = 0.2777778f * h * self->mField14;
        self->mField54 = dist / denom;
        f32 v = 0.024543693f * nw4r::math::Atan2FIdx(dmag.x, dmag.z);
        self->mFlags58.mPhase = self->mFlags58.mPhase + 1;
        self->mFieldC = v;
        self->mField10 = v;
        break;
    }
    case 1: {
        if (self->mFlags58.mParam == 0) {
            // Proximity abort: once the source closes on the player or the
            // stored anchor inside the probe radius, end the action.
            ml::CVec3* sp = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
            ml::CVec3* pp = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
            ml::CVec3 d1 = *(ml::CVec3*)sp - *(ml::CVec3*)pp;
            ml::CVec3 m1 = d1;
            f32 dPlayer = PSVECMag((const Vec*)&m1);
            ml::CVec3* sp2 = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
            ml::CVec3 d2 = *(ml::CVec3*)sp2 - *(ml::CVec3*)&self->mField3C;
            ml::CVec3 m2 = d2;
            f32 dSelf = PSVECMag((const Vec*)&m2);
            if (dPlayer < dSelf) {
                f32 lim =
                    0.9f *
                    (self->mPlayer->table->method1C0(self->mPlayer)[0] +
                     src->mField44D8);
                if (dPlayer < lim) {
                    self->mField14 = 0.0f;
                    memset(&self->mPos30, 0, 0x2c);
                    requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
                    return;
                }
            }
        }
        break;
    }
    default:
        break;
    }
    // Common tail: decay the timer; while live steer toward the player via
    // vf26 and the ground probe, otherwise reset the state block.
    ml::CVec3* pp3 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
    ml::CVec3 diff3 = self->mPos30 - *(ml::CVec3*)pp3;
    ml::CVec3 dir3 = diff3;
    if (dir3.y * dir3.y + dir3.x * dir3.x + dir3.z * dir3.z ==
        0.0f) {
        dir3 = ml::CVec3::zero;
    } else {
        PSVECNormalize((Vec*)&dir3, (Vec*)&dir3);
    }
    f32 dt = Scn_GetFrameDelta(gmScene);
    self->mField54 -= 0.033333335f * dt;
    if (self->mField54 <= 0.0f) {
        self->mField14 = 0.0f;
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    ml::CVec3 scopy = dir3 * 1.0f;
    ml::CVec3* pp4 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
    ml::CVec3 target = *(ml::CVec3*)pp4 + scopy;
    bool doReset = true;
    if (self->probeTargetReset(&target, 1) == 0) {
        ml::CVec3 off(0.0f, 1.0f, 0.0f);
        ml::CVec3 probePos = target + off;
        ml::CVec3 probeArg = probePos;
        if (ScnRes_VertRayForward_E398(&probeArg, 0x4a05, 0, 0, -3.0f,
                          0.0f) != 0) {
            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                doReset = false;
            }
        }
    } else {
        doReset = false;
    }
    if (doReset) {
        self->mField14 = 0.0f;
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    f32 v2 = 0.024543693f * nw4r::math::Atan2FIdx(dir3.x, dir3.z);
    self->mFieldC = v2;
    self->mField10 = v2;
}

// Target us-800d531c. Battle-facing action update: when the 0x807 control
// gate passes and a voice source resolves, decay the action timer and, while
// it is live, aim at the resolved source's position through the vf24/vf23
// slots and store the facing angle. Falling out of the timer or failing the
// vf24 probe resets the 0x30 state block.

void ctrlActState4Handler(cf::CtrlAct* self) {
    ml::CVec3 vec1c;
    ml::CVec3 vec10;
    f32 x8;
    cf::CfObjectActor* player = ((cf::CfObjectActor*)self->mPlayer);
    {
        u32 local = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &local, 0x807) == 0) {
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            return;
        }
    }
    void* t = MapFx_ResolveOwner(findObjectById(((cf::CfObjectActor*)self->mPlayer)->CObjectParam_getSelfObjectId()));
    void* other;
    if (t != 0) {
        other = t;
    } else {
        other = 0;
    }
    if (other == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    f32 dt = Scn_GetFrameDelta(gmScene);
    self->mField54 -= 0.033333335f * dt;
    if (self->mField54 > 0.0f) {
        CVoicePos* p2 =
            (CVoicePos*)((cf::CfObjectActor*)other)->CfObject_getPosVector();
        if (self->aimAtTarget(&vec1c, p2) != 0) {
            u8 x8;
            self->computeAimVec(&vec10, &x8, &vec1c, 1, 0);
            f32 az = vec10.z;
            f32 ax = vec10.x;
            f32 ang = nw4r::math::Atan2FIdx(ax, az);
            f32 v = 0.024543693f * ang;
            self->mField14 = 0.5f;
            self->mFieldC = v;
            self->mField10 = v;
            return;
        }
    }
    self->mField14 = 0.0f;
    memset(&self->mPos30, 0, 0x2c);
    requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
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
void testAimWobble(cf::CtrlAct* self) {
    {
        cf::CfObjectActor* player = ((cf::CfObjectActor*)self->mPlayer);
        u32 local = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &local, 0x807) == 0) {
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            return;
        }
    }
    void* t = MapFx_ResolveOwner(
        findObjectById(((cf::CfObjectActor*)self->mPlayer)->CObjectParam_getSelfObjectId()));
    CtrlActSrc* src;
    if (t != 0) {
        src = (CtrlActSrc*)t;
    } else {
        src = 0;
    }
    if (src == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    switch (self->mFlags58.mPhase) {
    case 0:
        // Fixed-duration setup: snapshot the source position/facing, set the
        // timer from the constants, pick the facing direction, then fall into
        // the phase-1 decay.
        {
            u32 flags = self->mPlayer->mField3F00;
            if (((u32)__cntlzw((u32)__cntlzw(flags & 2) >> 5) >> 5) != 0) {
                self->mField14 = 0.5f;
            } else {
                self->mField14 = 1.0f;
            }
            f32 f31;
            f32 f30;
            f30 = 0.0f;
            f31 = 10.0f;
            ml::CVec3* pos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
            self->mPos30 = *(ml::CVec3*)pos;
            self->mField48 = ((cf::CfObjectActor*)src)->CfObject_getMoveHeadAngle();
            self->mField54 = f31;
            self->mField50 = f30;
            ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
            nw4r::math::VEC3 diff =
                *(nw4r::math::VEC3*)ppos - *(nw4r::math::VEC3*)self->mPos30;
            ml::CVec3 d(diff.x, diff.y, diff.z);
            f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
            self->mField4C = 0.024543693f * ang;
            snapFacingAng(self);
            self->mFlags58.mPhase = self->mFlags58.mPhase + 1;
            // fallthrough
        }
    case 1: {
        f32 dt = Scn_GetFrameDelta(gmScene);
        self->mField54 -= 0.033333335f * dt;
        if (self->mField54 <= 0.0f) {
            self->mField14 = 0.0f;
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            break;
        }
        // First heading band: wrap the source-facing reference (base facing +
        // wobble D88) and the heading delta into (-pi, pi], then check the
        // delta is inside the [-f31, f31] band - if so the action ends.
        f32 f31 = 20.0f * ml::deg2rad;
        f32 f30 = 90.0f * ml::deg2rad;
        ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        nw4r::math::VEC3 diff =
            *(nw4r::math::VEC3*)ppos - *(nw4r::math::VEC3*)self->mPos30;
        ml::CVec3 d(diff.x, diff.y, diff.z);
        f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
        f32 f2;
        f32 f3 = 0.024543693f * ang;
        f2 = self->mField48 + f30;
        while (ml::pi <= f2) f2 -= ml::tau;
        while (f2 < -ml::pi) f2 += ml::tau;
        f2 = f3 - f2;
        while (ml::pi <= f2) f2 -= ml::tau;
        while (f2 < -ml::pi) f2 += ml::tau;
        int inRange;
        if ((-f31 <= f2 && f2 <= 0.0f)
            || (0.0f <= f2 && f2 <= f31)) {
            inRange = 1;
        } else {
            inRange = 0;
        }
        if (inRange != 0) {
            self->mField14 = 0.0f;
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            break;
        }
        // Second heading band: same test with the wider D8C wobble. Fresh
        // locals so MWCC keeps a distinct stack slot pair (retail frame 0x80).
        {
            f32 f31b = 20.0f * ml::deg2rad;
            f32 f30b = -90.0f * ml::deg2rad;
            ml::CVec3* ppos2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
            nw4r::math::VEC3 diff2 =
                *(nw4r::math::VEC3*)ppos2 - *(nw4r::math::VEC3*)self->mPos30;
            ml::CVec3 d2(diff2.x, diff2.y, diff2.z);
            f32 ang2 = nw4r::math::Atan2FIdx(d2.x, d2.z);
            f32 f2b;
            f32 f3b = 0.024543693f * ang2;
            f2b = self->mField48 + f30b;
            while (ml::pi <= f2b) f2b -= ml::tau;
            while (f2b < -ml::pi) f2b += ml::tau;
            f2b = f3b - f2b;
            while (ml::pi <= f2b) f2b -= ml::tau;
            while (f2b < -ml::pi) f2b += ml::tau;
            int inRange2;
            if ((-f31b <= f2b && f2b <= 0.0f)
                || (0.0f <= f2b && f2b <= f31b)) {
                inRange2 = 1;
            } else {
                inRange2 = 0;
            }
            if (inRange2 != 0) {
                self->mField14 = 0.0f;
                memset(&self->mPos30, 0, 0x2c);
                requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
                break;
            }
        }
        testFacingGap(self, src);
        break;
    }
    default:
        break;
    }
}

void stepActMotion(cf::CtrlAct* self) {
    {
        cf::CfObjectActor* player = ((cf::CfObjectActor*)self->mPlayer);
        u32 local = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
        if (testActorStatus(player, &local, 0x807) == 0) {
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            return;
        }
    }
    void* t = MapFx_ResolveOwner(
        findObjectById(((cf::CfObjectActor*)self->mPlayer)->CObjectParam_getSelfObjectId()));
    CtrlActSrc* src;
    if (t != 0) {
        src = (CtrlActSrc*)t;
    } else {
        src = 0;
    }
    if (src == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    switch (self->mFlags58.mPhase) {
    case 0:
        // Fixed-duration setup: snapshot the source position/facing, set the
        // timer from the constants, pick the facing direction, then fall into
        // the phase-1 decay.
        {
            u32 flags = self->mPlayer->mField3F00;
            if (((u32)__cntlzw((u32)__cntlzw(flags & 2) >> 5) >> 5) != 0) {
                self->mField14 = 0.5f;
            } else {
                self->mField14 = 1.0f;
            }
            f32 f31;
            f32 f30;
            f30 = 0.0f;
            f31 = 10.0f;
            ml::CVec3* pos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
            self->mPos30 = *(ml::CVec3*)pos;
            self->mField48 = ((cf::CfObjectActor*)src)->CfObject_getMoveHeadAngle();
            self->mField54 = f31;
            self->mField50 = f30;
            ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
            nw4r::math::VEC3 diff =
                *(nw4r::math::VEC3*)ppos - *(nw4r::math::VEC3*)self->mPos30;
            ml::CVec3 d(diff.x, diff.y, diff.z);
            f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
            self->mField4C = 0.024543693f * ang;
            snapFacingAng(self);
            self->mFlags58.mPhase = self->mFlags58.mPhase + 1;
            // fallthrough
        }
    case 1: {
        f32 dt = Scn_GetFrameDelta(gmScene);
        self->mField54 -= 0.033333335f * dt;
        if (self->mField54 <= 0.0f) {
            self->mField14 = 0.0f;
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            break;
        }
        f32 f31 = 30.0f * ml::deg2rad;
        f32 f30 = 180.0f * ml::deg2rad;
        ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        nw4r::math::VEC3 diff =
            *(nw4r::math::VEC3*)ppos - *(nw4r::math::VEC3*)self->mPos30;
        ml::CVec3 d(diff.x, diff.y, diff.z);
        f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
        f32 f2;
        f32 f3 = 0.024543693f * ang;
        // Wrap the facing reference
        // into (-pi, pi], then check the delta is within the wobble band.
        f2 = self->mField48 + f30;
        while (ml::pi <= f2) f2 -= ml::tau;
        while (f2 < -ml::pi) f2 += ml::tau;
        f2 = f3 - f2;
        while (ml::pi <= f2) f2 -= ml::tau;
        while (f2 < -ml::pi) f2 += ml::tau;
        int inRange;
        if ((-f31 <= f2 && f2 <= 0.0f)
            || (0.0f <= f2 && f2 <= f31)) {
            inRange = 1;
        } else {
            inRange = 0;
        }
        if (inRange != 0) {
            self->mField14 = 0.0f;
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        } else {
            testFacingGap(self, src);
        }
        break;
    }
    default:
        break;
    }
}

void loadActionSrc(cf::CtrlAct* self) {
    // Declared first so MWCC's saved-register coloring matches retail
    // (same idiom as setupActTimer/updateActMain).
    CtrlActSrc* src;
    int blocked;
    {
        u32 local = *(u32*)((cf::CObjectState*)((cf::CfObjectActor*)self->mPlayer)->CActorState::unk4)->getStateData();
        if (testActorStatus(self->mPlayer, &local, 0x807) == 0) {
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            return;
        }
    }
    void* t = MapFx_ResolveOwner(
        findObjectById(((cf::CfObjectActor*)self->mPlayer)->CObjectParam_getSelfObjectId()));
    if (t != 0) {
        src = (CtrlActSrc*)t;
    } else {
        src = 0;
    }
    if (src == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
        return;
    }
    // Facing angle (retail f31) and sine (retail f30) stay live across every
    // probe below. The probe offset (0,0,D68) is materialized before the trig
    // calls, then rotated around Y by the facing and scaled so the ground
    // probe point tracks the terrain height at the source.
    f32 angle = ((cf::CfObjectActor*)src)->CfObject_getMoveHeadAngle();
    ml::CVec3 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = -1.0f;
    f32 sin = nw4r::math::SinFIdx(40.743664f * angle);
    f32 cos = nw4r::math::CosFIdx(40.743664f * angle);
    // In-place Y-rotation of v: x' = -sin*x + cos*z, z' = cos*x + sin*z.
    f32 vx = v.x;
    f32 vz = v.z;
    v.x = -sin * vx + 0.0f * v.y + cos * vz;
    v.y = 0.0f * vx + 1.0f * v.y + 0.0f * vz;
    v.z = cos * vx + 0.0f * v.y + sin * vz;
    float* h = self->mPlayer->table->method1C0(self->mPlayer);
    f32 scale = 0.9f * (h[0] + src->mField44D8);
    v.x = v.x * scale;
    v.y = v.y * scale;
    v.z = v.z * scale;
    ml::CVec3* pos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
    ml::CVec3 sumA = *(ml::CVec3*)pos + v;
    ml::CVec3 point = sumA;
    int r0;
    if (self->checkBlockedProbe(&sumA) != 0) {
        blocked = 1;
        ml::CVec3 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        ml::CVec3 probe = point + up;
        ml::CVec3 probeCopy = probe;
        if (ScnRes_VertRayForward_E398(&probeCopy, 0x40004a05, 0, 0, -3.0f,
                          lbl_eu_8066AF20) != 0) {
            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                blocked = 0;
            }
        }
        if (blocked != 0) {
            r0 = 1;
        } else if (self->probeTargetReset(&point, 1) != 0) {
            r0 = 0;
        } else {
            r0 = 1;
        }
    } else {
        r0 = 0;
    }
    if (r0 != 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
    } else {
        ((cf::CfObjectActor*)self->mPlayer)->CfObject_setMoveTargetVec(&point);
        ((cf::CfObjectActor*)self->mPlayer)->CfObject_setMoveYaw(angle);
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
    }
}

// Target us-800d61d8. Idle-facing update: when the 0x807 control gate is
// clear, reset the 0x30 state block; otherwise decay the action timer and
// re-aim at the current facing target while the timer is live (vf25 probe),
// with the aim/fx state value written from either the success or failure
// path.
void ctrlActHandleCase4Move(cf::CtrlAct* self) {
    cf::CfObjectActor* player = ((cf::CfObjectActor*)self->mPlayer);
    u32 id = *(u32*)((cf::CObjectState*)player->CActorState::unk4)->getStateData();
    u32 local = id;
    if (testActorStatus(player, &local, 0x807) == 0) {
        memset(&self->mPos30, 0, 0x2c);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
    } else {
        f32 next = self->mField54 - 0.033333335f * Scn_GetFrameDelta(gmScene);
        self->mField54 = next;
        if (next > 0.0f) {
            ml::CVec3 vec;
            if (self->faceTargetVec(&vec) != 0) {
                f32 az = vec.z;
                f32 ax = vec.x;
                f32 ang = nw4r::math::Atan2FIdx(ax, az);
                f32 v = 0.024543693f * ang;
                self->mField14 = 0.5f;
                self->mFieldC = v;
                self->mField10 = v;
            } else {
                self->mField14 = 0.0f;
            }
        } else {
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            self->mField14 = 0.0f;
        }
    }
}

int cf::CtrlAct::faceTargetVec(ml::CVec3* out) { return 0; }

void ctrlActClearState30(void* self) {
    memset(&((cf::CtrlAct*)self)->mPos30, 0, 0x2C);
    requestItemLoad(reinterpret_cast<CfMapItemLoader*>(((cf::CtrlAct*)self)->mPlayer), 0x40);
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
void ctrlActSetupActionKind(cf::CtrlAct* self, u32 kindParam, int param2) {
    memset(&self->mPos30, 0, 0x2c);
    self->mFlags58.mKind = kindParam;
    self->mFlags58.mBit15 = 1;
    self->mField3C = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->x;
    self->mField40 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->y - 999.0f;
    self->mField44 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->z;
    // Kind dispatch: retail lowers this as two equality-cascade switches
    // over cached register subjects (kind, then param2).
    // Retail lowers both ladders as switch-style compare cascades with the
    // case bodies grouped after the full test sequence.
    switch (self->mFlags58.mKind) {
    case 3:
        self->mFlags58.mParam = param2;
        break;
    case 4:
    case 0xa:
        self->mField54 = 2.0f;
        break;
    case 2:
        switch (param2) {
        case 0x28:
            self->mFlags58.mParam = 5;
            break;
        case 0x29:
            self->mFlags58.mParam = 0xa;
            break;
        case 0x2a:
            self->mFlags58.mParam = 0xf;
            break;
        case 0x2b:
            self->mFlags58.mParam = 0x14;
            break;
        case 0x2c:
            self->mFlags58.mParam = 0x19;
            break;
        default:
            self->mFlags58.mParam = 5;
            break;
        }
        break;
    default:
        break;
    }
}

void ctrlActUpdateData70(void* obj) {
    struct __attribute__((packed)) Data70 {
        float f70;
        unsigned short u74;
        unsigned short u76;
        unsigned char u78;
        unsigned char u79;
        unsigned char u7a;
        unsigned char u7b;
    };
    Data70* data = (Data70*)&((cf::CtrlAct*)obj)->mField70;
    unsigned short temp = data->u74;
    f32 v = 1.0f;  // 1.0f (SDA2 float pool)
    data->u78 = 0;
    data->u7b = 0;
    data->f70 = v;
    data->u7a = 0;
    data->u79 = 0;
    data->u76 = 0;
    data->u74 = temp & 0x2000;
}

// Target us-800d6514. Facing picker: when the player's 0x3F00 bit 1 is set,
// scan three enum-list candidates for the actors nearest to the player (via
// the voice positions), aim at the nearer of the first two and latch the turn
// direction into mAngleState (wrapped into (-pi, pi]); otherwise - or with no
// candidates - pick a random turn.
void aimNearestFoe(cf::CtrlAct* self) {
    CtrlActPlayerView* player = self->mPlayer;
    if (((u32)__cntlzw((u32)__cntlzw(player->mField3F00 & 2) >> 5) >> 5) != 0) {
        void* list[3] = {0, 0};
        f32 mags[3] = {0.0f, 0.0f};
        static const u32 masks[3] = {0x10, 0x100000,
                                     0x200000}; // name-guess: retail .rodata enum filter masks
        ml::CVec3 vecs[3];
        int count = 0;
        for (int i = 0; i < 3; i++) {
            void* candidate = 0;
            CfEnumListHolder holder;
            CfEnumList* lst = (CfEnumList*)holder.get();
            startEnumObjects(lst, masks[i], 0);
            lst = (CfEnumList*)holder.get();
            int id = (int)(intptr_t)findFirstCleanObjectId(lst);
            if (id != 0) {
                void* actor = findObjectById(id);
                if (actor != 0) {
                    actor = (u8*)actor - 0x3E9C;
                }
                candidate = actor;
            }
            if (candidate != 0 && candidate != (void*)player) {
                list[count] = candidate;
                ml::CVec3* playerPos = ((cf::CfObjectActor*)player)->CfObject_getPosVector();
                ml::CVec3* candPos =
                    ((cf::CfObjectActor*)candidate)->CfObject_getPosVector();
                ml::CVec3 diff;
                nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                                    (const nw4r::math::VEC3*)candPos,
                                    (const nw4r::math::VEC3*)playerPos);
                vecs[count] = diff;
                mags[count] = PSVECMag((const Vec*)&vecs[count]);
                count++;
            }
        }
        if (count == 0) {
            if (ml::math::mtRand(2) == 0) {
                self->mFlags58.mAngleState = 1;
            } else {
                self->mFlags58.mAngleState = 0;
            }
            return;
        }
        int sel = 0;
        if (count == 2 && mags[0] > mags[1]) {
            sel = 1;
        }
        ml::CVec3* playerPos = ((cf::CfObjectActor*)player)->CfObject_getPosVector();
        ml::CVec3 diff2;
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff2,
                            (const nw4r::math::VEC3*)&self->mPos30,
                            (const nw4r::math::VEC3*)playerPos);
        ml::CVec3 d2 = diff2;
        f32 a1 = nw4r::math::Atan2FIdx(d2.x, d2.z);
        f32 f31 = 0.024543693f * a1;
        f32 a2 = nw4r::math::Atan2FIdx(vecs[sel].x, vecs[sel].z);
        f32 f1 = 0.024543693f * a2;
        f32 delta = f31 - f1;
        while (delta >= ml::pi) delta -= ml::tau;
        while (delta < -ml::pi) delta += ml::tau;
        if (delta >= 0.0f) {
            self->mFlags58.mAngleState = 0;
        } else {
            self->mFlags58.mAngleState = 1;
        }
        return;
    }
    if (ml::math::mtRand(2) == 0) {
        self->mFlags58.mAngleState = 1;
    } else {
        self->mFlags58.mAngleState = 0;
    }
}

// Target us-800d6850. Facing-angle update: derive the facing delta from the
// player position vs the 0x30 position block, then pick the facing-state
// table (kind 6/5) for the 0x48 base angle, wrap both deltas into (-pi, pi]
// and latch the chosen delta's sign into the 0x58 angle-state bits.
void snapFacingAng(cf::CtrlAct* self) {
    ml::CVec3* pos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
    ml::CVec3 diff;
    nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff,
                        (const nw4r::math::VEC3*)pos,
                        (const nw4r::math::VEC3*)&self->mPos30);
    ml::CVec3 d = diff;
    f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
    u32 kind = self->mFlags58.mKind;
    f32 f3 = 0.024543693f * ang;
    f32 f4, f2;
    if (kind == 6) {
        f4 = self->mField48 + gCtrlActFacingAnglePair[0];
        f2 = self->mField48 + gCtrlActFacingAnglePair[1];
    } else if (kind == 5) {
        f4 = self->mField48 + gCtrlActFacingAngles[0];
        f2 = self->mField48 + gCtrlActFacingAngles[1];
    }
    while (ml::pi <= f4) f4 -= ml::tau;
    while (f4 < -ml::pi) f4 += ml::tau;
    while (ml::pi <= f2) f2 -= ml::tau;
    while (f2 < -ml::pi) f2 += ml::tau;
    f4 = f3 - f4;
    f2 = f3 - f2;
    while (ml::pi <= f4) f4 -= ml::tau;
    while (f4 < -ml::pi) f4 += ml::tau;
    while (ml::pi <= f2) f2 -= ml::tau;
    while (f2 < -ml::pi) f2 += ml::tau;
    f32 s1 = f4;
    if (f4 < 0.0f) {
        s1 = f4 * -1.0f;
    }
    f32 s2 = f2;
    if (f2 < 0.0f) {
        s2 = f2 * -1.0f;
    }
    // Pick the delta with the larger wrapped magnitude.
    if (s1 >= s2) {
        f4 = f2;
    }
    if (f4 >= 0.0f) {
        self->mFlags58.mAngleState = 1;
    } else {
        self->mFlags58.mAngleState = 0;
    }
}

int testFacingGap(cf::CtrlAct* self, CtrlActSrc* src) {
    // Facing helper shared by the action handlers. Re-aims the target angle
    // at the action source, wraps the heading into (-pi, pi], latches the
    // heading-band flags into the 0x04 word, then projects a unit circle
    // along the facing and probes the collision height before deciding
    // whether the action state must be cleared (return 0) or kept (1).
    // Retail indexes the facing table with flag-word bits 18-19
    // (rlwinm rX, rX, 10, 28, 29) - the upper half of mParam.
    f32 f31 = gCtrlActFacingAngles[(self->mFlags58.mParam >> 4) & 3];
    ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
    ml::CVec3* spos = ((cf::CfObjectActor*)src)->CfObject_getPosVector();
    // Retail spills each difference twice (paired store + component
    // copies), reproduced here with an explicit intermediate.
    ml::CVec3 diff1 = *(ml::CVec3*)spos - *(ml::CVec3*)ppos;
    ml::CVec3 d1 = diff1;
    f32 ang = nw4r::math::Atan2FIdx(diff1.x, diff1.z);
    self->mField10 = 0.024543693f * ang;
    ml::CVec3* ppos2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
    ml::CVec3 diff2 = self->mPos30 - *(ml::CVec3*)ppos2;
    ml::CVec3 d2 = diff2;
    f32 ang2 = nw4r::math::Atan2FIdx(diff2.x, diff2.z);
    f32 f1 = 0.024543693f * ang2;
    f32 f3 = f1 + f31;
    while (ml::pi <= f3) f3 -= ml::tau;
    while (f3 < -ml::pi) f3 += ml::tau;
    int band800 = 0;
    int band400 = 0;
    int band2000 = 0;
    int band1000 = 0;
    f32 f1b = f31 * ml::rad2deg;
    self->mFieldC = f3;
    if (f1b > 35.0f && f1b < 140.0f) band800 = 1;
    if (f1b < -35.0f && f1b > -140.0f) band400 = 1;
    if (f1b < -35.0f && f1b >= 35.0f) band2000 = 1;
    if (f1b < 140.0f || f1b > -140.0f) band1000 = 1;
    if (band800) {
        self->mField4 |= 0x800;
    } else {
        self->mField4 &= ~0x800;
    }
    if (band400) {
        self->mField4 |= 0x400;
    } else {
        self->mField4 &= ~0x400;
    }
    if (band2000) {
        self->mField4 |= 0x2000;
    } else {
        self->mField4 &= ~0x2000;
    }
    if (band1000) {
        self->mField4 |= 0x1000;
    } else {
        self->mField4 &= ~0x1000;
    }
    if (band800 || band400) {
        self->mFlags58.mBit13 = 1;
    } else {
        self->mFlags58.mBit13 = 0;
    }
    // Project the unit circle along the stored facing: build the Y-rotation
    // from mFieldC, rotate the (0, 0, 1) local, then scale it and add the
    // player position for the collision probe.
    f32 f30 = self->mFieldC;
    f32 f1c = 40.743664f * f30;
    self->mFlags58.mBit14 = 1;
    ml::CVec3 v(0.0f, 0.0f, 1.0f);
    f32 sin = nw4r::math::SinFIdx(f1c);
    f32 cos = nw4r::math::CosFIdx(40.743664f * f30);
    ml::CMat33 mat(cos, 0.0f, sin,
                   0.0f, 1.0f, 0.0f,
                   -sin, 0.0f, cos);
    v = ml::CVec3(mat.m[0][0] * v.x + mat.m[0][2] * v.z,
                  mat.m[1][1] * v.y,
                  mat.m[2][0] * v.x + mat.m[2][2] * v.z);
    ml::CVec3 scaled = v * 1.0f;
    ml::CVec3* ppos3 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
    ml::CVec3 sum = *(ml::CVec3*)ppos3 + scaled;
    if (self->probeTargetReset(&sum, 1) == 0) {
        ml::CVec3 offset(0.0f, 1.0f, 0.0f);
        ml::CVec3 probe = sum + offset;
        int probeClear = 1;
        if (ScnRes_VertRayForward_E398(&probe, 0x4a05, 0, 0, -3.0f,
                          lbl_eu_8066AF20) != 0) {
            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                probeClear = 0;
            }
        }
        if (probeClear != 0) {
            self->mField14 = 0.0f;
            memset(&self->mPos30, 0, 0x2c);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(self->mPlayer), 0x40);
            return 0;
        }
    }
    return 1;
}

int cf::CtrlAct::checkBlockedProbe(ml::CVec3* out) { return 0; }

int cf::CtrlAct::probeTargetReset(ml::CVec3* out, int flag) { return 0; }

// Target us-800d6fd0. Facing-clearance probe: gate on the player's 0x3374
// bit 15 and a live battle target, project a unit circle along mFieldC at the
// player position, and scan the collision results for the highest point below
// the probe - if the tallest hit leaves a gap wider than the threshold the
// facing is clear (return 0).
int isMoveBlocked(cf::CtrlAct* self) {
    if ((self->mPlayer->mField3374 & 0x10000) != 0) {
        CtrlPlayerSub3F60* target = self->mPlayer->mField3F60;
        if (target != 0 && target->mField4F8 > 0.0f) {
            f32 cos = nw4r::math::CosFIdx(self->mFieldC * 40.743664f);
            f32 sin = nw4r::math::SinFIdx(self->mFieldC * 40.743664f);
            ml::CVec3 local(sin, 0.0f, cos);
            ml::CVec3 pos =
                *((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
            ml::CVec3 sum = pos + local;
            if (ScnRes_VertRayForward_E398(&sum, 0x4a11, 0, 1, 4.0f,
                              lbl_eu_8066AF20) != 0) {
                int best = -1;
                f32 bestY = -1e+06f;
                // Retail scans with an unsigned counter here but a signed
                // one in the second pass.
                for (u32 i = 0; i < (u32)ScnRes_GetEntryCount_E4AC(); i++) {
                    if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(i))->y
                        >= 0.0f) {
                        if (bestY > ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                            bestY = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                            best = i;
                        }
                    }
                }
                if (best >= 0 && ScnRes_EntryFlagThunk_E5A4(0x40000, best) != 0) {
                    f32 low = bestY - 100.0f;
                    for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
                        if (best != i && bestY > ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y
                            && low < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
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
    self->mField14 = 0.0f;
    return 1;
}

// Target us-800d7208. Height-clearance check for the facing direction:
// probe a unit circle along mFieldC at the player position, find the highest
// collision hit; depending on its height vs the player, gate on 0x40000/0x20000
// flags and the target's 0x4EC bit 8, and latch the result into mField74.
int testHeightGap(cf::CtrlAct* self, int flag) {
    self->mField74 &= 0xfff1;
    CtrlPlayerSub3F60* target = self->mPlayer->mField3F60;
    if (target != 0) {
    f32 cos = nw4r::math::CosFIdx(self->mFieldC * 40.743664f);
    f32 y;
    f32 z;
    z = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->z
        + 0.8f * cos;
    y = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->y + 2.0f;
    f32 sin = nw4r::math::SinFIdx(self->mFieldC * 40.743664f);
    ml::CVec3 local;
    local.x = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->x
              + 0.8f * sin;
    local.y = y;
    local.z = z;
    if (ScnRes_VertRayForward_E398(&local, 0x4a05, 0, 1, -13.0f,
                      lbl_eu_8066AF20) != 0) {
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
                f32 py = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->y;
                if (bestY <= py) {
                    return 1;
                }
            }
            self->mField74 |= 2;
            if (ScnRes_EntryFlagThunk_E5A4(0x40000, best) != 0) {
                f32 low = bestY - 100.0f;
                for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
                    if (best != i && bestY > ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y
                        && low < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                        low = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    }
                }
                if (bestY - low > target->mField508) {
                    self->mField74 |= 8;
                    return 1;
                }
            }
        }
        if (ScnRes_EntryFlagThunk_E5A4(0x20000, best) != 0) {
            if ((target->mField4EC & 0x100) == 0) {
                self->mField74 |= 4;
                return 1;
            }
        }
    } else {
        return 1;
    }
    return 0;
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
void tickTargetAct(cf::CtrlAct* self, ml::CVec3* pos,
                              CtrlActSrc* src, int flag) {
    ml::CVec3* target = pos;
    if (flag != 0) {
        self->mField7B = 0;
        self->mField74 &= 0xF83F;
    } else if ((self->mField74 & 0x40) != 0) {
        target = &self->mPos60;
        if ((self->mField74 & 0x180) != 0) {
            // Probe countdown: every 16th tick past 30 casts an up-offset
            // segment probe from the mPos60 block and latches the result
            // into the countdown itself.
            self->mField7B++;
            if ((u8)self->mField7B >= 0x1e
                && ((u8)self->mField7B & 0xf) == 0xf) {
                ml::CVec3 sum =
                    self->mPos60 +
                    ml::CVec3(0.0f, 0.5f,
                              0.0f);
                // Pre-compute the range object so the world-pointer load
                // lands last (right before the call) like retail.
                u8* rangeObj = (u8*)self->mPlayer + 0x44A8;
                if (Coli_SweepSegNodes(sEneColiProbe, rangeObj, &sum, 0,
                                  0) != 0) {
                    self->mField7B = 0x78;
                }
            }
            if (self->mField7B >= 0x78) {
                self->mField7B = 0;
                self->mField74 &= 0xFC3F;
            } else {
                ml::CVec3* pp = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
                ml::CVec3 diff = *(ml::CVec3*)pp - self->mPos60;
                if (diff.x * diff.x + diff.z * diff.z <= 2.25f) {
                    self->mField7B = 0;
                    if (self->mField74 & 0x80) {
                        self->mField74 = (self->mField74 | 0x200) & ~0x80;
                    } else {
                        self->mField74 &= 0xFC3F;
                    }
                }
            }
        }
        if ((self->mField74 & 0x200) != 0) {
            // Two-step facing scan: for each of two candidate directions
            // (alternating +1/-1), probe the segment from the player
            // position and walk it with vf26; the first success commits the
            // target block into mPos60 and the 0x100 latch.
            u16 save455A = src->mField455A;
            src->mField455A = 1;
            f32 f30 = 0.5f * ml::quarterpi;
            f32 f29 = ml::quarterpi;
            f32 f24 = 40.743664f;
            f32 f26 = 0.0f;
            f32 f27 = 1.0f;
            f32 f28 = 5.0f;
            int missFlag = 1;
            for (int i = 0; i < 2; i++) {
                f32 dir = (i & 1) ? 1.0f : -1.0f;
                f32 t = (f32)(int)(self->mField7B & 1);
                f32 f23 = dir * (f30 * t + f29) + self->mField6C;
                f32 cosv = nw4r::math::CosFIdx(f24 * f23);
                f32 sinv = nw4r::math::SinFIdx(f24 * f23);
                ml::CVec3 dirVec(sinv, f26, cosv);
                f32 pz = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->z;
                f32 py = 1.0f +
                         ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->y;
                f32 px = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->x;
                ml::CVec3 pos2(px, py, pz);
                ml::CVec3 scaled = dirVec * f28;
                ml::CVec3 sum = pos2 + scaled;
                ml::CVec3 probe = sum;
                u8* rangeObj = (u8*)self->mPlayer + 0x44A8;
                if (ColiWalkSegment(sEneColiProbe, rangeObj, &pos2,
                                  &probe, 0, 0, 0) == 0) {
                    if (self->probeTargetReset(&probe, 1) != 0) {
                        self->mField7B = 0;
                        missFlag = 0;
                        self->mField74 = (self->mField74 & ~0x200) | 0x100;
                        self->mPos60 = probe;
                        break;
                    }
                }
            }
            src->mField455A = save455A;
            if (missFlag != 0) {
                self->mField7B++;
                if ((u8)self->mField7B >= 2) {
                    self->mField7B = 0;
                    self->mField74 &= 0xFC3F;
                }
                ml::CVec3* pp = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
                ml::CVec3 diff = *(ml::CVec3*)pp - self->mPos60;
                if (diff.x * diff.x + diff.z * diff.z <= 0.25f) {
                    target = pos;
                }
            }
        }
    } else {
        // Facing-resolve branch: probe along the player's base-facing
        // direction; on a hit, refresh the mPos60 block from the player
        // position plus the facing offset and walk it with vf26.
        u16 save455A = src->mField455A;
        src->mField455A = 1;
        f32 facing = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getMoveHeadAngle();
        f32 cosv = nw4r::math::CosFIdx(40.743664f * facing);
        f32 sinv = nw4r::math::SinFIdx(40.743664f * facing);
        ml::CVec3 dirVec(sinv, 0.0f, cosv);
        f32 pz = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->z;
        f32 py =
            1.0f + ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->y;
        f32 px = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector()->x;
        ml::CVec3 pos2(px, py, pz);
        ml::CVec3 scaled = dirVec * 2.0f;
        ml::CVec3 sum = pos2 + scaled;
        ml::CVec3 probe = sum;
        int hit = 0;
        u8* rangeObj = (u8*)self->mPlayer + 0x44A8;
        if (ColiWalkSegment(sEneColiProbe, rangeObj,
                          &pos2, &probe, 0, 0, 0) == 0) {
            f32 scale =
                (self->mField74 & 0x400) ? 1.2f
                                         : 1.6f;
            ml::CVec3 scaled2 = dirVec * scale;
            pos2.y = pos2.y + 0.5f;
            ml::CVec3 sum2 = pos2 + scaled2;
            ml::CVec3 probe2 = sum2;
            u8* rangeObj2 = (u8*)self->mPlayer + 0x44A8;
            if (Coli_WalkQuery(sEneColiProbe, rangeObj2, &probe2, 0, 0,
                              0) != 0) {
                hit = 1;
            } else {
                if (self->mField74 & 0x400) {
                    self->mField74 &= ~0x400;
                } else {
                    self->mField74 |= 0x400;
                }
            }
        } else {
            hit = 1;
        }
        if (hit != 0) {
            self->mField7B++;
            if ((u8)self->mField7B >= 0x1e) {
                self->mField7B = 0;
                f32 facing2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getMoveHeadAngle();
                self->mField6C = facing2;
                f32 ang = facing2 + ml::pi;
                f32 cosv2 = nw4r::math::CosFIdx(40.743664f * ang);
                f32 sinv2 = nw4r::math::SinFIdx(40.743664f * ang);
                ml::CVec3 dir3(sinv2, 0.0f, cosv2);
                ml::CVec3 scaled3 = dir3 * 3.0f;
                ml::CVec3* pp = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
                ml::CVec3 sum3 = *(ml::CVec3*)pp + scaled3;
                ml::CVec3 newPos = sum3;
                self->mPos60 = newPos;
                if (self->probeTargetReset(&self->mPos60, 1) != 0) {
                    target = &self->mPos60;
                    self->mField74 |= 0xC0;
                }
            }
        } else {
            self->mField7B = 0;
        }
        src->mField455A = save455A;
    }
    // .L_800D7D50: mParam countdown, or re-aim through vf23 when the
    // countdown is clear.
    if (self->mField74 & 0x1000) {
        self->mField14 = 0.0f;
        u8 param = self->mFlags58.mParam;
        if (param - 1 > 0) {
            self->mFlags58.mParam = param - 1;
        } else {
            self->mField74 &= ~0x1000;
        }
    } else {
        u8 x8;
        ml::CVec3 outE4;
        if (self->computeAimVec(&outE4, &x8, target, 1, 0) != 0) {
            f32 f23 = 0.024543693f *
                      nw4r::math::Atan2FIdx(outE4.x, outE4.z);
            self->mFieldC = f23;
            if (testHeightGap(self, 0) != 0) {
                if (self->mField74 & 0x8) {
                    self->mFieldC = f23;
                    self->mField14 = 0.0f;
                    self->mField79 = 0;
                } else if (!(self->mField74 & 0x2)) {
                    u8 old = self->mField79;
                    self->mField79 = old + 1;
                    if ((s8)old >= 0x28) {
                        self->mField79 = 0x2D;
                        self->mFieldC = f23;
                        self->mField14 = 0.0f;
                    }
                }
            } else {
                self->mField79 = 0;
            }
            if (x8 != 0) {
                if (self->mField14 != 0.0f) {
                    ml::CVec3* pp = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
                    f32 dx = pos->x - pp->x;
                    ml::CVec3* pp2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
                    f32 dz = pos->z - pp2->z;
                    f32 r = self->mPlayer->mField44D8;
                    if (dx * dx + dz * dz <= 2.0f * r) {
                        self->mFlags58.mParam = 0x3C;
                        self->mField74 |= 0x1000;
                        self->mField14 = 0.0f;
                    }
                }
            }
            self->mField10 = self->mFieldC;
        } else {
            self->mField79 = 0;
            f32 f23 = 0.024543693f *
                      nw4r::math::Atan2FIdx(outE4.x, outE4.z);
            self->mFieldC = f23;
            if (testHeightGap(self, 0) != 0) {
                self->mFieldC = f23;
                self->mField14 = 0.0f;
            }
            if (self->mField14 != 0.0f) {
                ml::CVec3* pp = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
                f32 dx = pos->x - pp->x;
                ml::CVec3* pp2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
                f32 dz = pos->z - pp2->z;
                f32 r = self->mPlayer->mField44D8;
                if (dx * dx + dz * dz <= 2.0f * r) {
                    self->mFlags58.mParam = 0x3C;
                    self->mField74 |= 0x1000;
                    self->mField14 = 0.0f;
                }
            }
            self->mField10 = self->mFieldC;
        }
    }
}

void scanPlayerTgt(cf::CtrlAct* self, ml::CVec3* pos) {
    int segProbe = 0;
    ml::CVec3 out;
    u8 x8;
    if ((self->mPlayer->mField3374 & 0x100) != 0) {
        // Probe countdown: tick the 0x78 counter; on expiry reset it and cast
        // an up-offset segment probe between the player and the target.
        segProbe = 1;
        u8 c = self->mField78;
        self->mField78 = c - 1;
        if ((s8)c > 0) {
            goto probe_done;
        }
        self->mField78 = 0x78;
        ml::CVec3 offset;
        offset.x = 0.0f;
        offset.y = 1.5f;
        offset.z = 0.0f;
        ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        ml::CVec3 playerProbe = *(ml::CVec3*)ppos + offset;
        ml::CVec3 targetProbe = *pos + offset;
        if (ScnRes_SegQueryForward_E348(&playerProbe, &targetProbe, 0x44A11, 0, 0) != 0) {
            self->mField74 &= ~1;
        } else {
            self->mField74 |= 1;
        }
    }
probe_done:
    // Dispatch: when the bit-0 flag is set, clear bit 5 and aim once;
    // otherwise aim through vf23 and, when it rejects, walk the probe
    // counters (0x7B) and clear the facing when the target is close.
    if (self->mField74 & 1) {
        self->mField74 &= ~0x20;
        self->computeAimVec(&out, &x8, pos, 1, 1);
        goto finish;
    }
    if (self->computeAimVec(&out, &x8, pos, 1, 0) != 0) {
        self->mField7B = 0;
        self->mField74 &= ~0x820;
        goto finish;
    }
    self->mField74 |= 0x20;
    if (segProbe == 0) {
        f32 cos = nw4r::math::CosFIdx(self->mFieldC * 40.743664f);
        ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        f32 f29 = 0.5f * cos + ppos->z;
        ml::CVec3* ppos2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        f32 f30 = 2.0f + ppos2->y;
        f32 sin = nw4r::math::SinFIdx(self->mFieldC * 40.743664f);
        ml::CVec3* ppos3 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        f32 fx = 0.5f * sin + ppos3->x;
        ml::CVec3 local2;
        local2.x = fx;
        local2.y = f30;
        local2.z = f29;
        if (ScnRes_VertRayForward_E398(&local2, 0x4a11, 0, 0, -13.0f,
                          lbl_eu_8066AF20) != 0) {
            u16 v = self->mField74;
            if (v & 0x400) {
                self->mField14 = 0.0f;
                CtrlPlayerSub3F60* target = self->mPlayer->mField3F60;
                if (target != 0 && (target->mField4EC & 1) == 0) {
                    self->mField7B = self->mField7B + 1;
                } else {
                    self->mField7B = self->mField7B + 2;
                }
                if (self->mField7B >= 0x3C) {
                    self->mField7B = 0;
                    self->mField74 &= ~0x800;
                }
            } else {
                CtrlPlayerSub3F60* target = self->mPlayer->mField3F60;
                if (target != 0 && (target->mField4EC & 1) != 0) {
                    self->mField7B = self->mField7B + 1;
                    if (self->mField7B >= 0xF) {
                        self->mField7B = 0;
                        self->mField74 = v | 0x800;
                    }
                } else {
                    self->mField7B = 0;
                }
            }
        } else {
            self->mField14 = 0.0f;
        }
    }
    {
        ml::CVec3* ppos = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        f32 dx = pos->x - ppos->x;
        ml::CVec3* ppos2 = ((cf::CfObjectActor*)self->mPlayer)->CfObject_getPosVector();
        f32 dz = pos->z - ppos2->z;
        f32 dist2 = dx * dx + dz * dz;
        f32 r2 =
            self->mPlayer->mField44D8 * self->mPlayer->mField44D8;
        if (dist2 <= r2) {
            self->mField14 = 0.0f;
        }
    }
finish:
    f32 ang = nw4r::math::Atan2FIdx(out.x, out.z);
    f32 v = 0.024543693f * ang;
    self->mFieldC = v;
    ((cf::CfObjectActor*)self->mPlayer)->CfObject_setMoveHeadAngle(v);
}


// --- hard-symbol stubs (scaffold_hard_symbols) ---
// Static init: fill the facing tables with scaled defaults -
// gCtrlActFacingAngles[0..3] (index 2 untouched) and
// gCtrlActFacingAnglePair[0..1].
void sinit_800D79B4() {
    f32 a = 90.0f * ml::deg2rad;
    f32 b = -90.0f * ml::deg2rad;
    f32 c = 180.0f * ml::deg2rad;
    f32 d = 170.0f * ml::deg2rad;
    f32 e = -170.0f * ml::deg2rad;
    gCtrlActFacingAngles[0] = a;
    gCtrlActFacingAngles[1] = b;
    gCtrlActFacingAngles[3] = c;
    gCtrlActFacingAnglePair[0] = d;
    gCtrlActFacingAnglePair[1] = e;
}
