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
#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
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

// Scale of the 0..200 roll in ProbeApproachPoint (0..1). Retail keeps it as writable data.
static f32 sProbeRandScale = 0.005f;  // name-guess

inline void cf::CtrlMoveEne::startMoveAnim(CfObjectMove* obj) {
    if (obj->mTarget[0] != 0 && obj->mSubObj98 != 0 && (obj->mSubObj98->flags7A4 & 0x10000) == 0) {
        obj->setAnimModeArgs(3, 0, -1, 1);
        obj->setStateBitFlag(4);
        mStateFlags |= 1;
    }
}

inline void cf::CtrlMoveEne::faceAngle(f32 angle) {
    CfObjectMove* obj = mpDataPtr->mField28;
    obj->CfObject_setMoveHeadAngle(angle);
    startMoveAnim(obj);
}

inline void cf::CtrlMoveEne::calcGoalDirection(ml::CVec3* dir) {
    *dir = mPosition - *mpDataPtr->mField28->CfObject_getPosVector();
    if (dir->x || dir->y || dir->z) {
        dir->normalizeSub();
    }
}

// From CtrlNpc.cpp (do not include CtrlNpc.hpp here - its C-ABI decls
// clash with CtrlMoveEne.hpp on ColiSetAxisBlockInverse / scnImN4DynStart).


// Rate selectors indexed by the bdat move state (+0x50 / +0x5C): each one
// writes the next state timer and the move rate.
static void (cf::CtrlMoveEne::*sRateSelectors[])(s32* timer, f32* rate) = {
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
    mHeading = mpDataPtr->mField28->CfObject_getMoveHeadAngle();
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
    if (ctrl->mpDataPtr->mField28->CfObject_getMoveSpeedRate() != 0.0f) {
        ctrl->syncPosition();
        ctrl->TickMoveControl();
        if (ctrl->mMoveHook != 0) {
            if (ctrl->CheckKeepMoving() != 0) {
                (ctrl->*ctrl->mMoveHook)();
            }
        }
    }
}

inline int cf::CtrlMoveEne::isDisabled() {
    CfObjectEne* obj = static_cast<CfObjectEne*>(mpDataPtr->mField28);
    int disabled = 0;
    if (obj->CBattleState_isStatusActive(6) != 0 || obj->CBattleState_isStatusActive(7) != 0 ||
        obj->CBattleState_isStatusActive(12) != 0) {
        disabled = 1;
    }
    return disabled;
}

// Counts the frames spent within 2 units of mVec138; nonzero once a second has passed.
inline int cf::CtrlMoveEne::checkStationary(f32 frameStep) {
    ml::CVec3 diff;
    diff.sub(mVec138, *mpDataPtr->mField28->CfObject_getPosVector());
    if (diff.lenSq() <= 4.0f) {
        field_0x19C += frameStep;
        if (field_0x19C > 60.0f) {
            field_0x19C = 60.0f;
            return 1;
        }
    } else {
        mVec138 = *mpDataPtr->mField28->CfObject_getPosVector();
        field_0x19C = 0.0f;
    }
    return 0;
}

// Kills an enemy that fell out of the map; nonzero while it is falling.
inline int cf::CtrlMoveEne::checkFallDeath(CfObjectEne* obj, CActParamAnimGame* anim) {
    if ((anim->field4EC & 0x80) != 0 && (anim->field4EC & 0x40000) != 0) {
        obj->CActorParam_addHp(-obj->CActorParam_getHp());
        return 1;
    }
    if ((anim->field4EC & 0x100000) != 0) {
        field_0x178 = 0.0f;
        mStateFlags |= 0x40000000;
        if (anim->getField532() >= 100) {
            obj->CActorParam_addHp(-obj->CActorParam_getHp());
        }
        return 1;
    }
    u32 falling = anim->field4EC & 0x40000;
    return falling != 0;
}

// Nonzero when the enemy stays in battle; otherwise its home point is reset.
inline int cf::CtrlMoveEne::checkHoldBattle(CfObjectEne* obj, CActParamAnimGame* anim) {
    if ((mMoveFlags & 0x40) != 0) {
        if (anim->field4F8 > 0.0f) {
            return 1;
        }
        mVec144 = field_0x00;
        mVec144.y = obj->CfObject_getPosVector()->y;
    } else if ((mMoveFlags & 0x8) != 0) {
        return 1;
    } else if ((anim->field4EC & 2) == 0) {
        return 1;
    } else {
        mVec144 = field_0x00;
    }
    return 0;
}

// Per-frame battle update: flight height, speed scale, and the decision to stay in the
// battle or leave it (home point and player ranges, timers, the party leader's state).
void cf::CtrlMoveEne::UpdateBattleAI() {
    syncPosition();
    mStateFlags &= 0x7F613E7F;
    if ((mStateFlags & 0x1000) == 0) {
        if ((mStateFlags & 0x08000000) == 0) {
            // First battle frame: face the way the owner is heading.
            mVelocity.set(nw4r::math::SinRad(mpDataPtr->mField28->CfObject_getMoveHeadAngle()), 0.0f,
                          nw4r::math::CosRad(mpDataPtr->mField28->CfObject_getMoveHeadAngle()));
        }
        mStateFlags |= 0x08000000;
        if (++mBattleTickTimer > 300) {
            mBattleTickTimer = 300;
        }

        cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mpDataPtr->mField28);
        cf::CActParamAnimGame* anim = obj->mTarget[0];
        if (obj->CActorParam_isBattleLocked() != 0 && obj->CActorParam_getHp() <= 0.0f) {
            if (anim != 0 && (mMoveFlags & 0x8) != 0) {
                mStateFlags &= ~0x10000;
                anim->setSnapFlags(0, 1, 0.0f);
                obj->CfObject_setMoveBusyState(0);
            }
            return;
        }

        int forced = 0;
        if (anim != 0) {
            int acting = 1;
            if (!obj->hasActorStatus(0xA) && !obj->hasActorStatus(9)) {
                acting = 0;
            }
            CheckActorState(obj, 1, acting);

            if ((mMoveFlags & 0x38) != 0) {
                if ((mMoveFlags & 0x8) != 0) {
                    mStateFlags &= ~0x10000;
                    if (obj->hasActorStatus(0x1C)) {
                        anim->setSnapFlags(0, 1, 0.0f);
                        obj->CfObject_setMoveBusyState(0);
                    } else if ((mStateFlags & 0x800000) != 0) {
                        anim->setSnapFlags(0, 1, 0.0f);
                        obj->CfObject_setMoveBusyState(0);
                    } else {
                        // Pick the height to fly at from the target and the ground below.
                        obj->CfObject_setMoveBusyState(1);
                        cf::CfObjectActor* target =
                            MapFx_ResolveOwner(findObjectById(obj->CObjectParam_getSelfObjectId()));
                        if (target != 0) {
                            f32 height = 1.5f + target->CfObject_getPosVector()->y;
                            int keepHeight = 0;
                            if ((static_cast<cf::CtrlAct*>(mpDataPtr)->mField74 & 1) == 0) {
                                ml::CVec3 diff;
                                diff.sub(*obj->CfObject_getPosVector(), *target->CfObject_getPosVector());
                                if (--mApproachHeightTimer <= 0) {
                                    if (probeVertical(*obj->CfObject_getPosVector() + ml::CVec3(0.0f, 3.0f, 0.0f),
                                                      0x4A11, 0, 1, -12.0f, 0.7071f) != 0) {
                                        f32 floorY = obj->CfObject_getPosVector()->y - 20.0f;
                                        f32 ceilingY = 3.0f + obj->CfObject_getPosVector()->y;
                                        int found = 0;
                                        for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
                                            if (ScnRes_GetEntryHead2_E520(i)->y < 0.0f) {
                                                ml::CVec3* hit = ScnRes_GetEntryPtr_E50C(i);
                                                if (hit->y > obj->CfObject_getPosVector()->y && hit->y < ceilingY) {
                                                    ceilingY = hit->y;
                                                }
                                            }
                                        }
                                        for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
                                            if (ScnRes_GetEntryHead2_E520(i)->y > 0.0f) {
                                                ml::CVec3* hit = ScnRes_GetEntryPtr_E50C(i);
                                                if (hit->y > floorY && hit->y < ceilingY) {
                                                    found = 1;
                                                    floorY = hit->y;
                                                }
                                            }
                                        }
                                        if (found != 0) {
                                            mApproachHeight = 1.0f + floorY;
                                        } else {
                                            mApproachHeight = height;
                                        }
                                    } else {
                                        mApproachHeight = height;
                                    }
                                    mApproachHeightTimer = 60;
                                } else {
                                    height = mApproachHeight;
                                }
                            } else {
                                cf::CActParamAnimGame* targetAnim = target->mTarget[0];
                                if (targetAnim != 0) {
                                    if ((targetAnim->field4EC & 2) != 0) {
                                        height = 3.0f + target->CfObject_getPosVector()->y;
                                    } else if ((targetAnim->field0C & 2) == 0) {
                                        keepHeight = 1;
                                    }
                                }
                                mApproachHeight = height;
                                mApproachHeightTimer = 60;
                            }
                            if (acting != 0) {
                                keepHeight = 1;
                            }
                            if (keepHeight != 0) {
                                height = obj->CfObject_getPosVector()->y;
                            }
                            anim->setSnapFlags(1, 0, height);
                        }
                        setNodeSpeed(20.0f);
                    }
                }
                if ((mMoveFlags & 0x10) != 0) {
                    anim->field0C |= 0x2000;
                } else if ((mMoveFlags & 0x20) != 0) {
                    anim->field0C |= 0x4000;
                }
            }
            if ((mMoveFlags & 0x40) != 0) {
                anim->field4EC |= 4;
            }

            CScn* scene = gmScene;
            f32 frameStep = scene->getFrameDelta() * obj->CfObject_getMoveSpeedRate();
            int inAttack = 0;
            if (acting != 0) {
                obj->mColi.mFlags |= 0x200;
                cf::CAttackParam* attack = obj->CActorParam_getMoveRecord()->unk50;
                if (attack != 0) {
                    int kind = attack->unk3C;
                    inAttack = 1;
                    if (kind != 1 && kind != 2) {
                        inAttack = 0;
                    }
                }
            } else {
                obj->mColi.mFlags &= ~0x200;
            }

            // Ease the speed scale; a stuck enemy gets its full target speed for a while.
            if ((mStateFlags & 0x02000000) != 0) {
                f32 scale;
                if ((anim->field4EC & 0x80000000) != 0) {
                    field_0x19C = 0.0f;
                    scale = 0.7f;
                } else {
                    field_0x19C += frameStep;
                    if (field_0x19C >= 90.0f) {
                        if (field_0x19C >= 150.0f) {
                            mStateFlags &= ~0x02000000;
                            field_0x19C = 0.0f;
                        }
                        scale = mSpeedScaleTarget;
                    } else {
                        scale = 0.7f;
                    }
                }
                mSpeedScaleSmoothed += 0.1f * (scale - mSpeedScaleSmoothed);
            } else {
                mSpeedScaleSmoothed += 0.1f * (mSpeedScaleTarget - mSpeedScaleSmoothed);
                if (acting != 0) {
                    field_0x19C = 0.0f;
                    mVec138 = *obj->CfObject_getPosVector();
                } else if ((anim->field4EC & 0x80000000) != 0) {
                    if (checkStationary(frameStep) != 0) {
                        mStateFlags |= 0x02000000;
                    }
                } else {
                    field_0x19C -= frameStep;
                    if (field_0x19C < 0.0f) {
                        field_0x19C = 0.0f;
                    }
                }
            }
            mFloatParam2 = 0.1f;

            if ((mMoveFlags & 0x2) != 0) {
                mStateFlags &= ~0x04000000;
                return;
            }
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) {
                return;
            }
            if (cf::CBattleManager::getInstance()->mChain.isBattleType() != 0) {
                return;
            }

            scene = gmScene;
            f32 battleStep = scene->getFrameDelta() * obj->CfObject_getMoveSpeedRate();
            if (battleStep) {
                battleStep = 1.0f;
            }
            cf::CtrlAct* ctrl = static_cast<cf::CtrlAct*>(mpDataPtr);
            if (checkFallDeath(obj, anim) != 0) {
                return;
            }

            int chasing = 1;
            if ((mStateFlags & 0x04000000) != 0) {
                mStateFlags &= ~0x04000000;
                chasing = 0;
                forced = 1;
            } else {
                if ((anim->field4EC & 0x100) != 0 && (obj->unk3374 & 0x100000) == 0) {
                    return;
                }
                if ((mStateFlags & 4) != 0) {
                    // Follow the party leader out of battle.
                    cf::CfPartyInfo* party = lookupCA0ById(obj->field_0x45c0);
                    if (party != 0) {
                        cf::CfObjectActor* leader = party->ResolveLinkedObj();
                        if (leader != 0 && leader->mTarget[0] != 0) {
                            cf::CtrlEnemy* leaderCtrl =
                                static_cast<cf::CtrlEnemy*>(leader->CfObject_getCurrentTarget());
                            if (leaderCtrl != 0) {
                                if ((leaderCtrl->mMove.mStateFlags & 0x08000000) != 0) {
                                    field_0x196 = 0;
                                    if (checkHoldBattle(obj, anim) != 0) {
                                        return;
                                    }
                                    chasing = 0;
                                } else if (field_0x196++ >= 30) {
                                    chasing = 0;
                                }
                            }
                        }
                    }
                }
                if ((mStateFlags & 0x40000000) != 0) {
                    field_0x178 += battleStep;
                    if (field_0x178 >= 90.0f && field_0x178 <= 900.0f) {
                        field_0x178 = 0.0f;
                        mStateFlags &= ~0x40000000;
                    }
                    return;
                }
            }

            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != 0 && player->mTarget[0] != 0 && (player->mTarget[0]->field530 & 1) != 0) {
                chasing = 0;
            }
            if ((mMoveFlags & 0x40) != 0) {
                if (inAttack != 0) {
                    field_0x168 = 0.0f;
                } else {
                    if (isDisabled() == 0) {
                        field_0x168 += battleStep;
                        if (field_0x168 >= 600.0f) {
                            chasing = 0;
                            mVec144 = field_0x00;
                            mVec144.y = obj->CfObject_getPosVector()->y;
                        }
                    }
                }
            } else {
                if (inAttack != 0 || ((ctrl->mField74 >> 5) & 1) == 0) {
                    field_0x168 = 0.0f;
                } else {
                    field_0x168 += battleStep;
                    if (field_0x168 >= 900.0f) {
                        chasing = 0;
                    }
                }
            }
            if ((getUnk80664658()->mFlags & 0x10000) != 0) {
                chasing = 0;
            }

            if (chasing != 0) {
                // Give up once the home point and every player are out of range.
                ml::CVec3 diff;
                diff.sub(mVec144, *obj->CfObject_getPosVector());
                f32 limitSq;
                int range;
                if ((mStateFlags & 0x800) != 0) {
                    if ((mStateFlags & 0x10) != 0) {
                        limitSq = 10000.0f;
                        range = 1;
                    } else {
                        limitSq = 2500.0f;
                        range = 0;
                    }
                } else if ((mStateFlags & 0x10) != 0) {
                    limitSq = 57600.0f;
                    range = 1;
                } else {
                    range = 0;
                    limitSq = mAvoidDistSq;
                }
                if ((mMoveFlags & 0x4) != 0 || diff.lenSq() < limitSq) {
                    chasing = 0;
                    if (range != 1) {
                        if ((mMoveFlags & 0x100) != 0) {
                            range = 2;
                        }
                        f32 rangeSq = lbl_eu_804FB9C8[range];
                        if ((mMoveFlags & 0x400) != 0) {
                            rangeSq = mAvoidDistSq;
                        }
                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectActor* member =
                                static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                            if (member != 0 && member->CActorParam_getHp() > 0.0f) {
                                diff.sub(*obj->CfObject_getPosVector(), *member->CfObject_getPosVector());
                                if (diff.lenSq() < rangeSq) {
                                    chasing = 1;
                                    break;
                                }
                            }
                        }
                    } else {
                        f32 nearSq = lbl_eu_804FB9C8[0];
                        f32 farSq = lbl_eu_804FB9C8[1];
                        int away = 1;
                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectActor* member =
                                static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                            if (member != 0 && member->CActorParam_getHp() > 0.0f) {
                                diff.sub(*obj->CfObject_getPosVector(), *member->CfObject_getPosVector());
                                f32 distSq = diff.lenSq();
                                if (distSq < nearSq) {
                                    chasing = 1;
                                    away = 0;
                                    break;
                                }
                                if (distSq < farSq) {
                                    chasing = 1;
                                }
                            }
                        }
                        if (away != 0) {
                            if (++field_0x190 >= 450) {
                                chasing = 0;
                            }
                        } else {
                            field_0x190 = 0;
                        }
                    }
                    if (chasing != 0 && checkHoldBattle(obj, anim) != 0) {
                        return;
                    }
                }
            }
        }

        // Leave the battle, and make the whole group leave with this enemy.
        u32 grouped = mStateFlags & 4;
        int spread = !grouped;
        if (forced == 0 && grouped != 0) {
            spread = 1;
        }
        if (spread != 0) {
            cf::CfPartyInfo* party = lookupCA0ById(obj->field_0x45c0);
            if (party != 0) {
                for (int i = 0; i < party->mFieldA2; i++) {
                    cf::CfObjectActor* member = party->GetEnemySlotAt(i);
                    if (member != 0) {
                        cf::CtrlEnemy* memberCtrl =
                            static_cast<cf::CtrlEnemy*>(member->CfObject_getCurrentTarget());
                        if (memberCtrl != 0 && (memberCtrl->mMove.mStateFlags & 0x08000000) != 0) {
                            memberCtrl->mMove.mStateFlags |= 0x04000000;
                        }
                    }
                }
            }
        }
        ResetMoveState(obj, 1);
        if (anim != 0 && (obj->hasActorStatus(0x10) || obj->hasActorStatus(0xA) || obj->hasActorStatus(9))) {
            obj->setAnimModeArgs(0x31, 0, -1, 1);
        }
        cf::CBattleManager::getInstance()->unregisterBattleActor(obj);
    } else if ((mStateFlags & 0x2000) != 0) {
        mStateFlags &= ~0x2000;
        cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mpDataPtr->mField28);
        if (obj->checkStateFlags(0x200) == 0) {
            obj->unk3374 &= ~0x08000000;
            mStateFlags &= ~0x1000;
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
        f32 cz = nw4r::math::CosRad(ctrl->mpDataPtr->mField28->CfObject_getMoveHeadAngle());
        v->mVelocity.x = nw4r::math::SinRad(ctrl->mpDataPtr->mField28->CfObject_getMoveHeadAngle());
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
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(ctrl->mpDataPtr->mField28);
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
                                       const ml::CVec3* center, f32 distRange,
                                       f32 distMin, int arg) {
    cf::CfObjectMove* sub =
        mpDataPtr->mField28;
    // Random walk distance interpolated between distMin and distRange.
    f32 dist = distMin + distRange * (sProbeRandScale * (f32)ml::math::mtRand(201));
    // Heading index: the move sub's own heading, or a random half-turn.
    f32 ang;
    if (arg != 0) {
        ang = sub->CfObject_getMoveHeadAngle();
    } else {
        ang = ml::math::degToRad(ml::math::mtRand(360));
    }
    // Candidate point around `center` at angle ang, radius dist.
    ml::CVec3 pos;
    pos.x = dist * nw4r::math::SinRad(ang);
    pos.z = dist * nw4r::math::CosRad(ang);
    pos.z += center->z;
    pos.x += center->x;
    pos.y = center->y;
    // Reject points inside the keep-away radius around the move sub.
    ml::CVec3 diff;
    diff.sub(pos, *sub->CfObject_getPosVector());
    f32 th = 0.3f * distRange;
    if (diff.x * diff.x + diff.z * diff.z >= th * th) {
        if ((mMoveFlags & 0x8u) != 0) {
            // Adopt the point; return the normalized direction to the sub.
            mPosition = pos;
            mStateFlags |= 0x20;
            *out = mPosition - *sub->CfObject_getPosVector();
            if (out->x || out->y || out->z) {
                out->normalizeSub();
            }
            return 1;
        }
        // Ground probe at the candidate point.
        pos.y += 10.0f;
        typedef int (*BE398GroundProbe2)(void*, u32, u32, u32, f32, f32);
        if (((BE398GroundProbe2)ScnRes_VertRayForward_E398)(&pos, 0x4a11, 0, 1,  // DEBT(callcast): C symbol; retail callers use several incompatible arities / GPR-vs-FPR arg views
                                               -20.0f,
                                               0.7071f) != 0) {
        // Height-band scan over the collision-list objects near the candidate.
        f32 lo = center->y - 100.0f;
        f32 hi = 100.0f + center->y;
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
                    f32 d = ml::math::abs(y - center->y);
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
            f32 lim = 0.3f;
            if ((mMoveFlags & 0x40u) != 0) {
                if (sub->mTarget[0] != 0) {
                    lim = sub->mTarget[0]->field508 * 0.5f;
                }
                if (span <= lim) return 0;
            } else {
                if (sub->mTarget[0] != 0) {
                    lim = sub->mTarget[0]->field508 * 1.5f;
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
    cf::CActParamAnimGame* f60;
    int level = (int)(2.0f * obj->getColiRadius());
    if (level > 19) {
        level = 19;
    }
    f60 = obj->mTarget[0];
    int mode = 10;
    int canMove = 1;
    int locked = 0;
    int keepFlag = (keep == 0);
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
                        int esc = obj->field_0x45c4;
                        if (esc == 0) esc = 1;
                        f32 spawnDist = b89->mField8C;
                        u32 seedOrCount = obj->field_0x45c6;
                        if (esc == 1) {
                            seedOrCount = mListSel;
                        } else {
                            spawnDist += obj->mColi.mExtent.x;
                        }
                        ml::CVec3 target;
                        cf::CfSpawnPose info;
                        info.InitRecord(&ml::CVec3(*player->CfObject_getPosVector()),
                                        player->CfObject_getMoveHeadAngle(), esc, seedOrCount, spawnDist,
                                        obj->mColi.mExtent.x + player->mColi.mExtent.x);
                        info.field_2D = 0;
                        info.ComputeSpawnPose(&target);
                        mMachineFlags &= ~4;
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
            mpDataPtr->mField14 >= 0.1f) {
            if ((mStateFlags & 0x400u) != 0) {
                if (--mFallHoldTimer <= 0) {
                    mFallHoldTimer = 0;
                    mStateFlags &= ~0x400u;
                }
                if ((f60->field4EC & 0x40000u) == 0) {
                    keepFlag = 0;
                }
                mpDataPtr->mField14 = 0.0f;
            } else {
                f32 c = nw4r::math::CosRad(mpDataPtr->mFieldC);
                f32 s = nw4r::math::SinRad(mpDataPtr->mFieldC);
                int fall = 1;
                ml::CVec3 dir(s, 1.0f, c);
                ml::CVec3 probe = *obj->CfObject_getPosVector() + dir;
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
                        mStateFlags |= 0x400;
                        mFallHoldTimer = 15;
                        keepFlag = 0;
                    }
                    mpDataPtr->mField14 = 0.0f;
                } else if ((mMoveFlags & 0x100u) != 0 &&
                           ((ml::CVec3*)ScnRes_GetEntryHead2_E520(0))->y < 0.89f) {
                    mpDataPtr->mField14 = 0.0f;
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
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mpDataPtr->mField28);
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
    cf::CfObjectMove* sub = mpDataPtr->mField28;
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
        f32 len = dist + (field_0x18A >> 1);
        ml::CVec3 offset = dir * len;
        if (sEneColiProbe->walkSegment(&sub->mColi, &base, &(base + offset), 2, 1,
                                       &sEneColiProbeBuffer) == 0) {
            if (followRoute(&(*sub->CfObject_getPosVector() + offset), 1) != 0) {
                mVec150 = *sub->CfObject_getPosVector() + offset;
                mStateFlags = (mStateFlags | 0x40000) & ~0x20000u;
                field_0x18A = 30;
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                faceAngle(ang);
                *out = dir;
                mVelocity = *out;
                mpDataPtr->mField14 = 0.0f;
                return 1;
            }
        }
        field_0x18A--;
    } else if (field_0x18A-- == 0) {
        if ((mStateFlags & 0x80000u) != 0) {
            // Stuck: sweep straight down from just above the position.
            if (sEneColiProbe->sweepSegNodes(&sub->mColi,
                                             &(mPosition + ml::CVec3(0.0f, 0.5f, 0.0f)), 2, 1) != 0) {
                mEscapeTimer = 600;
            }
            mStateFlags &= ~0x80000u;
            field_0x18A = 15;
        } else {
            // Probe straight ahead along the move direction.
            ml::CVec3 base(sub->CfObject_getPosVector()->x,
                           0.5f + sub->CfObject_getPosVector()->y,
                           sub->CfObject_getPosVector()->z);
            if (sEneColiProbe->walkSegment(&sub->mColi, &base, &(base + *out * dist), 2, 1,
                                           &sEneColiProbeBuffer) != 0) {
                mStateFlags |= 0x20000;
                field_0x18A = 9;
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
        faceAngle(want);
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
void cf::CtrlMoveEne::TrackMoveTarget(ml::CVec3* out, const ml::CVec3* src, f32 dist) {
    cf::CfObjectMove* sub = mpDataPtr->mField28;
    if ((mStateFlags & 0x40000u) != 0) {
        // On a detour: stay on it until it is reached, blocked or timed out.
        f32 dx = mVec150.x - sub->CfObject_getPosVector()->x;
        f32 dz = mVec150.z - sub->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            mStateFlags &= ~0x60000u;
            field_0x18A = 60;
        } else {
            if (updateMove(out, &mVec150, 0, 0) != 0) {
                if (field_0x18A-- == 0) {
                    mStateFlags &= ~0x60000u;
                    field_0x18A = 60;
                }
            } else {
                mStateFlags &= ~0x60000u;
                field_0x18A = 60;
            }
            return;
        }
    }
    if (followRoute(&mPosition, 1) != 0) {
        calcGoalDirection(out);
    } else {
        updateMove(out, &mPosition, 0, 0);
    }
    if ((mStateFlags & 0x20000u) != 0) {
        // Blocked: look for a detour to the sides, alternating and widening.
        ml::CVec3 base(sub->CfObject_getPosVector()->x,
                       0.5f + sub->CfObject_getPosVector()->y,
                       sub->CfObject_getPosVector()->z);
        f32 heading = nw4r::math::Atan2Rad(out->x, out->z);
        u16 count = field_0x18A;
        f32 side = (count & 1) ? 1.0f : -1.0f;
        count >>= 1;
        heading += ml::halfpi * ((1.0f + (int)count) * side);
        f32 c = nw4r::math::CosRad(heading);
        f32 s = nw4r::math::SinRad(heading);
        ml::CVec3 dir(s, 0.0f, c);
        f32 len = 1.5f + dist;
        ml::CVec3 offset = dir * len;
        if (sEneColiProbe->walkSegment(&sub->mColi, &base, &(base + offset), 2, 1,
                                       &sEneColiProbeBuffer) == 0) {
            if (followRoute(&(*sub->CfObject_getPosVector() + offset), 1) != 0) {
                mVec150 = *sub->CfObject_getPosVector() + offset;
                mStateFlags = (mStateFlags | 0x40000) & ~0x20000u;
                field_0x18A = 150;
                return;
            }
        }
        if (++field_0x18A >= 3) {
            mStateFlags &= ~0x60000u;
            field_0x18A = 60;
        }
    } else if (field_0x18A-- == 0) {
        // Probe straight ahead along the move direction.
        ml::CVec3 base(sub->CfObject_getPosVector()->x,
                       0.5f + sub->CfObject_getPosVector()->y,
                       sub->CfObject_getPosVector()->z);
        if (sEneColiProbe->walkSegment(&sub->mColi, &base, &(base + *out * dist), 2, 1,
                                       &sEneColiProbeBuffer) != 0) {
            mStateFlags |= 0x20000;
            field_0x18A = 0;
        } else {
            field_0x18A = 30;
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
    static_cast<cf::CtrlAct*>(mpDataPtr)->clearState30();
    static_cast<cf::CtrlAct*>(mpDataPtr)->updateData70();
}

// Zeroes the +0x1928 move-data slots of the battle object (retail emits the
// 48-store block inline at each of the four call sites in CtrlMoveEne_CheckKeepMoving).
static inline void D51CZeroSlots(cf::CfObjectEne* obj) {
    for (int i = 0; i < 8; i++) {
        obj->unk1928.mEntries[i].init();
    }
}

// Goal of the return walk reached: stop, clear the combat records and pose
// flying bodies (three identical expansions in CheckKeepMoving).
// name-guess: finishReturn
inline void cf::CtrlMoveEne::finishReturn(cf::CfObjectEne* obj) {
    mpDataPtr->mField14 = 0.0f;
    mStateFlags |= 0x20000000;
    D51CZeroSlots(obj);
    obj->CObjectParam_signalActionEnd(0);
    if (obj->CActorParam_isBattleLocked() == 0) {
        obj->dispatchItemLoad(3);
    }
    field_0x168 = 0.0f;
    if ((mMoveFlags & 0x8u) != 0 && mPartsMode != 0) {
        cf::CActParamAnimGame* anim = obj->mTarget[0];
        if (anim != 0) {
            anim->setSnapFlags(0, 1, 0.0f);
            setAnimPosVec(anim, &ml::CVec3::zero);
        }
        obj->CfObject_setMoveBusyState(1);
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
    int keepMoving = 1;
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mpDataPtr->mField28);
    cf::CActParamAnimGame* anim = obj->mTarget[0];
    if ((mStateFlags & 0x8u) != 0 && anim != 0) {
        if (anim->getAnimModelId() != 0x66) {
            mStateFlags &= ~0x8u;
        } else {
            keepMoving = 0;
        }
    }
    if ((mStateFlags & 0x1000u) != 0) {
        if ((mStateFlags & 0x20000000u) != 0) {
            // Back at the goal: hold there for 150 frames, then drop the return state.
            mpDataPtr->mField14 = 0.0f;
            if (anim != 0 && (mMoveFlags & 0x8u) != 0) {
                if (mPartsMode != 0) {
                    anim->setSnapFlags(0, 1, 0.0f);
                    setAnimPosVec(anim, &ml::CVec3::zero);
                    obj->CfObject_setMoveBusyState(1);
                    obj->CfObject_setMoveTargetVec(&mVec144);
                } else {
                    anim->setSnapFlags(1, 0, mVec144.y);
                }
            }
            CScn* scene = gmScene;
            field_0x168 += scene->getFrameDelta() * obj->CfObject_getMoveSpeedRate();
            if (field_0x168 >= 150.0f) {
                mStateFlags &= ~0x22003800u;
                obj->unk3374 &= ~0x08000000u;
                D51CZeroSlots(obj);
                obj->CObjectParam_signalActionEnd(0);
                if (obj->CActorParam_isBattleLocked() == 0) {
                    obj->dispatchItemLoad(3);
                }
                field_0x168 = 0.0f;
                clearNodeFlags();
                field_0x19C = 0.0f;
                mIdleTimer = 0;
                CPartsChange_ClearElemTimerForObj(obj);
                mpDataPtr->mField14 = 0.0f;
            }
        } else {
            field_0x168 = 0.0f;
            if (anim != 0) {
                mSpeedScaleSmoothed += 0.1f * (0.7f - mSpeedScaleSmoothed);
                mStateFlags &= ~0x8000u;
                obj->mColi.mLevel = 249;
                obj->unk3374 |= 0x08000000;
                ml::CVec3 dir(0.0f, 0.0f, 0.0f);
                if (mIdleTimer++ >= 300 || (anim->field4EC & 0x40000u) != 0) {
                    // Took too long, or lost the ground (flag 0x40000): jump to the goal.
                    obj->CfObject_setMoveTargetVec(&mVec144);
                    finishReturn(obj);
                } else {
                    ml::CVec3 diff;
                    diff.sub(mVec144, *obj->CfObject_getPosVector());
                    f32 reachSq = mPartsMode != 0 ? 0.25f : 1.0f;
                    if (diff.lenSq() <= reachSq) {
                        if (mPartsMode != 0) {
                            obj->CfObject_setMoveTargetVec(&mVec144);
                        }
                        finishReturn(obj);
                    } else if ((mMoveFlags & 0x8u) != 0) {
                        dir = mVec144 - *obj->CfObject_getPosVector();
                        if (dir.x || dir.y || dir.z) {
                            dir.normalizeSub();
                        }
                        anim->setSnapFlags(1, 1, mVec144.y);
                        if (diff.x * diff.x + diff.z * diff.z > 0.25f) {
                            setFacing(&dir, 40.0f / *obj->CfObject_getMoveRateScale());
                        } else {
                            mpDataPtr->mField14 = 0.0f;
                        }
                    } else {
                        updateMove(&dir, &mVec144, 1, 0);
                        setFacing(&dir, 40.0f / *obj->CfObject_getMoveRateScale());
                    }
                }
            } else {
                obj->CfObject_setMoveTargetVec(&mVec144);
                finishReturn(obj);
            }
            obj->CObjectParam_signalActionEnd(0);
        }
        keepMoving = 0;
    } else {
        // Not returning: remember the position and ease the speed scale.
        mVec144 = *obj->CfObject_getPosVector();
        mSpeedScaleSmoothed += 0.1f * (mSpeedScaleTarget - mSpeedScaleSmoothed);
    }
    // Play the entry's waiting animation once, after a random delay.
    if ((mStateFlags & 0x80u) != 0) {
        if ((mStateFlags & 0x100u) != 0) {
            if (--mAnimDelayTimer <= 0) {
                mStateFlags &= ~0x180u;
                if (anim != 0) {
                    startAnimSlot(anim, 1, 0, 2, 0);
                }
            }
        } else {
            mStateFlags |= 0x100;
            mAnimDelayTimer = (ml::math::mtRand(60) + 30) * 30;
            if (anim != 0) {
                startAnimSlot(anim, 1, 0, 0, 0);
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
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mpDataPtr->mField28);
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
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mpDataPtr->mField28);
    startMoveList();
    BdatValue match;
    match.w = ene->getEneBdatColumn("routeID");
    int matchId = match.h;
    view->mMoveEntryCount = 0;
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
                entry->mPos.x = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posX", i));
                entry->mPos.y = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posY", i));
                entry->mPos.z = (f32)BdatValue::toS16(ene->getEneBdatByIndex("posZ", i));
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
        view->mMoveEntryCount = idx;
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
    cf::CfObject* sub = this->mpDataPtr->mField28;
    // Retail branches around the subtraction only (no null-materialising
    // select): obj stays null when the move-sub pointer is null.
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(sub);
    int active;
    if ((obj->CfObject::unk64 & 0x04000000u) != 0) {
        active = 1;
    } else {
        active = (lookupCA0BySelf(obj) == 0);
    }
    this->mStateFlags = 0;
    this->mMoveMode = 0;
    if ((obj->unk3374 & 0x800u) != 0) {
        // MWCC forwards the just-stored zero into this read-modify-write
        // (retail: ori r0, <zero reg>, 0x40).
        this->mStateFlags |= 0x40;
    }
    if (BdatValue::toU8(obj->getEneBdatColumn("snap")) == 0) {
        this->mMoveFlags |= 1;
    }
    if (active != 0) {
        // Battle state active: pick the hook / init path from the flags.
        if ((this->mStateFlags & 0x40u) != 0) {
            this->startMoveHeading();
            this->mMoveFlags &= ~0x800u;
        } else {
            u8 poposY = BdatValue::toU8(obj->getEneBdatColumn("pop_type"));
            if ((poposY & 1) != 0) {
                this->InitMoveHook();
            } else if ((poposY & 4) != 0) {
                this->InitMoveList();
            } else {
                this->startMoveHeading();
            }
        }
    } else {
        // Inactive: seed the counters and run the party-position probe.
        this->startStateMachine();
        this->mMachineFlags = 0;
        this->mMachineCounter = (u16)(ml::math::mtRand() & 0xF);
        this->mListSel = (u32)(ml::math::mtRand() & 0xFFFF);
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
                int esc = obj->field_0x45c4;
                if (esc == 0) esc = 1;
                f32 spawnDist = b89->mField8C;
                u32 seedOrCount = obj->field_0x45c6;
                if (esc == 1) {
                    seedOrCount = this->mListSel;
                } else {
                    spawnDist += obj->mColi.mExtent.x;
                }
                ml::CVec3 tmp20 = *player->CfObject_getPosVector();
                f32 playerHead = player->CfObject_getMoveHeadAngle();
                f32 sum = obj->mColi.mExtent.x + player->mColi.mExtent.x;
                cf::CfSpawnPose info;
                info.InitRecord(&tmp20, playerHead, esc, seedOrCount, spawnDist, sum);
                if ((this->mMoveFlags & 1) != 0) info.field_2D = 0;
                int r = info.ComputeSpawnPose(&this->mPosition);
                if ((obj->unk3374 & 0x100u) != 0) {
                    this->mMachineFlags |= 4;
                    this->mPosition.y = obj->CfObject_getPosVector()->y;
                    obj->CfObject_setMoveTargetVec(&this->mPosition);
                } else if (r != 0) {
                    this->mMachineFlags |= 4;
                    obj->CfObject_setMoveTargetVec(&this->mPosition);
                }
                if ((this->mMoveFlags & 1) != 0) this->mStateFlags |= 0x200;
            }
        }
        // Commit the battle position and the movement-rate divisor.
        this->mGoalPos = *obj->CfObject_getPosVector();
        f32 moveRate = this->getMoveRate();
        this->field_0x60 = moveRate;
        this->field_0x64 = 0.0f;
        this->field_0x70 = 0;
        this->field_0x72 = 0;
        this->field_0x76 = 0;
        this->mStateFlags |= 0x80000004u;
        this->mMoveMode = 3;
    }
    // Shared tail: resolve the mode byte and the scale values.
    this->mPartsMode = 0;
    u32 mode = BdatValue::toU8(obj->getEneBdatColumn("posATR"));
    if ((obj->unk3374 & 0x100u) != 0) {
        this->mMoveFlags |= 0x8;
        s16 m = (s16)this->mMoveMode;
        if (m != 1 && m != 2) {
            CfPartsElem4C* p = CPartsChange_GetActorTable()->FindPartsElem(obj);
            if (p != 0 && (p->mFlags24 & 0xB0) != 0) {
                this->mStateFlags |= 0x10000;
                u8 b24 = p->mFlags24;
                if ((b24 & 0x10) != 0) this->mPartsMode = 1;
                else if ((b24 & 0x20) != 0) this->mPartsMode = 2;
                else this->mPartsMode = 3;
            }
        }
        this->mTargetHeight = BdatValue::toS16(obj->getEneBdatColumn("posY"));
        if (mode == 1) this->mTargetHeight *= 0.1f;
        else if (mode == 2) this->mTargetHeight *= 0.01f;
        this->mApproachHeight = this->mTargetHeight;
    }
    if (mode == 5) this->mMoveFlags |= 0x200;
    if ((obj->unk3374 & 0x10000u) != 0) this->mMoveFlags |= 0x40;
    BdatHeader* fp = getFP(obj->mObjectName);
    u8 v = BdatValue::toU8(getBdatStringColumnValue(fp, "avoid", obj->unk8C_3));
    this->mAvoidDistSq = (f32)v;
    if (mode == 3 || v == 0xFF) this->mMoveFlags |= 0x2;
    else if (v == 0xFE) this->mMoveFlags |= 0x4;
    else if (v == 0xFD) this->mMoveFlags |= 0x80;
    else if (v == 0xFC) {
        this->mMoveFlags |= 0x100;
        this->mAvoidDistSq = 70.0f;
    } else if (v == 0xFB) {
        this->mMoveFlags |= 0x400;
        this->mAvoidDistSq = 80.0f;
    }
    f32 f16C = this->mAvoidDistSq;
    if (f16C >= 5.0f) this->mAvoidDistSq = f16C * f16C;
    else this->mAvoidDistSq = 2500.0f;
    if ((obj->unk3374 & 0x200u) != 0) this->mMoveFlags |= 0x10;
    if ((obj->unk3374 & 0x400u) != 0) this->mMoveFlags |= 0x20;
    this->field_0x00 = *obj->CfObject_getPosVector();
    if ((this->mMoveFlags & 0x40) != 0) {
        this->field_0x00.y = BdatValue::toS16(obj->getEneBdatColumn("posY"));
        if (mode == 1) this->field_0x00.y *= 0.1f;
        else if (mode == 2) this->field_0x00.y *= 0.01f;
    }
    this->mVec144 = this->field_0x00;
    if (mode == 4) {
        static_cast<cf::CtrlAct*>(this->mpDataPtr)->mField74 |= 0x2000;
    }
}


// Talk-state hold (inlined into every move hook): while the +1 state flag is
// set, a +0x10000 talk bit in the sub's +0x98 object restarts the +0xC4
// target's anim slot, and a busy +0xC4 target keeps the hold (returns 1 and
// zeroes the move data); otherwise the +1 flag is dropped.
inline int cf::CtrlMoveEne::checkTalkHold() {
    if ((mStateFlags & 1u) != 0) {
        cf::CfObjectMove* sub = mpDataPtr->mField28;
        CScnItemModelNw4r* p98 = sub->mSubObj98;
        if (p98 != 0 && (p98->flags7A4 & 0x10000u) != 0) {
            if (sub->mTarget[0] != 0) {
                startAnimSlot(sub->mTarget[0], 1, 0, -1, 0);
            }
        } else if (sub->mTarget[0] != 0 && sub->checkStateFlags(4) != 0) {
            mpDataPtr->mField14 = 0.0f;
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
            this->mpDataPtr->mField28->mTarget[0];
        if (c4 != 0) {
            c4->setSnapFlags(0, 1, 0.0f);
            this->mpDataPtr->mField28->CfObject_setMoveBusyState(1);
        }
    }
    if (this->checkTalkHold() == 0) {
        // Heading logic: compare the sub's heading with the +0x4C target
        // heading through the cos of their difference.
        f32 cosA = nw4r::math::CosRad(this->mpDataPtr->mField28->CfObject_getMoveHeadAngle());
        f32 cosB = nw4r::math::CosRad(this->mHeading);
        f32 sinA = nw4r::math::SinRad(this->mpDataPtr->mField28->CfObject_getMoveHeadAngle());
        f32 sinB = nw4r::math::SinRad(this->mHeading);
        if (sinB * sinA + cosB * cosA <= 0.707099974155426f) {
            // Facing the target: turn toward +0x4C and engage the +0x98 state
            // unless its +0x8000 bit is set.
            faceAngle(mHeading);
        } else {
            // Not facing: with mode 2/3, raise the +0x10000 flag and issue the
            // matching battle-event / icon-dismiss sequence.
            s16 mode = v->mPartsMode;
            if (mode != 0 && (this->mStateFlags & 0x10000u) == 0 &&
                (this->mpDataPtr->mField28)
                        ->mTarget[0] != 0) {
                this->mStateFlags |= 0x10000;
                if (mode == 2) {
                    this->mpDataPtr->mField28->setAnimModeArgs(1, 0, 0, 1);
                    (this->mpDataPtr->mField28)
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & 0x8u) != 0) {
                        this->mpDataPtr->mField28->CfObject_setMoveBusyState(1);
                    }
                } else if (mode == 3) {
                    this->mpDataPtr->mField28->setAnimModeArgs(1, 0, 1, 1);
                    (this->mpDataPtr->mField28)
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & 0x8u) != 0) {
                        this->mpDataPtr->mField28->CfObject_setMoveBusyState(1);
                    }
                }
            }
        }
        // Commit the heading as the movement direction and zero the move data.
        f32 c = nw4r::math::CosRad(this->mpDataPtr->mField28->CfObject_getMoveHeadAngle());
        f32 s = nw4r::math::SinRad(this->mpDataPtr->mField28->CfObject_getMoveHeadAngle());
        v->mVelocity.x = s;
        v->mVelocity.z = c;
        v->mVelocity.y = 0.0f;
        this->mpDataPtr->mField14 =
            0.0f;
    }
}

// Waypoint latch (inlined): counts the frames spent within 1.0 of mVec138
// and returns 1 once 60 have passed; moving away relatches mVec138.
inline int cf::CtrlMoveEne::checkWaypointLatch() {
    ml::CVec3 diff;
    diff.sub(mVec138, *mpDataPtr->mField28->CfObject_getPosVector());
    if (diff.lenSq() <= 1.0f) {
        if (++mIdleTimer > 60) {
            mIdleTimer = 60;
            return 1;
        }
    } else {
        mVec138 = *mpDataPtr->mField28->CfObject_getPosVector();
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
    cf::CfObjectMove* sub = this->mpDataPtr->mField28;
    if (sub->mTarget[0] == 0 || !sub->CfObject_checkTargetState()) {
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
                this->mRateTimer = (s32)((f32)this->mRateTimer * scale);
            }
        } else {
            this->mRateTimer = 0;
        }
    }
    if ((this->mStateFlags & 0x20u) == 0) {
        if (this->mRateTimer-- > 0) {
            return;
        }
        this->mRateTimer = 0;
        int retry = 0;
        if ((this->mRateFlags & 8u) != 0) {
            this->mRateFlags &= ~8u;
            retry = 1;
        }
        ml::CVec3 dir;
        if (this->ProbeApproachPoint(&dir, &field_0x00, this->mProbeRadius, 0.0f,
                                           retry) != 0) {
            if ((this->mMoveFlags & 8u) != 0 || this->followRoute(&this->mPosition, 1) != 0) {
                // Face the approach point: commit the normalized direction.
                calcGoalDirection(&dir);
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                faceAngle(ang);
                this->mVelocity = dir;
            } else {
                // Route blocked: sidestep for 12 frames.
                this->mRateTimer = 12;
                this->mStateFlags |= 0x100000;
            }
        }
        this->mpDataPtr->mField14 = 0.0f;
        this->mIdleTimer = 0;
        return;
    }
    if ((this->mStateFlags & 0x100000u) != 0) {
        ml::CVec3 dir;
        this->updateMove(&dir, &this->mPosition, 0, 0);
        if (this->mRateTimer-- <= 0) {
            f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
            faceAngle(ang);
            this->mVelocity = dir;
            this->mStateFlags &= ~0x100000u;
        }
        this->mpDataPtr->mField14 = 0.0f;
        return;
    }
    if (this->checkTalkHold() != 0) {
        return;
    }
    f32 dx = this->mPosition.x - this->mpDataPtr->mField28->CfObject_getPosVector()->x;
    f32 dz = this->mPosition.z - this->mpDataPtr->mField28->CfObject_getPosVector()->z;
    if (dx * dx + dz * dz > 1.0f && this->mEscapeTimer++ < 600) {
        ml::CVec3 dir(0.0f, 0.0f, 0.0f);
        if (this->CheckPursuitStop(&dir, 2.0f * sub->getColiRadius()) != 0) {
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
    this->mpDataPtr->mField14 = 0.0f;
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
    cf::CfObjectMove* sub = mpDataPtr->mField28;
    if (sub->mTarget[0] == 0 || !sub->CfObject_checkTargetState()) {
        return;
    }
    if ((mStateFlags & 0x20u) == 0) {
        // Wander: refresh the movement-rate divisor, then either pick a
        // random direction (when the probe succeeds) or idle.
        if (mRateSel != 0) {
            mRate = 1.0f;
        } else {
            mRate = getMoveRate();
        }
        ml::CVec3 out;
        if (ProbeApproachPoint(&out, &field_0x00, mProbeRadius, 0.0f, 0) != 0) {
            // Random heading change, scaled by the wander radius.
            field_0x60 = mProbeRadius * (0.03f * (f32)ml::math::mtRand(10) + 0.3f);
            setFacing(&ml::CVec3(nw4r::math::SinRad(sub->CfObject_getMoveHeadAngle()), 0.0f,
                                 nw4r::math::CosRad(sub->CfObject_getMoveHeadAngle())),
                      mRate);
        } else {
            mpDataPtr->mField14 = 0.0f;
        }
        mIdleTimer = 0;
        mRateTimer = 0;
        mRateFlags &= ~3u;
        return;
    }

    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    int cont = 1;
    if ((mRateFlags & 1u) != 0) {
        // Circle the marked point an eighth of a turn ahead, on the side bit 1 picks.
        f32 dx = mpDataPtr->mField28->CfObject_getPosVector()->x - mPosition.x;
        f32 dz = mpDataPtr->mField28->CfObject_getPosVector()->z - mPosition.z;
        f32 ang = nw4r::math::Atan2Rad(dx, dz);
        if ((mRateFlags & 2u) != 0) {
            ang += ml::quarterpi;
        } else {
            ang -= ml::quarterpi;
        }
        ml::CVec3 tgt;
        tgt.x = field_0x60 * nw4r::math::SinRad(ang) + mPosition.x;
        tgt.z = field_0x60 * nw4r::math::CosRad(ang) + mPosition.z;
        tgt.y = mPosition.y;
        chaseTarget(&dir, &tgt);
        if (--mRateTimer <= 0) {
            cont = 0;
        }
    } else {
        chaseTarget(&dir, &mPosition);
        // Already within the circle: start circling for a random time, on a random side.
        f32 dx = mPosition.x - mpDataPtr->mField28->CfObject_getPosVector()->x;
        f32 dz = mPosition.z - mpDataPtr->mField28->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz <= field_0x60 * field_0x60) {
            mRateFlags |= 1u;
            mRateTimer = ml::math::mtRand(300) + 450;
            if ((mRateTimer & 1u) != 0) {
                mRateFlags |= 2u;
            }
        }
    }
    setFacing(&dir, mRate);
    if (cont != 0 && checkWaypointLatch() == 0) {
        return;
    }
    // Flee over: clear the wander/flee flag bits.
    mEscapeTimer = 0;
    mIdleTimer = 0;
    mStateFlags &= ~0x60020u;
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
        mStateFlags &= ~0x20u;
        mpDataPtr->mField14 = 0.0f;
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
    if (checkGimmickScan()) return;

    CfMoveSubEntry* entry = mMoveEntries;
    if ((mStateFlags & 0x20u) == 0) {
        // Waited long enough: head for the next entry.
        if (mStepTimer-- > 0) return;
        field_0x72 = 0;
        mStepTimer = 0;
        if ((entry[mCurrMoveEntryIndex].mFlags & 0x400u) != 0) {
            field_0x70 |= 0x40;
        } else {
            field_0x70 &= ~0x40u;
        }
        mPosition = entry[mCurrMoveEntryIndex].mPos;
        mStateFlags |= 0x20;
        if ((mMoveFlags & 0x8u) != 0) {
            mTargetHeight = mPosition.y;
            field_0x74 = 60;
            field_0x70 |= 0x80;
        } else {
            ml::CVec3 dir(0.0f, 0.0f, 0.0f);
            if ((field_0x70 & 0x40u) != 0) {
                calcGoalDirection(&dir);
                mVelocity = dir;
                faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
            } else if ((field_0x70 & 0x100u) != 0) {
                field_0x74 = 10;
                field_0x70 |= 0x80;
            } else if (mpDataPtr->mField28->getColiRadius() >= 10.0f) {
                // Large body: turn on the spot first.
                updateMove(&dir, &mPosition, 0, 0);
                mStateFlags |= 0x100000;
                mStepTimer = 12;
            } else {
                updateMove(&dir, &mPosition, 0, 0);
                calcGoalDirection(&dir);
                mVelocity = dir;
                faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
            }
            // Never true: the negation binds first (retail computes it too).
            if (!field_0x70 & 0x100) {
                mpDataPtr->mField14 = 0.0f;
                return;
            }
        }
    } else if ((mStateFlags & 0x100000u) != 0) {
        ml::CVec3 dir;
        updateMove(&dir, &mPosition, 0, 0);
        if (mStepTimer-- <= 0) {
            faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
            mVelocity = dir;
            mStateFlags &= ~0x100000u;
        }
        mpDataPtr->mField14 = 0.0f;
        return;
    }

    if (checkTalkHold() != 0) return;

    mStateFlags |= 0x10000000;
    if ((field_0x70 & 0x80u) != 0) {
        mFloatParam2 = 0.05f;
        if (field_0x74-- <= 0) {
            field_0x70 &= ~0x80u;
        }
    }
    f32 dx = mPosition.x - mpDataPtr->mField28->CfObject_getPosVector()->x;
    f32 dz = mPosition.z - mpDataPtr->mField28->CfObject_getPosVector()->z;
    f32 distSq = dx * dx + dz * dz;
    bool outOfReach = distSq > (mpDataPtr->mField28->getColiRadius() >= 10.0f ? 16.0f : 1.0f);
    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    if ((mMoveFlags & 0x8u) != 0 || (field_0x70 & 0x40u) != 0) {
        calcGoalDirection(&dir);
        lerpVelocity(&dir);
    } else if (mpDataPtr->mField28->getColiRadius() >= 10.0f) {
        ml::CVec3 vel = mVelocity;
        updateMove(&dir, &mPosition, 0, 0);
        mVelocity = vel;
        f32 cos = nw4r::math::CosRad(mpDataPtr->mField28->CfObject_getMoveHeadAngle());
        f32 sin = nw4r::math::SinRad(mpDataPtr->mField28->CfObject_getMoveHeadAngle());
        f32 dot = dir.x * sin + dir.z * cos;
        if (dot <= 0.0f) {
            // The goal is behind: stop and turn.
            mStateFlags |= 0x100000;
            mStepTimer = 6;
            mpDataPtr->mField14 = 0.0f;
            return;
        }
        if (dot <= 0.7071f) {
            mFloatParam2 = 0.01f;
        }
        lerpVelocity(&dir);
    } else {
        updateMove(&dir, &mPosition, 1, 0);
    }
    if ((entry[mCurrMoveEntryIndex].mFlags & 0x8000u) != 0 && distSq > 9.0f) {
        // Weave from side to side on the way.
        if (field_0x72 == 0) {
            if ((field_0x70 & 0x2u) != 0) {
                field_0x72 = 10;
                field_0x70 &= ~0x2u;
                field_0x64 = 0.0f;
            } else {
                field_0x72 = 40;
                field_0x70 |= 0x2;
                field_0x64 = ml::math::degToRad(rand() % 160 - 80);
            }
        }
        field_0x68 += 0.05f * (field_0x64 - field_0x68);
        field_0x72--;
        f32 ang = field_0x68 + nw4r::math::Atan2Rad(dir.x, dir.z);
        dir.x = nw4r::math::SinRad(ang);
        dir.z = nw4r::math::CosRad(ang);
    }
    if (checkWaypointLatch() != 0) {
        setFacing(&dir, 1.0f);
    } else {
        setFacing(&dir, field_0x6C);
    }
    if (outOfReach) {
        if ((mMoveFlags & 0x8u) != 0) {
            // Flying: ease the height toward the goal's.
            cf::CfObjectMove* sub = mpDataPtr->mField28;
            if (sub->mTarget[0] == 0 || sub->mSubObj98 == 0) {
                ml::CVec3 pos = *sub->CfObject_getPosVector();
                f32 diff = mTargetHeight - pos.y;
                if (ml::math::abs(diff) > 1.0f) {
                    if (diff > 0.0f) {
                        pos.y += 0.25f;
                    } else {
                        pos.y -= 0.25f;
                    }
                    sub->CfObject_setMoveTargetVec(&pos);
                }
            }
        }
        return;
    }

    // Reached the entry.
    mStateFlags &= ~0x100020u;
    if ((entry[mCurrMoveEntryIndex].mFlags & 0x8u) != 0) {
        if (mpDataPtr->mField28->mTarget[0] != 0) {
            mpDataPtr->mField28->setAnimModeArgs(0x66, 0, -1, 1);
            mStateFlags |= 0x8;
        }
    } else if ((entry[mCurrMoveEntryIndex].mFlags & 0x10u) != 0) {
        mStateFlags |= 0x80;
    }
    entry += mCurrMoveEntryIndex;
    if ((entry->mFlags & 0x80u) != 0) {
        startMoveHeading();
        mpDataPtr->mField14 = 0.0f;
        return;
    }
    if ((entry->mFlags & 0x20u) != 0) {
        mMoveHook = &cf::CtrlMoveEne::StepMoveEntry;
        field_0x72 = entry->mPatTime * 30;
        field_0x70 |= 0x4;
        mpDataPtr->mField14 = 0.0f;
        return;
    }
    if ((entry->mFlags & 0x4u) != 0) {
        field_0x70 |= 1;
    }
    (this->*sRateSelectors[mListSel])(&mStepTimer, &field_0x6C);
    mStepTimer = entry->mWaitTime * 30;
    if ((field_0x70 & 1u) != 0) {
        if (--mCurrMoveEntryIndex < 0) {
            mCurrMoveEntryIndex = 1;
            field_0x70 &= ~1u;
        }
    } else {
        if (++mCurrMoveEntryIndex >= mMoveEntryCount) {
            mCurrMoveEntryIndex = 0;
        }
    }
    if ((f32)mStepTimer == 0.0f) {
        field_0x70 |= 0x100;
    } else {
        mpDataPtr->mField14 = 0.0f;
        field_0x70 &= ~0x100u;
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
    if (checkGimmickScan()) return;

    CfMoveSubEntry* entry = mMoveEntries;
    entry += mCurrMoveEntryIndex;
    if (field_0x72 == 0) {
        // Pattern time is over: back to the move list, on to the next entry.
        mMoveHook = &cf::CtrlMoveEne::StepMoveList;
        field_0x70 &= ~4u;
        if ((entry->mFlags & 4u) != 0) {
            field_0x70 |= 1;
        }
        (this->*sRateSelectors[mListSel])(&mStepTimer, &field_0x6C);
        mStepTimer = entry->mWaitTime * 30;
        if ((field_0x70 & 1u) != 0) {
            if (--mCurrMoveEntryIndex < 0) {
                mCurrMoveEntryIndex = 1;
                field_0x70 &= ~1u;
            }
        } else {
            if (++mCurrMoveEntryIndex >= mMoveEntryCount) {
                mCurrMoveEntryIndex = 0;
            }
        }
        mStepTimer = 0;
        mStateFlags &= ~0x160020u;
        mpDataPtr->mField14 = 0.0f;
        mIdleTimer = 0;
        return;
    }

    field_0x72--;
    cf::CfObjectMove* sub = mpDataPtr->mField28;
    if ((mStateFlags & 0x20u) == 0) {
        if (mStepTimer-- > 0) return;
        mStepTimer = 0;
        ml::CVec3 dir;
        if (ProbeApproachPoint(&dir, &entry->mPos, entry->mPatR, 0.0f, 0) != 0) {
            if ((mMoveFlags & 0x8u) != 0 || followRoute(&mPosition, 1) != 0) {
                // Turn toward the adopted point.
                calcGoalDirection(&dir);
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                faceAngle(ang);
                mVelocity = dir;
            } else {
                // Route blocked: retry after a short delay.
                mStepTimer = 12;
                mStateFlags |= 0x100000;
            }
        }
        mpDataPtr->mField14 = 0.0f;
        mIdleTimer = 0;
        return;
    }

    if ((mStateFlags & 0x100000u) != 0) {
        ml::CVec3 dir;
        updateMove(&dir, &mPosition, 0, 0);
        if (mStepTimer-- <= 0) {
            mStepTimer = 0;
            f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
            faceAngle(ang);
            mVelocity = dir;
            mStateFlags &= ~0x100000u;
        }
        mpDataPtr->mField14 = 0.0f;
        return;
    }

    if (checkTalkHold() != 0) return;

    f32 dx = mPosition.x - mpDataPtr->mField28->CfObject_getPosVector()->x;
    f32 dz = mPosition.z - mpDataPtr->mField28->CfObject_getPosVector()->z;
    if (dx * dx + dz * dz > 1.0f && mEscapeTimer++ < 600) {
        ml::CVec3 dir(0.0f, 0.0f, 0.0f);
        if (CheckPursuitStop(&dir, 2.0f * sub->getColiRadius()) != 0) {
            return;
        }
        if (checkWaypointLatch() == 0) {
            setFacing(&dir, field_0x6C);
            return;
        }
    }
    // Arrived or stuck: wait at the entry.
    (this->*sRateSelectors[mListSel])(&mStepTimer, &field_0x6C);
    mStepTimer = entry->mWaitTime * 30;
    mIdleTimer = 0;
    mEscapeTimer = 0;
    mStateFlags &= ~0x160020u;
    mpDataPtr->mField14 = 0.0f;
}


// Enemy pursuit scan (retail CtrlMoveEne_ScanGimmickTargets): while the +0x8000 flag is set,
// either leap toward the move sub's position (when far) or, once close, run a
// two-tick gate before scanning the gimmick list for nearby targets to mark.
inline void cf::CtrlMoveEne::markGimmickTarget(int flag, int actorId) {
    if (mpDataPtr->mField28->mTarget[0] != 0) {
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
                 this->mpDataPtr->mField28->CfObject_getPosVector()->x;
        f32 dz = this->mPosition.z -
                 this->mpDataPtr->mField28->CfObject_getPosVector()->z;
        if (dx * dx + dz * dz > 1.0f) {
            ml::CVec3 zero(0.0f, 0.0f, 0.0f);
            this->updateMove(&zero, &this->mPosition, 1, 0);
            this->setFacing(&zero, 1.0f);
            return;
        }
        // Close: honour the +0x70 event bits, then step the +0x72 gate.
        if (this->field_0x72 == 0) {
            if ((this->field_0x70 & 0x10u) != 0) {
                if ((this->mpDataPtr->mField28)
                        ->mTarget[0] != 0) {
                    this->mpDataPtr->mField28->setAnimModeArgs(0x66, 0, -1, 1);
                    this->mStateFlags |= 0x8;
                }
            } else if ((this->field_0x70 & 0x20u) != 0) {
                this->mStateFlags |= 0x80;
            }
        }
        this->mStateFlags |= 0x10000000u;
        this->field_0x72++;
        if (this->field_0x72 >= 2) {
            // Scan the gimmick list: mark any target whose XZ distance to the
            // move sub is at most the threshold.
            cf::CfObject* sub = this->mpDataPtr->mField28;
            reslist<cf::CfObject*>* list = getReslistB48();
            f32 th = 225.0f;
            for (reslist<cf::CfObject*>::iterator it = list->begin();
                 it != list->end(); ++it) {
                cf::CfObject* gimmick = *it;
                ml::CVec3 diff;
                diff.sub(*sub->CfObject_getPosVector(), *gimmick->CfObject_getPosVector());
                if (diff.lenSq() <= th) {
                    cf::CtrlEnemy* t = static_cast<cf::CtrlEnemy*>(gimmick->CfObject_getCurrentTarget());
                    if (t != 0) {
                        t->mMove.markGimmickTarget((this->mMoveFlags >> 7) & 1, this->mLatchedActorId);
                    }
                }
            }
            markGimmickTarget(0, mLatchedActorId);
            this->mStateFlags &= ~0x8000u;
        } else {
            this->mpDataPtr->mField14 =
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
    this->mpDataPtr->mField14 =
        0.0f;
}

// Formation movement: keeps this enemy near its party leader. Picks a goal around the
// leader, matches the leader's speed by distance band, halts when it makes no progress,
// and turns to the leader's heading on arrival.
void cf::CtrlMoveEne::RunMoveStateMachine() {
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mpDataPtr->mField28);
    if (ene->mTarget[0] == 0) {
        mpDataPtr->mField14 = 0.0f;
        return;
    }

    cf::CfPartyInfo* party = lookupCA0ById(ene->field_0x45c0);
    if (party != 0) {
        cf::CfObjectActor* leader = party->ResolveLinkedObj();
        if (leader != 0) {
            if ((mMachineFlags & 0x200) != 0) {
                mVec144 = mPosition;
            }
            if (checkTalkHold() != 0) {
                return;
            }
            if (leader->mTarget[0] == 0) {
                mpDataPtr->mField14 = 0.0f;
                return;
            }

            bool leaderActive = false;
            cf::CtrlEnemy* leaderCtrl =
                static_cast<cf::CtrlEnemy*>(leader->CfObject_getCurrentTarget());
            if (leaderCtrl != 0) {
                u32 active = leaderCtrl->mMove.mStateFlags & 0x10000000;
                leaderActive = active != 0;
            }

            ml::CVec3 goal;
            int adopted = 0;
            if ((mMachineFlags & 1) != 0) {
                // Keep the adopted goal for a few frames.
                if (mMachineCounter++ > 15) {
                    mMachineFlags &= ~1;
                    mMachineCounter = 0;
                }
                goal = mPosition;
                if ((mMoveFlags & 0x8) != 0) {
                    if ((leader->unk3374 & 0x100) != 0) {
                        mTargetHeight = leader->CfObject_getPosVector()->y;
                    } else {
                        mTargetHeight = 1.5f + leader->CfObject_getPosVector()->y;
                    }
                }
            } else {
                int formation = ene->field_0x45c4;
                if (formation == 0) {
                    formation = 1;
                }
                f32 radius = party->mField8C;
                int slot = ene->field_0x45c6;
                if (formation == 1) {
                    // Free formation: mListSel is a random seed for angle and distance.
                    slot = mListSel;
                    if ((mMachineFlags & 2) == 0) {
                        f32 angle = (f32)((s32)mListSel % 360) * ml::deg2rad;
                        f32 heading = leader->CfObject_getMoveHeadAngle() + angle;
                        f32 dist = 0.01f * (f32)((s32)mListSel % 100) * radius +
                                   ene->mColi.mExtent.x + leader->mColi.mExtent.x;
                        ml::CVec3 spot(*leader->CfObject_getPosVector());
                        spot.x += dist * nw4r::math::SinRad(heading);
                        spot.z += dist * nw4r::math::CosRad(heading);

                        // Draw a new seed while another member already holds the spot.
                        int taken = 0;
                        for (int i = ene->field_0x45c6 - 1; i >= 0; i--) {
                            cf::CfObjectActor* member = party->GetEnemySlotAt(i);
                            if (member == 0) {
                                continue;
                            }
                            cf::CtrlEnemy* memberCtrl =
                                static_cast<cf::CtrlEnemy*>(member->CfObject_getCurrentTarget());
                            if (memberCtrl == 0) {
                                continue;
                            }
                            f32 memberAngle =
                                (f32)((s32)memberCtrl->mMove.mListSel % 360) * ml::deg2rad;
                            f32 memberHeading = leader->CfObject_getMoveHeadAngle() + memberAngle;
                            f32 memberDist =
                                0.01f * (f32)((s32)memberCtrl->mMove.mListSel % 100) * radius +
                                member->mColi.mExtent.x + leader->mColi.mExtent.x;
                            ml::CVec3 memberSpot(*leader->CfObject_getPosVector());
                            memberSpot.x += memberDist * nw4r::math::SinRad(memberHeading);
                            memberSpot.z += memberDist * nw4r::math::CosRad(memberHeading);
                            f32 dx = spot.x - memberSpot.x;
                            f32 dz = spot.z - memberSpot.z;
                            f32 gap = 1.2f * member->mColi.mExtent.x + 1.2f * ene->mColi.mExtent.x;
                            if (dx * dx + dz * dz <= gap * gap) {
                                taken = 1;
                                break;
                            }
                        }
                        if (taken != 0) {
                            mListSel = (u16)ml::math::mtRand();
                        } else {
                            mMachineFlags |= 2;
                            mWanderTimer = 600;
                        }
                    } else if (mWanderTimer-- < 0) {
                        mListSel = (u16)ml::math::mtRand();
                        mMachineFlags &= ~2;
                    }
                } else {
                    radius += ene->mColi.mExtent.x;
                }

                cf::CfSpawnPose pose;
                pose.InitRecord(&ml::CVec3(*leader->CfObject_getPosVector()),
                                leader->CfObject_getMoveHeadAngle(), formation, slot, radius,
                                ene->mColi.mExtent.x + leader->mColi.mExtent.x);
                if ((mMoveFlags & 1) != 0) {
                    pose.field_2D = 0;
                }
                if ((mMoveFlags & 0x8) != 0) {
                    pose.field_2D = 0;
                    if ((leader->unk3374 & 0x100) != 0) {
                        mTargetHeight = leader->CfObject_getPosVector()->y;
                    } else {
                        mTargetHeight = 1.5f + leader->CfObject_getPosVector()->y;
                    }
                }

                int rejected = 1;
                if (pose.ComputeSpawnPose(&goal) != 0) {
                    int reachable = 1;
                    if ((mStateFlags & 0x80000000) != 0 && formation == 1 && field_0x76++ <= 6) {
                        if (isSegmentBlocked(*leader->CfObject_getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f),
                                             goal + ml::CVec3(0.0f, 1.0f, 0.0f), 0x44A11)) {
                            reachable = 0;
                        }
                    }
                    if (reachable != 0) {
                        rejected = 0;
                        adopted = 1;
                        mVec144 = mPosition = goal;
                        mMachineFlags |= 0x201;
                        if ((mMachineFlags & 4) != 0 && (mStateFlags & 0x80000000) != 0) {
                            ene->CfObject_setMoveTargetVec(&mPosition);
                        }
                        mStateFlags &= ~0x80000000;
                    }
                }
                if (rejected != 0) {
                    if ((mMachineFlags & 0x200) != 0) {
                        goal = mPosition;
                    } else {
                        goal = *leader->CfObject_getPosVector();
                    }
                }
                mMachineFlags &= ~4;
                mStateFlags &= ~0x200;
            }

            // Follow the leader's speed, scaled to this enemy's own rate.
            f32 speed = 0.0f;
            if (leader->CfObject_getCurrentTarget() != 0 &&
                *ene->CfObject_getMoveRateScale() &&
                *leader->CfObject_getMoveRateScale()) {
                if (static_cast<cf::CtrlEnemy*>(leader->CfObject_getCurrentTarget())->mField14 &&
                    !leader->hasActorStatus(0x19) && leader->hasActorStatus(3)) {
                    f32 leaderSpeed =
                        static_cast<cf::CtrlEnemy*>(leader->CfObject_getCurrentTarget())->mField14;
                    f32 scale = *ene->CfObject_getMoveRateScale();
                    speed = leaderSpeed * (*leader->CfObject_getMoveRateScale() / scale);
                    field_0x68 = speed;
                    mMachineFlags |= 0x100;
                    field_0x74 = 120;
                } else if ((mMachineFlags & 0x100) != 0) {
                    speed = field_0x68;
                    if (--field_0x74 <= 0) {
                        mMachineFlags &= ~0x100;
                    }
                }
            }

            int faster = 0;
            if (speed > field_0x60) {
                faster = 1;
            }
            if ((mMachineFlags & 0x20) != 0) {
                // Halted: wait until the leader moves or the timer runs out.
                int release = 0;
                mGoalPos = *ene->CfObject_getPosVector();
                mStallTimer--;
                if (faster != 0) {
                    release = 1;
                } else if ((mMachineFlags & 0x40) != 0) {
                    if (mStallTimer < 0) {
                        if (speed) {
                            release = 1;
                        } else {
                            mStallTimer = 60;
                            mMachineFlags &= ~0x40;
                        }
                    }
                } else if (speed) {
                    release = 1;
                } else if (mStallTimer < 0) {
                    release = 1;
                }
                if (release != 0) {
                    mStallTimer = 0;
                    mMachineFlags &= ~0x460;
                }
            } else {
                ml::CVec3 toGoal;
                toGoal.sub(goal, *ene->CfObject_getPosVector());
                f32 distSq = toGoal.x * toGoal.x + toGoal.z * toGoal.z;
                f32 reach = ene->getColiRadius();
                if (reach < 1.0f) {
                    reach = 1.0f;
                }
                if (distSq > reach * reach) {
                    mStateFlags &= ~0x10000;
                    f32 pace = speed * *ene->CfObject_getMoveRateScale();
                    f32 nearDist;
                    f32 farDist;
                    if ((mMachineFlags & 0x400) != 0) {
                        nearDist = 2.0f + reach;
                        if (pace >= 22.0f) {
                            nearDist += 3.0f;
                        }
                        farDist = 9.0f + reach;
                    } else {
                        nearDist = 4.0f + reach;
                        if (pace >= 22.0f) {
                            nearDist += 3.0f;
                        }
                        farDist = 12.0f + reach;
                    }

                    if (!speed) {
                        speed = field_0x60;
                        if (leaderActive && distSq > nearDist * nearDist) {
                            speed += 0.1f * (nw4r::math::FSqrt(distSq) - nearDist);
                            if (speed > 1.0f) {
                                speed = 1.0f;
                            }
                            mMachineFlags |= 0x400;
                        } else if (distSq > farDist * farDist) {
                            speed += 0.1f * (nw4r::math::FSqrt(distSq) - farDist);
                            if (speed > 1.0f) {
                                speed = 1.0f;
                            }
                            mMachineFlags |= 0x400;
                        } else {
                            mMachineFlags &= ~0x400;
                        }
                    } else if (leaderActive && distSq > nearDist * nearDist) {
                        speed *= 2.0f;
                        mMachineFlags |= 0x400;
                    } else if (distSq > farDist * farDist) {
                        speed *= 2.0f;
                        mMachineFlags |= 0x400;
                    } else {
                        mMachineFlags &= ~0x400;
                    }

                    if (faster != 0) {
                        field_0x64 = speed;
                        mMachineFlags &= ~0x18;
                    } else {
                        if ((mMachineFlags & 8) != 0) {
                            f32 restart = 1.0f + reach;
                            if (leaderActive && distSq >= restart * restart) {
                                field_0x64 = speed;
                                mMachineFlags &= ~0x418;
                            } else if (distSq >= 2.25f) {
                                if ((mMachineFlags & 0x10) != 0) {
                                    mWanderHaltTimer = ml::math::mtRand(120) + 60;
                                    mMachineFlags &= ~0x10;
                                    speed = 0.0f;
                                } else if (mWanderHaltTimer-- < 0) {
                                    mMachineFlags &= ~0x418;
                                } else {
                                    speed = 0.0f;
                                }
                            } else {
                                speed = 0.0f;
                            }
                        }
                        if (!speed) {
                            speed = field_0x64 + 0.02f * (speed - field_0x64);
                            field_0x64 = speed;
                        } else {
                            field_0x64 = speed;
                        }
                    }

                    if ((mMachineFlags & 0x80) != 0) {
                        mFloatParam2 = 0.05f;
                        if (mTurnTimer-- <= 0) {
                            mMachineFlags &= ~0x80;
                        }
                    }

                    if (speed) {
                        ml::CVec3 dir;
                        ml::CVec3 savedVelocity(mVelocity);
                        if ((mMoveFlags & 0x8) != 0) {
                            aimMove(&dir, &goal, 0);
                        } else {
                            TrackMoveTarget(&dir, &goal, 1.7f * ene->getColiRadius());
                        }
                        mVelocity = savedVelocity;

                        if (mpDataPtr->mField28->getColiRadius() >= 2.0f) {
                            // Large bodies turn on the spot before they walk back.
                            f32 headCos = nw4r::math::CosRad(ene->CfObject_getMoveHeadAngle());
                            f32 headSin = nw4r::math::SinRad(ene->CfObject_getMoveHeadAngle());
                            f32 facing = dir.x * headSin + dir.z * headCos;
                            if (facing <= 0.7071f) {
                                if (facing <= 0.0f) {
                                    speed = 0.0f;
                                    mVelocity = dir;
                                    faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
                                    mMachineFlags &= ~0x80;
                                } else if ((mMachineFlags & 0x80) == 0) {
                                    mMachineFlags |= 0x80;
                                    mTurnTimer = 30;
                                }
                            }
                        }
                        if (adopted != 0) {
                            mPosition = goal;
                            mMachineFlags |= 1;
                        }
                        if (speed) {
                            lerpVelocity(&dir);
                            setFacing(&dir, speed);
                            // Count the frames spent without leaving mGoalPos.
                            ml::CVec3 moved;
                            moved.sub(mGoalPos, *ene->CfObject_getPosVector());
                            if (moved.lenSq() <= 1.0f) {
                                if (++mStallTimer >= 60) {
                                    mStallTimer = 60;
                                    mMachineFlags |= 0x60;
                                }
                            } else {
                                mStallTimer = 0;
                                mGoalPos = *ene->CfObject_getPosVector();
                            }
                            return;
                        }
                    }
                    mGoalPos = *ene->CfObject_getPosVector();
                    mStallTimer = 0;
                } else {
                    // Arrived: turn to the leader's heading.
                    field_0x64 = 0.0f;
                    mGoalPos = *ene->CfObject_getPosVector();
                    mStallTimer = 0;
                    if ((mMachineFlags & 8) == 0) {
                        mMachineFlags |= 0x18;
                    }
                    f32 eneCos = nw4r::math::CosRad(ene->CfObject_getMoveHeadAngle());
                    f32 leaderCos = nw4r::math::CosRad(leader->CfObject_getMoveHeadAngle());
                    f32 eneSin = nw4r::math::SinRad(ene->CfObject_getMoveHeadAngle());
                    f32 leaderSin = nw4r::math::SinRad(leader->CfObject_getMoveHeadAngle());
                    if (leaderSin * eneSin + leaderCos * eneCos <= sMoveAlignCosThreshold) {
                        faceAngle(leader->CfObject_getMoveHeadAngle());
                        mVelocity = ml::CVec3(nw4r::math::SinRad(leader->CfObject_getMoveHeadAngle()),
                                              0.0f,
                                              nw4r::math::CosRad(leader->CfObject_getMoveHeadAngle()));
                    }
                }
            }
        } else if ((mMoveFlags & 0x8) != 0) {
            mTargetHeight = field_0x00.y;
        }
    }
    mpDataPtr->mField14 = 0.0f;
}


f32* cf::CfObjectMove::CfObjectMove_getMovementRate() {
    return &this->mField6E8;
}

void cf::CtrlMoveEne::RateZeroFlat(s32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 0.0f;
}

// Stores the movement-rate divisor into *out2: the +0x1D8 slot's value over
// the +0x138 slot's value, falling back to 0.0f when +0x138 reads 0. *out1
// receives 0.
void cf::CtrlMoveEne::RateDivisorSlot0(s32* out1, f32* out2) {
    *out1 = 0;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot12C(s32* out1, f32* out2) {
    *out1 = 0x12C;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot258(s32* out1, f32* out2) {
    *out1 = 0x258;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateDivisorSlot384(s32* out1, f32* out2) {
    *out1 = 0x384;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::RateUnitFlat(s32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot12C(s32* a, f32* b) {
    *a = 0x12C;
    *b = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot258(s32* a, f32* b) {
    *a = 0x258;
    *b = 1.0f;
}

void cf::CtrlMoveEne::RateUnitSlot384(s32* a, f32* b) {
    *a = 0x384;
    *b = 1.0f;
}

// Rand-gated rate query: when mtRand(100) is at/above the threshold, writes
// the 1.0f fallback to *out2; otherwise writes the movement-rate divisor
// (*out2 = +0x1D8 rate over +0x138 divisor, 0.0f when the divisor reads 0).
// *out1 receives 0.
void cf::CtrlMoveEne::RateRandGate50Slot0(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 70 and *out1 = 0x12C.
void cf::CtrlMoveEne::RateRandGate46Slot12C(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x46) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x12C;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 60 and *out1 = 0x258.
void cf::CtrlMoveEne::RateRandGate3CSlot258(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x3C) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x258;
}

// Same as CtrlMoveEne_RateRandGate50Slot0 with threshold 50 and *out1 = 0x384.
void cf::CtrlMoveEne::RateRandGate32Slot384(s32* out1, f32* out2) {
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
void cf::CtrlMoveEne::RateSelectDuel50(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        f32 div = *this->mpDataPtr->mField28->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = this->mpDataPtr->mField28;
            f32 denom = *sub->CfObject_getMoveRateScale();
            result = *sub->CfObjectMove_getMovementRate() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x3C;
        this->mStateFlags |= 0x80;
    } else {
        f32 div = *this->mpDataPtr->mField28->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = this->mpDataPtr->mField28;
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
void cf::CtrlMoveEne::RateSelectTriple5A3C(s32* out1, f32* out2) {
    int r = ml::math::mtRand(100);
    if (r >= 0x5A) {
        f32 div = *this->mpDataPtr->mField28->CfObject_getMoveRateScale();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = this->mpDataPtr->mField28;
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
            f32 div = *this->mpDataPtr->mField28->CfObject_getMoveRateScale();
            f32 result;
            if (div) {
                cf::CfObjectMove* sub = this->mpDataPtr->mField28;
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
void cf::CtrlBase::commitHeadAngle(f32 f) {
    mFieldC = f;
    cf::CfObject* sub = mField28;
    if (sub) {
        sub->CfObject_setMoveHeadAngle(f);
        if (mField28->CfObject_isMoveActiveNow() != 0) {
            mField28->setAnimModeArgs(3, 0, -1, 1);
        }
    }
}

// Tail 0.9238 .sdata2 slot used by RunMoveStateMachine's alignment check.
extern const f32 sMoveAlignCosThreshold = 0.923799991607666f;
