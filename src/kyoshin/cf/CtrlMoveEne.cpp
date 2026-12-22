// Auto-scaffolded catalog TU for kyoshin/cf/CtrlMoveEne
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/code_800B06A4Api.hpp"  // lookupCA0BySelf
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical getInstance/initPadSubSystem
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <stddef.h>
#include "monolib/scn/CScn.hpp"

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CtrlActApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// From CtrlNpc.cpp (do not include CtrlNpc.hpp here - its C-ABI decls
// clash with CtrlMoveEne.hpp on ColiSetAxisBlockInverse / scnImN4DynStart).


// Rate selectors indexed by the bdat move state (+0x50 / +0x5C): each one
// writes the next state timer and the move rate.
static void (cf::CtrlMoveEne::*sRateSelectors[])(u32* timer, f32* rate) = {
    &cf::CtrlMoveEne::RateZeroFlat,
    &cf::CtrlMoveEne::RateDivisorSlot0,
    &cf::CtrlMoveEne::RateDivisorSlot12C,
    &cf::CtrlMoveEne::RateDivisorSlot258,
    &cf::CtrlMoveEne::RateDivisorSlot384,
    &cf::CtrlMoveEne::RateUnitFlat,
    &cf::CtrlMoveEne::RateUnitSlot12C,
    &cf::CtrlMoveEne::RateUnitSlot258,
    &cf::CtrlMoveEne::RateUnitSlot384,
    &cf::CtrlMoveEne::RateRandGate50Slot0,
    &cf::CtrlMoveEne::RateRandGate46Slot12C,
    &cf::CtrlMoveEne::RateRandGate3CSlot258,
    &cf::CtrlMoveEne::RateRandGate32Slot384,
    &cf::CtrlMoveEne::RateSelectDuel50,
    &cf::CtrlMoveEne::RateSelectTriple5A3C,
};

// Enemy move-controller constructor:
// ctor, installs the +0x48 vtable
// halfword / vector fields, seeds field_0x18A from mtRand(60), installs the
// +0x12C dispatch hook, forwards the move sub-object's +0xCC result to
// mHeading and raises the +0x800 flag.
cf::CtrlMoveEne::CtrlMoveEne(cf::CtrlEnemy* owner) : CtrlMoveBase(owner) {
    mMoveHook = 0;
    mStateFlags = 0;
    mMoveFlags = 0;
    mIdleTimer = 0;
    mEscapeTimer = 0;
    field_0x190 = 0;
    mApproachHeightTimer = 0;
    field_0x168 = 0.0f;
    field_0x178 = 0.0f;
    field_0x196 = 0;
    mBattleTickTimer = 0;
    mVec138 = ml::CVec3::zero;
    mVec144 = ml::CVec3::zero;
    mTargetHeight = 10.0f;
    mApproachHeight = 0.0f;
    field_0x19C = 0.0f;
    field_0x18A = (u16)ml::math::mtRand(0x3c);
    startMoveHeading();
    mFloatParam1 = 0.0f;
    mSpeedScaleTarget = 0.699999988079071f;
    mSpeedScaleSmoothed = 0.699999988079071f;
}

// Move-hook switches. -inline auto folds each one into its callers; the
// out-of-line copies are dead-stripped from retail. Evidence: retail .data
// keeps their ptmf constants (UpdateMoveHeading, UpdatePursuit, StepMoveList,
// UpdateFleeWander, RunMoveStateMachine) between the ctor's constant and
// CheckActorState's speed table, ahead of the inlined copies' constants.
// name-guess: startMoveHeading / startPursuit / startMoveList /
// startFleeWander / startStateMachine
void cf::CtrlMoveEne::startMoveHeading() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdateMoveHeading;
    mHeading = mpDataPtr->mPosObj->CfObject_getMoveHeadAngle();
    mMoveFlags |= 0x800;
}

void cf::CtrlMoveEne::startPursuit() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdatePursuit;
}

void cf::CtrlMoveEne::startMoveList() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::StepMoveList;
}

void cf::CtrlMoveEne::startFleeWander() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdateFleeWander;
}

void cf::CtrlMoveEne::startStateMachine() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::RunMoveStateMachine;
}

// Dispatches the +0x12C move hook when the movement sub-object's +0x8C slot
// reports a nonzero rate, the +0x12C hook is set, and CtrlMoveEne_CheckKeepMoving accepts.
void cf::CtrlMoveEne::dispatchMoveHook() {
    cf::CtrlMoveEne* ctrl = this;
    if (static_cast<cf::CfObjectMove*>(ctrl->mpDataPtr->mPosObj)->CfObject_getMoveSpeedRate() != 0.0f) {
        ctrl->syncPosition();
        ctrl->TickMoveControl();
        if (ctrl->mMoveHook != 0) {
            if (ctrl->CheckKeepMoving() != 0) {
                (ctrl->*ctrl->mMoveHook)();
            }
        }
    }
}

// Enemy move-controller per-frame update: the big
// battle-AI driver. It refreshes the controller state, orients the velocity
// toward the move-sub heading, runs the battle-object busy/HP gate, dispatches
// CtrlMoveEne_CheckActorState for the actor-word checks, runs the approach/ground-probe
// chain (actor lookup via findObjectById__Fi / MapFx_ResolveOwner, the collision
// height-band scan, the +0x192 timer), then the heading / +0x178 / +0x168
// pursuit gates, the player proximity scan and the mVec144 commit, the
// +0x8000 / +0x4 / +0x5 flag paths and finally the +0x31 battle event.
void cf::CtrlMoveEne::UpdateBattleAI() {
    this->syncPosition();
    this->mStateFlags &= 0x7F613E7F;
    if ((this->mStateFlags & 0x1000u) == 0) {
        if ((this->mStateFlags & 0x08000000u) == 0) {
            // Face the move-sub heading.
            cf::CfObject* sub = this->mpDataPtr->mPosObj;
            f32 h = sub->CfObject_getMoveHeadAngle();
            this->mVelocity.z =
                nw4r::math::CosRad(h);
            this->mVelocity.x =
                nw4r::math::SinRad(h);
            this->mVelocity.y = 0.0f;
        }
        s16 t = (s16)(this->mBattleTickTimer + 1);
        this->mBattleTickTimer = t;
        this->mStateFlags |= 0x08000000;
        if (t > 0x12C) {
            this->mBattleTickTimer = 0x12C;
        }
        cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(this->mpDataPtr->mPosObj);
        cf::CActorParam* actor = obj;
        cf::CActParamAnimGame* f60 =
            obj->mTarget[0];
        if (actor->CActorParam_isBattleLocked() != 0 && actor->CActorParam_getHp() <= 0.0f) {
            if (f60 != 0 && (this->mMoveFlags & 0x8u) != 0) {
                this->mStateFlags &= ~0x8000u;
                f60->setSnapFlags(0, 1, 0.0f);
                obj->CfObject_setMoveBusyState(0);
            }
            return;
        }
        int skipMark = 0;
        if (f60 != 0) {
            int actorStateOk = 1;
            u32 w = *obj->CActorState::unk4->getStateData();
            if (testActorStatus(obj, &w, 0xA) == 0) {
                u32 w2 = *obj->CActorState::unk4->getStateData();
                if (testActorStatus(obj, &w2, 0x9) == 0) {
                    actorStateOk = 0;
                }
            }
            this->CheckActorState(obj, 1, actorStateOk);
            u32 f180 = this->mMoveFlags;
            if ((f180 & 0x1C000000u) != 0) {
                if ((f180 & 0x8u) != 0) {
                    this->mStateFlags &= ~0x8000u;
                    u32 w3 = *obj->CActorState::unk4->getStateData();
                    if (testActorStatus(obj, &w3, 0x1C) != 0) {
                        f60->setSnapFlags(0, 1, 0.0f);
                        obj->CfObject_setMoveBusyState(0);
                    } else if ((this->mStateFlags & 0x800000u) != 0) {
                        f60->setSnapFlags(0, 1, 0.0f);
                        obj->CfObject_setMoveBusyState(0);
                    } else {
                        // Approach: resolve the action source and probe.
                        obj->CfObject_setMoveBusyState(1);
                        // +0x4C on Move subobject is CObjectParam::UVF5 (Fv id getter).
                        cf::CfObject* src = findObjectById(
                            obj->CObjectParam_getSelfObjectId());
                        cf::CfObjectActor* owner = MapFx_ResolveOwner(src);
                        if (owner != 0) {
                            ml::CVec3* p =
                                owner->CfObject_getPosVector();
                            f32 approachY = 1.5f + p->y;
                            u16 d74 =
                                ((cf::CFunc8008E760Data*)this->mpDataPtr)
                                    ->field_74;
                            int usePosY = 0;
                            if ((d74 & 1u) != 0) {
                                cf::CActParamAnimGame* f3 =
                                    owner->mTarget[0];
                                if (f3 != 0) {
                                    if ((f3->field4EC & 0x2u) != 0) {
                                        approachY = 3.0f +
                                              owner->CfObject_getPosVector()
                                                  ->y;
                                    } else if ((f3->field0C & 0x2u) == 0) {
                                        usePosY = 1;
                                    }
                                }
                                this->mApproachHeight = approachY;
                                this->mApproachHeightTimer = 0x3C;
                            } else {
                                // Collision height-band scan.
                                ml::CVec3* pa =
                                    owner->CfObject_getPosVector();
                                ml::CVec3* pb =
                                    obj->CfObject_getPosVector();
                                f32 ceilingY = 3.0f + pb->y;
                                s16 t192 = (s16)(this->mApproachHeightTimer - 1);
                                this->mApproachHeightTimer = t192;
                                if (t192 > 0) {
                                    approachY = this->mApproachHeight;
                                } else {
                                    ml::CVec3 vec(0.0f,
                                                 3.0f,
                                                 0.0f);
                                    ml::CVec3 probe =
                                        *obj->CfObject_getPosVector() +
                                        vec;
                                    typedef int (*BE398GroundProbe)(
                                        void*, u32, u32, u32, f32, f32);
                                    if (((BE398GroundProbe)ScnRes_VertRayForward_E398)(  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
                                            &probe, 0x4A11, 0, 1,
                                            -12.0f,
                                            0.707099974155426f) != 0) {
                                        f32 floorY = pb->y - 20.0f;
                                        int probeHit = 0;
                                        for (int i = 0;
                                             i < ScnRes_GetEntryCount_E4AC(); i++) {
                                            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(
                                                     i))
                                                    ->y <
                                                0.0f) {
                                                continue;
                                            }
                                            ml::CVec3* c =
                                                (ml::CVec3*)ScnRes_GetEntryPtr_E50C(i);
                                            f32 py = obj->CfObject_getPosVector()
                                                         ->y;
                                            if (c->y > py &&
                                                c->y < ceilingY) {
                                                ceilingY = c->y;
                                            }
                                        }
                                        for (int i = 0;
                                             i < ScnRes_GetEntryCount_E4AC(); i++) {
                                            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(
                                                     i))
                                                    ->y <=
                                                0.0f) {
                                                continue;
                                            }
                                            f32 cy =
                                                ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))
                                                    ->y;
                                            if (cy > floorY && cy < ceilingY) {
                                                probeHit = 1;
                                                floorY = cy;
                                            }
                                        }
                                        if (probeHit != 0) {
                                            this->mApproachHeight =
                                                1.0f + floorY;
                                        } else {
                                            this->mApproachHeight = approachY;
                                        }
                                    } else {
                                        this->mApproachHeight = approachY;
                                    }
                                    this->mApproachHeightTimer = 0x3C;
                                }
                            }
                            if (actorStateOk != 0) usePosY = 1;
                            if (usePosY != 0) {
                                approachY = obj->CfObject_getPosVector()
                                          ->y;
                            }
                            f60->setSnapFlags(1, 0, approachY);
                        }
                        this->setNodeSpeed(20.0f);
                    }
                }
            }
        a2c8_b2c4:
            u32 f180b = this->mMoveFlags;
            if ((f180b & 0x08000000u) != 0) {
                f60->field0C |= 0x2000;
            } else if ((f180b & 0x04000000u) != 0) {
                f60->field0C |= 0x4000;
            }
            if ((this->mMoveFlags & 0x40u) != 0) {
                f60->field4EC |= 4;
            }
            // Heading / pursuit gates.
            f32 moveRate = obj->CfObject_getMoveSpeedRate();
            f32 frameStep = gmScene->getFrameDelta() * moveRate;
            int resetTimer = 0;
            if (actorStateOk != 0) {
                obj->mColi.mFlags |= 0x200;
                cf::CActorParam_UnkStruct1* sub2 =
                    actor->CActorParam_getMoveRecord();
                if (sub2 != 0) {
                    cf::CAttackParam* w50 = sub2->unk50;
                    if (w50 != 0) {
                        u16 w = w50->unk3C;
                        resetTimer = (w == 1 || w == 2) ? 1 : 0;
                    }
                }
            } else {
                obj->mColi.mFlags &= ~0x200u;
            }
            if ((this->mStateFlags & 0x02000000u) != 0) {
                f32 speedScale;
                if ((f60->field4EC & 1u) != 0) {
                    this->field_0x19C = 0.0f;
                    speedScale = 0.699999988079071f;
                } else {
                    speedScale = this->field_0x19C + frameStep;
                    this->field_0x19C = speedScale;
                    if (speedScale >= 90.0f) {
                        if (speedScale >= 150.0f) {
                            this->mStateFlags &= 0xFC7FFFFF;
                            this->field_0x19C = 0.0f;
                        }
                        speedScale = this->mSpeedScaleTarget;
                    } else {
                        speedScale = 0.699999988079071f;
                    }
                }
                this->mSpeedScaleSmoothed =
                    0.10000000149011612f * (speedScale - this->mSpeedScaleSmoothed) +
                    this->mSpeedScaleSmoothed;
            } else {
                this->mSpeedScaleSmoothed =
                    0.10000000149011612f *
                        (this->mSpeedScaleTarget - this->mSpeedScaleSmoothed) +
                    this->mSpeedScaleSmoothed;
                if (actorStateOk != 0) {
                    this->field_0x19C = 0.0f;
                    ml::CVec3* pp =
                        obj->CfObject_getPosVector();
                    this->mVec138 = *pp;
                } else if ((f60->field4EC & 1u) != 0) {
                    ml::CVec3* pp =
                        obj->CfObject_getPosVector();
                    ml::CVec3* me =
                        this->mpDataPtr->mPosObj
                            ? (ml::CVec3*)0
                            : (ml::CVec3*)0;
                    (void)me;
                    f32 dx = this->mVec138.x - pp->x;
                    f32 dz = this->mVec138.z - pp->z;
                    f32 d2 = dx * dx + dz * dz;
                    if (d2 <= 4.0f) {
                        f32 elapsed = this->field_0x19C + frameStep;
                        this->field_0x19C = elapsed;
                        if (elapsed > 60.0f) {
                            this->field_0x19C = 60.0f;
                            this->mStateFlags |= 0x02000000;
                        }
                    } else {
                        this->mVec138 = *pp;
                        this->field_0x19C = 0.0f;
                    }
                } else {
                    f32 elapsed = this->field_0x19C - frameStep;
                    this->field_0x19C = elapsed;
                    if (elapsed < 0.0f) {
                        this->field_0x19C = 0.0f;
                    }
                }
            }
            this->mFloatParam2 = 0.10000000149011612f;
            if ((this->mMoveFlags & 0x2u) != 0) {
                this->mStateFlags &= 0xF9FFFFFF;
                return;
            }
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x400) != 0) return;
            if (cf::CBattleManager::getInstance()->mChain.isBattleType() != 0) return;
            // Battle-state / damage gate.
            f32 battleRate = obj->CfObject_getMoveSpeedRate();
            f32 battleStep = gmScene->getFrameDelta() * battleRate;
            if (battleStep == 0.0f) {
                battleStep = 1.0f;
            }
            int killed = 0;
            u32 f4ec = f60->field4EC;
            if ((f4ec & 0x100u) != 0 && (f4ec & 0x40000u) != 0) {
                f32 hp = actor->CActorParam_getHp();
                actor->CActorParam_addHp(-hp);
                killed = 1;
            } else if ((f4ec & 0x100000u) != 0) {
                this->mStateFlags |= 0x40000000;
                this->field_0x178 = 0.0f;
                if (f60->field532 >= 100) {
                    f32 hp = actor->CActorParam_getHp();
                    actor->CActorParam_addHp(-hp);
                }
                killed = 1;
            } else {
                killed = (f4ec & 0x40000u) != 0 ? 1 : 0;
            }
            if (killed != 0) return;
            int commitMove = 1;
            if ((this->mStateFlags & 0x04000000u) != 0) {
                this->mStateFlags &= 0xFC7FFFFF;
                commitMove = 0;
                skipMark = 1;
            } else if ((f60->field4EC & 0x100u) == 0 ||
                       (obj->unk3374 & 0x100000u) != 0) {
                if ((this->mStateFlags & 0x4u) != 0) {
                    cf::CfPartyInfo* b89 = lookupCA0ById(obj->field_0x45c0);
                    cf::CfObjectActor* ro;
                    if (b89 != 0 &&
                        (ro = b89->ResolveLinkedObj()) != 0) {
                        if (ro->mTarget[0] != 0) {
                            // +0x110 getCurrentTarget: the linked enemy's controller.
                            cf::CtrlEnemy* tgt =
                                static_cast<cf::CtrlEnemy*>(
                                    ro->CfObject_getCurrentTarget());
                            if (tgt != 0 &&
                                (tgt->mMove.mStateFlags & 0x08000000u) != 0) {
                                this->field_0x196 = 0;
                                int r0b = 0;
                                if ((this->mMoveFlags & 0x40u) != 0) {
                                    if (f60->field4F8 > 0.0f) {
                                        r0b = 1;
                                    } else {
                                        this->mVec144 = this->field_0x00;
                                        this->mVec144.y =
                                            obj->CfObject_getPosVector()
                                                    ->y;
                                        r0b = 0;
                                    }
                                } else if ((this->mMoveFlags & 0x8u) !=
                                           0) {
                                    r0b = 1;
                                } else if ((f60->field4EC & 0x2u) == 0) {
                                    r0b = 1;
                                } else {
                                    this->mVec144 = this->field_0x00;
                                    r0b = 0;
                                }
                                if (r0b != 0) return;
                                commitMove = 0;
                            } else {
                                s16 t = (s16)(this->field_0x196 + 1);
                                this->field_0x196 = t;
                                if (t >= 0x1E) commitMove = 0;
                            }
                        }
                    }
                }
                if ((this->mStateFlags & 0x40000000u) != 0) {
                    f32 elapsed = this->field_0x178 + battleStep;
                    this->field_0x178 = elapsed;
                    if (elapsed >= 90.0f) {
                        if (elapsed <= 900.0f) {
                            this->field_0x178 = 0.0f;
                            this->mStateFlags &= 0xBFFFFFFF;
                            return;
                        }
                    } else {
                        return;
                    }
                }
                // Player proximity scan.
                cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
                if (pl != 0) {
                    cf::CActParamAnimGame* c4 = pl->mTarget[0];
                    if (c4 != 0 && (c4->field530 & 1u) != 0) {
                        commitMove = 0;
                    }
                }
                if ((this->mMoveFlags & 0x40u) != 0) {
                    if (resetTimer != 0) {
                        this->field_0x168 = 0.0f;
                    } else {
                        cf::CfObjectEne* obj2 = static_cast<cf::CfObjectEne*>(this->mpDataPtr->mPosObj);
                        if (obj2->CBattleState_isStatusActive(6) != 0 ||
                            obj2->CBattleState_isStatusActive(7) != 0 ||
                            obj2->CBattleState_isStatusActive(0xC) != 0) {
                            resetTimer = 1;
                        }
                        if (resetTimer == 0) {
                            f32 elapsed = this->field_0x168 + battleStep;
                            this->field_0x168 = elapsed;
                            if (elapsed >= 600.0f) {
                                this->mVec144 = this->field_0x00;
                                this->mVec144.y =
                                    obj->CfObject_getPosVector()
                                            ->y;
                                commitMove = 0;
                            }
                        }
                    }
                } else {
                    if (resetTimer == 0 &&
                        (((cf::CFunc8008E760Data*)this->mpDataPtr)
                             ->field_74 &
                         0x20u) != 0) {
                        f32 elapsed = this->field_0x168 + battleStep;
                        this->field_0x168 = elapsed;
                        if (elapsed >= 900.0f) commitMove = 0;
                    } else {
                        this->field_0x168 = 0.0f;
                    }
                }
            }
            if (getUnk80664658()->mFlags & 0x10000u) {
                commitMove = 0;
            }
            if (commitMove != 0) {
                // Commit the +0x144 target / proximity decision.
                ml::CVec3* pos =
                    obj->CfObject_getPosVector();
                f32 dx = this->mVec144.x - pos->x;
                f32 dz = this->mVec144.z - pos->z;
                f32 d2 = dx * dx + dz * dz;
                f32 th;
                int sel;
                if ((this->mStateFlags & 0x800u) != 0) {
                    if ((this->mStateFlags & 0x10u) != 0) {
                        th = 10000.0f;
                        sel = 1;
                    } else {
                        th = 2500.0f;
                        sel = 0;
                    }
                } else {
                    if ((this->mStateFlags & 0x10u) != 0) {
                        th = 57600.0f;
                        sel = 1;
                    } else {
                        sel = 0;
                        th = this->mAvoidDistSq;
                    }
                }
                if ((this->mMoveFlags & 0x4u) != 0 || d2 >= th) {
                    commitMove = 0;
                    if (sel != 1) {
                        if ((this->mMoveFlags & 0x100u) != 0) {
                            sel = 2;
                        }
                        if ((this->mMoveFlags & 0x400u) != 0) {
                            battleStep = this->mAvoidDistSq;
                        } else {
                            battleStep = cf::lbl_eu_804FB9C8[sel];
                        }
                        f32 minHp = 0.0f;
                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectMove* p =
                                cf::CfGameManager::getPlayer(i);
                            if (p == 0) continue;
                            cf::CfObjectActor* pobj =
                                &static_cast<cf::CfObjectActor&>(*p);
                            if (((cf::CActorParam*)pobj)->CActorParam_getHp() <= minHp) continue;
                            ml::CVec3* pa =
                                pobj->CfObject_getPosVector();
                            ml::CVec3* pb =
                                obj->CfObject_getPosVector();
                            f32 pdx = pa->x - pb->x;
                            f32 pdz = pa->z - pb->z;
                            if (pdx * pdx + pdz * pdz < battleStep) {
                                commitMove = 1;
                                break;
                            }
                        }
                        if (commitMove == 0) {
                            f32 avoidNear = cf::lbl_eu_804FB9C8[0];
                            f32 avoidFar = cf::lbl_eu_804FB9C8[1];
                            int timerActive = 0;
                            for (int i = 1; i < 3; i++) {
                                cf::CfObjectMove* p =
                                    cf::CfGameManager::getPlayer(i);
                                if (p == 0) continue;
                                cf::CfObjectActor* pobj =
                                    &static_cast<cf::CfObjectActor&>(*p);
                                if (((cf::CActorParam*)pobj)->CActorParam_getHp() <= 0.0f) {
                                    continue;
                                }
                                ml::CVec3* pa =
                                    pobj->CfObject_getPosVector();
                                ml::CVec3* pb =
                                    obj->CfObject_getPosVector();
                                f32 pdx = pa->x - pb->x;
                                f32 pdz = pa->z - pb->z;
                                f32 pd2 = pdx * pdx + pdz * pdz;
                                if (pd2 < avoidNear) {
                                    commitMove = 1;
                                    timerActive = 0;
                                    break;
                                }
                                if (pd2 < avoidFar) commitMove = 1;
                            }
                            if (timerActive != 0) {
                                this->field_0x190 =
                                    this->field_0x190 + 1;
                                if (this->field_0x190 >= 0x1C2) {
                                    commitMove = 0;
                                }
                            } else {
                                this->field_0x190 = 0;
                            }
                        }
                    }
                }
            }
            if (commitMove != 0) {
                int r0b = 0;
                if ((this->mMoveFlags & 0x40u) != 0) {
                    if (f60->field4F8 > 0.0f) {
                        r0b = 1;
                    } else {
                        this->mVec144 = this->field_0x00;
                        this->mVec144.y =
                            obj->CfObject_getPosVector()
                                    ->y;
                        r0b = 0;
                    }
                } else if ((this->mMoveFlags & 0x8u) != 0) {
                    r0b = 1;
                } else if ((f60->field4EC & 0x2u) == 0) {
                    r0b = 1;
                } else {
                    this->mVec144 = this->field_0x00;
                    r0b = 0;
                }
                if (r0b != 0) return;
            }
            if (skipMark == 0 && (this->mStateFlags & 0x4u) != 0) {
                // Mark the party targets with the +0x08000000 flag.
                cf::CfPartyInfo* b89 = lookupCA0ById(obj->field_0x45c0);
                if (b89 != 0) {
                    s16 cnt = b89->mFieldA2;
                    for (int i = 0; i < cnt; i++) {
                        cf::CfObjectActor* cand = b89->GetEnemySlotAt(i);
                        if (cand != 0) {
                            cf::CfObjectActor* ro = cand;
                            cf::CtrlEnemy* tgt =
                                static_cast<cf::CtrlEnemy*>(
                                    ro->CfObject_getCurrentTarget());
                            if (tgt != 0) {
                                u32 w = tgt->mMove.mStateFlags;
                                if ((w & 0x08000000u) != 0) {
                                    tgt->mMove.mStateFlags = w | 0x40000000;
                                }
                            }
                        }
                    }
                }
            }
            this->ResetMoveState((cf::CfObjectEne*)obj, 1);
            if (f60 != 0) {
                u32 w = *obj->CActorState::unk4->getStateData();
                if (testActorStatus(obj, &w, 0x10) != 0 ||
                    testActorStatus(obj, &w, 0xA) != 0 ||
                    testActorStatus(obj, &w, 0x9) != 0) {
                    obj->setAnimModeArgs(0x31, 0, -1, 1);
                }
            }
            cf::CBattleManager* bm2 = cf::CBattleManager::getInstance();
            bm2->unregisterBattleActor((cf::CfObjectActor*)obj);
            return;
        }
        return;
    }
    if ((this->mStateFlags & 0x4000u) != 0) {
        this->mStateFlags &= ~0x6000u;
        cf::CfObjectEne* obj2 = static_cast<cf::CfObjectEne*>(this->mpDataPtr->mPosObj);
        // +0x0C on Move = CObjectState::UVF2(mask).
        if (obj2->checkStateFlags(0x200) == 0) {
            obj2->unk3374 &= 0xFBFFFFFF;
            this->mStateFlags &= 0xEFFFFFFF;
        }
    }
}


cf::CActorParam_UnkStruct1* cf::CActorParam::CActorParam_getMoveRecord() { return &this->unk3298; }

void cf::CtrlMoveEne::updateBattleMove() {
    cf::CtrlMoveEne* ctrl = this;
    cf::CtrlMoveEne* v = ctrl;
    ctrl->syncPosition();
    u32 flags = ctrl->mStateFlags & 0x7F613E7Fu;
    ctrl->mStateFlags = flags;
    if ((flags & 0x1000u) != 0) return;
    if ((flags & 0x08000000u) == 0) {
        // Face the +0xCC heading: velocity = {sin, 0, cos} of the scaled index.
        f32 cz = nw4r::math::CosRad(ctrl->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        v->mVelocity.x = nw4r::math::SinRad(ctrl->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        v->mVelocity.y = 0.0f;
        v->mVelocity.z = cz;
    }
    s16 t = ctrl->mBattleTickTimer;
    u32 f17c = ctrl->mStateFlags | 0x08000000u;
    ctrl->mBattleTickTimer = t + 1;
    ctrl->mStateFlags = f17c;
    if (ctrl->mBattleTickTimer > 300) {
        ctrl->mBattleTickTimer = 300;
    }
    cf::CActParamAnimGame* f60;
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(ctrl->mpDataPtr->mPosObj);
    cf::CActorParam* actor = obj;
    f60 = obj->mTarget[0];
    if (actor->CActorParam_isBattleLocked() != 0 && actor->CActorParam_getHp() <= 0.0f) {
        if (f60 == 0) return;
        if ((ctrl->mMoveFlags & 0x8u) == 0) return;
        ctrl->mStateFlags &= ~0x10000u;
        f60->setSnapFlags(0, 1, 0.0f);
        obj->CfObject_setMoveBusyState(0);
        return;
    }
    if (f60 == 0) return;
    ctrl->CheckActorState(obj, 1, 0);
    if ((ctrl->mMoveFlags & 0x38u) != 0) {
        if ((ctrl->mMoveFlags & 0x8u) != 0) {
            // Death/forced-stop states: clear the +0x10000 move flag, then
            // check the bdat action columns 0x1C / 0x805 / 0x18 (each with a
            // fresh state word); on a hit kill the enemy via the flag object
            // and the sub-object's +0x150 slot.
            ctrl->mStateFlags &= ~0x10000u;
            u32 w1 = *obj->CActorState::unk4->getStateData();
            if (testActorStatus(obj, &w1, 0x1C) != 0) {
                f60->setSnapFlags(0, 1, 0.0f);
                obj->CfObject_setMoveBusyState(0);
            } else {
                u32 w2 = *obj->CActorState::unk4->getStateData();
                u32 w3;
                if (testActorStatus(obj, &w2, 0x805) != 0 ||
                    (w3 = *obj->CActorState::unk4->getStateData(),
                     testActorStatus(obj, &w3, 0x18)) != 0) {
                    f60->setSnapFlags(0, 1, 0.0f);
                    obj->CfObject_setMoveBusyState(0);
                }
            }
        }
        // Mirror the +0x10 / +0x20 flags into the battle sub-object.
        if ((ctrl->mMoveFlags & 0x10u) != 0) {
            f60->field0C |= 0x2000;
        } else if ((ctrl->mMoveFlags & 0x20u) != 0) {
            f60->field0C |= 0x4000;
        }
    }
    u32 f4ec = f60->field4EC;
    if ((f4ec & 0x80u) != 0 && (f4ec & 0x40000u) != 0) {
        // Poison-style drain: subtract the full HP.
        actor->CActorParam_addHp(-actor->CActorParam_getHp());
    } else if ((f4ec & 0x100000u) != 0) {
        ctrl->field_0x178 = 0.0f;
        ctrl->mStateFlags |= 0x40000000u;
        if (f60->field532 >= 100) {
            actor->CActorParam_addHp(-actor->CActorParam_getHp());
        }
    }
    obj->mColi.mFlags &= ~0x200u;
    ctrl->mFloatParam2 = 0.10000000149011612f;
}

// Release the pooled move node (tail call into the base unlink; CtrlEnemy's dtor).
void cf::CtrlMoveEne::releaseMoveNode() { this->releaseWalkNode(); }

// Flag-guarded set of the +0x8000 flag bit and the +0x15C actor id; returns
// 0 when the +0x2 bit is set (1 otherwise).
int cf::CtrlMoveEne::tryLatchTargetActor(int arg) {
    cf::CtrlMoveEne* ctrl = this;
    u32 flags = ctrl->mStateFlags;
    if (flags & 0x2u) {
        ctrl->mStateFlags = flags | 0x8000u;
        ctrl->mLatchedActorId = arg;
        return 0;
    }
    return 1;
}

// Sets the +0x04000000 flag bit when the +0x08000000 bit is already set.
void cf::CtrlMoveEne::markActiveSteady() {
    cf::CtrlMoveEne* ctrl = this;
    if (ctrl->mStateFlags & 0x08000000u) {
        ctrl->mStateFlags |= 0x04000000u;
    }
}

// Clears the +0x4000 flag bit and resolves the +0x15C actor id; returns 1
// only when the id resolves to a live action source.
int cf::CtrlMoveEne::consumeTargetResolve() {
    cf::CtrlMoveEne* ctrl = this;
    u32 flags = ctrl->mStateFlags;
    if (flags & 0x4000u) {
        ctrl->mStateFlags = flags & ~0x4000u;
        if (findObjectById(ctrl->mLatchedActorId) != 0) {
            return 1;
        }
    }
    return 0;
}

// Enemy approach probe (retail CtrlMoveEne_ProbeApproachPoint): picks a candidate point around
// `other` at a random walk distance interpolated between f2 and f1 (or along
// the move sub's +0xCC heading when arg is set), and accepts it only when the
// XZ distance to the move sub stays at/above (lbl_80666610 * f1). With the
// +0x8 flag it adopts the point and returns the normalized direction to the
// move sub; otherwise it runs a ground probe and a height-band scan to pick
// the fall height, gates on the +0x40 flag and the target's +0x508 height,
// then re-probes before committing.
// noinline keeps CtrlMoveEne_UpdateFleeWander's call site an opaque bl (retail has one): with
// a visible body -ipa file would transform the `!= 0` test at the call site.
extern const f32 sMoveAlignCosThreshold;

int cf::CtrlMoveEne::ProbeApproachPoint(ml::CVec3* out,
                                       cf::CtrlMoveEne* other, f32 distRange,
                                       f32 distMin, int arg) {
    cf::CfObjectMove* sub =
        static_cast<cf::CfObjectMove*>(mpDataPtr->mPosObj);
    // Random walk distance interpolated between distMin and distRange.
    f32 dist = distMin + distRange * (((f32)ml::math::mtRand(0xC9) * 3.0f) / 600.0f);
    // Heading index: the move sub's own heading, or a random half-turn.
    f32 ang;
    if (arg != 0) {
        ang = sub->CfObject_getMoveHeadAngle();
    } else {
        ang = (f32)ml::math::mtRand(0x168) * ml::deg2rad;
    }
    // Candidate point around `other` at angle ang, radius dist.
    ml::CVec3 pos;
    pos.x = dist * nw4r::math::SinRad(ang) +
            ((ml::CVec3*)other)->x;
    pos.y = ((ml::CVec3*)other)->y;
    pos.z = dist * nw4r::math::CosRad(ang) +
            ((ml::CVec3*)other)->z;
    // Reject points inside the keep-away radius around the move sub.
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, pos, *sub->CfObject_getPosVector());
    f32 th = 0.30000001192092896f * distRange;
    if (diff.x * diff.x + diff.z * diff.z >= th * th) {
        if ((mMoveFlags & 0x8u) != 0) {
            // Adopt the point; return the normalized direction to the sub.
            mPosition = pos;
            mStateFlags |= 0x20;
            *out = mPosition - *sub->CfObject_getPosVector();
            if (out->x == 0.0f && out->y == 0.0f &&
                out->z == 0.0f) {
                return 1;
            }
            if (out->x * out->x + out->y * out->y + out->z * out->z ==
                0.0f) {
                *out = ml::CVec3::zero;
            } else {
                PSVECNormalize(*out, *out);
            }
            return 1;
        }
        // Ground probe at the candidate point.
        pos.y += 10.0f;
        typedef int (*BE398GroundProbe2)(void*, u32, u32, u32, f32, f32);
        if (((BE398GroundProbe2)ScnRes_VertRayForward_E398)(&pos, 0x4a11, 0, 1,  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
                                               -20.0f,
                                               0.707099974155426f) == 0) {
            return 0;
        }
        // Height-band scan over the collision-list objects near the candidate.
        f32 lo = ((ml::CVec3*)other)->y - 100.0f;
        f32 hi = 100.0f + ((ml::CVec3*)other)->y;
        int found = 0;
        int any = 0;
        f32 best = 10000.0f;
        int sel;
        u32 i;
        for (i = 0; i < (u32)ScnRes_GetEntryCount_E4AC(); i++) {
            if (((ml::CVec3*)ScnRes_GetEntryHead2_E520(i))->y >= 0.0f) {
                any = 1;
                if (ScnRes_EntryFlagThunk_E5A4(0x40000, (int)i) != 0) {
                    if (hi >= ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y) {
                        sel = (int)i;
                        found = 1;
                        hi = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    }
                } else {
                    f32 y = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    f32 d = ml::math::abs(y - ((ml::CVec3*)other)->y);
                    if (best >= d) {
                        best = d;
                        lo = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(i))->y;
                    }
                }
            }
        }
        if (found && hi >= lo) {
            f32 low = hi - 100.0f;
            for (int j = 0; j < ScnRes_GetEntryCount_E4AC(); j++) {
                if (sel != j && hi > ((ml::CVec3*)ScnRes_GetEntryPtr_E50C((u32)j))->y
                    && low < ((ml::CVec3*)ScnRes_GetEntryPtr_E50C((u32)j))->y) {
                    low = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C((u32)j))->y;
                }
            }
            f32 span = hi - low;
            f32 lim = 0.30000001192092896f;
            if ((mMoveFlags & 0x40u) != 0) {
                if (sub->mTarget[0] != 0) {
                    lim = 0.5f *
                          sub->mTarget[0]->field508;
                }
                if (span <= lim) return 0;
            } else {
                if (sub->mTarget[0] != 0) {
                    lim = 1.5f *
                          sub->mTarget[0]->field508;
                }
                if (span > lim) return 0;
            }
        } else {
            if ((mMoveFlags & 0x40u) != 0) return 0;
        }
        if (any) {
            pos.y = lo;
            if (this->queryWalkPair(&pos) != 0) {
                if (this->updateMove(out, &pos, 0, 0) != 0) {
                    mPosition = pos;
                    mStateFlags |= 0x20;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Enemy move-controller actor-state check (retail CtrlMoveEne_CheckActorState):
// latches the +0x170/+0x174 speed scale from the actor's speed class once,
// and (when `active`) re-resolves the linked party position, evaluates the
// actor-status words and the ground probe ahead of the heading, then mirrors
// the result into the +0x3F60 flag object and the +0x455A motion id.
void cf::CtrlMoveEne::CheckActorState(
    cf::CfObjectEne* obj, int active, u32 keep) {
    int level = (int)(2.0f * obj->mColi.mExtent.x);
    if (level > 19) {
        level = 19;
    }
    int keepFlag = (keep == 0);
    cf::CActParamAnimGame* f60 = obj->mTarget[0];
    int mode = 10;
    int canMove = 1;
    int locked = 0;
    if ((mStateFlags & 0x01000000u) == 0) {
        mStateFlags |= 0x01000000;
        s32 speedClass = obj->unk15E4;
        if (1 <= speedClass && speedClass <= 6) {
            static f32 sSpeedClassScale[] = {0.7f, 0.7f, 0.7f, 2.0f, 4.5f, 4.5f};
            mSpeedScaleTarget = sSpeedClassScale[speedClass - 1];
        } else {
            mSpeedScaleTarget = 0.7f;
        }
        mSpeedScaleSmoothed = mSpeedScaleTarget;
    }
    if (active != 0) {
        if ((mMoveFlags & 0x80u) != 0) {
            mStateFlags |= 0x800;
        }
        if ((mStateFlags & 0x200u) != 0) {
            int done = 1;
            cf::CfPartyInfo* b89 = lookupCA0ById(obj->field_0x45c0);
            if (b89 != 0) {
                cf::CfObjectActor* player = b89->ResolveLinkedObj();
                if (player != 0) {
                    if (player->mTarget[0] != 0 && f60 != 0) {
                        u16 esc = obj->field_0x45c4;
                        if (esc == 0) esc = 1;
                        f32 spawnDist = b89->mField8C;
                        u32 seedOrCount = obj->field_0x45c6;
                        if (esc == 1) {
                            seedOrCount = mListSel;
                        } else {
                            spawnDist += obj->mColi.mExtent.x;
                        }
                        ml::CVec3 pos = *player->CfObject_getPosVector();
                        f32 head = player->CfObject_getMoveHeadAngle();
                        ml::CVec3 target;
                        cf::CfSpawnPose info;
                        info.InitRecord(&pos, head, esc, seedOrCount, spawnDist,
                                        obj->mColi.mExtent.x + player->mColi.mExtent.x);
                        info.field_2D = 0;
                        info.ComputeSpawnPose(&target);
                        mListFlags &= ~4;
                        obj->CfObject_setMoveTargetVec(&target);
                    } else {
                        done = 0;
                    }
                }
            }
            if (done != 0) {
                mStateFlags &= ~0x200u;
            }
        }
        if ((mMoveFlags & 0x8u) != 0) {
            u32 st1;
            u32 st2;
            if (testActorStatus(obj, &(st1 = *obj->CActorState::unk4->getStateData()), 0x805) != 0 ||
                testActorStatus(obj, &(st2 = *obj->CActorState::unk4->getStateData()), 0x18) != 0) {
                mStateFlags |= 0x00800000;
                canMove = 1;
            } else {
                canMove = 0;
            }
        } else if ((f60->field4EC & 0x2u) != 0) {
            canMove = 0;
        } else {
            u32 w = *obj->CActorState::unk4->getStateData();
            if (testActorStatus(obj, &w, 0x19) != 0) {
                mStateFlags &= ~0x400u;
                mode = 1;
                canMove = 0;
                locked = 1;
            }
        }
        if ((mMoveFlags & 0x48u) == 0 && canMove != 0 &&
            mpDataPtr->field_0x14 >= 0.1f) {
            if ((mStateFlags & 0x400u) != 0) {
                if (--mFallHoldTimer <= 0) {
                    mFallHoldTimer = 0;
                    mStateFlags &= ~0x400u;
                }
                if ((f60->field4EC & 0x40000u) == 0) {
                    keepFlag = 0;
                }
                mpDataPtr->field_0x14 = 0.0f;
            } else {
                f32 c = nw4r::math::CosRad(mpDataPtr->field_0x0C);
                f32 s = nw4r::math::SinRad(mpDataPtr->field_0x0C);
                int fall = 1;
                ml::CVec3 dir(s, 1.0f, c);
                ml::CVec3 probe;
                probe = *obj->CfObject_getPosVector() + dir;
                if (ScnRes_VertRayForward_E398(&probe, 0x4A11, 0, 0, -8.0f,
                                               ScnRes_slopeCos45) != 0 &&
                    ((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y > 0.0f) {
                    fall = 0;
                }
                if ((mMoveFlags & 0x200u) != 0 && fall == 0) {
                    f32 ground = ((ml::CVec3*)ScnRes_GetEntryPtr_E50C(0))->y;
                    if (obj->CfObject_getPosVector()->y - ground >= 1.1f) {
                        fall = 1;
                    }
                }
                if (fall != 0) {
                    if ((f60->field4EC & 0x40000u) == 0) {
                        mFallHoldTimer = 15;
                        keepFlag = 0;
                        mStateFlags |= 0x400;
                    }
                    mpDataPtr->field_0x14 = 0.0f;
                } else if ((mMoveFlags & 0x100u) != 0 &&
                           ((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y < 0.89f) {
                    mpDataPtr->field_0x14 = 0.0f;
                }
            }
        }
    } else if ((mMoveFlags & 0x8u) != 0 || (f60->field4EC & 0x2u) != 0) {
        canMove = 0;
    }
    if (canMove != 0) {
        f60->field4EC |= 0x200;
    } else {
        f60->field4EC &= ~0x200u;
    }
    if (keepFlag != 0) {
        f60->field4EC |= 0x800;
    } else {
        f60->field4EC &= ~0x800u;
    }
    f60->field536 = mode;
    if (locked != 0) {
        f60->field0C |= 0x00800000;
    } else {
        f60->field0C &= ~0x00800000u;
    }
    f60->field494 = mSpeedScaleSmoothed;
    f60->field490 = 2.0f * mSpeedScaleSmoothed;
    if ((mStateFlags & 0x40u) != 0) {
        obj->mColi.mLevel = 0x10E;
    } else if ((mStateFlags & 0x4u) != 0 && (f60->field4EC & 0x400u) == 0) {
        obj->mColi.mLevel = level + 0xD2;
    } else {
        obj->mColi.mLevel = level + 0xE6;
    }
}

// Enemy movement-controller per-frame update (retail CtrlMoveEne_TickMoveControl): recovers
// the battle object from the move data's +0x28 sub-object, stores the +0x3C
// target constant, dispatches CtrlMoveEne_ResetMoveState while the +0x198 timer is at/over
// 90 with the +0x08000000 flag set and the +0x1000 / +0x2 bits clear, clears
// the +0x40000000/+0x10000000/+0x08000000/+0x04000000/+0x400 flag bits,
// forwards the +0x1000 bit to CtrlMoveEne_CheckActorState and mirrors the +0x180 flag bits
// into the +0x3F60 sub-object.
// noinline keeps CtrlMoveEne_DispatchMoveHook's call site an opaque bl (retail has one).
void cf::CtrlMoveEne::TickMoveControl() {
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mpDataPtr->mPosObj);
    mFloatParam2 = 0.10000000149011612f;
    if ((mStateFlags & 0x08000000u) != 0 &&
        (mStateFlags & 0x1000u) == 0 &&
        mBattleTickTimer >= 90 && (mMoveFlags & 0x2u) == 0) {
        ResetMoveState(obj, 0);
    }
    // Reload after the opaque call: retail re-reads +0x17C from memory.
    u32 newFlags = mStateFlags & ~0x5C000000u & ~0x400u;
    mStateFlags = newFlags;
    mBattleTickTimer = 0;
    field_0x190 = 0;
    if (obj->mTarget[0] != 0) {
        cf::CActParamAnimGame* f60 = obj->mTarget[0];
        CheckActorState(obj, 0, (newFlags >> 12) & 1u);
        if ((mMoveFlags & 0x38u) != 0) {
            if ((mMoveFlags & 0x8u) != 0) {
                if ((mStateFlags & 0x10000u) == 0) {
                    f60->setSnapFlags(1, 1, mTargetHeight);
                    this->setNodeSpeed(20.0f);
                } else {
                    f60->setSnapFlags(0, 1, 0.0f);
                }
            }
            if ((mMoveFlags & 0x10u) != 0) {
                f60->field0C |= 0x2000;
            } else if ((mMoveFlags & 0x20u) != 0) {
                f60->field0C |= 0x4000;
            }
        }
        if ((mMoveFlags & 0x40u) != 0) {
            f60->field4EC |= 4;
        }
    }
}

// Enemy move-controller pursuit step (retail CtrlMoveEne_CheckPursuitStop):
// routes toward the controller position (or the +0x150 detour point while
// the +0x40000 flag is set) and writes the move direction to `out`. With the
// +0x20000 flag it probes a side-step around the obstacle and, when the
// collision walk and route accept it, latches the detour point and turns the
// move sub toward it (returns 1). Otherwise it steps the +0x18A probe timer
// and turns the move sub when the heading is off by more than pi/4.
int cf::CtrlMoveEne::CheckPursuitStop(ml::CVec3* out, f32 dist) {
    ml::CVec3* target = &mPosition;
    cf::CfObject* sub = mpDataPtr->mPosObj;
    if ((mStateFlags & 0x40000u) != 0) {
        f32 dx = mVec150.x - sub->CfObject_getPosVector()->x;
        f32 dz = mVec150.z - sub->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            mStateFlags &= ~0x40000u;
        } else {
            target = &mVec150;
        }
    }
    int moved;
    if (this->followRoute(target, 1) != 0) {
        this->chaseTarget(out, target);
        moved = 1;
    } else {
        moved = this->updateMove(out, target, 1, 0);
    }
    if (moved != 0) {
    if ((mStateFlags & 0x20000u) != 0) {
        // Side-step probe: perpendicular to the move direction, alternating
        // sides with the timer parity and widening with the timer.
        ml::CVec3 base(sub->CfObject_getPosVector()->x,
                       0.5f + sub->CfObject_getPosVector()->y,
                       sub->CfObject_getPosVector()->z);
        f32 heading = nw4r::math::Atan2Rad(out->x, out->z) +
                      ml::halfpi * ((field_0x18A & 1) ? 1.0f : -1.0f);
        f32 c = nw4r::math::CosRad(heading);
        f32 s = nw4r::math::SinRad(heading);
        ml::CVec3 dir(s, 0.0f, c);
        ml::CVec3 offset = dir * (dist + (f32)(field_0x18A >> 1));
        ml::CVec3 dest;
        ml::CVec3::add(dest, base, offset);
        if (sEneColiProbe->walkSegment(&static_cast<cf::CfObjectMove*>(sub)->mColi,
                            &base, &dest, 2, 1, &sEneColiProbeBuffer) == 0) {
            ml::CVec3 route;
            ml::CVec3::add(route, *sub->CfObject_getPosVector(), offset);
            if (this->followRoute(&route, 1) != 0) {
                ml::CVec3 detour;
                ml::CVec3::add(detour, *sub->CfObject_getPosVector(), offset);
                mVec150 = detour;
                mStateFlags = (mStateFlags | 0x40000) & ~0x20000u;
                field_0x18A = 30;
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(mpDataPtr->mPosObj);
                moveSub->CfObject_setMoveHeadAngle(ang);
                if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
                    (moveSub->mSubObj98->flags7A4 & 0x10000u) == 0) {
                    moveSub->setAnimModeArgs(3, 0, -1, 1);
                    moveSub->setStateBitFlag(4);
                    mStateFlags |= 1;
                }
                *out = dir;
                mVelocity = *out;
                mpDataPtr->field_0x14 = 0.0f;
                return 1;
            }
        }
        field_0x18A--;
    } else if (field_0x18A-- == 0) {
        if ((mStateFlags & 0x80000u) != 0) {
            // Stuck: sweep straight down from just above the position.
            ml::CVec3 up(0.0f, 0.5f, 0.0f);
            ml::CVec3 probe;
            ml::CVec3::add(probe, mPosition, up);
            if (sEneColiProbe->sweepSegNodes(&static_cast<cf::CfObjectMove*>(sub)->mColi,
                                   &probe, 2, 1) != 0) {
                mEscapeTimer = 600;
            }
            field_0x18A = 15;
            mStateFlags &= ~0x80000u;
        } else {
            // Probe straight ahead along the move direction.
            ml::CVec3 base(sub->CfObject_getPosVector()->x,
                           0.5f + sub->CfObject_getPosVector()->y,
                           sub->CfObject_getPosVector()->z);
            ml::CVec3 offset = *out * dist;
            ml::CVec3 dest;
            ml::CVec3::add(dest, base, offset);
            if (sEneColiProbe->walkSegment(&static_cast<cf::CfObjectMove*>(sub)->mColi,
                                &base, &dest, 2, 1, &sEneColiProbeBuffer) != 0) {
                field_0x18A = 9;
                mStateFlags |= 0x20000;
            } else {
                field_0x18A = 15;
            }
            if (mEscapeTimer >= 100) {
                mStateFlags |= 0x80000;
            }
        }
    }
    f32 want = nw4r::math::Atan2Rad(out->x, out->z);
    f32 head = sub->CfObject_getMoveHeadAngle();
    if (want < 0.0f) want += ml::tau;
    if (head < 0.0f) head += ml::tau;
    if (ml::math::abs(want - head) >= ml::quarterpi) {
        cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(mpDataPtr->mPosObj);
        moveSub->CfObject_setMoveHeadAngle(want);
        if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
            (moveSub->mSubObj98->flags7A4 & 0x10000u) == 0) {
            moveSub->setAnimModeArgs(3, 0, -1, 1);
            moveSub->setStateBitFlag(4);
            mStateFlags |= 1;
        }
    }
    } else {
        mStateFlags &= ~0x60000u;
    }
    return 0;
}

// Enemy move-controller direction/turn helper (retail CtrlMoveEne_TrackMoveTarget): while the
// +0x40000 flag is set, re-approaches the +0x150 target point (or resets the
// +0x18A timer and clears the flag once the move sub is within reach); then
// computes the direction to the move sub into `out`. With the +0x20000 flag it
// probes the collision system at the sub position plus a heading-scaled offset
// and, on success, latches the probe point as the new target; otherwise it
// steps the timer and retries after a delay.
void cf::CtrlMoveEne::TrackMoveTarget(ml::CVec3* out, const ml::CVec3* src, f32 f1) {
    cf::CfObject* sub = mpDataPtr->mPosObj;
    if ((mStateFlags & 0x40000u) != 0) {
        f32 dx = mVec150.x - sub->CfObject_getPosVector()->x;
        f32 dz = mVec150.z - sub->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            field_0x18A = 0x3c;
            mStateFlags &= ~0x60000u;
        } else {
            if (this->updateMove(out, &mVec150, 0, 0) != 0) {
                u16 t = field_0x18A;
                field_0x18A = t - 1;
                if (t == 0) {
                    field_0x18A = 0x3c;
                    mStateFlags &= ~0x60000u;
                    return;
                }
            }
            field_0x18A = 0x3c;
            mStateFlags &= ~0x60000u;
            return;
        }
    }
    if (this->followRoute(&mPosition, 1) != 0) {
        // Direction from the move sub to the controller position (fresh access
        // to the move sub, matching the retail lwz/lwz reload here).
        *out = mPosition -
               *mpDataPtr->mPosObj->CfObject_getPosVector();
        if (out->x != 0.0f || out->y != 0.0f ||
            out->z != 0.0f) {
            if (out->x * out->x + out->y * out->y + out->z * out->z ==
                0.0f) {
                *out = ml::CVec3::zero;
            } else {
                PSVECNormalize(*out, *out);
            }
        }
    } else {
        this->updateMove(out, &mPosition, 0, 0);
    }
    if ((mStateFlags & 0x20000u) != 0) {
        // Probe the ground ahead: sub position plus a heading/rand-scaled
        // offset, gated on the +0x20000 flag and the +0x18A timer parity.
        ml::CVec3 tgt;
        tgt.x = sub->CfObject_getPosVector()->x;
        tgt.y = 0.5f + sub->CfObject_getPosVector()->y;
        tgt.z = sub->CfObject_getPosVector()->z;
        f32 ang = nw4r::math::Atan2FIdx(out->x, out->z);
        f32 baseAngle = 0.02454369328916073f * ang;
        f32 turnSign = (field_0x18A & 1) ? 1.0f : -1.0f;
        f32 r = (f32)((field_0x18A >> 1) & 0x7FFF);
        f32 probeAngle = ml::halfpi * ((1.0f + r) * turnSign) + baseAngle;
        // Heading direction: cosine first (survives the sine call in f30),
        // then the sine; the probe offset is the scaled direction.
        f32 cos = nw4r::math::CosRad(probeAngle);
        f32 sin = nw4r::math::SinRad(probeAngle);
        ml::CVec3 dir;
        dir.x = sin;
        dir.y = 0.0f;
        dir.z = cos;
        ml::CVec3 scaled = dir * (1.5f + f1);
        ml::CVec3 dest = tgt + scaled;
        if (sEneColiProbe->walkSegment(&static_cast<cf::CfObjectMove*>(sub)->mColi, &tgt, &dest, 2, 1,
                          &sEneColiProbeBuffer) == 0) {
            ml::CVec3 dest2 = *sub->CfObject_getPosVector() + scaled;
            if (this->followRoute(&dest2, 1) != 0) {
                mVec150 = *sub->CfObject_getPosVector() + scaled;
                mStateFlags = (mStateFlags | 0x40000) & ~0x20000u;
                field_0x18A = 0x96;
                return;
            }
        }
        u16 t = field_0x18A + 1;
        field_0x18A = t;
        if (t >= 3) {
            field_0x18A = 0x3c;
            mStateFlags &= ~0x60000u;
        }
    } else {
        u16 t = field_0x18A;
        field_0x18A = t - 1;
        if (t == 0) {
            // Timer expired: probe the ground at the sub position plus the
            // out direction scaled by f1; latch the +0x20000 flag on success.
            ml::CVec3 tgt;
            tgt.x = sub->CfObject_getPosVector()->x;
            tgt.y = 0.5f + sub->CfObject_getPosVector()->y;
            tgt.z = sub->CfObject_getPosVector()->z;
            ml::CVec3 scaled = *out * f1;
            ml::CVec3 dest = tgt + scaled;
            if (sEneColiProbe->walkSegment(&static_cast<cf::CfObjectMove*>(sub)->mColi, &tgt, &dest,
                              2, 1, &sEneColiProbeBuffer) != 0) {
                field_0x18A = 0;
                mStateFlags |= 0x20000;
            } else {
                field_0x18A = 0x1e;
            }
        }
    }
}

// Enemy movement-controller setup: zeroes the +0x168/+0x178/+0x19C floats and
// the +0x184/+0x190/+0x192/+0x196 halfwords, sets +0x1000 and clears the
// +0x04604810 bits of the +0x17C flags, forwards the enable flag to the battle
// object's embedded move sub-object (or sets +0x2000), then raises the
// +0x08000000 battle flag, clears +0x200 of the +0x4550 word and refreshes the
// movement data block.
void cf::CtrlMoveEne::ResetMoveState(cf::CfObjectEne* obj, int flag) {
    u32 flags = mStateFlags;
    field_0x168 = 0.0f;
    mStateFlags = (flags | 0x1000) & 0xB9FFB7EF;
    field_0x178 = 0.0f;
    field_0x19C = 0.0f;
    mIdleTimer = 0;
    field_0x190 = 0;
    mApproachHeightTimer = 0;
    field_0x196 = 0;
    this->clearNodeFlags();
    if (flag != 0) {
        obj->setStateBitMask(0x200);
    } else {
        mStateFlags |= 0x2000;
    }
    obj->unk3374 |= 0x08000000;
    obj->mColi.mFlags &= ~0x200u;
    ctrlActClearState30(mpDataPtr);
    ctrlActUpdateData70(mpDataPtr);
}

// Zeroes the +0x1928 move-data slots of the battle object (retail emits the
// 48-store block inline at each of the four call sites in CtrlMoveEne_CheckKeepMoving).
static inline void D51CZeroSlots(cf::CfObjectEne* obj) {
    for (int i = 0; i < 8; i++) {
        obj->unk1928.mEntries[i].init();
    }
}

// Enemy move-controller hook gate (retail CtrlMoveEne_CheckKeepMoving, called by the +0x12C
// move hook dispatch): returns nonzero while the controller should keep
// running its move. The +0x1000 flag gates the whole body; with the +0x2 bit
// set it tracks the battle state via the +0x8C slot and resets the battle
// object when the +0x168 accumulator crosses the threshold; otherwise it runs
// the close-range / approach logic against the +0x144 target point and the
// +0x3F60 flag object, then handles the +0x100 / +0x200 timer flags.
int cf::CtrlMoveEne::CheckKeepMoving() {
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mpDataPtr->mPosObj);
    cf::CActParamAnimGame* f60 = obj->mTarget[0];
    int keepMoving = 1;
    if ((mStateFlags & 0x8u) != 0 && f60 != 0) {
        if (f60->getAnimModelId() != 0x66) {
            mStateFlags &= ~0x8u;
        } else {
            keepMoving = 0;
        }
    }
    if ((mStateFlags & 0x1000u) != 0) {
        if ((mStateFlags & 0x20000000u) != 0) {
            // Battle-state track: refresh the +0x168 accumulator, then reset the
            // battle object once it crosses the threshold.
            mpDataPtr->field_0x14 =
                0.0f;
            if (f60 != 0 && (mMoveFlags & 0x8u) != 0) {
                if (mPartsMode != 0) {
                    f60->setSnapFlags(0, 1, 0.0f);
                    setAnimPosVec(f60, &ml::CVec3::zero);
                    obj->CfObject_setMoveBusyState(1);
                    obj->CfObject_setMoveTargetVec(&mVec144);
                } else {
                    f60->setSnapFlags(1, 0, mVec144.y);
                }
            }
            f32 moveRate = obj->CfObject_getMoveSpeedRate();
            field_0x168 =
                gmScene->getFrameDelta() * moveRate + field_0x168;
            if (field_0x168 >= 150.0f) {
                mStateFlags &= 0xDDFFC7FF;
                D51CZeroSlots(obj);
                obj->CObjectParam_signalActionEnd(0);
                if (obj->CActorParam_isBattleLocked() == 0) {
                    dispatchItemLoad(obj, 3);
                }
                field_0x168 = 0.0f;
                this->clearNodeFlags();
                field_0x19C = 0.0f;
                mIdleTimer = 0;
                CPartsChange_ClearElemTimerForObj(obj);
                mpDataPtr->field_0x14 =
                    0.0f;
            }
        } else {
            // Bit-2 clear: run the approach / close-range logic.
            field_0x168 = 0.0f;
            if (f60 != 0) {
            mSpeedScaleSmoothed = 0.10000000149011612f *
                                    (0.699999988079071f - mSpeedScaleSmoothed) +
                                mSpeedScaleSmoothed;
            mStateFlags &= ~0x8000u;
            obj->mColi.mLevel = 0xF9;
            obj->unk3374 |= 0x08000000;
            ml::CVec3 z(0.0f, 0.0f, 0.0f);
            u16 f184 = mIdleTimer;
            mIdleTimer = f184 + 1;
            if (f184 < 0x12C && (f60->field4EC & 0x40000u) != 0) {
                // Close: turn toward the +0x144 target point and engage the move.
                ml::CVec3 diff = mVec144 - *obj->CfObject_getPosVector();
                f32 th = (mPartsMode != 0) ? 0.25f
                                                  : 1.0f;
                if (diff.x * diff.x + diff.y * diff.y + diff.z * diff.z <= th) {
                    if (mPartsMode != 0) {
                        obj->CfObject_setMoveTargetVec(&mVec144);
                    }
                    mpDataPtr->field_0x14 =
                        0.0f;
                    mStateFlags |= 0x20000000;
                    D51CZeroSlots(obj);
                    obj->CObjectParam_signalActionEnd(0);
                    if (obj->CActorParam_isBattleLocked() == 0) {
                        dispatchItemLoad(obj, 3);
                    }
                    field_0x168 = 0.0f;
                    if ((mMoveFlags & 0x8u) != 0 &&
                        mPartsMode != 0) {
                        cf::CActParamAnimGame* w = obj->mTarget[0];
                        if (w != 0) {
                            w->setSnapFlags(0, 1, 0.0f);
                            setAnimPosVec(w, &ml::CVec3::zero);
                        }
                        obj->CfObject_setMoveBusyState(1);
                    }
                } else {
                    // Far: flee / close in with the +0x180 & 8 flag set.
                    if ((mMoveFlags & 0x8u) != 0) {
                        ml::CVec3 dir = mVec144 -
                                        *obj->CfObject_getPosVector();
                        if (dir.x != 0.0f ||
                            dir.y != 0.0f ||
                            dir.z != 0.0f) {
                            if (dir.x * dir.x + dir.y * dir.y +
                                    dir.z * dir.z == 0.0f) {
                                dir = ml::CVec3::zero;
                            } else {
                                PSVECNormalize(dir, dir);
                            }
                        }
                        f60->setSnapFlags(1, 1, mVec144.y);
                        if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z >
                            0.25f) {
                            f32 rate = 40.0f /
                                       *obj->CfObject_getMoveRateScale();
                            this->setFacing(&dir, rate);
                        } else {
                            mpDataPtr->field_0x14 =
                                0.0f;
                        }
                    } else {
                        ml::CVec3 dir;
                        this->updateMove(&dir, &mVec144, 1, 0);
                        f32 rate = 40.0f /
                                   *obj->CfObject_getMoveRateScale();
                        this->setFacing(&dir, rate);
                    }
                }
            } else {
                // Timer / flag gate: reset the object and hand off to the +0x150 slot.
                obj->CfObject_setMoveTargetVec(&mVec144);
                mpDataPtr->field_0x14 =
                    0.0f;
                mStateFlags |= 0x20000000;
                D51CZeroSlots(obj);
                obj->CObjectParam_signalActionEnd(0);
                if (obj->CActorParam_isBattleLocked() == 0) {
                    dispatchItemLoad(obj, 3);
                }
                field_0x168 = 0.0f;
                if ((mMoveFlags & 0x8u) != 0 && mPartsMode != 0) {
                    cf::CActParamAnimGame* w = obj->mTarget[0];
                    if (w != 0) {
                        w->setSnapFlags(0, 1, 0.0f);
                        setAnimPosVec(w, &ml::CVec3::zero);
                    }
                    obj->CfObject_setMoveBusyState(1);
                }
            }
            } else {
            // No flag object: reset and hand off.
            obj->CfObject_setMoveTargetVec(&mVec144);
            mpDataPtr->field_0x14 =
                0.0f;
            mStateFlags |= 0x20000000;
            D51CZeroSlots(obj);
            obj->CObjectParam_signalActionEnd(0);
            if (obj->CActorParam_isBattleLocked() == 0) {
                dispatchItemLoad(obj, 3);
            }
            field_0x168 = 0.0f;
            if ((mMoveFlags & 0x8u) != 0 && mPartsMode != 0) {
                cf::CActParamAnimGame* w = obj->mTarget[0];
                if (w != 0) {
                    w->setSnapFlags(0, 1, 0.0f);
                    setAnimPosVec(w, &ml::CVec3::zero);
                }
                obj->CfObject_setMoveBusyState(1);
            }
            }
            obj->CObjectParam_signalActionEnd(0);
            keepMoving = 0;
        }
    } else {
        // Bit-2 / +0x1000 clear: copy the sub position to +0x144 and ease the
        // +0x174 heading toward +0x170.
        ml::CVec3* pos = obj->CfObject_getPosVector();
        mVec144 = *pos;
        mSpeedScaleSmoothed = 0.10000000149011612f *
                                (mSpeedScaleTarget - mSpeedScaleSmoothed) +
                            mSpeedScaleSmoothed;
    }
    // The +0x100 / +0x200 timer flags.
    if ((mStateFlags & 0x80u) != 0) {
        if ((mStateFlags & 0x100u) != 0) {
            s16 t = (s16)(mAnimDelayTimer - 1);
            mAnimDelayTimer = t;
            if (t <= 0) {
                mStateFlags &= ~0x180u;
                if (f60 != 0) {
                    startAnimSlot(f60, 1, 0, 2, 0);
                }
            }
        } else {
            mStateFlags |= 0x100;
            mAnimDelayTimer =
                (s16)((ml::math::mtRand(0x3C) + 0x1E) * 0x1E);
            if (f60 != 0) {
                startAnimSlot(f60, 1, 0, 0, 0);
            }
        }
        keepMoving = 0;
    }
    return keepMoving;
}


f32* cf::CfObjectMove::CfObject_getMoveRateScale() { return &this->mField6E4; }

// Enemy movement-controller (re)initialisation (retail CtrlMoveEne_InitMoveHook): picks a
// state from a bdat column, installs the matching move hook, seeds the +0x4C
// word via the embedded sub-object's vtable +0xC4 slot with a rand angle, then
// stores the movement-rate divisor and a level-derived value into +0x58/+0x5C.
void cf::CtrlMoveEne::InitMoveHook() {
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mpDataPtr->mPosObj);
    mRateFlags = 0;
    BdatValue row;
    row.w = ene->getEneBdatColumn("move_type");
    int state = row.b;
    if (state >= 15) {
        state -= 15;
        if (state >= 2) {
            state = 0;
        }
        mRateSel = state;
        startFleeWander();
        mMoveMode = 2;
    } else {
        startPursuit();
        mRateSel = state;
        if (state == 0) {
            startMoveHeading();
        } else {
            mMoveMode = 2;
            f32 deg = ml::math::mtRand(360);
            f32 angle = deg * ml::deg2rad;
            ene->CfObject_setMoveHeadAngle(angle);
            mRateFlags |= 4;
        }
    }
    mRateTimer = 0;
    mRate = getMoveRate();
    BdatValue row2;
    row2.w = ene->getEneBdatColumn("rndwalkR");
    if (row2.h != 0) {
        mProbeRadius = (f32)row2.h;
    } else {
        mProbeRadius = 30.0f;
    }
}

// Enemy move-controller (re)initialisation (retail CtrlMoveEne_InitMoveList): installs
// the +0x13C dispatch hook, reads a match id and a state byte from bdat
// columns, seeds the +0x5C state / +0x60 timer, scans the move-table rows for
// the match id and fills either the +0x4C..+0x70 fields (flag row) or one of
// the +0x78 move-list entries, then installs the +0x148 hook or dispatches the
// state record and commits the entry count / scaled timer.
void cf::CtrlMoveEne::InitMoveList() {
    cf::CtrlMoveEne* view = this;
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mpDataPtr->mPosObj);
    startMoveList();
    BdatValue match;
    match.w = ene->getEneBdatColumn("routeID");
    int matchId = match.h;
    view->mListFlags = 0;
    view->mCurrMoveEntryIndex = 0;
    view->field_0x70 = 0;
    view->field_0x64 = 0.0f;
    view->field_0x68 = 0.0f;
    int state = BdatValue::toU8(ene->getEneBdatColumn("move_type"));
    if (state >= 0xF) {
        state = 0;
    }
    view->mListSel = state;
    view->mStepTimer = 0;
    view->field_0x72 = 0;
    // Movement-rate divisor: slot 0x1D8 over slot 0x138 when the denominator probe
    // is nonzero (both slots re-probed fresh, matching the retail reloads).
    f32 rate = this->getMoveRate();
    view->mStepTimer = (s32)rate;
    int count = cf::CfGameManager::initPadSubSystem();
    int idx = 0;
    cf::CfMoveSubEntry* entry = view->mMoveEntries;
    for (int i = 0; i < count; i++) {
        if (BdatValue::toU16(ene->getEneBdatByIndex("routeID", i)) == matchId && idx < 8) {
            int flags = BdatValue::toU16(ene->getEneBdatByIndex("p_type", i));
            if ((flags & 0x200u) != 0) {
                // Flag row: direct target fields instead of a move-list entry.
                view->mGoalPos.x = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posX", i));
                view->mGoalPos.y = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posY", i));
                view->mGoalPos.z = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posZ", i));
                view->mStateFlags |= 0x2;
                view->field_0x70 |= 0x8;
                if ((flags & 0x8u) != 0) {
                    view->field_0x70 |= 0x10;
                }
                if ((flags & 0x10u) != 0) {
                    view->field_0x70 |= 0x20;
                }
            } else {
                // Move-list row: fill the next +0x78 entry (0x14 bytes).
                entry->mFlags = flags;
                entry->mPosX = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posX", i));
                entry->mPosY = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posY", i));
                entry->mPosZ = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posZ", i));
                // Column +0x31 is a byte gate: any nonzero value marks the
                // entry's flags halfword with bit 0x8000.
                if (BdatValue::toU8(ene->getEneBdatByIndex("line_type", i)) != 0) {
                    entry->mFlags |= 0x8000;
                }
                entry->mWaitTime = BdatValue::toU8(ene->getEneBdatByIndex("wait_time", i));
                entry->mPatTime = BdatValue::toU8(ene->getEneBdatByIndex("pat_time", i));
                entry->mPatR = (f32)BdatValue::toU8(ene->getEneBdatByIndex("patR", i));
                idx++;
                entry++;
            }
        }
    }
    if (view->mListSel == 0) {
        view->mListSel = 1;
    }
    if (idx == 0 || view->mListSel == 0) {
        // No matching row: fall back to the +0x148 hook and the +0xCC heading.
        view->field_0x6C = 0.0f;
        startMoveHeading();
    } else {
        // Dispatch the state record and commit the entry count / scaled timer.
        (this->*sRateSelectors[view->mListSel])(
            &view->mStepTimer, &view->field_0x6C);
        view->mListFlags = (u16)idx;
        view->mMoveMode = 1;
        view->mStepTimer = view->mMoveEntries[0].mWaitTime * 30;
    }
}

// Enemy move-controller (re)initialisation (retail CtrlMoveEne_InitBattleMove): the big
// setup split between the battle-state probe (r28) and the plain path. When
// the +0x3F00 bit-26 state is clear and lookupCA0BySelf reports the object
// inactive, the plain path installs the +0x16C hook, seeds the +0x58/+0x5A/
// +0x5C counters, runs the actor-id lookup / party-info probe, copies the
// battle position and computes the movement-rate divisor. The active path
// installs one of the +0x154 / +0x160 hooks or dispatches CtrlMoveEne_InitMoveHook /
// CtrlMoveEne_InitMoveList by the +0x58 bdat column. The shared tail then resolves the
// +0x18E mode from the parts element, computes the +0x160/+0x16C scale
// values from the bdat columns and commits the position to mVec144.
void cf::CtrlMoveEne::initMove() {
    cf::CtrlMoveEne* self = this;
    cf::CtrlMoveEne* view = self;
    cf::CfObject* sub = self->mpDataPtr->mPosObj;
    // Retail branches around the subtraction only (no null-materialising
    // select): obj stays null when the move-sub pointer is null.
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(sub);
    int active;
    if ((obj->CfObject::unk64 & 0x04000000u) != 0) {
        active = 1;
    } else {
        active = (lookupCA0BySelf(obj) == 0);
    }
    view->mStateFlags = 0;
    view->mMoveMode = 0;
    if ((obj->unk3374 & 0x800u) != 0) {
        // MWCC forwards the just-stored zero into this read-modify-write
        // (retail: ori r0, <zero reg>, 0x40).
        view->mStateFlags |= 0x40;
    }
    BdatValue row53;
    row53.w = obj->getEneBdatColumn("snap");
    if (row53.b == 0) {
        self->mMoveFlags |= 1;
    }
    if (active != 0) {
        // Battle state active: pick the hook / init path from the flags.
        if ((view->mStateFlags & 0x40u) != 0) {
            self->startMoveHeading();
            self->mMoveFlags &= ~0x80000u;
        } else {
            BdatValue row58;
            row58.w = obj->getEneBdatColumn("pop_type");
            u8 v58 = row58.b;
            if ((v58 & 1) != 0) {
                self->InitMoveHook();
            } else if ((v58 & 4) != 0) {
                self->InitMoveList();
            } else {
                self->startMoveHeading();
            }
        }
    } else {
        // Inactive: seed the counters and run the party-position probe.
        self->startStateMachine();
        view->mListFlags = 0;
        view->mCurrMoveEntryIndex = (u16)(ml::math::mtRand() & 0xF);
        view->mListSel = (u32)(ml::math::mtRand() & 0xFFFF);
        cf::CfPartyInfo* b89 = lookupCA0ById(obj->field_0x45c0);
        if (b89 != 0) {
            cf::CfObjectActor* player = b89->ResolveLinkedObj();
            if (player != 0) {
                // +0x5B4 = CfObjectActor::UVF6 -> float; +0xC4 = CfObject::UVF29(float).
                // First call leaves f1 live into UVF29 (retail Fv on both).
                {
                    f32 h = player->CfObject_getMoveHeadAngle();
                    obj->CfObject_setMoveHeadAngle(h);
                }
                u16 esc = obj->field_0x45c4;
                if (esc == 0) esc = 1;
                f32 spawnDist = b89->mField8C;
                u32 seedOrCount = obj->field_0x45c6;
                if (esc == 1) {
                    seedOrCount = view->mListSel;
                } else {
                    spawnDist += obj->mColi.mExtent.x;
                }
                ml::CVec3 tmp20 = *player->CfObject_getPosVector();
                f32 playerHead = player->CfObject_getMoveHeadAngle();
                f32 sum = obj->mColi.mExtent.x + player->mColi.mExtent.x;
                cf::CfSpawnPose info;
                info.InitRecord(&tmp20, playerHead, esc, seedOrCount, spawnDist, sum);
                if ((self->mMoveFlags & 1) != 0) info.field_2D = 0;
                int r = info.ComputeSpawnPose(&view->mPosition);
                if ((obj->unk3374 & 0x100u) != 0) {
                    view->mListFlags |= 4;
                    view->mPosition.y = obj->CfObject_getPosVector()->y;
                    obj->CfObject_setMoveTargetVec(&view->mPosition);
                } else if (r != 0) {
                    view->mListFlags |= 4;
                    obj->CfObject_setMoveTargetVec(&view->mPosition);
                }
                if ((self->mMoveFlags & 1) != 0) view->mStateFlags |= 0x200;
            }
        }
        // Commit the battle position and the movement-rate divisor.
        view->mGoalPos = *obj->CfObject_getPosVector();
        f32 moveRate = self->getMoveRate();
        view->field_0x60 = moveRate;
        view->field_0x64 = 0.0f;
        view->field_0x70 = 0;
        view->field_0x72 = 0;
        view->field_0x76 = 0;
        view->mStateFlags |= 0x80000004u;
        view->mMoveMode = 3;
    }
    // Shared tail: resolve the mode byte and the scale values.
    view->mPartsMode = 0;
    BdatValue row61;
    row61.w = obj->getEneBdatColumn("posATR");
    u8 mode = row61.b;
    if ((obj->unk3374 & 0x100u) != 0) {
        self->mMoveFlags |= 0x8;
        s16 m = (s16)view->mMoveMode;
        if (m != 1 && m != 2) {
            CfPartsElem4C* p = CPartsChange_GetActorTable()->FindPartsElem(obj);
            if (p != 0 && (p->mFlags24 & 0xB0) != 0) {
                self->mStateFlags |= 0x10000;
                u8 b24 = p->mFlags24;
                if ((b24 & 0x10) != 0) view->mPartsMode = 1;
                else if ((b24 & 0x20) != 0) view->mPartsMode = 2;
                else view->mPartsMode = 3;
            }
        }
        BdatValue conv160;
        conv160.w = obj->getEneBdatColumn("p_type");
        f32 f160 = (f32)conv160.s;
        view->mTargetHeight = f160;
        if (mode == 1) view->mTargetHeight = f160 * 0.10000000149011612f;
        else if (mode == 2) view->mTargetHeight = f160 * 0.009999999776482582f;
        view->mApproachHeight = view->mTargetHeight;
    }
    if (mode == 5) self->mMoveFlags |= 0x200;
    if ((obj->unk3374 & 0x10000u) != 0) self->mMoveFlags |= 0x40;
    BdatFileData* fp = static_cast<BdatFileData*>(getFP(obj->mObjectName));
    u32 bval = getBdatStringColumnValue(fp, "avoid",
                                        obj->unk8C_3);
    BdatValue rowC;
    rowC.w = bval;
    u8 v = rowC.b;
    view->mAvoidDistSq = (f32)v;
    if (mode == 3 || v == 0xFF) self->mMoveFlags |= 0x2;
    else if (v == 0xFE) self->mMoveFlags |= 0x4;
    else if (v == 0xFD) self->mMoveFlags |= 0x80;
    else if (v == 0xFC) {
        self->mMoveFlags |= 0x100;
        view->mAvoidDistSq = 70.0f;
    } else if (v == 0xFB) {
        self->mMoveFlags |= 0x400;
        view->mAvoidDistSq = 80.0f;
    }
    f32 f16C = view->mAvoidDistSq;
    if (f16C >= 5.0f) view->mAvoidDistSq = f16C * f16C;
    else view->mAvoidDistSq = 2500.0f;
    if ((obj->unk3374 & 0x200u) != 0) self->mMoveFlags |= 0x10;
    if ((obj->unk3374 & 0x400u) != 0) self->mMoveFlags |= 0x20;
    view->field_0x00 = *obj->CfObject_getPosVector();
    if ((self->mMoveFlags & 0x40) != 0) {
        BdatValue conv4;
        conv4.w = obj->getEneBdatColumn("p_type");
        f32 pType = (f32)conv4.s;
        view->field_0x00.y = pType;
        if (mode == 1) view->field_0x00.y = pType * 0.10000000149011612f;
        else if (mode == 2) view->field_0x00.y = pType * 0.009999999776482582f;
    }
    view->mVec144 = view->field_0x00;
    if (mode == 4) {
        ((cf::CFunc8008E760Data*)self->mpDataPtr)->field_74 |= 0x2000;
    }
}


// Talk-state hold (inlined into every move hook): while the +1 state flag is
// set, a +0x10000 talk bit in the sub's +0x98 object restarts the +0xC4
// target's anim slot, and a busy +0xC4 target keeps the hold (returns 1 and
// zeroes the move data); otherwise the +1 flag is dropped.
inline int cf::CtrlMoveEne::checkTalkHold() {
    if ((mStateFlags & 1u) != 0) {
        cf::CfObjectMove* sub = static_cast<cf::CfObjectMove*>(mpDataPtr->mPosObj);
        CScnItemModelNw4r* p98 = sub->mSubObj98;
        if (p98 != 0 && (p98->flags7A4 & 0x10000u) != 0) {
            if (sub->mTarget[0] != 0) {
                startAnimSlot(sub->mTarget[0], 1, 0, -1, 0);
            }
        } else if (sub->mTarget[0] != 0 && sub->checkStateFlags(4) != 0) {
            mpDataPtr->field_0x14 = 0.0f;
            return 1;
        }
        mStateFlags &= ~1u;
    }
    return 0;
}

void cf::CtrlMoveEne::UpdateMoveHeading() {
    cf::CtrlMoveEne* v = this;
    // Battle-start pulse: with the +0x18E mode, +0x8 flag and no +0x10000 flag,
    // dismiss the +0xC4 target icon and refresh the move sub's +0x150 slot.
    if (v->mPartsMode != 0 && (this->mMoveFlags & 0x8u) != 0 &&
        (this->mStateFlags & 0x10000u) == 0) {
        cf::CActParamAnimGame* c4 =
            static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj)->mTarget[0];
        if (c4 != 0) {
            c4->setSnapFlags(0, 1, 0.0f);
            this->mpDataPtr->mPosObj->CfObject_setMoveBusyState(1);
        }
    }
    if (this->checkTalkHold() == 0) {
        // Heading logic: compare the sub's heading with the +0x4C target
        // heading through the cos of their difference.
        f32 cosA = nw4r::math::CosRad(this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        f32 cosB = nw4r::math::CosRad(this->mHeading);
        f32 sinA = nw4r::math::SinRad(this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        f32 sinB = nw4r::math::SinRad(this->mHeading);
        if (sinB * sinA + cosB * cosA <= 0.707099974155426f) {
            // Facing the target: turn toward +0x4C and engage the +0x98 state
            // unless its +0x8000 bit is set.
            cf::CCtrlMoveData* data = this->mpDataPtr;
            f32 h4c = this->mHeading;
            cf::CfObjectMove* sub =
                static_cast<cf::CfObjectMove*>(data->mPosObj);
            sub->CfObject_setMoveHeadAngle(h4c);
            if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
                (sub->mSubObj98->flags7A4 & 0x10000u) == 0) {
                sub->setAnimModeArgs(3, 0, -1, 1);
                sub->setStateBitFlag(4);
                this->mStateFlags |= 1;
            }
        } else {
            // Not facing: with mode 2/3, raise the +0x10000 flag and issue the
            // matching battle-event / icon-dismiss sequence.
            s16 mode = v->mPartsMode;
            if (mode != 0 && (this->mStateFlags & 0x10000u) == 0 &&
                (static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                        ->mTarget[0] != 0) {
                this->mStateFlags |= 0x10000;
                if (mode == 2) {
                    static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj)->setAnimModeArgs(1, 0, 0, 1);
                    (static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & 0x8u) != 0) {
                        this->mpDataPtr->mPosObj->CfObject_setMoveBusyState(1);
                    }
                } else if (mode == 3) {
                    static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj)->setAnimModeArgs(1, 0, 1, 1);
                    (static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & 0x8u) != 0) {
                        this->mpDataPtr->mPosObj->CfObject_setMoveBusyState(1);
                    }
                }
            }
        }
        // Commit the heading as the movement direction and zero the move data.
        f32 c = nw4r::math::CosRad(this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        f32 s = nw4r::math::SinRad(this->mpDataPtr->mPosObj->CfObject_getMoveHeadAngle());
        v->mVelocity.x = s;
        v->mVelocity.z = c;
        v->mVelocity.y = 0.0f;
        this->mpDataPtr->field_0x14 =
            0.0f;
    }
}

// Waypoint latch (inlined): counts the frames spent within 1.0 of mVec138
// and returns 1 once 60 have passed; moving away relatches mVec138.
inline int cf::CtrlMoveEne::checkWaypointLatch() {
    ml::CVec3 diff;
    nw4r::math::VEC3Sub(diff, mVec138, *mpDataPtr->mPosObj->CfObject_getPosVector());
    if (nw4r::math::VEC3LenSq(diff) <= 1.0f) {
        if (++mIdleTimer > 60) {
            mIdleTimer = 60;
            return 1;
        }
    } else {
        mVec138 = *mpDataPtr->mPosObj->CfObject_getPosVector();
        mIdleTimer = 0;
    }
    return 0;
}

// Enemy pursuit controller (retail CtrlMoveEne_UpdatePursuit): with the +0x20
// flag clear it waits out the +0x54 timer, re-probes an approach point and
// faces it (or, when the route is blocked, arms the +0x100000 sidestep with a
// 12-frame timer); with +0x100000 it walks the sidestep until the timer runs
// out. Otherwise it pursues the controller position through
// CtrlMoveEne_CheckPursuitStop and the mVec138 waypoint latch, and gives up
// (re-dispatching the +0x50 state record) after 600 escape frames or 60 idle
// frames.
void cf::CtrlMoveEne::UpdatePursuit() {
    cf::CfObjectMove* sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
    if (sub->mTarget[0] == 0) {
        return;
    }
    if (sub->CfObject_checkTargetState() == 0) {
        return;
    }
    if ((this->mRateFlags & 4u) != 0) {
        // Re-dispatch request: run the state record and rescale its timer.
        this->mRateFlags = (this->mRateFlags & ~4u) | 8;
        if ((ml::math::mtRand(100) & 3) != 3) {
            (this->*sRateSelectors[this->mRateSel])(
                &this->mRateTimer, &this->mRate);
            if (this->mRateTimer != 0) {
                f32 scale = (f32)ml::math::mtRand(100) / 100.0f;
                this->mRateTimer = (s32)((f32)(s32)this->mRateTimer * scale);
            }
        } else {
            this->mRateTimer = 0;
        }
    }
    if ((this->mStateFlags & 0x20u) == 0) {
        if ((s32)this->mRateTimer-- > 0) {
            return;
        }
        this->mRateTimer = 0;
        int retry = 0;
        if ((this->mRateFlags & 8u) != 0) {
            this->mRateFlags &= ~8u;
            retry = 1;
        }
        ml::CVec3 dir;
        if (this->ProbeApproachPoint(&dir, this, this->mProbeRadius, 0.0f,
                                           retry) != 0) {
            if ((this->mMoveFlags & 8u) != 0 || this->followRoute(&this->mPosition, 1) != 0) {
                // Face the approach point: commit the normalized direction.
                dir = this->mPosition - *this->mpDataPtr->mPosObj->CfObject_getPosVector();
                if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
                    if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z == 0.0f) {
                        dir = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(dir, dir);
                    }
                }
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
                moveSub->CfObject_setMoveHeadAngle(ang);
                if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
                    (moveSub->mSubObj98->flags7A4 & 0x10000u) == 0) {
                    moveSub->setAnimModeArgs(3, 0, -1, 1);
                    moveSub->setStateBitFlag(4);
                    this->mStateFlags |= 1;
                }
                this->mVelocity = dir;
            } else {
                // Route blocked: sidestep for 12 frames.
                this->mRateTimer = 12;
                this->mStateFlags |= 0x100000;
            }
        }
        this->mpDataPtr->field_0x14 = 0.0f;
        this->mIdleTimer = 0;
        return;
    }
    if ((this->mStateFlags & 0x100000u) != 0) {
        ml::CVec3 dir;
        this->updateMove(&dir, &this->mPosition, 0, 0);
        if ((s32)this->mRateTimer-- <= 0) {
            f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
            cf::CfObjectMove* moveSub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
            moveSub->CfObject_setMoveHeadAngle(ang);
            if (moveSub->mTarget[0] != 0 && moveSub->mSubObj98 != 0 &&
                (moveSub->mSubObj98->flags7A4 & 0x10000u) == 0) {
                moveSub->setAnimModeArgs(3, 0, -1, 1);
                moveSub->setStateBitFlag(4);
                this->mStateFlags |= 1;
            }
            this->mVelocity = dir;
            this->mStateFlags &= ~0x100000u;
        }
        this->mpDataPtr->field_0x14 = 0.0f;
        return;
    }
    if (this->checkTalkHold() != 0) {
        return;
    }
    f32 dx = this->mPosition.x - this->mpDataPtr->mPosObj->CfObject_getPosVector()->x;
    f32 dz = this->mPosition.z - this->mpDataPtr->mPosObj->CfObject_getPosVector()->z;
    if (dx * dx + dz * dz > 1.0f && this->mEscapeTimer++ < 600) {
        ml::CVec3 dir(0.0f, 0.0f, 0.0f);
        if (this->CheckPursuitStop(&dir, 2.0f * sub->mColi.mExtent.x) != 0) {
            return;
        }
        if (this->checkWaypointLatch() == 0) {
            this->setFacing(&dir, this->mRate);
            return;
        }
    }
    // Pursuit over: re-dispatch the state record and clear the pursuit flags.
    (this->*sRateSelectors[this->mRateSel])(
        &this->mRateTimer, &this->mRate);
    this->mEscapeTimer = 0;
    this->mIdleTimer = 0;
    this->mStateFlags &= ~0x160020u;
    this->mpDataPtr->field_0x14 = 0.0f;
}

// Returns bit 8 of the +0x270 state word of the +0xC4 target object, or 1
// when the target is absent.
int cf::CfObjectMove::CfObject_checkTargetState() {
    if (mTarget[0] != 0) {
        return (mTarget[0]->mData.mSubA.mField00 >> 8) & 1;
    }
    return 1;
}

// Enemy flee/wander controller (retail CtrlMoveEne_UpdateFleeWander): with the +0x20 flag
// clear the enemy wanders (refreshing the +0x58 rate divisor and picking a
// random heading via CtrlMoveEne_ProbeApproachPoint); with it set it flees the +0x4C-marked
// target until the +0x54 timer expires or it stays pinned near mVec138 for
// 60 frames, then clears the flee/wander flag bits.
void cf::CtrlMoveEne::UpdateFleeWander() {
    cf::CtrlMoveEne* v = this;
    cf::CfObjectMove* sub =
        static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
    if (sub->mTarget[0] != 0) {
    if (sub->CfObject_checkTargetState() != 0) {
    if ((this->mStateFlags & 0x20u) == 0) {
        // Wander: refresh the movement-rate divisor, then either pick a
        // random direction (when the +0x5C-scaled probe succeeds) or idle.
        if (this->mRateSel != 0) {
            v->mRate = 1.0f;
        } else {
            f32 rate = this->getMoveRate();
            v->mRate = rate;
        }
        ml::CVec3 out;
        if (this->ProbeApproachPoint(&out, this, v->mProbeRadius,
                          0.0f, 0) != 0) {
            // Random heading change, scaled by the wander radius.
            v->field_0x60 = v->mProbeRadius *
                (0.029999999329447746f * (f32)ml::math::mtRand(10) +
                 0.30000001192092896f);
            // Cosine is evaluated first into a temp (live across the sine
            // call), then the direction vector is filled in x, y, z order.
            f32 cz = nw4r::math::CosRad(sub->CfObject_getMoveHeadAngle());
            ml::CVec3 dir;
            dir.x = nw4r::math::SinRad(sub->CfObject_getMoveHeadAngle());
            dir.y = 0.0f;
            dir.z = cz;
            this->setFacing(&dir, v->mRate);
        } else {
            this->mpDataPtr->field_0x14 =
                0.0f;
        }
        this->mIdleTimer = 0;
        this->mRateTimer = 0;
        this->mRateFlags &= ~3u;
        return;
    }

    // Flee path.
    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    int cont = 1;
    if ((this->mRateFlags & 1u) != 0) {
        // Run from the marked target: heading opposite the target direction,
        // half-turn offset depending on the +0x4C bit 1 parity.
        f32 dx = this->mpDataPtr->mPosObj->CfObject_getPosVector()->x - v->mPosition.x;
        f32 dz = this->mpDataPtr->mPosObj->CfObject_getPosVector()->z - v->mPosition.z;
        f32 ang = 0.02454369328916073f * nw4r::math::Atan2FIdx(dx, dz);
        if ((this->mRateFlags & 2u) != 0) {
            ang += ml::quarterpi;
        } else {
            ang -= ml::quarterpi;
        }
        ml::CVec3 tgt;
        tgt.x = v->field_0x60 *
                    nw4r::math::SinRad(ang) +
                v->mPosition.x;
        tgt.z = v->field_0x60 *
                    nw4r::math::CosRad(ang) +
                v->mPosition.z;
        tgt.y = v->mPosition.y;
        this->chaseTarget(&dir, &tgt);
        if ((s32)--this->mRateTimer <= 0) cont = 0;
    } else {
        this->chaseTarget(&dir, &v->mPosition);
        // Already next to the target: latch the flee state and a fresh
        // randomized timer (parity seeds the half-turn offset bit).
        f32 dx = v->mPosition.x -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->x;
        f32 dz = v->mPosition.z -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= v->field_0x60 * v->field_0x60) {
            this->mRateFlags |= 1u;
            this->mRateTimer = ml::math::mtRand(0x12c) + 0x1c2;
            if ((this->mRateTimer & 1u) != 0) {
                this->mRateFlags |= 2u;
            }
        }
    }
    this->setFacing(&dir, v->mRate);
    if (cont != 0) {
        // Pinned-proximity gate: count consecutive frames spent near mVec138.
        ml::CVec3* pos = this->mpDataPtr->mPosObj->CfObject_getPosVector();
        ml::CVec3 diff;
        nw4r::math::VEC3Sub(diff, this->mVec138, *pos);
        int stop = 0;
        if (diff.x * diff.x + diff.y * diff.y + diff.z * diff.z <=
            1.0f) {
            this->mIdleTimer = this->mIdleTimer + 1;
            if (this->mIdleTimer > 60) {
                this->mIdleTimer = 60;
                stop = 1;
            }
        } else {
            // Word copy of the target position into mVec138.
            this->mVec138 = *pos;
            this->mIdleTimer = 0;
        }
        if (stop == 0) return;
    }
    // Flee over: clear the wander/flee flag bits.
    this->mEscapeTimer = 0;
    this->mIdleTimer = 0;
    this->mStateFlags &= 0xFFF9FFDF;
    } else {
        return;
    }
    }
}

// Gimmick-scan takeover: while the +0x8000 flag is up, install the scan
// hook, park the move-list state and restore the saved base position.
// -inline auto folds it into StepMoveList / StepMoveEntry; the out-of-line
// copy is dead-stripped from retail. Evidence: retail .data keeps its
// ScanGimmickTargets ptmf constant between InitBattleMove's constants and
// StepMoveList's.
// name-guess: checkGimmickScan
int cf::CtrlMoveEne::checkGimmickScan() {
    if ((mStateFlags & 0x8000u) != 0) {
        mMoveHook = &cf::CtrlMoveEne::ScanGimmickTargets;
        field_0x72 = 0;
        mStepTimer = 0;
        field_0x70 &= 0xFFFB;
        mPosition = mGoalPos;
        if ((mMoveFlags & 0x8u) != 0) {
            mTargetHeight = mPosition.y;
        }
        mStateFlags &= 0xFBFFFFFF;
        mpDataPtr->field_0x14 = 0.0f;
        return 1;
    }
    return 0;
}

// Enemy move-controller per-frame update (retail CtrlMoveEne_StepMoveList): the +0x8000
// flag path reinstalls the +0x184 hook and resets the move-list state; the
// main path steps the +0x60 timer, latches the current move-list entry into
// the base position, and runs the direction / turn logic (the +0x70 & 0x40
// sub-heading branch, the +0x70 & 0x100 idle branch with the +0x74 timer, the
// +0x100000 pursuit branch), then the talk-state takeover, the +0x74 heading
// gate, the mVec138 pursuit-distance gate and finally the +0x5A row advance
// with the +0x190 / +0x19C / dispatch hooks.
void cf::CtrlMoveEne::StepMoveList() {
    cf::CtrlMoveEne* view = this;
    // Kept live across the branchy region (retail parks it in a callee-saved
    // register); every assignment reads the same movement-data slot.
    cf::CfObjectMove* sub;
    if (checkGimmickScan()) return;

    if ((view->mStateFlags & 0x20u) == 0) {
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if (t > 0) return;
        view->mStepTimer = 0;
        cf::CfMoveSubEntry* entry =
            &view->mMoveEntries[(s16)view->mCurrMoveEntryIndex];
        if ((entry->mFlags & 0x400u) != 0) {
            view->field_0x70 |= 0x40;
        } else {
            view->field_0x70 &= ~0x40u;
        }
        cf::CfMoveSubEntry* entry2 =
            &view->mMoveEntries[(s16)view->mCurrMoveEntryIndex];
        view->mPosition.x = entry2->mPosX;
        view->mPosition.y = entry2->mPosY;
        view->mPosition.z = entry2->mPosZ;
        view->mStateFlags |= 0x20;
        if ((this->mMoveFlags & 0x8u) != 0) {
            view->mTargetHeight = view->mPosition.y;
            view->field_0x74 = 0x3C;
            view->field_0x70 |= 0x80;
        } else {
            ml::CVec3 dir(0.0f, 0.0f,
                          0.0f);
            sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
            if ((view->field_0x70 & 0x40u) != 0) {
                // Face the sub: commit the normalized direction.
                ml::CVec3 d = view->mPosition - *sub->CfObject_getPosVector();
                if (d.x != 0.0f || d.y != 0.0f ||
                    d.z != 0.0f) {
                    if (d.x * d.x + d.y * d.y + d.z * d.z ==
                        0.0f) {
                        d = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(d, d);
                    }
                }
                view->mVelocity = d;
                f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
                sub->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
                    (sub->mSubObj98->flags7A4 &
                     0x10000u) == 0) {
                    sub->setAnimModeArgs(3, 0, -1, 1);
                    sub->setStateBitFlag(4);
                    view->mStateFlags |= 1;
                }
            } else if ((view->field_0x70 & 0x100u) != 0) {
                view->field_0x70 |= 0x80;
                view->field_0x74 = 0xA;
            } else if (sub->mColi.mExtent.x <= 10.0f) {
                this->updateMove(&dir, &view->mPosition, 0, 0);
                view->mStepTimer = 12;
                view->mStateFlags |= 0x100000;
            } else {
                this->updateMove(&dir, &view->mPosition, 0, 0);
                ml::CVec3 d = view->mPosition - *sub->CfObject_getPosVector();
                if (d.x != 0.0f || d.y != 0.0f ||
                    d.z != 0.0f) {
                    if (d.x * d.x + d.y * d.y + d.z * d.z ==
                        0.0f) {
                        d = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(d, d);
                    }
                }
                view->mVelocity = d;
                f32 ang = nw4r::math::Atan2FIdx(d.x, d.z);
                sub->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
                    (sub->mSubObj98->flags7A4 &
                     0x10000u) == 0) {
                    sub->setAnimModeArgs(3, 0, -1, 1);
                    sub->setStateBitFlag(4);
                    view->mStateFlags |= 1;
                }
            }
            if ((view->field_0x70 & 0x80u) != 0) {
                this->mpDataPtr->field_0x14 =
                    0.0f;
                return;
            }
        }
    } else if ((view->mStateFlags & 0x100000u) != 0) {
        // Pursuit: turn toward the controller position, then hand off.
        ml::CVec3 dir;
        this->updateMove(&dir, &view->mPosition, 0, 0);
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if (t > 0) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
        f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
        sub->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
        if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
            (sub->mSubObj98->flags7A4 &
             0x10000u) == 0) {
            sub->setAnimModeArgs(3, 0, -1, 1);
            sub->setStateBitFlag(4);
            view->mStateFlags |= 1;
        }
        view->mVelocity = dir;
        view->mStateFlags &= ~0x100000u;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    // Talk-state takeover / +0x74 heading gate / pursuit distance.
    if (this->checkTalkHold() != 0) return;
    view->mStateFlags |= 0x10000000;
    if ((view->field_0x70 & 0x80u) != 0) {
        s16 t74 = (s16)(view->field_0x74 - 1);
        view->field_0x74 = t74;
        view->mFloatParam2 = 0.05000000074505806f;
        if (t74 <= 0) {
            view->field_0x70 &= ~0x80u;
        }
    }
    sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
    ml::CVec3* p = sub->CfObject_getPosVector();
    f32 dx = p->x - view->mPosition.x;
    f32 dz = p->z - view->mPosition.z;
    f32 dist2 = dx * dx + dz * dz;
    f32 th = (sub->mColi.mExtent.x <= 10.0f) ? 16.0f
                                                 : 1.0f;
    int beyondReach = (dist2 > th);
    ml::CVec3 dir74(0.0f, 0.0f, 0.0f);
    if ((this->mMoveFlags & 0x8u) != 0 ||
        (view->field_0x70 & 0x40u) != 0) {
        ml::CVec3 d = view->mPosition - *sub->CfObject_getPosVector();
        if (d.x != 0.0f || d.y != 0.0f ||
            d.z != 0.0f) {
            if (d.x * d.x + d.y * d.y + d.z * d.z == 0.0f) {
                d = ml::CVec3::zero;
            } else {
                PSVECNormalize(d, d);
            }
        }
        dir74 = d;
        this->lerpVelocity(&dir74);
    } else if (sub->mColi.mExtent.x <= 10.0f) {
        ml::CVec3 vel = view->mVelocity;
        this->updateMove(&dir74, &view->mPosition, 0, 0);
        view->mVelocity = vel;
        f32 h = sub->CfObject_getMoveHeadAngle();
        f32 cos = nw4r::math::CosRad(h);
        f32 sin = nw4r::math::SinRad(h);
        f32 dot = dir74.x * sin + dir74.z * cos;
        if (dot <= 0.0f) {
            view->mStepTimer = 6;
            view->mStateFlags |= 0x100000;
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        if (dot <= 0.707099974155426f) {
            view->mFloatParam2 = 0.009999999776482582f;
        }
        this->lerpVelocity(&dir74);
    } else {
        this->updateMove(&dir74, &view->mPosition, 1, 0);
    }
    cf::CfMoveSubEntry* entry3 =
        &view->mMoveEntries[(s16)view->mCurrMoveEntryIndex];
    if ((entry3->mFlags & 0x8000u) != 0 && dist2 > 9.0f) {
        if (view->field_0x72 == 0) {
            if ((view->field_0x70 & 0x2u) != 0) {
                view->field_0x70 &= ~0x2u;
                view->field_0x72 = 0xA;
                view->field_0x64 = 0.0f;
            } else {
                view->field_0x70 |= 0x2;
                view->field_0x72 = 0x28;
                view->field_0x64 =
                    (f32)((rand() % 160) - 80) * ml::deg2rad;
            }
        }
        view->field_0x68 = 0.05000000074505806f *
                               (view->field_0x64 - view->field_0x68) +
                           view->field_0x68;
        view->field_0x72 = view->field_0x72 - 1;
        f32 wanderAngle = view->field_0x68 +
                  0.02454369328916073f *
                      nw4r::math::Atan2FIdx(dir74.x, dir74.z);
        dir74.x = nw4r::math::SinRad(wanderAngle);
        dir74.z = nw4r::math::CosRad(wanderAngle);
    }
    // mVec138 pursuit-distance gate.
    ml::CVec3* p2 = sub->CfObject_getPosVector();
    f32 mdx = view->mVec138.x - p2->x;
    f32 mdz = view->mVec138.z - p2->z;
    int idleLatched;
    if (mdx * mdx + mdz * mdz <= 1.0f) {
        view->mIdleTimer = view->mIdleTimer + 1;
        if (view->mIdleTimer > 0x3C) {
            view->mIdleTimer = 0x3C;
            idleLatched = 1;
        } else {
            idleLatched = 0;
        }
    } else {
        view->mVec138 = *p2;
        view->mIdleTimer = 0;
        idleLatched = 0;
    }
    if (idleLatched != 0) {
        this->setFacing(&dir74, 1.0f);
    } else {
        this->setFacing(&dir74, view->field_0x6C);
    }
    if (beyondReach != 0) {
        if ((this->mMoveFlags & 0x8u) != 0) {
            // Keep the sub within reach of the controller.
            if (sub->mTarget[0] == 0 || sub->mSubObj98 == 0) {
                ml::CVec3 stk = *sub->CfObject_getPosVector();
                f32 diff = view->mTargetHeight - stk.y;
                if (fabsf(diff) > 1.0f) {
                    if (diff > 0.0f) {
                        stk.y += 0.25f;
                    } else {
                        stk.y -= 0.25f;
                    }
                }
                sub->CfObject_setMoveTargetVec(&stk);
            }
            return;
        }
        view->mStateFlags &= 0xFFEFFFDF;
        cf::CfMoveSubEntry* entry4 =
            &view->mMoveEntries[(s16)view->mCurrMoveEntryIndex];
        if ((entry4->mFlags & 0x8u) != 0) {
            if (sub->mTarget[0] != 0) {
                sub->setAnimModeArgs(0x66, 0, -1, 1);
                view->mStateFlags |= 0x8;
            }
        } else if ((entry4->mFlags & 0x10u) != 0) {
            view->mStateFlags |= 0x80;
        }
        cf::CfMoveSubEntry* entry5 =
            &view->mMoveEntries[(s16)view->mCurrMoveEntryIndex];
        if ((entry5->mFlags & 0x80u) != 0) {
            startMoveHeading();
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        if ((entry5->mFlags & 0x20u) != 0) {
            this->mMoveHook = &cf::CtrlMoveEne::StepMoveEntry;
            view->field_0x70 |= 0x4;
            view->field_0x72 = entry5->mPatTime * 30;
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        if ((entry5->mFlags & 0x4u) != 0) {
            view->field_0x70 |= 1;
        }
        (this->*sRateSelectors[view->mListSel])(&view->mStepTimer,
                                                 &view->field_0x6C);
        view->mStepTimer = entry5->mWaitTime * 30;
        if ((view->field_0x70 & 1u) != 0) {
            s16 t5 = (s16)(view->mCurrMoveEntryIndex - 1);
            view->mCurrMoveEntryIndex = t5;
            if (t5 < 0) {
                view->mCurrMoveEntryIndex = 1;
                view->field_0x70 &= ~1u;
            }
        } else {
            s16 t5 = (s16)(view->mCurrMoveEntryIndex + 1);
            view->mCurrMoveEntryIndex = t5;
            if (t5 >= view->mListFlags) {
                view->mCurrMoveEntryIndex = 0;
            }
        }
        if (view->mStepTimer == 0) {
            view->field_0x70 |= 0x100;
        } else {
            this->mpDataPtr->field_0x14 =
                0.0f;
            view->field_0x70 &= ~0x100u;
        }
    }
}


// Enemy move-controller per-frame update (retail CtrlMoveEne_StepMoveEntry): the +0x8000
// flag path reinstalls the +0x1A8 hook, resets the move-list counters and
// copies the heading into the base position; otherwise the move-list entry at
// +0x78 + mCurrMoveEntryIndex*0x14 drives the update: when the +0x72 gate is clear it
// installs the +0x1B4 hook, dispatches the +0x5C record, steps the +0x5A
// timer and clears the flags; when set it decrements the +0x72 gate and runs
// the approach/pursuit logic (CtrlMoveEne_ProbeApproachPoint probe, direction commit via the
// +0xC4 heading, the +0x20 / +0x100000 / +1 flag branches, the mVec138
// pursuit-distance gate) before dispatching the state record again.
void cf::CtrlMoveEne::StepMoveEntry() {
    cf::CtrlMoveEne* view = this;
    if (checkGimmickScan()) return;

    // Active row of the +0x78 move list drives the update.
    cf::CfMoveSubEntry* entry =
        &view->mMoveEntries[(s16)view->mCurrMoveEntryIndex];
    if (view->field_0x72 == 0) {
        // Gate clear: install the +0x1B4 hook, dispatch the state record and
        // step the +0x5A row timer.
        this->mMoveHook = &cf::CtrlMoveEne::StepMoveList;
        u32 ev = view->field_0x70 & 0xFFFBu;
        view->field_0x70 = (u16)ev;
        if ((entry->mFlags & 4u) != 0) {
            view->field_0x70 = (u16)(ev | 1);
        }
        (this->*sRateSelectors[view->mListSel])(&view->mStepTimer,
                                                 &view->field_0x6C);
        view->mStepTimer = entry->mWaitTime * 30;
        if ((view->field_0x70 & 1u) != 0) {
            s16 t = (s16)(view->mCurrMoveEntryIndex - 1);
            view->mCurrMoveEntryIndex = t;
            if (t < 0) {
                view->mCurrMoveEntryIndex = 1;
                view->field_0x70 &= 0xFFFE;
            }
        } else {
            s16 t = (s16)(view->mCurrMoveEntryIndex + 1);
            view->mCurrMoveEntryIndex = t;
            if (t >= view->mListFlags) {
                view->mCurrMoveEntryIndex = 0;
            }
        }
        view->mStepTimer = 0;
        view->mStateFlags &= 0xFFE9FFDF;
        this->mpDataPtr->field_0x14 =
            0.0f;
        view->mIdleTimer = 0;
        return;
    }

    // Gate set: step it and run the approach / pursuit logic. Retail keeps
    // the move sub-object in a callee-saved register across the branches.
    view->field_0x72 = view->field_0x72 - 1;
    u32 flags = view->mStateFlags;
    cf::CfObjectMove* sub =
        static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
    if ((flags & 0x20u) == 0) {
        // Approach a candidate point around the entry (CtrlMoveEne_ProbeApproachPoint).
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if ((int)t > 0) return;
        view->mStepTimer = 0;
        ml::CVec3 out;
        if (this->ProbeApproachPoint(&out, (cf::CtrlMoveEne*)entry,
                          entry->mPatR, 0.0f, 0) != 0) {
            if ((this->mMoveFlags & 0x8u) == 0 &&
                this->followRoute(&view->mPosition, 1) == 0) {
                // Probe rejected: retry after a short delay.
                view->mStepTimer = 12;
                view->mStateFlags |= 0x100000;
            } else {
                // Commit: turn the sub toward the adopted point and mirror
                // the normalized direction into the velocity.
                cf::CfObjectMove* sub2 =
                    static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
                ml::CVec3 dir = view->mPosition - *sub2->CfObject_getPosVector();
                if (dir.x != 0.0f || dir.y != 0.0f ||
                    dir.z != 0.0f) {
                    if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z ==
                        0.0f) {
                        dir = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(dir, dir);
                    }
                }
                f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
                sub2->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub2->mTarget[0] != 0 && sub2->mSubObj98 != 0 &&
                    (sub2->mSubObj98->flags7A4 &
                     0x10000u) == 0) {
                    sub2->setAnimModeArgs(3, 0, -1, 1);
                    sub2->setStateBitFlag(4);
                    view->mStateFlags |= 1;
                }
                view->mVelocity = dir;
            }
        }
        this->mpDataPtr->field_0x14 =
            0.0f;
        view->mIdleTimer = 0;
        return;
    }

    if ((flags & 0x100000u) != 0) {
        // Pursuit: head toward the controller position while the +0x60 timer
        // runs, then re-approach.
        ml::CVec3 dir;
        this->updateMove(&dir, &view->mPosition, 0, 0);
        u32 t = view->mStepTimer;
        view->mStepTimer = t - 1;
        if (t == 0) {
            view->mStepTimer = 0;
            cf::CfObjectMove* sub2 =
                static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
            f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
            sub2->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
            if (sub2->mTarget[0] != 0 && sub2->mSubObj98 != 0 &&
                (sub2->mSubObj98->flags7A4 &
                 0x10000u) == 0) {
                sub2->setAnimModeArgs(3, 0, -1, 1);
                sub2->setStateBitFlag(4);
                view->mStateFlags |= 1;
            }
            view->mVelocity = dir;
            view->mStateFlags &= ~0x100000u;
        }
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    if (this->checkTalkHold() != 0) return;

    // Close pursuit: keep the sub within reach of the controller. Retail
    // re-queries the position between the two axis loads (dx lives across
    // the second virtual call).
    ml::CVec3* pa = sub->CfObject_getPosVector();
    f32 dx = view->mPosition.x - pa->x;
    ml::CVec3* pb = sub->CfObject_getPosVector();
    f32 dz = view->mPosition.z - pb->z;
    if (dx * dx + dz * dz > 1.0f) {
        // Out of reach: count the escape frames, then pursue via
        // CtrlMoveEne_CheckPursuitStop / the mVec138 waypoint latch.
        u16 esc = view->mEscapeTimer;
        view->mEscapeTimer = esc + 1;
        if (esc < 0x258) {
            ml::CVec3 z(0.0f, 0.0f,
                        0.0f);
            if (this->CheckPursuitStop(&z,
                              2.0f * sub->mColi.mExtent.x) != 0) {
                return;
            }
            ml::CVec3* p2 = sub->CfObject_getPosVector();
            f32 mdx = view->mVec138.x - p2->x;
            f32 mdz = view->mVec138.z - p2->z;
            int stuck = 0;
            if (mdx * mdx + mdz * mdz <= 1.0f) {
                // Reached the waypoint: count the idle frames, then give up.
                u16 idle = view->mIdleTimer + 1;
                view->mIdleTimer = idle;
                if ((u32)idle > 0x3C) {
                    view->mIdleTimer = 0x3C;
                    stuck = 1;
                }
            } else {
                // Waypoint moved: relatch it from a fresh position query.
                ml::CVec3* p3 = sub->CfObject_getPosVector();
                view->mVec138 = *p3;
                view->mIdleTimer = 0;
            }
            if (stuck == 0) {
                this->setFacing(&z, view->field_0x6C);
                return;
            }
        }
    }
    // Dispatch the state record and finalize the move-list fields.
    (this->*sRateSelectors[view->mListSel])(&view->mStepTimer,
                                             &view->field_0x6C);
    view->mIdleTimer = 0;
    view->mStepTimer = entry->mWaitTime * 30;
    view->mEscapeTimer = 0;
    view->mStateFlags &= 0xFFE9FFDF;
    this->mpDataPtr->field_0x14 =
        0.0f;
}


// Enemy pursuit scan (retail CtrlMoveEne_ScanGimmickTargets): while the +0x8000 flag is set,
// either leap toward the move sub's position (when far) or, once close, run a
// two-tick gate before scanning the gimmick list for nearby targets to mark.
inline void cf::CtrlMoveEne::markGimmickTarget(int actorId, int flag) {
    if (static_cast<cf::CfObjectMove*>(mpDataPtr->mPosObj)->mTarget[0] != 0) {
        mStateFlags |= 0x4010;
        mLatchedActorId = actorId;
        if (flag != 0) {
            mStateFlags |= 0x800;
        }
    }
}

void cf::CtrlMoveEne::ScanGimmickTargets() {
    if ((this->mStateFlags & 0x8000u) != 0) {
        f32 dx = this->mPosition.x -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->x;
        f32 dz = this->mPosition.z -
                 this->mpDataPtr->mPosObj->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz > 1.0f) {
            ml::CVec3 zero(0.0f, 0.0f, 0.0f);
            this->updateMove(&zero, &this->mPosition, 1, 0);
            this->setFacing(&zero, 1.0f);
            return;
        }
        // Close: honour the +0x70 event bits, then step the +0x72 gate.
        if (this->field_0x72 == 0) {
            if ((this->field_0x70 & 0x10u) != 0) {
                if ((static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj))
                        ->mTarget[0] != 0) {
                    static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj)->setAnimModeArgs(0x66, 0, -1, 1);
                    this->mStateFlags |= 0x8;
                }
            } else if ((this->field_0x70 & 0x20u) != 0) {
                this->mStateFlags |= 0x80;
            }
        }
        this->field_0x72 = this->field_0x72 + 1;
        this->mStateFlags |= 0x10000000u;
        if (this->field_0x72 >= 2) {
            // Scan the gimmick list: mark any target whose XZ distance to the
            // move sub is at most the threshold.
            cf::CfObject* sub = this->mpDataPtr->mPosObj;
            reslist<cf::CfObject*>* list = getReslistB48();
            f32 th = 225.0f;
            for (reslist<cf::CfObject*>::iterator it = list->begin();
                 it != list->end(); ++it) {
                cf::CfObject* gimmick = *it;
                ml::CVec3* gp = gimmick->CfObject_getPosVector();
                ml::CVec3 diff;
                nw4r::math::VEC3Sub(diff, *sub->CfObject_getPosVector(), *gp);
                if (nw4r::math::VEC3LenSq(diff) <= th) {
                    cf::CtrlEnemy* t = static_cast<cf::CtrlEnemy*>(gimmick->CfObject_getCurrentTarget());
                    if (t != 0) {
                        t->mMove.markGimmickTarget(this->mLatchedActorId, (this->mMoveFlags >> 7) & 1);
                    }
                }
            }
            markGimmickTarget(mLatchedActorId, 0);
            this->mStateFlags &= ~0x8000u;
        } else {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
    }
    // Common tail: install the StepMoveList hook, clear the +0x20 flag and
    // reset the +0x72 gate / +0x60 step timer / move-data float.
    this->mMoveHook = &cf::CtrlMoveEne::StepMoveList;
    this->field_0x72 = 0;
    this->mStepTimer = 0;
    this->mStateFlags &= ~0x20u;
    this->mpDataPtr->field_0x14 =
        0.0f;
}

// Enemy movement state machine (retail CtrlMoveEne_RunMoveStateMachine). Validates the enemy
// battle object, plans a wander / party-info goal, then either waits on the
// +0x20 bit or pursues: arts-speed latch, distance bands, heading commit
// (aimMoveTarget / CtrlMoveEne_TrackMoveTarget / setMoveFacing) or a close-range face.
void cf::CtrlMoveEne::RunMoveStateMachine() {
    cf::CfObjectEne* ene;
    cf::CfPartyInfo* b89;
    cf::CfObjectActor* player;
    u16 esc = 1;
    u32 seedOrCount = 0;
    {
        cf::CCtrlMoveData* data = this->mpDataPtr;
        cf::CCtrlMoveData* data14 = data;
        cf::CfObject* moveObj = data->mPosObj;
        ene = static_cast<cf::CfObjectEne*>(moveObj);
        if (ene->mTarget[0] == 0) {
            data14->field_0x14 = 0.0f;
            return;
        }
    }

    b89 = lookupCA0ById(ene->field_0x45c0);
    if (b89 == 0) {
        this
             ->mpDataPtr->field_0x14 = 0.0f;
        return;
    }

    player = b89->ResolveLinkedObj();
    if (player == 0) {
        if ((this->mMoveFlags & 0x8) != 0) {
            this->mTargetHeight = this->field_0x00.y;
        }
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    if ((this->mListFlags & 0x200) != 0) {
        this->mVec144 = this->field_0x00;
    }

    if (this->checkTalkHold() != 0) return;

    if (player->mTarget[0] == 0) {
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    int tgtActive = 0;
    {
        cf::CtrlEnemy* tgt = static_cast<cf::CtrlEnemy*>(
            player->CfObject_getCurrentTarget());
        if (tgt != 0) {
            tgtActive = (tgt->mMove.mStateFlags & 0x10000000u) != 0;
        }
    }

    u16 hw58 = this->mListFlags;
    ml::CVec3 goal;
    int adopted = 0;
    int planned = 0;
    seedOrCount = ene->field_0x45c6;

    if ((hw58 & 1) != 0) {
        u16 gate = (u16)(this->mCurrMoveEntryIndex + 1);
        this->mCurrMoveEntryIndex = gate;
        if (gate > 0xF) {
            this->mListFlags = (u16)(hw58 & ~1u);
            this->mCurrMoveEntryIndex = 0;
        }
        goal = this->field_0x00;
        if ((this->mMoveFlags & 0x8) != 0) {
            if ((player->unk3374 & 0x100) != 0) {
                this->mTargetHeight =
                    player->CfObject_getPosVector()
                        ->y;
            } else {
                this->mTargetHeight =
                    1.5f +
                    player->CfObject_getPosVector()
                        ->y;
            }
        }
    } else {
        esc = ene->field_0x45c4;
        if (esc == 0) esc = 1;
        seedOrCount = ene->field_0x45c6;
        if (esc == 1) {
            seedOrCount = this->mListSel;
            if ((hw58 & 2) != 0) {
                s16 t = (s16)(this->mWanderTimer - 1);
                this->mWanderTimer = t;
                if (t < 0) {
                    this->mListSel = (u32)(ml::math::mtRand() & 0xFFFF);
                    this->mListFlags = (u16)(this->mListFlags & ~2u);
                }
            } else {
                s32 sv = (s32)this->mListSel;
                s32 rem360 = sv - sv / 360 * 360;
                s32 rem100 = sv - sv / 100 * 100;
                f32 ang = (f32)rem360 * ml::deg2rad;
                f32 dist =
                    0.009999999776482582f *
                        (f32)rem100 * b89->mField8C +
                    ene->mColi.mExtent.x + player->mColi.mExtent.x;
                f32 head =
                    player->CfObject_getMoveHeadAngle() +
                    ang;
                ml::CVec3 pred =
                    *player->CfObject_getPosVector();
                pred.x += dist * nw4r::math::SinRad(head);
                pred.z += dist * nw4r::math::CosRad(head);

                int found = 0;
                for (s32 idx = (s32)ene->field_0x45c6 - 1; idx >= 0; idx--) {
                    cf::CfObjectActor* cand = b89->GetEnemySlotAt(idx);
                    if (cand == 0) continue;
                    cf::CtrlEnemy* tgt =
                        static_cast<cf::CtrlEnemy*>(
                            cand->CfObject_getCurrentTarget());
                    if (tgt == 0) continue;
                    s32 iv = (s32)tgt->mMove.mListSel;
                    s32 irem360 = iv - iv / 360 * 360;
                    s32 irem100 = iv - iv / 100 * 100;
                    f32 iang = (f32)irem360 * ml::deg2rad;
                    f32 idist =
                        0.009999999776482582f *
                            (f32)irem100 * b89->mField8C +
                        cand->mColi.mExtent.x + player->mColi.mExtent.x;
                    f32 ihead =
                        player->CfObject_getMoveHeadAngle() +
                        iang;
                    ml::CVec3 ip =
                        *cand->CfObject_getPosVector();
                    ip.x += idist * nw4r::math::SinRad(ihead);
                    ip.z += idist * nw4r::math::CosRad(ihead);
                    f32 dx = pred.x - ip.x;
                    f32 dz = pred.z - ip.z;
                    f32 th = 1.2000000476837158f *
                             (ene->mColi.mExtent.x + cand->mColi.mExtent.x);
                    if (dx * dx + dz * dz <= th * th) {
                        found = 1;
                        break;
                    }
                }
                if (found != 0) {
                    this->mListSel = (u32)(ml::math::mtRand() & 0xFFFF);
                } else {
                    this->mWanderTimer = 0x258;
                    this->mListFlags = (u16)(this->mListFlags | 2);
                }
            }
        }

        ml::CVec3 pos =
            *player->CfObject_getPosVector();
        f32 head2 =
            player->CfObject_getMoveHeadAngle();
        f32 partyR = b89->mField8C;
        if (esc != 1) partyR += ene->mColi.mExtent.x;
        cf::CfSpawnPose pi;
        pi.InitRecord(&pos, head2, (int)esc, (int)seedOrCount, partyR,
                      ene->mColi.mExtent.x + player->mColi.mExtent.x);
        if ((this->mMoveFlags & 1) != 0) pi.field_2D = 0;
        if ((this->mMoveFlags & 0x8) != 0) {
            pi.field_2D = 0;
            if ((player->unk3374 & 0x100) != 0) {
                this->mTargetHeight =
                    player->CfObject_getPosVector()
                        ->y;
            } else {
                this->mTargetHeight =
                    1.5f +
                    player->CfObject_getPosVector()
                        ->y;
            }
        }

        planned = 1;
        int ok = pi.ComputeSpawnPose(&goal);
        int accept = 1;
        if (ok != 0) {
            if ((this->mStateFlags & 0x80000000u) != 0 && esc == 1) {
                s16 n = (s16)(this->field_0x76 + 1);
                this->field_0x76 = n;
                if (n <= 6) {
                    ml::CVec3 lift(1.0f, 0.0f,
                                   1.0f);
                    ml::CVec3 from =
                        *player->CfObject_getPosVector() +
                        lift;
                    ml::CVec3 to = goal + lift;
                    if (ScnRes_SegQueryForward_E348(&from, &to, 0x44A11, 0, 0) != 0) {
                        accept = 0;
                    }
                }
            }
            if (accept != 0) {
                planned = 0;
                adopted = 1;
                u16 st = (u16)(this->mListFlags | 0x201);
                this->field_0x00 = goal;
                this->mVec144 = this->field_0x00;
                this->mListFlags = st;
                if ((st & 4) != 0 &&
                    (this->mStateFlags & 0x80000000u) != 0) {
                    ene->CfObject_setMoveTargetVec(
                            &this->field_0x00);
                }
                this->mStateFlags &= 0x7FFFFFFFu;
            }
        }
        if (planned != 0) {
            if ((this->mListFlags & 0x200) != 0) {
                goal = this->field_0x00;
            } else {
                goal = *player->CfObject_getPosVector();
            }
        }
        this->mStateFlags &= ~0x200u;
        this->mListFlags = (u16)(this->mListFlags & ~4u);
    }

    f32 speed = 0.0f;
    {
        cf::CtrlEnemy* tgt = static_cast<cf::CtrlEnemy*>(
            player->CfObject_getCurrentTarget());
        if (tgt != 0) {
            f32* eneScale = ene->CfObject_getMoveRateScale();
            if (*eneScale != 0.0f) {
                f32* pcScale =
                    player->CfObject_getMoveRateScale();
                if (*pcScale != 0.0f) {
                    tgt = static_cast<cf::CtrlEnemy*>(
                        player->CfObject_getCurrentTarget());
                    if (tgt != 0 && tgt->mField14 != 0.0f) {
                        u32 w = *player->CActorState::unk4->getStateData();
                        if (testActorStatus(player, &w, 0x19) == 0) {
                            u32 w2 =
                                *player->CActorState::unk4->getStateData();
                            if (testActorStatus(player, &w2, 3) != 0) {
                                tgt = static_cast<cf::CtrlEnemy*>(
                                    player->CfObject_getCurrentTarget());
                                f32 arts = tgt->mField14;
                                f32 er =
                                    *ene->CfObject_getMoveRateScale();
                                f32 pr =
                                    *player->CfObject_getMoveRateScale();
                                speed = arts * (pr / er);
                                this->field_0x74 = 0x78;
                                this->mListFlags =
                                    (u16)(this->mListFlags | 0x100);
                                this->field_0x68 = speed;
                            }
                        }
                    }
                }
            }
        }
        if ((this->mListFlags & 0x100) != 0 && speed == 0.0f) {
            s16 t74 = (s16)(this->field_0x74 - 1);
            speed = this->field_0x68;
            this->field_0x74 = t74;
            if (t74 <= 0) {
                this->mListFlags = (u16)(this->mListFlags & ~0x100u);
            }
        }
    }

    int over = this->field_0x60 > speed;
    if ((this->mListFlags & 0x20) != 0) {
        this->mGoalPos = *ene->CfObject_getPosVector();
        s16 wait = (s16)(this->field_0x70 - 1);
        this->field_0x70 = wait;
        int give = 0;
        if (over) {
            give = 1;
        } else if ((this->mListFlags & 0x40) != 0) {
            if (wait < 0) {
                if (speed != 0.0f) give = 1;
                else {
                    this->field_0x70 = 0x3C;
                    this->mListFlags = (u16)(this->mListFlags & ~0x40u);
                }
            }
        } else if (speed != 0.0f) {
            give = 1;
        } else if (wait < 0) {
            give = 1;
        }
        if (give == 0) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        this->field_0x70 = 0;
        this->mListFlags = (u16)(this->mListFlags & ~0x460u);
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    ml::CVec3* ep = ene->CfObject_getPosVector();
    ml::CVec3 delta = *ep - goal;
    ml::CVec3 deltaXZ = delta;
    f32 rad = ene->mColi.mExtent.x;
    if (rad <= 0.0f) rad = -rad;
    f32 distSq = deltaXZ.x * deltaXZ.x + deltaXZ.z * deltaXZ.z;
    if (distSq <= rad * rad) {
        this->field_0x64 = 0.0f;
        this->mGoalPos = *ep;
        this->field_0x70 = 0;
        if ((this->mListFlags & 8) != 0) {
            this->mListFlags = (u16)(this->mListFlags | 0x18);
        }
        f32 eh =
            ene->CfObject_getMoveHeadAngle();
        f32 ph =
            player->CfObject_getMoveHeadAngle();
        f32 align = nw4r::math::CosRad(eh) *
                        nw4r::math::CosRad(ph) +
                    nw4r::math::SinRad(eh) *
                        nw4r::math::SinRad(ph);
        if (align > sMoveAlignCosThreshold) {
            this->mpDataPtr->field_0x14 =
                0.0f;
            return;
        }
        cf::CfObjectMove* sub =
            static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
        if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
            (sub->mSubObj98->flags7A4 & 0x10000) ==
                0) {
            sub->setAnimModeArgs(3, 0, -1, 1);
            sub->setStateBitFlag(4);
            this->mStateFlags |= 1;
        }
        f32 ps = nw4r::math::SinRad(ph);
        f32 pc = nw4r::math::CosRad(ph);
        this->mVelocity.x = pc;
        this->mVelocity.y = 0.0f;
        this->mVelocity.z = ps;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    this->mStateFlags &= ~0x8000u;
    f32 scaled =
        speed * *ene->CfObject_getMoveRateScale();
    f32 nearR;
    f32 farR;
    if ((this->mListFlags & 0x400) != 0) {
        nearR = 2.0f + rad;
        if (scaled >= 22.0f) nearR += 3.0f;
        farR = 9.0f + rad;
    } else {
        nearR = 4.0f + rad;
        if (scaled >= 22.0f) nearR += 3.0f;
        farR = 12.0f + rad;
    }

    if (speed == 0.0f) {
        if (tgtActive != 0) {
            if (nearR * nearR > distSq) {
                f32 len = distSq;
                if (distSq > 0.0f) {
                    len = nw4r::math::FSqrt(distSq);
                }
                speed = this->field_0x60;
                speed = speed + 0.10000000149011612f * (len - nearR);
                if (speed < 0.0f) speed = 0.0f;
                this->mListFlags = (u16)(this->mListFlags | 0x400);
            } else if (farR * farR > distSq) {
                f32 len = distSq;
                if (distSq > 0.0f) {
                    len = nw4r::math::FSqrt(distSq);
                }
                speed = this->field_0x60;
                speed = speed + 0.10000000149011612f * (len - farR);
                if (speed < 0.0f) speed = 0.0f;
                this->mListFlags = (u16)(this->mListFlags | 0x400);
            } else {
                this->mListFlags = (u16)(this->mListFlags & ~0x400u);
            }
        } else {
            if (nearR * nearR > distSq) {
                speed = this->field_0x60;
                speed = speed * 2.25f;
                this->mListFlags = (u16)(this->mListFlags | 0x400);
            } else if (farR * farR > distSq) {
                speed = this->field_0x60;
                speed = speed * 2.25f;
                this->mListFlags = (u16)(this->mListFlags | 0x400);
            } else {
                this->mListFlags = (u16)(this->mListFlags & ~0x400u);
            }
        }
    }

    if (over) {
        this->field_0x64 = speed;
        this->mListFlags = (u16)(this->mListFlags & ~0x18u);
    } else {
        if ((this->mListFlags & 8) != 0) {
            f32 haltR = 1.0f + rad;
            if (tgtActive != 0 && haltR * haltR >= distSq) {
                this->field_0x64 = speed;
                this->mListFlags = (u16)(this->mListFlags & ~0x418u);
            } else if (distSq >= 0.019999999552965164f) {
                if ((this->mListFlags & 0x10) != 0) {
                    this->mWanderHaltTimer = (s16)(ml::math::mtRand(0x78) + 0x3C);
                    this->mListFlags = (u16)(this->mListFlags & ~0x10u);
                    speed = 0.0f;
                } else {
                    s16 ht = (s16)(this->mWanderHaltTimer - 1);
                    this->mWanderHaltTimer = ht;
                    if (ht < 0) {
                        this->mListFlags = (u16)(this->mListFlags & ~0x418u);
                    } else {
                        speed = 0.0f;
                    }
                }
            } else {
                speed = 0.0f;
            }
        }
        if (speed == 0.0f) {
            speed = this->field_0x64 +
                    0.05000000074505806f * (speed - this->field_0x64);
        }
        this->field_0x64 = speed;
    }

    if ((this->mListFlags & 0x80) != 0) {
        s16 tt = (s16)(this->field_0x72 - 1);
        this->mFloatParam2 = 0.0f;
        this->field_0x72 = tt;
        if (tt <= 0) {
            this->mListFlags = (u16)(this->mListFlags & ~0x80u);
        }
    }

    if (speed == 0.0f) {
        this->mGoalPos = *ene->CfObject_getPosVector();
        this->field_0x70 = 0;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    ml::CVec3 savedVel = this->mVelocity;
    ml::CVec3 dir;
    ml::CVec3 goal2 = goal;
    if ((this->mMoveFlags & 0x8) != 0) {
        this->aimMove(&dir, &goal2, 0);
    } else {
        this->TrackMoveTarget(&dir, &goal2,
                            1.7000000476837158f * ene->mColi.mExtent.x);
    }
    this->mVelocity = savedVel;

    cf::CfObjectMove* sub63 =
        static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
    if (sub63->mColi.mExtent.x >= 1.0f) {
        f32 eh =
            ene->CfObject_getMoveHeadAngle();
        f32 c = nw4r::math::CosRad(eh);
        f32 s = nw4r::math::SinRad(ene->CfObject_getMoveHeadAngle());
        f32 dot = dir.x * s + dir.z * c;
        if (dot <= 0.707099974155426f) {
            if (dot <= 0.0f) {
                this->mVelocity = dir;
                cf::CfObjectMove* sub =
                    static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
                f32 ang = nw4r::math::Atan2FIdx(dir.x, dir.z);
                ((cf::CfObject*)sub)
                    ->CfObject_setMoveHeadAngle(0.02454369328916073f * ang);
                if (sub->mTarget[0] != 0 && sub->mSubObj98 != 0 &&
                    (sub->mSubObj98->flags7A4 &
                     0x10000) == 0) {
                    sub->setAnimModeArgs(3, 0, -1, 1);
                    sub->setStateBitFlag(4);
                    this->mStateFlags |= 1;
                }
                this->mListFlags = (u16)(this->mListFlags & ~0x80u);
            } else if ((this->mListFlags & 0x80) == 0) {
                this->mListFlags = (u16)(this->mListFlags | 0x80);
                this->field_0x72 = 0x1E;
            }
        }
    }

    if (adopted != 0) {
        this->field_0x00 = goal;
        this->mListFlags = (u16)(this->mListFlags | 1);
    }

    if (speed == 0.0f) {
        this->mGoalPos = *ene->CfObject_getPosVector();
        this->field_0x70 = 0;
        this->mpDataPtr->field_0x14 =
            0.0f;
        return;
    }

    ml::CVec3 commitDir = dir;
    this->lerpVelocity(&commitDir);
    this->setFacing(&commitDir, speed);

    ml::CVec3* ep2 = ene->CfObject_getPosVector();
    f32 lx = this->mGoalPos.x - ep2->x;
    f32 ly = this->mGoalPos.y - ep2->y;
    f32 lz = this->mGoalPos.z - ep2->z;
    if (lx * lx + ly * ly + lz * lz <= 0.0f) {
        s16 lost = (s16)(this->field_0x70 + 1);
        this->field_0x70 = lost;
        if (lost >= 0x3C) {
            this->field_0x70 = 0x3C;
            this->mListFlags = (u16)(this->mListFlags | 0x60);
        }
        return;
    }
    this->field_0x70 = 0;
    this->mGoalPos = *ep2;
}


f32* cf::CfObjectMove::CfObjectMove_getMovementRate() {
    return &this->mField6E8;
}

void cf::CtrlMoveEne::RateZeroFlat(u32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 0.0f;
}

// Stores the movement-rate divisor into *out2: the +0x1D8 slot's value over
// the +0x138 slot's value, falling back to 0.0f when +0x138 reads 0. *out1
// receives 0.
void cf::CtrlMoveEne::RateDivisorSlot0(u32* out1, f32* out2) {
    *out1 = 0;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot12C(u32* out1, f32* out2) {
    *out1 = 0x12C;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot258(u32* out1, f32* out2) {
    *out1 = 0x258;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot384(u32* out1, f32* out2) {
    *out1 = 0x384;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateUnitFlat(u32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot12C(u32* a, f32* b) {
    *a = 0x12C;
    *b = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot258(u32* a, f32* b) {
    *a = 0x258;
    *b = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot384(u32* a, f32* b) {
    *a = 0x384;
    *b = 1.0f;
}

// Rand-gated rate query: when mtRand(100) is at/above the threshold, writes
// the 1.0f fallback to *out2; otherwise writes the movement-rate divisor
// (*out2 = +0x1D8 rate over +0x138 divisor, 0.0f when the divisor reads 0).
// *out1 receives 0.
void cf::CtrlMoveEne::RateRandGate50Slot0(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 70 and *out1 = 0x12C.
void cf::CtrlMoveEne::RateRandGate46Slot12C(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x46) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x12C;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 60 and *out1 = 0x258.
void cf::CtrlMoveEne::RateRandGate3CSlot258(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x3C) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x258;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 50 and *out1 = 0x384.
void cf::CtrlMoveEne::RateRandGate32Slot384(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x32) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x384;
}

// Rand-gated movement-rate setter (retail CtrlMoveEne_RateSelectDuel50): when mtRand(100) is
// at/above 0x50, writes the movement-rate divisor into *out2, *out1 = 0x3C and
// raises the +0x80 flag; otherwise the same rate with *out1 = 0x12C. The rate
// is +0x1D8 over +0x138 (0.0f fallback when the divisor reads 0).
void cf::CtrlMoveEne::RateSelectDuel50(u32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        f32 div = *this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
            f32 denom = *sub->CfObject_getMoveRateScale();
            result = *sub->CfObjectMove_getMovementRate() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x3C;
        this->mStateFlags |= 0x80;
    } else {
        f32 div = *this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
            f32 denom = *sub->CfObject_getMoveRateScale();
            result = *sub->CfObjectMove_getMovementRate() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x12C;
    }
}

// Three-way rand-gated movement-rate setter (retail CtrlMoveEne_RateSelectTriple5A3C): mtRand(100)
// at/above 0x5A behaves like CtrlMoveEne_RateSelectDuel50's high path (*out1 = 0x3C + flag);
// in [0x3C, 0x5A) writes the 1.0f fallback; below 0x3C writes the rate with
// *out1 = 0x12C.
void cf::CtrlMoveEne::RateSelectTriple5A3C(u32* out1, f32* out2) {
    int r = ml::math::mtRand(100);
    if (r >= 0x5A) {
        f32 div = *this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
            f32 denom = *sub->CfObject_getMoveRateScale();
            result = *sub->CfObjectMove_getMovementRate() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x3C;
        this->mStateFlags |= 0x80;
    } else {
        if (r >= 0x3C) {
            *out2 = 1.0f;
        } else {
            f32 div = *this->mpDataPtr->mPosObj->CfObject_getMoveRateScale();
            f32 result;
            if (div) {
                cf::CfObjectMove* sub = static_cast<cf::CfObjectMove*>(this->mpDataPtr->mPosObj);
                f32 denom = *sub->CfObject_getMoveRateScale();
                result = *sub->CfObjectMove_getMovementRate() / denom;
            } else {
                result = 0.0f;
            }
            *out2 = result;
        }
        *out1 = 0x12C;
    }
}

// Stores a heading value, forwards it to the movement sub-object's vtable
// +0xC4 slot, and raises the battle-state event while the +0x74 slot reports
// active.
void cf::CCtrlMoveData::commitHeadAngle(f32 f) {
    cf::CCtrlMoveData* data = this;
    data->field_0x0C = f;
    cf::CfObject* sub = data->mPosObj;
    if (sub) {
        sub->CfObject_setMoveHeadAngle(f);
        if (data->mPosObj->CfObject_isMoveActiveNow() != 0) {
            static_cast<cf::CfObjectMove*>(data->mPosObj)->setAnimModeArgs(3, 0, -1, 1);
        }
    }
}

// Tail 0.9238 .sdata2 slot used by RunMoveStateMachine's alignment check.
extern const f32 sMoveAlignCosThreshold = 0.923799991607666f;
