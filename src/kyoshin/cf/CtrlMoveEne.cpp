
#include "kyoshin/code_800B06A4Api.hpp"  // findPartyLeaderOf
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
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
#include "kyoshin/cf/CfGameManagerData.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Squared distances (40, 100 and 60 units) at which an enemy keeps chasing a
// party member; indexed by the pursuit range picked in UpdateBattleAI. (name-guess)
static const f32 sPartyRangeSq[3] = { 1600.0f, 10000.0f, 3600.0f };

// Scale of the 0..200 roll in pickPointAround (0..1). Retail keeps it as writable data.
static f32 sProbeRandScale = 0.005f;  // name-guess

inline void cf::CtrlMoveEne::startMoveAnim(CfObjectMove* obj) {
    if (obj->mTarget[0] != 0 && obj->mModel != 0 && !obj->mModel->mFlags.test(SCN_MODEL_CULLED)) {
        obj->startAct(3, 0, -1, 1);
        obj->setStateBitFlag(4);
        mStateFlags |= 1;
    }
}

inline void cf::CtrlMoveEne::faceAngle(f32 angle) {
    CfObjectMove* obj = mCtrl->getMove();
    obj->setRotY(angle);
    startMoveAnim(obj);
}

inline void cf::CtrlMoveEne::calcGoalDirection(ml::CVec3* dir) {
    *dir = mPosition - *mCtrl->mMoveObj->getPosVector();
    if (dir->x || dir->y || dir->z) {
        dir->normalizeSub();
    }
}

// Indexed by the "move_type" column: each one gives the frames to wait and the move rate.
static void (cf::CtrlMoveEne::*sRateSelectors[])(s32* timer, f32* rate) = {
    &cf::CtrlMoveEne::rateStop,
    &cf::CtrlMoveEne::rateWalk,
    &cf::CtrlMoveEne::rateWalkWait300,
    &cf::CtrlMoveEne::rateWalkWait600,
    &cf::CtrlMoveEne::rateWalkWait900,
    &cf::CtrlMoveEne::rateRun,
    &cf::CtrlMoveEne::rateRunWait300,
    &cf::CtrlMoveEne::rateRunWait600,
    &cf::CtrlMoveEne::rateRunWait900,
    &cf::CtrlMoveEne::rateRun20,
    &cf::CtrlMoveEne::rateRun30Wait300,
    &cf::CtrlMoveEne::rateRun40Wait600,
    &cf::CtrlMoveEne::rateRun50Wait900,
    &cf::CtrlMoveEne::rateWalkPlayAnim20,
    &cf::CtrlMoveEne::rateRun30PlayAnim10,
};

cf::CtrlMoveEne::CtrlMoveEne(cf::CtrlEnemy* owner) : CtrlMoveBase(owner) {
    mMoveHook = 0;
    mStateFlags = 0;
    mMoveFlags = 0;
    mStuckFrames = 0;
    mWalkFrames = 0;
    mPlayersAwayFrames = 0;
    mApproachHeightTimer = 0;
    mGiveUpTimer = 0.0f;
    mFallFrames = 0.0f;
    mLeaderLeftFrames = 0;
    mBattleFrames = 0;
    mLastPos = ml::CVec3::zero;
    mReturnPos = ml::CVec3::zero;
    mTargetHeight = 10.0f;
    mApproachHeight = 0.0f;
    mStationaryFrames = 0.0f;
    mDetourTimer = (u16)ml::math::mtRand(0x3c);
    startMoveHeading();
    mClearance = 0.0f;
    mSpeedScaleTarget = 0.699999988079071f;
    mSpeedScaleSmoothed = 0.699999988079071f;
}

// Movement states. Inlined into every caller; the ptmf constants left in retail's .data show
// that they were written here. (name-guess)
void cf::CtrlMoveEne::startMoveHeading() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdateMoveHeading;
    mHeading = mCtrl->mMoveObj->getRotY();
    mMoveFlags |= 0x800;
}

void cf::CtrlMoveEne::startWander() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdateWander;
}

void cf::CtrlMoveEne::startMoveList() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::StepMoveList;
}

void cf::CtrlMoveEne::startCircleWander() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdateCircleWander;
}

void cf::CtrlMoveEne::startFormation() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdateFormation;
}

// Runs the current movement state, unless the enemy stands still or is on its way home.
void cf::CtrlMoveEne::dispatchMoveHook() {
    cf::CtrlMoveEne* ctrl = this;
    if (ctrl->mCtrl->mMoveObj->getActSpeed() != 0.0f) {
        ctrl->syncPosition();
        ctrl->TickMoveControl();
        if (ctrl->mMoveHook != 0) {
            if (ctrl->updateReturn() != 0) {
                (ctrl->*ctrl->mMoveHook)();
            }
        }
    }
}

inline int cf::CtrlMoveEne::isDisabled() {
    CfObjectEne* obj = static_cast<CfObjectEne*>(mCtrl->mMoveObj);
    int disabled = 0;
    if (obj->isStatusActive(6) != 0 || obj->isStatusActive(7) != 0 ||
        obj->isStatusActive(12) != 0) {
        disabled = 1;
    }
    return disabled;
}

// Counts the frames spent within 2 units of mLastPos; nonzero once a second has passed.
inline int cf::CtrlMoveEne::checkStationary(f32 frameStep) {
    ml::CVec3 diff;
    diff.sub(mLastPos, *mCtrl->mMoveObj->getPosVector());
    if (diff.lenSq() <= 4.0f) {
        mStationaryFrames += frameStep;
        if (mStationaryFrames > 60.0f) {
            mStationaryFrames = 60.0f;
            return 1;
        }
    } else {
        mLastPos = *mCtrl->mMoveObj->getPosVector();
        mStationaryFrames = 0.0f;
    }
    return 0;
}

// Kills an enemy that fell out of the map; nonzero while it is falling.
inline int cf::CtrlMoveEne::checkFallDeath(CfObjectEne* obj, CActParamAnimGame* anim) {
    if ((anim->getMoveFlags() & 0x80) != 0 && (anim->getMoveFlags() & 0x40000) != 0) {
        obj->addHp(-obj->getHp());
        return 1;
    }
    if ((anim->mMoveFlags & 0x100000) != 0) {
        mFallFrames = 0.0f;
        mStateFlags |= 0x40000000;
        if (anim->getFallDamage() >= 100) {
            obj->addHp(-obj->getHp());
        }
        return 1;
    }
    u32 falling = anim->mMoveFlags & 0x40000;
    return falling != 0;
}

// Nonzero when the enemy stays in battle; otherwise its home point is reset.
inline int cf::CtrlMoveEne::checkHoldBattle(CfObjectEne* obj, CActParamAnimGame* anim) {
    if ((mMoveFlags & 0x40) != 0) {
        if (anim->mWaterDepth > 0.0f) {
            return 1;
        }
        mReturnPos = mHomePos;
        mReturnPos.y = obj->getPosVector()->y;
    } else if ((mMoveFlags & 0x8) != 0) {
        return 1;
    } else if ((anim->mMoveFlags & 2) == 0) {
        return 1;
    } else {
        mReturnPos = mHomePos;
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
            mVelocity.set(nw4r::math::SinRad(mCtrl->mMoveObj->getRotY()), 0.0f,
                          nw4r::math::CosRad(mCtrl->mMoveObj->getRotY()));
        }
        mStateFlags |= 0x08000000;
        if (++mBattleFrames > 300) {
            mBattleFrames = 300;
        }

        cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
        cf::CActParamAnimGame* anim = obj->mTarget[0];
        if (obj->isDead() != 0 && obj->getHp() <= 0.0f) {
            if (anim != 0 && (mMoveFlags & 0x8) != 0) {
                mStateFlags &= ~0x10000;
                anim->setSnapFlags(0, 1, 0.0f);
                obj->setGravityOff(0);
            }
            return;
        }

        int forced = 0;
        if (anim != 0) {
            int acting = obj->hasActorStatus(0xA) || obj->hasActorStatus(9);
            updateAnimFlags(obj, 1, acting);

            if ((mMoveFlags & 0x38) != 0) {
                if ((mMoveFlags & 0x8) != 0) {
                    mStateFlags &= ~0x10000;
                    if (obj->hasActorStatus(0x1C)) {
                        anim->setSnapFlags(0, 1, 0.0f);
                        obj->setGravityOff(0);
                    } else if ((mStateFlags & 0x800000) != 0) {
                        anim->setSnapFlags(0, 1, 0.0f);
                        obj->setGravityOff(0);
                    } else {
                        // Pick the height to fly at from the target and the ground below.
                        obj->setGravityOff(1);
                        cf::CfObjectActor* target =
                            MapFx_ResolveOwner(findObjectById(obj->CObjectParam_getTargetId()));
                        if (target != 0) {
                            f32 height = 1.5f + target->getPosVector()->y;
                            int keepHeight = 0;
                            if ((static_cast<cf::CtrlAct*>(mCtrl)->mStateFlags & 1) == 0) {
                                ml::CVec3 diff;
                                diff.sub(*obj->getPosVector(), *target->getPosVector());
                                if (--mApproachHeightTimer <= 0) {
                                    if (probeVertical(*obj->getPosVector() + ml::CVec3(0.0f, 3.0f, 0.0f),
                                                      0x4A11, 0, 1, -12.0f, 0.7071f) != 0) {
                                        f32 floorY = obj->getPosVector()->y - 20.0f;
                                        f32 ceilingY = 3.0f + obj->getPosVector()->y;
                                        int found = 0;
                                        for (int i = 0; i < ScnColi_GetHitCount(); i++) {
                                            if (ScnColi_GetHitNormal(i)->y < 0.0f) {
                                                ml::CVec3* hit = ScnColi_GetHitPos(i);
                                                if (hit->y > obj->getPosVector()->y && hit->y < ceilingY) {
                                                    ceilingY = hit->y;
                                                }
                                            }
                                        }
                                        for (int i = 0; i < ScnColi_GetHitCount(); i++) {
                                            if (ScnColi_GetHitNormal(i)->y > 0.0f) {
                                                ml::CVec3* hit = ScnColi_GetHitPos(i);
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
                                    if ((targetAnim->mMoveFlags & 2) != 0) {
                                        height = 3.0f + target->getPosVector()->y;
                                    } else if (!targetAnim->mFlags.test(2)) {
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
                                height = obj->getPosVector()->y;
                            }
                            anim->setSnapFlags(1, 0, height);
                        }
                        setNodeSpeed(20.0f);
                    }
                }
                if ((mMoveFlags & 0x10) != 0) {
                    anim->mFlags.set(0x2000);
                } else if ((mMoveFlags & 0x20) != 0) {
                    anim->mFlags.set(0x4000);
                }
            }
            if ((mMoveFlags & 0x40) != 0) {
                anim->mMoveFlags |= 4;
            }

            f32 frameStep = obj->getFrameStep();
            int inAttack = 0;
            if (acting != 0) {
                obj->mColi.mFlags |= 0x200;
                cf::CAttackParam* attack = obj->getSelectedMove()->mArts;
                if (attack != 0) {
                    int kind = attack->mAtkType;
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
                if ((anim->mMoveFlags & 0x80000000) != 0) {
                    mStationaryFrames = 0.0f;
                    scale = 0.7f;
                } else {
                    mStationaryFrames += frameStep;
                    if (mStationaryFrames >= 90.0f) {
                        if (mStationaryFrames >= 150.0f) {
                            mStateFlags &= ~0x02000000;
                            mStationaryFrames = 0.0f;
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
                    mStationaryFrames = 0.0f;
                    mLastPos = *obj->getPosVector();
                } else if ((anim->mMoveFlags & 0x80000000) != 0) {
                    if (checkStationary(frameStep) != 0) {
                        mStateFlags |= 0x02000000;
                    }
                } else {
                    mStationaryFrames -= frameStep;
                    if (mStationaryFrames < 0.0f) {
                        mStationaryFrames = 0.0f;
                    }
                }
            }
            mTurnRate = 0.1f;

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

            f32 battleStep = obj->getFrameStep();
            if (battleStep) {
                battleStep = 1.0f;
            }
            cf::CtrlAct* ctrl = static_cast<cf::CtrlAct*>(mCtrl);
            if (checkFallDeath(obj, anim) != 0) {
                return;
            }

            int chasing = 1;
            if ((mStateFlags & 0x04000000) != 0) {
                mStateFlags &= ~0x04000000;
                chasing = 0;
                forced = 1;
            } else {
                if ((anim->mMoveFlags & 0x100) != 0 && (obj->mActorFlags & 0x100000) == 0) {
                    return;
                }
                if ((mStateFlags & 4) != 0) {
                    // Follow the party leader out of battle.
                    cf::CfPartyInfo* party = findPartyInfo(obj->mPopSerial);
                    if (party != 0) {
                        cf::CfObjectActor* leader = party->getLeader();
                        if (leader != 0 && leader->mTarget[0] != 0) {
                            cf::CtrlEnemy* leaderCtrl =
                                static_cast<cf::CtrlEnemy*>(leader->getController());
                            if (leaderCtrl != 0) {
                                if ((leaderCtrl->mMove.mStateFlags & 0x08000000) != 0) {
                                    mLeaderLeftFrames = 0;
                                    if (checkHoldBattle(obj, anim) != 0) {
                                        return;
                                    }
                                    chasing = 0;
                                } else if (mLeaderLeftFrames++ >= 30) {
                                    chasing = 0;
                                }
                            }
                        }
                    }
                }
                if ((mStateFlags & 0x40000000) != 0) {
                    mFallFrames += battleStep;
                    if (mFallFrames >= 90.0f && mFallFrames <= 900.0f) {
                        mFallFrames = 0.0f;
                        mStateFlags &= ~0x40000000;
                    }
                    return;
                }
            }

            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != 0 && player->mTarget[0] != 0 && (player->mTarget[0]->mClimbFlags & 1) != 0) {
                chasing = 0;
            }
            if ((mMoveFlags & 0x40) != 0) {
                if (inAttack != 0) {
                    mGiveUpTimer = 0.0f;
                } else {
                    if (isDisabled() == 0) {
                        mGiveUpTimer += battleStep;
                        if (mGiveUpTimer >= 600.0f) {
                            chasing = 0;
                            mReturnPos = mHomePos;
                            mReturnPos.y = obj->getPosVector()->y;
                        }
                    }
                }
            } else {
                if (inAttack != 0 || ((ctrl->mStateFlags >> 5) & 1) == 0) {
                    mGiveUpTimer = 0.0f;
                } else {
                    mGiveUpTimer += battleStep;
                    if (mGiveUpTimer >= 900.0f) {
                        chasing = 0;
                    }
                }
            }
            if ((getGimmickGlobal()->mFlags & 0x10000) != 0) {
                chasing = 0;
            }

            if (chasing != 0) {
                // Give up once the home point and every player are out of range.
                ml::CVec3 diff;
                diff.sub(mReturnPos, *obj->getPosVector());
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
                    int inRange = 0;
                    if (range != 1) {
                        if ((mMoveFlags & 0x100) != 0) {
                            range = 2;
                        }
                        f32 rangeSq = sPartyRangeSq[range];
                        if ((mMoveFlags & 0x400) != 0) {
                            rangeSq = mAvoidDistSq;
                        }
                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectActor* member =
                                static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                            if (member != 0 && member->getHp() > 0.0f) {
                                diff.sub(*obj->getPosVector(), *member->getPosVector());
                                if (diff.lenSq() < rangeSq) {
                                    inRange = 1;
                                    break;
                                }
                            }
                        }
                    } else {
                        int away = 1;
                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectActor* member =
                                static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                            if (member != 0 && member->getHp() > 0.0f) {
                                diff.sub(*obj->getPosVector(), *member->getPosVector());
                                f32 distSq = diff.lenSq();
                                if (distSq < sPartyRangeSq[0]) {
                                    inRange = 1;
                                    away = 0;
                                    break;
                                }
                                if (distSq < sPartyRangeSq[1]) {
                                    inRange = 1;
                                }
                            }
                        }
                        if (away != 0) {
                            if (++mPlayersAwayFrames >= 450) {
                                inRange = 0;
                            }
                        } else {
                            mPlayersAwayFrames = 0;
                        }
                    }
                    if (inRange != 0 && checkHoldBattle(obj, anim) != 0) {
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
            cf::CfPartyInfo* party = findPartyInfo(obj->mPopSerial);
            if (party != 0) {
                for (int i = 0; i < party->mMemberCount; i++) {
                    cf::CfObjectActor* member = party->getMember(i);
                    if (member != 0) {
                        cf::CtrlEnemy* memberCtrl =
                            static_cast<cf::CtrlEnemy*>(member->getController());
                        if (memberCtrl != 0 && (memberCtrl->mMove.mStateFlags & 0x08000000) != 0) {
                            memberCtrl->mMove.mStateFlags |= 0x04000000;
                        }
                    }
                }
            }
        }
        startReturn(obj, 1);
        if (anim != 0 && (obj->hasActorStatus(0x10) || obj->hasActorStatus(0xA) || obj->hasActorStatus(9))) {
            obj->startAct(0x31, 0, -1, 1);
        }
        cf::CBattleManager::getInstance()->unregisterBattleActor(obj);
    } else if ((mStateFlags & 0x2000) != 0) {
        mStateFlags &= ~0x2000;
        cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
        if (obj->checkStateFlags(0x200) == 0) {
            obj->mActorFlags &= ~0x08000000;
            mStateFlags &= ~0x1000;
        }
    }
}


cf::CActorMove* cf::CActorParam::getSelectedMove() { return &this->mSelectedMove; }

void cf::CtrlMoveEne::updateBattleMove() {
    cf::CtrlMoveEne* ctrl = this;
    cf::CtrlMoveEne* v = ctrl;
    ctrl->syncPosition();
    u32 flags = ctrl->mStateFlags & 0x7F613E7Fu;
    ctrl->mStateFlags = flags;
    if ((flags & 0x1000u) != 0) return;
    if ((flags & 0x08000000u) == 0) {
        // Not in battle before: the course is where the enemy looks.
        f32 cz = nw4r::math::CosRad(ctrl->mCtrl->mMoveObj->getRotY());
        v->mVelocity.x = nw4r::math::SinRad(ctrl->mCtrl->mMoveObj->getRotY());
        v->mVelocity.y = 0.0f;
        v->mVelocity.z = cz;
    }
    s16 t = ctrl->mBattleFrames;
    u32 f17c = ctrl->mStateFlags | 0x08000000u;
    ctrl->mBattleFrames = t + 1;
    ctrl->mStateFlags = f17c;
    if (ctrl->mBattleFrames > 300) {
        ctrl->mBattleFrames = 300;
    }
    cf::CActParamAnimGame* f60;
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(ctrl->mCtrl->mMoveObj);
    cf::CfObjectActor* actor = obj;
    f60 = obj->mTarget[0];
    if (actor->isDead() != 0 && actor->getHp() <= 0.0f) {
        if (f60 == 0) return;
        if ((ctrl->mMoveFlags & 0x8u) == 0) return;
        ctrl->mStateFlags &= ~0x10000u;
        f60->setSnapFlags(0, 1, 0.0f);
        obj->setGravityOff(0);
        return;
    }
    if (f60 == 0) return;
    ctrl->updateAnimFlags(obj, 1, 0);
    if ((ctrl->mMoveFlags & 0x38u) != 0) {
        if ((ctrl->mMoveFlags & 0x8u) != 0) {
            // Actor states 0x1C, 0x805 and 0x18 bring a flyer to the ground.
            ctrl->mStateFlags &= ~0x10000u;
            if (obj->hasActorStatus(0x1C) != 0) {
                f60->setSnapFlags(0, 1, 0.0f);
                obj->setGravityOff(0);
            } else {
                if (obj->hasActorStatus(0x805) != 0 ||
                    obj->hasActorStatus(0x18) != 0) {
                    f60->setSnapFlags(0, 1, 0.0f);
                    obj->setGravityOff(0);
                }
            }
        }
        if ((ctrl->mMoveFlags & 0x10u) != 0) {
            f60->mFlags.set(0x2000);
        } else if ((ctrl->mMoveFlags & 0x20u) != 0) {
            f60->mFlags.set(0x4000);
        }
    }
    u32 f4ec = f60->mMoveFlags;
    if ((f4ec & 0x80u) != 0 && (f4ec & 0x40000u) != 0) {
        // Fell to its death.
        actor->addHp(-actor->getHp());
    } else if ((f4ec & 0x100000u) != 0) {
        ctrl->mFallFrames = 0.0f;
        ctrl->mStateFlags |= 0x40000000u;
        if (f60->mFallDamage >= 100) {
            actor->addHp(-actor->getHp());
        }
    }
    obj->mColi.mFlags &= ~0x200u;
    ctrl->mTurnRate = 0.10000000149011612f;
}

void cf::CtrlMoveEne::releaseMoveNode() { this->releaseWalkNode(); }

// Has the enemy run to its call point to call others against `arg`. Returns nonzero when it
// has no call point.
int cf::CtrlMoveEne::tryStartCall(int arg) {
    cf::CtrlMoveEne* ctrl = this;
    u32 flags = ctrl->mStateFlags;
    if (flags & 0x2u) {
        ctrl->mStateFlags = flags | 0x8000u;
        ctrl->mCallTargetId = arg;
        return 0;
    }
    return 1;
}

void cf::CtrlMoveEne::requestLeaveBattle() {
    cf::CtrlMoveEne* ctrl = this;
    if (ctrl->mStateFlags & 0x08000000u) {
        ctrl->mStateFlags |= 0x04000000u;
    }
}

// Nonzero, once, when the enemy was called and the target it was called to exists.
int cf::CtrlMoveEne::takeCalledTarget() {
    cf::CtrlMoveEne* ctrl = this;
    u32 flags = ctrl->mStateFlags;
    if (flags & 0x4000u) {
        ctrl->mStateFlags = flags & ~0x4000u;
        if (findObjectById(ctrl->mCallTargetId) != 0) {
            return 1;
        }
    }
    return 0;
}

// Picks a random point between `distMin` and `distRange` from `center`, or straight ahead when
// `arg` is set, and makes it the goal. Points too near to the enemy are rejected, and so are
// points a walking or swimming enemy can't stand on. `out` gets the direction to it.
extern const f32 sMoveAlignCosThreshold;

int cf::CtrlMoveEne::pickPointAround(ml::CVec3* out,
                                       const ml::CVec3* center, f32 distRange,
                                       f32 distMin, int arg) {
    cf::CfObjectMove* sub =
        mCtrl->mMoveObj;
    // Random distance.
    f32 dist = distMin + distRange * (sProbeRandScale * (f32)ml::math::mtRand(201));
    // Own heading, or a random one.
    f32 ang;
    if (arg != 0) {
        ang = sub->getRotY();
    } else {
        ang = ml::math::degToRad(ml::math::mtRand(360));
    }
    ml::CVec3 pos;
    pos.x = dist * nw4r::math::SinRad(ang);
    pos.z = dist * nw4r::math::CosRad(ang);
    pos.x += center->x;
    pos.z += center->z;
    pos.y = center->y;
    // Too near to the enemy.
    ml::CVec3 diff;
    diff.sub(pos, *sub->getPosVector());
    f32 th = 0.3f * distRange;
    if (diff.x * diff.x + diff.z * diff.z >= th * th) {
        if ((mMoveFlags & 0x8u) != 0) {
            // A flyer needs no ground.
            mPosition = pos;
            mStateFlags |= 0x20;
            *out = mPosition - *sub->getPosVector();
            if (out->x || out->y || out->z) {
                out->normalizeSub();
            }
            return 1;
        }
        pos.y += 10.0f;
        if (probeVertical(pos, 0x4A11, 0, 1, -20.0f, 0.7071f) != 0) {
            // Nearest ground below the centre and lowest marked ceiling above it.
            f32 best = 10000.0f;
            f32 lo = center->y - 100.0f;
            f32 hi = 100.0f + center->y;
            int found = 0;
            int any = 0;
            int sel;
            for (u32 i = 0; i < (u32)ScnColi_GetHitCount(); i++) {
                if (ScnColi_GetHitNormal(i)->y >= 0.0f) {
                    any = 1;
                    if (ScnColi_HitHasFlag(0x40000, i) != 0) {
                        if (hi >= ScnColi_GetHitPos(i)->y) {
                            sel = i;
                            found = 1;
                            hi = ScnColi_GetHitPos(i)->y;
                        }
                    } else {
                        f32 height = ml::math::abs(ScnColi_GetHitPos(i)->y - center->y);
                        if (best >= height) {
                            best = height;
                            lo = ScnColi_GetHitPos(i)->y;
                        }
                    }
                }
            }
            if (found && hi >= lo) {
                f32 low = hi - 100.0f;
                for (int j = 0; j < ScnColi_GetHitCount(); j++) {
                    if (sel != j && hi > ScnColi_GetHitPos(j)->y && low < ScnColi_GetHitPos(j)->y) {
                        low = ScnColi_GetHitPos(j)->y;
                    }
                }
                f32 span = hi - low;
                f32 lim = 0.3f;
                if ((mMoveFlags & 0x40) != 0) {
                    if (sub->mTarget[0] != 0) {
                        lim = sub->mTarget[0]->getSwimDepth() * 0.5f;
                    }
                    if (span <= lim) {
                        return 0;
                    }
                } else {
                    if (sub->mTarget[0] != 0) {
                        lim = sub->mTarget[0]->getSwimDepth() * 1.5f;
                    }
                    if (span > lim) {
                        return 0;
                    }
                }
            } else if ((mMoveFlags & 0x40) != 0) {
                return 0;
            }
            if (any) {
                pos.y = lo;
                if (queryWalkPair(&pos) != 0 && updateMove(out, &pos, 0, 0) != 0) {
                    mPosition = pos;
                    mStateFlags |= 0x20;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Sets the speed scale once the size of the enemy is known, stops it when it is not allowed to
// move or the ground ends ahead, and passes the result to its animation and collision.
void cf::CtrlMoveEne::updateAnimFlags(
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
        s32 speedClass = obj->mSize;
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
            cf::CfPartyInfo* b89 = findPartyInfo(obj->mPopSerial);
            if (b89 != 0) {
                cf::CfObjectActor* player = b89->getLeader();
                if (player != 0) {
                    if (player->mTarget[0] != 0 && f60 != 0) {
                        int esc = obj->mFormation;
                        if (esc == 0) esc = 1;
                        f32 spawnDist = b89->mFormationRange;
                        u32 seedOrCount = obj->mGroupSlot;
                        if (esc == 1) {
                            seedOrCount = mSpotSeed;
                        } else {
                            spawnDist += obj->mColi.mBodySize.x;
                        }
                        ml::CVec3 target;
                        cf::CfSpawnPose info(ml::CVec3(*player->getPosVector()),
                                        player->getRotY(), esc, seedOrCount, spawnDist,
                                        obj->mColi.mBodySize.x + player->mColi.mBodySize.x);
                        info.field_2D = 0;
                        info.ComputeSpawnPose(&target);
                        mFormationFlags &= ~4;
                        obj->setPos(&target);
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
            if (obj->hasActorStatus(0x805) || obj->hasActorStatus(0x18)) {
                mStateFlags |= 0x00800000;
                canMove = 1;
            } else {
                canMove = 0;
            }
        } else if ((f60->mMoveFlags & 0x2u) != 0) {
            canMove = 0;
        } else {
            if (obj->hasActorStatus(0x19)) {
                mStateFlags &= ~0x400u;
                mode = 1;
                canMove = 0;
                locked = 1;
            }
        }
        if ((mMoveFlags & 0x48u) == 0 && canMove != 0 &&
            mCtrl->mMoveRate >= 0.1f) {
            if ((mStateFlags & 0x400u) != 0) {
                if (--mEdgeHoldTimer <= 0) {
                    mEdgeHoldTimer = 0;
                    mStateFlags &= ~0x400u;
                }
                if ((f60->mMoveFlags & 0x40000u) == 0) {
                    keepFlag = 0;
                }
                mCtrl->setMoveRate(0.0f);
            } else {
                f32 c = nw4r::math::CosRad(mCtrl->mMoveAngle);
                f32 s = nw4r::math::SinRad(mCtrl->mMoveAngle);
                int fall = 1;
                ml::CVec3 dir(s, 1.0f, c);
                if (probeFloor(*obj->getPosVector() + dir, -8.0f, 0x4A11, 0) != 0 &&
                    ScnColi_GetHitNormal(0)->y > 0.0f) {
                    fall = 0;
                }
                if ((mMoveFlags & 0x200u) != 0 && fall == 0) {
                    f32 ground = ScnColi_GetHitPos(0)->y;
                    if (obj->getPosVector()->y - ground >= 1.1f) {
                        fall = 1;
                    }
                }
                if (fall != 0) {
                    if ((f60->mMoveFlags & 0x40000u) == 0) {
                        mStateFlags |= 0x400;
                        mEdgeHoldTimer = 15;
                        keepFlag = 0;
                    }
                    mCtrl->setMoveRate(0.0f);
                } else if ((mMoveFlags & 0x100u) != 0 &&
                           ScnColi_GetHitNormal(0)->y < 0.89f) {
                    mCtrl->setMoveRate(0.0f);
                }
            }
        }
    } else if ((mMoveFlags & 0x8u) != 0 || (f60->mMoveFlags & 0x2u) != 0) {
        canMove = 0;
    }
    if (canMove != 0) {
        f60->mMoveFlags |= 0x200;
    } else {
        f60->mMoveFlags &= ~0x200u;
    }
    if (keepFlag != 0) {
        f60->mMoveFlags |= 0x800;
    } else {
        f60->mMoveFlags &= ~0x800u;
    }
    f60->mOffGroundFramesMax = mode;
    if (locked != 0) {
        f60->mFlags.set(0x00800000);
    } else {
        f60->mFlags.reset(0x00800000);
    }
    f60->mCollisionRadius = mSpeedScaleSmoothed;
    f60->mCollisionHeight = 2.0f * mSpeedScaleSmoothed;
    if ((mStateFlags & 0x40u) != 0) {
        obj->mColi.mLevel = 0x10E;
    } else if ((mStateFlags & 0x4u) != 0 && (f60->mMoveFlags & 0x400u) == 0) {
        obj->mColi.mLevel = level + 0xD2;
    } else {
        obj->mColi.mLevel = level + 0xE6;
    }
}

// Update outside battle: starts the way home after 90 battle updates, then drops the battle
// state and passes the flight and swim flags to the animation.
void cf::CtrlMoveEne::TickMoveControl() {
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
    mTurnRate = 0.10000000149011612f;
    if ((mStateFlags & 0x08000000u) != 0 &&
        (mStateFlags & 0x1000u) == 0 &&
        mBattleFrames >= 90 && (mMoveFlags & 0x2u) == 0) {
        startReturn(obj, 0);
    }
    u32 newFlags = mStateFlags & ~0x5C000000u & ~0x400u;
    mStateFlags = newFlags;
    mBattleFrames = 0;
    mPlayersAwayFrames = 0;
    if (obj->mTarget[0] != 0) {
        cf::CActParamAnimGame* f60 = obj->mTarget[0];
        updateAnimFlags(obj, 0, (newFlags >> 12) & 1u);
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
                f60->mFlags.set(0x2000);
            } else if ((mMoveFlags & 0x20u) != 0) {
                f60->mFlags.set(0x4000);
            }
        }
        if ((mMoveFlags & 0x40u) != 0) {
            f60->mMoveFlags |= 4;
        }
    }
}

// Direction to the goal mPosition, or to mDetourPos while on a detour. When something is in the
// way it looks for a detour to the sides. Returns 1 when it turned to a new detour.
int cf::CtrlMoveEne::walkWithDetour(ml::CVec3* out, f32 dist) {
    ml::CVec3* target = &mPosition;
    cf::CfObjectMove* sub = mCtrl->mMoveObj;
    if ((mStateFlags & 0x40000u) != 0) {
        f32 dx = mDetourPos.x - sub->getPosVector()->x;
        f32 dz = mDetourPos.z - sub->getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            mStateFlags &= ~0x40000u;
        } else {
            target = &mDetourPos;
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
        // Look for a detour to the sides, alternating and widening.
        ml::CVec3 base(sub->getPosVector()->x,
                       0.5f + sub->getPosVector()->y,
                       sub->getPosVector()->z);
        f32 heading = nw4r::math::Atan2Rad(out->x, out->z) +
                      ml::halfpi * ((mDetourTimer & 1) ? 1.0f : -1.0f);
        f32 c = nw4r::math::CosRad(heading);
        f32 s = nw4r::math::SinRad(heading);
        ml::CVec3 dir(s, 0.0f, c);
        f32 len = dist + (mDetourTimer >> 1);
        ml::CVec3 offset = dir * len;
        if (sColiManager->hitSegment(&sub->mColi, base, base + offset, 2, 1, &sEneColiProbeBuffer) == 0) {
            if (followRoute(&(*sub->getPosVector() + offset), 1) != 0) {
                mDetourPos = *sub->getPosVector() + offset;
                mStateFlags = (mStateFlags | 0x40000) & ~0x20000u;
                mDetourTimer = 30;
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                faceAngle(ang);
                *out = dir;
                mVelocity = *out;
                mCtrl->setMoveRate(0.0f);
                return 1;
            }
        }
        mDetourTimer--;
    } else if (mDetourTimer-- == 0) {
        if ((mStateFlags & 0x80000u) != 0) {
            // Stuck: sweep straight down from just above the position.
            if (sColiManager->isPointInside(&sub->mColi,
                                             mPosition + ml::CVec3(0.0f, 0.5f, 0.0f), 2, 1) != 0) {
                mWalkFrames = 600;
            }
            mStateFlags &= ~0x80000u;
            mDetourTimer = 15;
        } else {
            // Probe straight ahead along the move direction.
            ml::CVec3 base(sub->getPosVector()->x,
                           0.5f + sub->getPosVector()->y,
                           sub->getPosVector()->z);
            if (sColiManager->hitSegment(&sub->mColi, base, base + *out * dist, 2, 1, &sEneColiProbeBuffer) != 0) {
                mStateFlags |= 0x20000;
                mDetourTimer = 9;
            } else {
                mDetourTimer = 15;
            }
            if (mWalkFrames >= 100) {
                mStateFlags |= 0x80000;
            }
        }
    }
    f32 want = nw4r::math::Atan2Rad(out->x, out->z);
    f32 head = sub->getRotY();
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

// Direction to `src`, by way of a detour when something is in the way.
void cf::CtrlMoveEne::walkToGoalWithDetour(ml::CVec3* out, const ml::CVec3* src, f32 dist) {
    cf::CfObjectMove* sub = mCtrl->mMoveObj;
    if ((mStateFlags & 0x40000u) != 0) {
        // On a detour: stay on it until it is reached, blocked or timed out.
        f32 dx = mDetourPos.x - sub->getPosVector()->x;
        f32 dz = mDetourPos.z - sub->getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            mStateFlags &= ~0x60000u;
            mDetourTimer = 60;
        } else {
            if (updateMove(out, &mDetourPos, 0, 0) != 0) {
                if (mDetourTimer-- == 0) {
                    mStateFlags &= ~0x60000u;
                    mDetourTimer = 60;
                }
            } else {
                mStateFlags &= ~0x60000u;
                mDetourTimer = 60;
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
        ml::CVec3 base(sub->getPosVector()->x,
                       0.5f + sub->getPosVector()->y,
                       sub->getPosVector()->z);
        f32 heading = nw4r::math::Atan2Rad(out->x, out->z);
        u16 count = mDetourTimer;
        f32 side = (count & 1) ? 1.0f : -1.0f;
        count >>= 1;
        heading += ml::halfpi * ((1.0f + (int)count) * side);
        f32 c = nw4r::math::CosRad(heading);
        f32 s = nw4r::math::SinRad(heading);
        ml::CVec3 dir(s, 0.0f, c);
        f32 len = 1.5f + dist;
        ml::CVec3 offset = dir * len;
        if (sColiManager->hitSegment(&sub->mColi, base, base + offset, 2, 1, &sEneColiProbeBuffer) == 0) {
            if (followRoute(&(*sub->getPosVector() + offset), 1) != 0) {
                mDetourPos = *sub->getPosVector() + offset;
                mStateFlags = (mStateFlags | 0x40000) & ~0x20000u;
                mDetourTimer = 150;
                return;
            }
        }
        if (++mDetourTimer >= 3) {
            mStateFlags &= ~0x60000u;
            mDetourTimer = 60;
        }
    } else if (mDetourTimer-- == 0) {
        // Probe straight ahead along the move direction.
        ml::CVec3 base(sub->getPosVector()->x,
                       0.5f + sub->getPosVector()->y,
                       sub->getPosVector()->z);
        if (sColiManager->hitSegment(&sub->mColi, base, base + *out * dist, 2, 1, &sEneColiProbeBuffer) != 0) {
            mStateFlags |= 0x20000;
            mDetourTimer = 0;
        } else {
            mDetourTimer = 30;
        }
    }
}

// Sends the enemy home (updateReturn).
void cf::CtrlMoveEne::startReturn(cf::CfObjectEne* obj, int flag) {
    u32 flags = mStateFlags;
    mGiveUpTimer = 0.0f;
    mStateFlags = (flags | 0x1000) & 0xB9FFB7EF;
    mFallFrames = 0.0f;
    mStationaryFrames = 0.0f;
    mStuckFrames = 0;
    mPlayersAwayFrames = 0;
    mApproachHeightTimer = 0;
    mLeaderLeftFrames = 0;
    this->clearNodeFlags();
    if (flag != 0) {
        obj->setStateBitMask(0x200);
    } else {
        mStateFlags |= 0x2000;
    }
    obj->mActorFlags |= 0x08000000;
    obj->mColi.mFlags &= ~0x200u;
    static_cast<cf::CtrlAct*>(mCtrl)->stopAct();
    static_cast<cf::CtrlAct*>(mCtrl)->resetApproach();
}

// Forgets every target.
static inline void clearHate(cf::CfObjectEne* obj) {
    for (int i = 0; i < 8; i++) {
        obj->mHateTable.mEntries[i].init();
    }
}

// Arrived at home: stop and forget the battle. (name-guess)
inline void cf::CtrlMoveEne::finishReturn(cf::CfObjectEne* obj) {
    mCtrl->setMoveRate(0.0f);
    mStateFlags |= 0x20000000;
    clearHate(obj);
    obj->CObjectParam_setTargetId(0);
    if (obj->isDead() == 0) {
        obj->dispatchItemLoad(3);
    }
    mGiveUpTimer = 0.0f;
    if ((mMoveFlags & 0x8u) != 0 && mPartsMode != 0) {
        cf::CActParamAnimGame* anim = obj->mTarget[0];
        if (anim != 0) {
            anim->setSnapFlags(0, 1, 0.0f);
            setAnimVelocity(anim, &ml::CVec3::zero);
        }
        obj->setGravityOff(1);
    }
}

// Walks the enemy home while it is returning. Returns nonzero when the movement state may
// run.
int cf::CtrlMoveEne::updateReturn() {
    int keepMoving = 1;
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
    cf::CActParamAnimGame* anim = obj->mTarget[0];
    if ((mStateFlags & 0x8u) != 0 && anim != 0) {
        if (anim->getCurrentActionId() != 0x66) {
            mStateFlags &= ~0x8u;
        } else {
            keepMoving = 0;
        }
    }
    if ((mStateFlags & 0x1000u) != 0) {
        if ((mStateFlags & 0x20000000u) != 0) {
            // Back at the goal: hold there for 150 frames, then drop the return state.
            mCtrl->setMoveRate(0.0f);
            if (anim != 0 && (mMoveFlags & 0x8u) != 0) {
                if (mPartsMode != 0) {
                    anim->setSnapFlags(0, 1, 0.0f);
                    setAnimVelocity(anim, &ml::CVec3::zero);
                    obj->setGravityOff(1);
                    obj->setPos(&mReturnPos);
                } else {
                    anim->setSnapFlags(1, 0, mReturnPos.y);
                }
            }
            CScn* scene = gmScene;
            mGiveUpTimer += scene->getFrameDelta() * obj->getActSpeed();
            if (mGiveUpTimer >= 150.0f) {
                mStateFlags &= ~0x22003800u;
                obj->mActorFlags &= ~0x08000000u;
                clearHate(obj);
                obj->CObjectParam_setTargetId(0);
                if (obj->isDead() == 0) {
                    obj->dispatchItemLoad(3);
                }
                mGiveUpTimer = 0.0f;
                clearNodeFlags();
                mStationaryFrames = 0.0f;
                mStuckFrames = 0;
                CPartsChange_ResetPointOf(obj);
                mCtrl->setMoveRate(0.0f);
            }
        } else {
            mGiveUpTimer = 0.0f;
            if (anim != 0) {
                mSpeedScaleSmoothed += 0.1f * (0.7f - mSpeedScaleSmoothed);
                mStateFlags &= ~0x8000u;
                obj->mColi.mLevel = 249;
                obj->mActorFlags |= 0x08000000;
                ml::CVec3 dir(0.0f, 0.0f, 0.0f);
                if (mStuckFrames++ >= 300 || (anim->mMoveFlags & 0x40000u) != 0) {
                    // Took too long, or lost the ground (flag 0x40000): jump to the goal.
                    obj->setPos(&mReturnPos);
                    finishReturn(obj);
                } else {
                    ml::CVec3 diff;
                    diff.sub(mReturnPos, *obj->getPosVector());
                    f32 reachSq = mPartsMode != 0 ? 0.25f : 1.0f;
                    if (diff.lenSq() <= reachSq) {
                        if (mPartsMode != 0) {
                            obj->setPos(&mReturnPos);
                        }
                        finishReturn(obj);
                    } else if ((mMoveFlags & 0x8u) != 0) {
                        dir = mReturnPos - *obj->getPosVector();
                        if (dir.x || dir.y || dir.z) {
                            dir.normalizeSub();
                        }
                        anim->setSnapFlags(1, 1, mReturnPos.y);
                        if (diff.x * diff.x + diff.z * diff.z > 0.25f) {
                            setFacing(&dir, 40.0f / *obj->getRunSpeed());
                        } else {
                            mCtrl->setMoveRate(0.0f);
                        }
                    } else {
                        updateMove(&dir, &mReturnPos, 1, 0);
                        setFacing(&dir, 40.0f / *obj->getRunSpeed());
                    }
                }
            } else {
                obj->setPos(&mReturnPos);
                finishReturn(obj);
            }
            obj->CObjectParam_setTargetId(0);
        }
        keepMoving = 0;
    } else {
        // Not returning: remember the position and ease the speed scale.
        mReturnPos = *obj->getPosVector();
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


f32* cf::CfObjectMove::getRunSpeed() { return &this->mRunSpeed; }

// Enemies that wander: "move_type" 15 and up circles around, the others walk to random points.
void cf::CtrlMoveEne::InitMoveHook() {
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
    mRateFlags = 0;
    BdatValue row = ene->getEneBdatColumn("move_type");
    int state = row.b;
    if (state >= 15) {
        state -= 15;
        if (state >= 2) {
            state = 0;
        }
        mRateSel = state;
        startCircleWander();
        mMoveMode = 2;
    } else {
        startWander();
        mRateSel = state;
        if (state == 0) {
            startMoveHeading();
        } else {
            mMoveMode = 2;
            f32 deg = ml::math::mtRand(360);
            f32 angle = deg * ml::deg2rad;
            ene->setRotY(angle);
            mRateFlags |= 4;
        }
    }
    mRateTimer = 0;
    mRate = getMoveRate();
    BdatValue row2 = ene->getEneBdatColumn("rndwalkR");
    if (row2.h != 0) {
        mProbeRadius = (f32)row2.h;
    } else {
        mProbeRadius = 30.0f;
    }
}

// Enemies that walk a route: reads the points with their "routeID".
void cf::CtrlMoveEne::InitMoveList() {
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
    BdatValue value;
    startMoveList();
    value = ene->getEneBdatColumn("routeID");
    int matchId = value.h;
    mMoveEntryCount = 0;
    mCurrMoveEntryIndex = 0;
    mListFlags = 0;
    mWeaveTarget = 0.0f;
    mWeaveAngle = 0.0f;
    value = ene->getEneBdatColumn("move_type");
    int state = value.b;
    if (state >= 0xF) {
        state = 0;
    }
    mListSel = state;
    mStepTimer = 0;
    mListTimer = 0;
    f32 rate = this->getMoveRate();
    mStepTimer = (s32)rate;
    int count = cf::CfGameManager::getCurRouteCount();
    int idx = 0;
    cf::CfMoveSubEntry* entry = mMoveEntries;
    for (int i = 0; i < count; i++) {
        value = ene->getEneBdatByIndex("routeID", i);
        if (value.h != matchId) {
            continue;
        }
        if (idx < 8) {
            value = ene->getEneBdatByIndex("p_type", i);
            int flags = value.h;
            if ((flags & 0x200u) != 0) {
                // The call point.
                value = ene->getEneBdatByIndex("posX", i);
                mGoalPos.x = (f32)value.s;
                value = ene->getEneBdatByIndex("posY", i);
                mGoalPos.y = (f32)value.s;
                value = ene->getEneBdatByIndex("posZ", i);
                mGoalPos.z = (f32)value.s;
                mStateFlags |= 0x2;
                mListFlags |= 0x8;
                if ((flags & 0x8u) != 0) {
                    mListFlags |= 0x10;
                }
                if ((flags & 0x10u) != 0) {
                    mListFlags |= 0x20;
                }
            } else {
                entry->mFlags = flags;
                value = ene->getEneBdatByIndex("posX", i);
                entry->mPos.x = (f32)value.s;
                value = ene->getEneBdatByIndex("posY", i);
                entry->mPos.y = (f32)value.s;
                value = ene->getEneBdatByIndex("posZ", i);
                entry->mPos.z = (f32)value.s;
                value = ene->getEneBdatByIndex("line_type", i);
                if (value.b != 0) {
                    entry->mFlags |= 0x8000;
                }
                value = ene->getEneBdatByIndex("wait_time", i);
                entry->mWaitTime = value.b;
                value = ene->getEneBdatByIndex("pat_time", i);
                entry->mPatTime = value.b;
                value = ene->getEneBdatByIndex("patR", i);
                entry->mPatR = (f32)value.b;
                idx++;
                entry++;
            }
        }
    }
    if (mListSel == 0) {
        mListSel = 1;
    }
    if (idx == 0 || mListSel == 0) {
        // No route: stand still.
        mListRate = 0.0f;
        startMoveHeading();
    } else {
        (this->*sRateSelectors[mListSel])(
            &mStepTimer, &mListRate);
        mMoveEntryCount = idx;
        mStepTimer = mMoveEntries[0].mWaitTime * 30;
        mMoveMode = 1;
    }
}

// name-guess: whether the enemy follows no group leader.
inline bool cf::CtrlMoveEne::hasNoParty(cf::CfObjectEne* enemy) {
    return findPartyLeaderOf(enemy) == 0;
}

// Picks the movement state: group members keep their formation, the others follow the
// "pop_type" column (1 wander, 4 route). Then reads height, home range and spawn flags.
void cf::CtrlMoveEne::initMove() {
    cf::CfObject* sub = this->mCtrl->getMove();
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(sub);
    int active;
    if ((obj->CfObject::mKindFlags & 0x04000000u) != 0) {
        active = 1;
    } else {
        active = hasNoParty(obj);
    }
    this->mStateFlags = 0;
    this->mMoveMode = 0;
    if ((obj->mActorFlags & 0x800u) != 0) {
        this->mStateFlags |= 0x40;
    }
    if (obj->getEneBdatColumn("snap").b == 0) {
        this->mMoveFlags |= 1;
    }
    if (active != 0) {
        if ((this->mStateFlags & 0x40u) != 0) {
            this->startMoveHeading();
            this->mMoveFlags &= ~0x800u;
        } else {
            BdatValue popType = obj->getEneBdatColumn("pop_type");
            if ((popType.b & 1) != 0) {
                this->InitMoveHook();
            } else if ((popType.b & 4) != 0) {
                this->InitMoveList();
            } else {
                this->startMoveHeading();
            }
        }
    } else {
        // Member of a group: take the place in the formation.
        this->startFormation();
        this->mFormationFlags = 0;
        this->mGoalHoldFrames = (u16)(ml::math::mtRand() & 0xF);
        this->mSpotSeed = (u32)(ml::math::mtRand() & 0xFFFF);
        cf::CfPartyInfo* b89 = findPartyInfo(obj->mPopSerial);
        if (b89 != 0) {
            cf::CfObjectActor* player = b89->getLeader();
            if (player != 0) {
                {
                    f32 h = player->getRotY();
                    obj->setRotY(h);
                }
                int esc = obj->mFormation;
                if (esc == 0) esc = 1;
                f32 spawnDist = b89->mFormationRange;
                u32 seedOrCount = obj->mGroupSlot;
                if (esc == 1) {
                    seedOrCount = this->mSpotSeed;
                } else {
                    spawnDist += obj->mColi.mBodySize.x;
                }
                ml::CVec3 tmp20 = *player->getPosVector();
                f32 playerHead = player->getRotY();
                f32 sum = obj->mColi.mBodySize.x + player->mColi.mBodySize.x;
                cf::CfSpawnPose info(tmp20, playerHead, esc, seedOrCount, spawnDist, sum);
                if ((this->mMoveFlags & 1) != 0) info.field_2D = 0;
                int r = info.ComputeSpawnPose(&this->mPosition);
                if ((obj->mActorFlags & 0x100u) != 0) {
                    this->mFormationFlags |= 4;
                    this->mPosition.y = obj->getPosVector()->y;
                    obj->setPos(&this->mPosition);
                } else if (r != 0) {
                    this->mFormationFlags |= 4;
                    obj->setPos(&this->mPosition);
                }
                if ((this->mMoveFlags & 1) != 0) this->mStateFlags |= 0x200;
            }
        }
        this->mStallPos = *obj->getPosVector();
        f32 moveRate = this->getMoveRate();
        this->mOwnRate = moveRate;
        this->mFollowRate = 0.0f;
        this->mStallTimer = 0;
        this->mTurnTimer = 0;
        this->mGoalTries = 0;
        this->mStateFlags |= 0x80000004u;
        this->mMoveMode = 3;
    }
    this->mPartsMode = 0;
    u32 mode = obj->getEneBdatColumn("posATR").b;
    if ((obj->mActorFlags & 0x100u) != 0) {
        this->mMoveFlags |= 0x8;
        s16 m = (s16)this->mMoveMode;
        if (m != 1 && m != 2) {
            CfPopPoint* p = CPartsChange_GetManager()->findPointOf(obj);
            if (p != 0 && (p->mPopType & 0xB0) != 0) {
                this->mStateFlags |= 0x10000;
                u8 b24 = p->mPopType;
                if ((b24 & 0x10) != 0) this->mPartsMode = 1;
                else if ((b24 & 0x20) != 0) this->mPartsMode = 2;
                else this->mPartsMode = 3;
            }
        }
        this->mTargetHeight = obj->getEneBdatColumn("posY").s;
        if (mode == 1) this->mTargetHeight *= 0.1f;
        else if (mode == 2) this->mTargetHeight *= 0.01f;
        this->mApproachHeight = this->mTargetHeight;
    }
    if (mode == 5) this->mMoveFlags |= 0x200;
    if ((obj->mActorFlags & 0x10000u) != 0) this->mMoveFlags |= 0x40;
    BdatHeader* fp = CBdat::getFP(obj->mObjectName);
    u8 v = getBdatStringColumnValue(fp, "avoid", obj->mDataIndex).b;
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
    if ((obj->mActorFlags & 0x200u) != 0) this->mMoveFlags |= 0x10;
    if ((obj->mActorFlags & 0x400u) != 0) this->mMoveFlags |= 0x20;
    this->mHomePos = *obj->getPosVector();
    if ((this->mMoveFlags & 0x40) != 0) {
        this->mHomePos.y = obj->getEneBdatColumn("posY").s;
        if (mode == 1) this->mHomePos.y *= 0.1f;
        else if (mode == 2) this->mHomePos.y *= 0.01f;
    }
    this->mReturnPos = this->mHomePos;
    if (mode == 4) {
        static_cast<cf::CtrlAct*>(this->mCtrl)->mStateFlags |= 0x2000;
    }
}


// Nonzero while a talk holds the enemy; plays its idle animation again afterwards.
inline int cf::CtrlMoveEne::checkTalkHold() {
    if ((mStateFlags & 1u) != 0) {
        cf::CfObjectMove* sub = mCtrl->mMoveObj;
        CScnItemModelNw4r* p98 = sub->mModel;
        if (p98 != 0 && p98->mFlags.test(SCN_MODEL_CULLED)) {
            if (sub->mTarget[0] != 0) {
                startAnimSlot(sub->mTarget[0], 1, 0, -1, 0);
            }
        } else if (sub->mTarget[0] != 0 && sub->checkStateFlags(4) != 0) {
            mCtrl->setMoveRate(0.0f);
            return 1;
        }
        mStateFlags &= ~1u;
    }
    return 0;
}

void cf::CtrlMoveEne::UpdateMoveHeading() {
    cf::CtrlMoveEne* v = this;
    // Placed on a part: hover there.
    if (v->mPartsMode != 0 && (this->mMoveFlags & 0x8u) != 0 &&
        (this->mStateFlags & 0x10000u) == 0) {
        cf::CActParamAnimGame* c4 =
            this->mCtrl->mMoveObj->mTarget[0];
        if (c4 != 0) {
            c4->setSnapFlags(0, 1, 0.0f);
            this->mCtrl->mMoveObj->setGravityOff(1);
        }
    }
    if (this->checkTalkHold() == 0) {
        f32 cosA = nw4r::math::CosRad(this->mCtrl->mMoveObj->getRotY());
        f32 cosB = nw4r::math::CosRad(this->mHeading);
        f32 sinA = nw4r::math::SinRad(this->mCtrl->mMoveObj->getRotY());
        f32 sinB = nw4r::math::SinRad(this->mHeading);
        if (sinB * sinA + cosB * cosA <= 0.707099974155426f) {
            // More than 45 degrees off: turn back.
            faceAngle(mHeading);
        } else {
            // Parts 2 and 3 start with an animation of their own.
            s16 mode = v->mPartsMode;
            if (mode != 0 && (this->mStateFlags & 0x10000u) == 0 &&
                (this->mCtrl->mMoveObj)
                        ->mTarget[0] != 0) {
                this->mStateFlags |= 0x10000;
                if (mode == 2) {
                    this->mCtrl->mMoveObj->startAct(1, 0, 0, 1);
                    (this->mCtrl->mMoveObj)
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & 0x8u) != 0) {
                        this->mCtrl->mMoveObj->setGravityOff(1);
                    }
                } else if (mode == 3) {
                    this->mCtrl->mMoveObj->startAct(1, 0, 1, 1);
                    (this->mCtrl->mMoveObj)
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & 0x8u) != 0) {
                        this->mCtrl->mMoveObj->setGravityOff(1);
                    }
                }
            }
        }
        // Stand still; the course is where the enemy looks.
        f32 c = nw4r::math::CosRad(this->mCtrl->mMoveObj->getRotY());
        f32 s = nw4r::math::SinRad(this->mCtrl->mMoveObj->getRotY());
        v->mVelocity.x = s;
        v->mVelocity.z = c;
        v->mVelocity.y = 0.0f;
        mCtrl->setMoveRate(0.0f);
    }
}

// Nonzero once the enemy has hardly moved for 60 updates.
inline int cf::CtrlMoveEne::isStuckAtPos() {
    ml::CVec3 diff;
    diff.sub(mLastPos, *mCtrl->mMoveObj->getPosVector());
    if (diff.lenSq() <= 1.0f) {
        if (++mStuckFrames > 60) {
            mStuckFrames = 60;
            return 1;
        }
    } else {
        mLastPos = *mCtrl->mMoveObj->getPosVector();
        mStuckFrames = 0;
    }
    return 0;
}

// Wanders: walks to a random point near home, waits, and picks the next one. Gives up after
// 600 updates or when stuck.
void cf::CtrlMoveEne::UpdateWander() {
    cf::CfObjectMove* sub = this->mCtrl->mMoveObj;
    if (sub->mTarget[0] == 0 || !sub->isMoveAllowed()) {
        return;
    }
    if ((this->mRateFlags & 4u) != 0) {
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
        if (this->pickPointAround(&dir, &mHomePos, this->mProbeRadius, 0.0f,
                                           retry) != 0) {
            if ((this->mMoveFlags & 8u) != 0 || this->followRoute(&this->mPosition, 1) != 0) {
                calcGoalDirection(&dir);
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                faceAngle(ang);
                this->mVelocity = dir;
            } else {
                // No straight way: turn on the spot first.
                this->mRateTimer = 12;
                this->mStateFlags |= 0x100000;
            }
        }
        this->mCtrl->setMoveRate(0.0f);
        this->mStuckFrames = 0;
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
        this->mCtrl->setMoveRate(0.0f);
        return;
    }
    if (this->checkTalkHold() != 0) {
        return;
    }
    f32 dx = this->mPosition.x - this->mCtrl->mMoveObj->getPosVector()->x;
    f32 dz = this->mPosition.z - this->mCtrl->mMoveObj->getPosVector()->z;
    if (dx * dx + dz * dz > 1.0f && this->mWalkFrames++ < 600) {
        ml::CVec3 dir(0.0f, 0.0f, 0.0f);
        if (this->walkWithDetour(&dir, 2.0f * sub->getColiRadius()) != 0) {
            return;
        }
        if (this->isStuckAtPos() == 0) {
            this->setFacing(&dir, this->mRate);
            return;
        }
    }
    // Arrived or stuck: wait.
    (this->*sRateSelectors[this->mRateSel])(
        &this->mRateTimer, &this->mRate);
    this->mWalkFrames = 0;
    this->mStuckFrames = 0;
    this->mStateFlags &= ~0x160020u;
    this->mCtrl->setMoveRate(0.0f);
}

// name-guess: bit 8 of the action flags, or nonzero without an animation.
int cf::CfObjectMove::isMoveAllowed() {
    if (mTarget[0] != 0) {
        return mTarget[0]->mData.mMain.mFlags.bit(8);
    }
    return 1;
}

// Circles around a random point near home for a random time, then picks the next one.
void cf::CtrlMoveEne::UpdateCircleWander() {
    cf::CfObjectMove* sub = mCtrl->getMove();
    if (sub->mTarget[0] == 0 || !sub->isMoveAllowed()) {
        return;
    }
    if ((mStateFlags & 0x20u) == 0) {
        // Pick the next point to circle.
        if (mRateSel != 0) {
            mRate = 1.0f;
        } else {
            mRate = getMoveRate();
        }
        ml::CVec3 out;
        if (pickPointAround(&out, &mHomePos, mProbeRadius, 0.0f, 0) != 0) {
            mCircleRadius = mProbeRadius * (0.03f * (f32)ml::math::mtRand(10) + 0.3f);
            setFacing(&ml::CVec3(nw4r::math::SinRad(sub->getRotY()), 0.0f,
                                 nw4r::math::CosRad(sub->getRotY())),
                      mRate);
        } else {
            mCtrl->setMoveRate(0.0f);
        }
        mStuckFrames = 0;
        mRateTimer = 0;
        mRateFlags &= ~3u;
        return;
    }

    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    int cont = 1;
    if ((mRateFlags & 1u) != 0) {
        // Aim an eighth of a turn ahead on the circle.
        f32 dx = mCtrl->getMove()->getPosVector()->x - mPosition.x;
        f32 dz = mCtrl->getMove()->getPosVector()->z - mPosition.z;
        f32 ang = nw4r::math::Atan2Rad(dx, dz);
        if ((mRateFlags & 2u) != 0) {
            ang += ml::quarterpi;
        } else {
            ang -= ml::quarterpi;
        }
        ml::CVec3 tgt;
        tgt.x = mCircleRadius * nw4r::math::SinRad(ang) + mPosition.x;
        tgt.z = mCircleRadius * nw4r::math::CosRad(ang) + mPosition.z;
        tgt.y = mPosition.y;
        chaseTarget(&dir, &tgt);
        if (--mRateTimer <= 0) {
            cont = 0;
        }
    } else {
        chaseTarget(&dir, &mPosition);
        // On the circle: go round it for a random time, on a random side.
        f32 dx = mPosition.x - mCtrl->getMove()->getPosVector()->x;
        f32 dz = mPosition.z - mCtrl->getMove()->getPosVector()->z;
        if (dx * dx + dz * dz <= mCircleRadius * mCircleRadius) {
            mRateFlags |= 1u;
            mRateTimer = ml::math::mtRand(300) + 450;
            if ((mRateTimer & 1u) != 0) {
                mRateFlags |= 2u;
            }
        }
    }
    setFacing(&dir, mRate);
    if (cont != 0 && isStuckAtPos() == 0) {
        return;
    }
    mWalkFrames = 0;
    mStuckFrames = 0;
    mStateFlags &= ~0x60020u;
}

// Starts the run to the call point when the enemy is to call others. (name-guess)
int cf::CtrlMoveEne::checkCall() {
    if ((mStateFlags & 0x8000u) != 0) {
        mMoveHook = &cf::CtrlMoveEne::RunToCallPoint;
        mListTimer = 0;
        mStepTimer = 0;
        mListFlags &= 0xFFFB;
        mPosition = mGoalPos;
        if ((mMoveFlags & 0x8u) != 0) {
            mTargetHeight = mPosition.y;
        }
        mStateFlags &= ~0x20u;
        mCtrl->setMoveRate(0.0f);
        return 1;
    }
    return 0;
}

// Walks a route: waits at an entry, then walks to the next one.
void cf::CtrlMoveEne::StepMoveList() {
    if (checkCall()) return;

    CfMoveSubEntry* entry = mMoveEntries;
    if ((mStateFlags & 0x20u) == 0) {
        // Waited long enough: head for the next entry.
        if (mStepTimer-- <= 0) {
            mListTimer = 0;
            mStepTimer = 0;
            if ((entry[mCurrMoveEntryIndex].mFlags & 0x400u) != 0) {
                mListFlags |= 0x40;
            } else {
                mListFlags &= ~0x40u;
            }
            mPosition = entry[mCurrMoveEntryIndex].mPos;
            mStateFlags |= 0x20;
            if ((mMoveFlags & 0x8u) != 0) {
                mTargetHeight = mPosition.y;
                mSlowTurnTimer = 60;
                mListFlags |= 0x80;
            } else {
                ml::CVec3 dir(0.0f, 0.0f, 0.0f);
                if ((mListFlags & 0x40u) != 0) {
                    calcGoalDirection(&dir);
                    mVelocity = dir;
                    faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
                } else if ((mListFlags & 0x100u) != 0) {
                    mSlowTurnTimer = 10;
                    mListFlags |= 0x80;
                } else if (mCtrl->getMove()->getColiRadius() >= 10.0f) {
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
                if (!mListFlags & 0x100) {
                    mCtrl->setMoveRate(0.0f);
                    return;
                }
            }
        } else {
            return;
        }
    } else if ((mStateFlags & 0x100000u) != 0) {
        ml::CVec3 dir;
        updateMove(&dir, &mPosition, 0, 0);
        if (mStepTimer-- <= 0) {
            faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
            mVelocity = dir;
            mStateFlags &= ~0x100000u;
        }
        mCtrl->setMoveRate(0.0f);
        return;
    }

    if (checkTalkHold() != 0) return;

    mStateFlags |= 0x10000000;
    if ((mListFlags & 0x80u) != 0) {
        mTurnRate = 0.05f;
        if (mSlowTurnTimer-- <= 0) {
            mListFlags &= ~0x80u;
        }
    }
    f32 dx = mPosition.x - mCtrl->getMove()->getPosVector()->x;
    f32 dz = mPosition.z - mCtrl->getMove()->getPosVector()->z;
    f32 distSq = dx * dx + dz * dz;
    bool outOfReach = distSq > (mCtrl->getMove()->getColiRadius() >= 10.0f ? 16.0f : 1.0f);
    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    if ((mMoveFlags & 0x8u) != 0 || (mListFlags & 0x40u) != 0) {
        calcGoalDirection(&dir);
        lerpVelocity(&dir);
    } else if (mCtrl->getMove()->getColiRadius() >= 10.0f) {
        ml::CVec3 vel = mVelocity;
        updateMove(&dir, &mPosition, 0, 0);
        mVelocity = vel;
        f32 cos = nw4r::math::CosRad(mCtrl->getMove()->getRotY());
        f32 sin = nw4r::math::SinRad(mCtrl->getMove()->getRotY());
        f32 dot = dir.x * sin + dir.z * cos;
        if (dot <= 0.0f) {
            // The goal is behind: stop and turn.
            mStateFlags |= 0x100000;
            mStepTimer = 6;
            mCtrl->setMoveRate(0.0f);
            return;
        }
        if (dot <= 0.7071f) {
            mTurnRate = 0.01f;
        }
        lerpVelocity(&dir);
    } else {
        updateMove(&dir, &mPosition, 1, 0);
    }
    if ((entry[mCurrMoveEntryIndex].mFlags & 0x8000u) != 0 && distSq > 9.0f) {
        // Weave from side to side on the way.
        if (mListTimer == 0) {
            if ((mListFlags & 0x2u) != 0) {
                mListTimer = 10;
                mListFlags &= ~0x2u;
                mWeaveTarget = 0.0f;
            } else {
                mListTimer = 40;
                mListFlags |= 0x2;
                mWeaveTarget = ml::math::degToRad(rand() % 160 - 80);
            }
        }
        mWeaveAngle += 0.05f * (mWeaveTarget - mWeaveAngle);
        mListTimer--;
        f32 ang = mWeaveAngle + nw4r::math::Atan2Rad(dir.x, dir.z);
        dir.x = nw4r::math::SinRad(ang);
        dir.z = nw4r::math::CosRad(ang);
    }
    if (isStuckAtPos() != 0) {
        setFacing(&dir, 1.0f);
    } else {
        setFacing(&dir, mListRate);
    }
    if (outOfReach) {
        if ((mMoveFlags & 0x8u) != 0) {
            // Flying: ease the height toward the goal's.
            cf::CfObjectMove* sub = mCtrl->getMove();
            if (sub->mTarget[0] == 0 || sub->mModel == 0) {
                ml::CVec3 pos = *sub->getPosVector();
                f32 diff = mTargetHeight - pos.y;
                if (ml::math::abs(diff) > 1.0f) {
                    if (diff > 0.0f) {
                        pos.y += 0.25f;
                    } else {
                        pos.y -= 0.25f;
                    }
                    sub->setPos(&pos);
                }
            }
        }
        return;
    }

    // Reached the entry.
    mStateFlags &= ~0x100020u;
    if ((entry[mCurrMoveEntryIndex].mFlags & 0x8u) != 0) {
        if (mCtrl->getMove()->mTarget[0] != 0) {
            mCtrl->getMove()->startAct(0x66, 0, -1, 1);
            mStateFlags |= 0x8;
        }
    } else if ((entry[mCurrMoveEntryIndex].mFlags & 0x10u) != 0) {
        mStateFlags |= 0x80;
    }
    entry += mCurrMoveEntryIndex;
    if ((entry->mFlags & 0x80u) != 0) {
        startMoveHeading();
        mCtrl->setMoveRate(0.0f);
        return;
    }
    if ((entry->mFlags & 0x20u) != 0) {
        mMoveHook = &cf::CtrlMoveEne::StepMoveEntry;
        mListTimer = entry->mPatTime * 30;
        mListFlags |= 0x4;
        mCtrl->setMoveRate(0.0f);
        return;
    }
    if ((entry->mFlags & 0x4u) != 0) {
        mListFlags |= 1;
    }
    (this->*sRateSelectors[mListSel])(&mStepTimer, &mListRate);
    mStepTimer = entry->mWaitTime * 30;
    if ((mListFlags & 1u) != 0) {
        if (--mCurrMoveEntryIndex < 0) {
            mCurrMoveEntryIndex = 1;
            mListFlags &= ~1u;
        }
    } else {
        if (++mCurrMoveEntryIndex >= mMoveEntryCount) {
            mCurrMoveEntryIndex = 0;
        }
    }
    if ((f32)mStepTimer == 0.0f) {
        mListFlags |= 0x100;
    } else {
        mCtrl->setMoveRate(0.0f);
        mListFlags &= ~0x100u;
    }
}


// Wanders around a route entry for its "pat_time", then goes on with the route.
void cf::CtrlMoveEne::StepMoveEntry() {
    if (checkCall()) return;

    CfMoveSubEntry* entry = mMoveEntries;
    entry += mCurrMoveEntryIndex;
    if (mListTimer == 0) {
        // Pattern time is over: back to the move list, on to the next entry.
        mMoveHook = &cf::CtrlMoveEne::StepMoveList;
        mListFlags &= ~4u;
        if ((entry->mFlags & 4u) != 0) {
            mListFlags |= 1;
        }
        (this->*sRateSelectors[mListSel])(&mStepTimer, &mListRate);
        mStepTimer = entry->mWaitTime * 30;
        if ((mListFlags & 1u) != 0) {
            if (--mCurrMoveEntryIndex < 0) {
                mCurrMoveEntryIndex = 1;
                mListFlags &= ~1u;
            }
        } else {
            if (++mCurrMoveEntryIndex >= mMoveEntryCount) {
                mCurrMoveEntryIndex = 0;
            }
        }
        mStepTimer = 0;
        mStateFlags &= ~0x160020u;
        mCtrl->setMoveRate(0.0f);
        mStuckFrames = 0;
        return;
    }

    mListTimer--;
    cf::CfObjectMove* sub = mCtrl->mMoveObj;
    if ((mStateFlags & 0x20u) == 0) {
        if (mStepTimer-- > 0) return;
        mStepTimer = 0;
        ml::CVec3 dir;
        if (pickPointAround(&dir, &entry->mPos, entry->mPatR, 0.0f, 0) != 0) {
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
        mCtrl->setMoveRate(0.0f);
        mStuckFrames = 0;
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
        mCtrl->setMoveRate(0.0f);
        return;
    }

    if (checkTalkHold() != 0) return;

    f32 dx = mPosition.x - mCtrl->mMoveObj->getPosVector()->x;
    f32 dz = mPosition.z - mCtrl->mMoveObj->getPosVector()->z;
    if (dx * dx + dz * dz > 1.0f && mWalkFrames++ < 600) {
        ml::CVec3 dir(0.0f, 0.0f, 0.0f);
        if (walkWithDetour(&dir, 2.0f * sub->getColiRadius()) != 0) {
            return;
        }
        if (isStuckAtPos() == 0) {
            setFacing(&dir, mListRate);
            return;
        }
    }
    // Arrived or stuck: wait at the entry.
    (this->*sRateSelectors[mListSel])(&mStepTimer, &mListRate);
    mStepTimer = entry->mWaitTime * 30;
    mStuckFrames = 0;
    mWalkFrames = 0;
    mStateFlags &= ~0x160020u;
    mCtrl->setMoveRate(0.0f);
}


// Has the enemy come to the target of a call; with `flag` it may not go far from home.
inline void cf::CtrlMoveEne::callToTarget(int flag, int actorId) {
    if (mCtrl->mMoveObj->mTarget[0] != 0) {
        mStateFlags |= 0x4010;
        mCallTargetId = actorId;
        if (flag != 0) {
            mStateFlags |= 0x800;
        }
    }
}

void cf::CtrlMoveEne::RunToCallPoint() {
    if ((this->mStateFlags & 0x8000u) != 0) {
        f32 dx = this->mPosition.x -
                 this->mCtrl->mMoveObj->getPosVector()->x;
        f32 dz = this->mPosition.z -
                 this->mCtrl->mMoveObj->getPosVector()->z;
        if (dx * dx + dz * dz > 1.0f) {
            ml::CVec3 zero(0.0f, 0.0f, 0.0f);
            this->updateMove(&zero, &this->mPosition, 1, 0);
            this->setFacing(&zero, 1.0f);
            return;
        }
        // At the call point: play the calling action.
        if (this->mListTimer == 0) {
            if ((this->mListFlags & 0x10u) != 0) {
                if ((this->mCtrl->mMoveObj)
                        ->mTarget[0] != 0) {
                    this->mCtrl->mMoveObj->startAct(0x66, 0, -1, 1);
                    this->mStateFlags |= 0x8;
                }
            } else if ((this->mListFlags & 0x20u) != 0) {
                this->mStateFlags |= 0x80;
            }
        }
        this->mStateFlags |= 0x10000000u;
        this->mListTimer++;
        if (this->mListTimer >= 2) {
            // Call every enemy within 15 units.
            cf::CfObject* sub = this->mCtrl->mMoveObj;
            reslist<cf::CfObject*>* list = getEneObjList();
            f32 th = 225.0f;
            for (reslist<cf::CfObject*>::iterator it = list->begin();
                 it != list->end(); ++it) {
                cf::CfObject* gimmick = *it;
                ml::CVec3 diff;
                diff.sub(*sub->getPosVector(), *gimmick->getPosVector());
                if (diff.lenSq() <= th) {
                    cf::CtrlEnemy* t = static_cast<cf::CtrlEnemy*>(gimmick->getController());
                    if (t != 0) {
                        t->mMove.callToTarget((this->mMoveFlags >> 7) & 1, this->mCallTargetId);
                    }
                }
            }
            callToTarget(0, mCallTargetId);
            this->mStateFlags &= ~0x8000u;
        } else {
            mCtrl->setMoveRate(0.0f);
            return;
        }
    }
    // Back to the route.
    this->mMoveHook = &cf::CtrlMoveEne::StepMoveList;
    this->mListTimer = 0;
    this->mStepTimer = 0;
    this->mStateFlags &= ~0x20u;
    mCtrl->setMoveRate(0.0f);
}

// Formation movement: keeps this enemy near its party leader. Picks a goal around the
// leader, matches the leader's speed by distance band, halts when it makes no progress,
// and turns to the leader's heading on arrival.
void cf::CtrlMoveEne::UpdateFormation() {
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
    if (ene->mTarget[0] == 0) {
        mCtrl->setMoveRate(0.0f);
        return;
    }

    cf::CfPartyInfo* party = findPartyInfo(ene->mPopSerial);
    if (party != 0) {
        cf::CfObjectActor* leader = party->getLeader();
        if (leader != 0) {
            if ((mFormationFlags & 0x200) != 0) {
                mReturnPos = mPosition;
            }
            if (checkTalkHold() != 0) {
                return;
            }
            if (leader->mTarget[0] == 0) {
                mCtrl->setMoveRate(0.0f);
                return;
            }

            bool leaderActive = false;
            cf::CtrlEnemy* leaderCtrl =
                static_cast<cf::CtrlEnemy*>(leader->getController());
            if (leaderCtrl != 0) {
                u32 active = leaderCtrl->mMove.mStateFlags & 0x10000000;
                leaderActive = active != 0;
            }

            ml::CVec3 goal;
            int adopted = 0;
            if ((mFormationFlags & 1) != 0) {
                // Keep the adopted goal for a few frames.
                if (mGoalHoldFrames++ > 15) {
                    mFormationFlags &= ~1;
                    mGoalHoldFrames = 0;
                }
                goal = mPosition;
                if ((mMoveFlags & 0x8) != 0) {
                    if ((leader->mActorFlags & 0x100) != 0) {
                        mTargetHeight = leader->getPosVector()->y;
                    } else {
                        mTargetHeight = 1.5f + leader->getPosVector()->y;
                    }
                }
            } else {
                int formation = ene->mFormation;
                if (formation == 0) {
                    formation = 1;
                }
                f32 radius = party->mFormationRange;
                int slot = ene->mGroupSlot;
                if (formation == 1) {
                    // Free formation: mSpotSeed is a random seed for angle and distance.
                    slot = mSpotSeed;
                    if ((mFormationFlags & 2) == 0) {
                        f32 heading;
                        f32 dist;
                        heading = leader->getRotY() + ml::math::degToRad((s32)mSpotSeed % 360);
                        dist = 0.01f * (f32)((s32)mSpotSeed % 100) * radius +
                               ene->getColi()->mBodySize.x + leader->getColi()->mBodySize.x;
                        ml::CVec3 spot(*leader->getPosVector());
                        spot.x += dist * nw4r::math::SinRad(heading);
                        spot.z += dist * nw4r::math::CosRad(heading);

                        // Draw a new seed while another member already holds the spot.
                        int taken = 0;
                        for (int i = ene->mGroupSlot - 1; i >= 0; i--) {
                            cf::CfObjectActor* member = party->getMember(i);
                            if (member == 0) {
                                continue;
                            }
                            cf::CtrlEnemy* memberCtrl =
                                static_cast<cf::CtrlEnemy*>(member->getController());
                            if (memberCtrl == 0) {
                                continue;
                            }
                            heading = leader->getRotY() +
                                      ml::math::degToRad((s32)memberCtrl->mMove.mSpotSeed % 360);
                            dist = 0.01f * (f32)((s32)memberCtrl->mMove.mSpotSeed % 100) * radius +
                                   member->getColi()->mBodySize.x + leader->getColi()->mBodySize.x;
                            ml::CVec3 memberSpot(*leader->getPosVector());
                            memberSpot.x += dist * nw4r::math::SinRad(heading);
                            memberSpot.z += dist * nw4r::math::CosRad(heading);
                            f32 dx = spot.x - memberSpot.x;
                            f32 dz = spot.z - memberSpot.z;
                            f32 gap = 1.2f * member->mColi.mBodySize.x + 1.2f * ene->mColi.mBodySize.x;
                            if (dx * dx + dz * dz <= gap * gap) {
                                taken = 1;
                                break;
                            }
                        }
                        if (taken != 0) {
                            mSpotSeed = (u16)ml::math::mtRand();
                        } else {
                            mFormationFlags |= 2;
                            mSpotTimer = 600;
                        }
                    } else if (mSpotTimer-- < 0) {
                        mSpotSeed = (u16)ml::math::mtRand();
                        mFormationFlags &= ~2;
                    }
                } else {
                    radius += ene->mColi.mBodySize.x;
                }

                cf::CfSpawnPose pose(ml::CVec3(*leader->getPosVector()),
                                leader->getRotY(), formation, slot, radius,
                                ene->mColi.mBodySize.x + leader->mColi.mBodySize.x);
                if ((mMoveFlags & 1) != 0) {
                    pose.field_2D = 0;
                }
                if ((mMoveFlags & 0x8) != 0) {
                    pose.field_2D = 0;
                    if ((leader->mActorFlags & 0x100) != 0) {
                        mTargetHeight = leader->getPosVector()->y;
                    } else {
                        mTargetHeight = 1.5f + leader->getPosVector()->y;
                    }
                }

                int rejected = 1;
                if (pose.ComputeSpawnPose(&goal) != 0) {
                    int reachable = 1;
                    if ((mStateFlags & 0x80000000) != 0 && formation == 1 && mGoalTries++ <= 6) {
                        if (isSegmentBlocked(*leader->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f),
                                             goal + ml::CVec3(0.0f, 1.0f, 0.0f), 0x44A11)) {
                            reachable = 0;
                        }
                    }
                    if (reachable != 0) {
                        rejected = 0;
                        adopted = 1;
                        mReturnPos = mPosition = goal;
                        mFormationFlags |= 0x201;
                        if ((mFormationFlags & 4) != 0 && (mStateFlags & 0x80000000) != 0) {
                            ene->setPos(&mPosition);
                        }
                        mStateFlags &= ~0x80000000;
                    }
                }
                if (rejected != 0) {
                    if ((mFormationFlags & 0x200) != 0) {
                        goal = mPosition;
                    } else {
                        goal = *leader->getPosVector();
                    }
                }
                mFormationFlags &= ~4;
                mStateFlags &= ~0x200;
            }

            // Follow the leader's speed, scaled to this enemy's own rate.
            f32 speed = 0.0f;
            if (leader->getController() != 0 &&
                *ene->getRunSpeed() &&
                *leader->getRunSpeed()) {
                if (static_cast<cf::CtrlEnemy*>(leader->getController())->getMoveRate() &&
                    !leader->hasActorStatus(0x19) && leader->hasActorStatus(3)) {
                    speed = static_cast<cf::CtrlEnemy*>(leader->getController())->getMoveRate() *
                            (*leader->getRunSpeed() / *ene->getRunSpeed());
                    mLeaderRate = speed;
                    mFormationFlags |= 0x100;
                    mLeaderRateTimer = 120;
                } else if ((mFormationFlags & 0x100) != 0) {
                    speed = mLeaderRate;
                    if (--mLeaderRateTimer <= 0) {
                        mFormationFlags &= ~0x100;
                    }
                }
            }

            int faster = 0;
            if (speed > mOwnRate) {
                faster = 1;
            }
            if ((mFormationFlags & 0x20) != 0) {
                // Halted: wait until the leader moves or the timer runs out.
                int release = 0;
                mStallPos = *ene->getPosVector();
                mStallTimer--;
                if (faster != 0) {
                    release = 1;
                } else if ((mFormationFlags & 0x40) != 0) {
                    if (mStallTimer < 0) {
                        if (speed) {
                            release = 1;
                        } else {
                            mStallTimer = 60;
                            mFormationFlags &= ~0x40;
                        }
                    }
                } else if (speed) {
                    release = 1;
                } else if (mStallTimer < 0) {
                    release = 1;
                }
                if (release != 0) {
                    mStallTimer = 0;
                    mFormationFlags &= ~0x460;
                }
            } else {
                ml::CVec3 toGoal;
                toGoal.sub(goal, *ene->getPosVector());
                f32 distSq = toGoal.x * toGoal.x + toGoal.z * toGoal.z;
                f32 reach = ene->getColiRadius();
                if (reach < 1.0f) {
                    reach = 1.0f;
                }
                if (distSq > reach * reach) {
                    mStateFlags &= ~0x10000;
                    f32 pace = speed * *ene->getRunSpeed();
                    f32 nearDist;
                    f32 farDist;
                    if ((mFormationFlags & 0x400) != 0) {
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
                        speed = mOwnRate;
                        if (leaderActive && distSq > nearDist * nearDist) {
                            speed += 0.1f * (nw4r::math::FSqrt(distSq) - nearDist);
                            if (speed > 1.0f) {
                                speed = 1.0f;
                            }
                            mFormationFlags |= 0x400;
                        } else if (distSq > farDist * farDist) {
                            speed += 0.1f * (nw4r::math::FSqrt(distSq) - farDist);
                            if (speed > 1.0f) {
                                speed = 1.0f;
                            }
                            mFormationFlags |= 0x400;
                        } else {
                            mFormationFlags &= ~0x400;
                        }
                    } else if (leaderActive && distSq > nearDist * nearDist) {
                        speed *= 2.0f;
                        mFormationFlags |= 0x400;
                    } else if (distSq > farDist * farDist) {
                        speed *= 2.0f;
                        mFormationFlags |= 0x400;
                    } else {
                        mFormationFlags &= ~0x400;
                    }

                    if (faster != 0) {
                        mFollowRate = speed;
                        mFormationFlags &= ~0x18;
                    } else {
                        if ((mFormationFlags & 8) != 0) {
                            f32 restart = 1.0f + reach;
                            if (leaderActive && distSq >= restart * restart) {
                                mFollowRate = speed;
                                mFormationFlags &= ~0x418;
                            } else if (distSq >= 2.25f) {
                                if ((mFormationFlags & 0x10) != 0) {
                                    mRestTimer = ml::math::mtRand(120) + 60;
                                    mFormationFlags &= ~0x10;
                                    speed = 0.0f;
                                } else if (mRestTimer-- < 0) {
                                    mFormationFlags &= ~0x418;
                                } else {
                                    speed = 0.0f;
                                }
                            } else {
                                speed = 0.0f;
                            }
                        }
                        if (!speed) {
                            speed = mFollowRate + 0.02f * (speed - mFollowRate);
                            mFollowRate = speed;
                        } else {
                            mFollowRate = speed;
                        }
                    }

                    if ((mFormationFlags & 0x80) != 0) {
                        mTurnRate = 0.05f;
                        if (mTurnTimer-- <= 0) {
                            mFormationFlags &= ~0x80;
                        }
                    }

                    if (speed) {
                        ml::CVec3 dir;
                        ml::CVec3 savedVelocity(mVelocity);
                        if ((mMoveFlags & 0x8) != 0) {
                            aimMove(&dir, &goal, 0);
                        } else {
                            walkToGoalWithDetour(&dir, &goal, 1.7f * ene->getColiRadius());
                        }
                        mVelocity = savedVelocity;

                        if (mCtrl->mMoveObj->getColiRadius() >= 2.0f) {
                            // Large bodies turn on the spot before they walk back.
                            f32 headCos = nw4r::math::CosRad(ene->getRotY());
                            f32 headSin = nw4r::math::SinRad(ene->getRotY());
                            f32 facing = dir.x * headSin + dir.z * headCos;
                            if (facing <= 0.7071f) {
                                if (facing <= 0.0f) {
                                    speed = 0.0f;
                                    mVelocity = dir;
                                    faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
                                    mFormationFlags &= ~0x80;
                                } else if ((mFormationFlags & 0x80) == 0) {
                                    mFormationFlags |= 0x80;
                                    mTurnTimer = 30;
                                }
                            }
                        }
                        if (adopted != 0) {
                            mPosition = goal;
                            mFormationFlags |= 1;
                        }
                        if (speed) {
                            lerpVelocity(&dir);
                            setFacing(&dir, speed);
                            // Count the frames spent without leaving mStallPos.
                            ml::CVec3 moved;
                            moved.sub(mStallPos, *ene->getPosVector());
                            if (moved.lenSq() <= 1.0f) {
                                if (++mStallTimer >= 60) {
                                    mStallTimer = 60;
                                    mFormationFlags |= 0x60;
                                }
                            } else {
                                mStallTimer = 0;
                                mStallPos = *ene->getPosVector();
                            }
                            return;
                        }
                    }
                    mStallPos = *ene->getPosVector();
                    mStallTimer = 0;
                } else {
                    // Arrived: turn to the leader's heading.
                    mFollowRate = 0.0f;
                    mStallPos = *ene->getPosVector();
                    mStallTimer = 0;
                    if ((mFormationFlags & 8) == 0) {
                        mFormationFlags |= 0x18;
                    }
                    f32 eneCos = nw4r::math::CosRad(ene->getRotY());
                    f32 leaderCos = nw4r::math::CosRad(leader->getRotY());
                    f32 eneSin = nw4r::math::SinRad(ene->getRotY());
                    f32 leaderSin = nw4r::math::SinRad(leader->getRotY());
                    if (leaderSin * eneSin + leaderCos * eneCos <= sMoveAlignCosThreshold) {
                        faceAngle(leader->getRotY());
                        mVelocity = ml::CVec3(nw4r::math::SinRad(leader->getRotY()),
                                              0.0f,
                                              nw4r::math::CosRad(leader->getRotY()));
                    }
                }
            }
        } else if ((mMoveFlags & 0x8) != 0) {
            mTargetHeight = mHomePos.y;
        }
    }
    mCtrl->setMoveRate(0.0f);
}


f32* cf::CfObjectMove::getWalkSpeed() {
    return &this->mWalkSpeed;
}

void cf::CtrlMoveEne::rateStop(s32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 0.0f;
}

// The rates: walk speed or run speed, always or by chance (Run20 = run in 20 percent), and the
// frames to wait.
void cf::CtrlMoveEne::rateWalk(s32* out1, f32* out2) {
    *out1 = 0;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::rateWalkWait300(s32* out1, f32* out2) {
    *out1 = 0x12C;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::rateWalkWait600(s32* out1, f32* out2) {
    *out1 = 0x258;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::rateWalkWait900(s32* out1, f32* out2) {
    *out1 = 0x384;
    f32 result = getMoveRate();
    *out2 = result;
}

void cf::CtrlMoveEne::rateRun(s32* out1, f32* out2) {
    *out1 = 0;
    *out2 = 1.0f;
}

void cf::CtrlMoveEne::rateRunWait300(s32* a, f32* b) {
    *a = 0x12C;
    *b = 1.0f;
}

void cf::CtrlMoveEne::rateRunWait600(s32* a, f32* b) {
    *a = 0x258;
    *b = 1.0f;
}

void cf::CtrlMoveEne::rateRunWait900(s32* a, f32* b) {
    *a = 0x384;
    *b = 1.0f;
}

void cf::CtrlMoveEne::rateRun20(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0;
}

void cf::CtrlMoveEne::rateRun30Wait300(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x46) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x12C;
}

void cf::CtrlMoveEne::rateRun40Wait600(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x3C) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x258;
}

void cf::CtrlMoveEne::rateRun50Wait900(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x32) {
        *out2 = 1.0f;
    } else {
        f32 result = getMoveRate();
        *out2 = result;
    }
    *out1 = 0x384;
}

// Walks; in 20 percent of the cases waits shorter and plays an idle animation.
void cf::CtrlMoveEne::rateWalkPlayAnim20(s32* out1, f32* out2) {
    if (ml::math::mtRand(100) >= 0x50) {
        f32 div = *this->mCtrl->mMoveObj->getRunSpeed();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = this->mCtrl->mMoveObj;
            f32 denom = *sub->getRunSpeed();
            result = *sub->getWalkSpeed() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x3C;
        this->mStateFlags |= 0x80;
    } else {
        f32 div = *this->mCtrl->mMoveObj->getRunSpeed();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = this->mCtrl->mMoveObj;
            f32 denom = *sub->getRunSpeed();
            result = *sub->getWalkSpeed() / denom;
        } else {
            result = 0.0f;
        }
        *out2 = result;
        *out1 = 0x12C;
    }
}

// 10 percent idle animation, 30 percent run, else walk.
void cf::CtrlMoveEne::rateRun30PlayAnim10(s32* out1, f32* out2) {
    int r = ml::math::mtRand(100);
    if (r >= 0x5A) {
        f32 div = *this->mCtrl->mMoveObj->getRunSpeed();
        f32 result;
        if (div) {
            cf::CfObjectMove* sub = this->mCtrl->mMoveObj;
            f32 denom = *sub->getRunSpeed();
            result = *sub->getWalkSpeed() / denom;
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
            f32 div = *this->mCtrl->mMoveObj->getRunSpeed();
            f32 result;
            if (div) {
                cf::CfObjectMove* sub = this->mCtrl->mMoveObj;
                f32 denom = *sub->getRunSpeed();
                result = *sub->getWalkSpeed() / denom;
            } else {
                result = 0.0f;
            }
            *out2 = result;
        }
        *out1 = 0x12C;
    }
}

extern const f32 sMoveAlignCosThreshold = 0.923799991607666f;
