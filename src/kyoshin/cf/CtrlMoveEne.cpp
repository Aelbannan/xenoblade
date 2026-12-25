
#include "kyoshin/cf/CfObjectManagerApi.hpp"  // findPartyLeaderOf
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "monolib/coli/ColiShape.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <stddef.h>
#include "monolib/scn/CScn.hpp"

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Squared distances (40, 100 and 60 units) at which an enemy keeps chasing a
// party member; indexed by the pursuit range picked in UpdateBattleAI. (name-guess)
static const f32 sPartyRangeSq[3] = { 1600.0f, 10000.0f, 3600.0f };

// name-guess: makes 0 to 1 of the random number 0 to 200 in pickPointAround. Writable data.
static f32 sProbeRandScale = 0.005f;  // name-guess

inline void cf::CtrlMoveEne::startMoveAnim(CfObjectMove* obj) {
    if (obj->mTarget[0] != nullptr && obj->mModel != nullptr && !obj->mModel->mFlags.test(SCN_MODEL_CULLED)) {
        obj->startAct(cf::ACTION_TURN, 0, -1, 1);
        obj->clearObjFlags(cf::ACTOR_WANTS_TURN);
        mStateFlags |= STATE_HOLD;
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
    mMoveHook = nullptr;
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

// name-guess: movement states. Dead-stripped from retail, only inlined. Evidence: the constants of their member
// pointers stand here in .data.
void cf::CtrlMoveEne::startMoveHeading() {
    this->clearMoveFlags();
    mMoveHook = &cf::CtrlMoveEne::UpdateMoveHeading;
    mHeading = mCtrl->mMoveObj->getRotY();
    mMoveFlags |= MOVE_AT_PLACE;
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
    if (mCtrl->mMoveObj->getActSpeed() != 0.0f) {
        syncPosition();
        TickMoveControl();
        if (mMoveHook != nullptr) {
            if (updateReturn() != 0) {
                (this->*mMoveHook)();
            }
        }
    }
}

inline int cf::CtrlMoveEne::isDisabled() {
    CfObjectEne* obj = static_cast<CfObjectEne*>(mCtrl->mMoveObj);
    int disabled = 0;
    if (obj->isStatusActive(cf::BATTLE_STATUS_BIND) != 0 || obj->isStatusActive(cf::BATTLE_STATUS_ACT_FAIL) != 0 ||
        obj->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL) != 0) {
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
    if ((anim->getMoveFlags() & cf::CActParamAnimGame::MOVE_FATAL) != 0 &&
        (anim->getMoveFlags() & cf::CActParamAnimGame::MOVE_FALLING) != 0) {
        obj->addHp(-obj->getHp());
        return 1;
    }
    if ((anim->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING_DEEP) != 0) {
        mFallFrames = 0.0f;
        mStateFlags |= STATE_FELL;
        if (anim->getFallDamage() >= 100) {
            obj->addHp(-obj->getHp());
        }
        return 1;
    }
    u32 falling = anim->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING;
    return falling != 0;
}

// Nonzero when the enemy stays in battle; otherwise its home point is reset.
inline int cf::CtrlMoveEne::checkHoldBattle(CfObjectEne* obj, CActParamAnimGame* anim) {
    if ((mMoveFlags & MOVE_SWIMS) != 0) {
        if (anim->mWaterDepth > 0.0f) {
            return 1;
        }
        mReturnPos = mHomePos;
        mReturnPos.y = obj->getPosVector()->y;
    } else if ((mMoveFlags & MOVE_FLIES) != 0) {
        return 1;
    } else if ((anim->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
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
    mStateFlags &= ~STATE_ENDED_BY_BATTLE;
    if ((mStateFlags & STATE_RETURNING) == 0) {
        if ((mStateFlags & STATE_IN_BATTLE) == 0) {
            // First battle frame: face the way the owner is heading.
            mVelocity.set(nw4r::math::SinRad(mCtrl->mMoveObj->getRotY()), 0.0f,
                          nw4r::math::CosRad(mCtrl->mMoveObj->getRotY()));
        }
        mStateFlags |= STATE_IN_BATTLE;
        if (++mBattleFrames > 300) {
            mBattleFrames = 300;
        }

        cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
        cf::CActParamAnimGame* anim = obj->mTarget[0];
        if (obj->isDead() != 0 && obj->getHp() <= 0.0f) {
            if (anim != nullptr && (mMoveFlags & MOVE_FLIES) != 0) {
                mStateFlags &= ~STATE_ON_PART;
                anim->setSnapFlags(0, 1, 0.0f);
                obj->setGravityOff(0);
            }
            return;
        }

        int forced = 0;
        if (anim != nullptr) {
            int acting = obj->hasActorStatus(cf::ACTOR_STATE_ARTS) || obj->hasActorStatus(cf::ACTOR_STATE_ATTACK);
            updateAnimFlags(obj, 1, acting);

            if ((mMoveFlags & (MOVE_FLIES | MOVE_LEANS | MOVE_LEANS_ALONG_HEADING)) != 0) {
                if ((mMoveFlags & MOVE_FLIES) != 0) {
                    mStateFlags &= ~STATE_ON_PART;
                    if (obj->hasActorStatus(cf::ACTOR_STATE_DEFEATED)) {
                        anim->setSnapFlags(0, 1, 0.0f);
                        obj->setGravityOff(0);
                    } else if ((mStateFlags & STATE_FLYER_GROUNDED) != 0) {
                        anim->setSnapFlags(0, 1, 0.0f);
                        obj->setGravityOff(0);
                    } else {
                        // Pick the height to fly at from the target and the ground below.
                        obj->setGravityOff(1);
                        cf::CfObjectActor* target = getObjectActor(findObjectById(obj->getTargetId()));
                        if (target != nullptr) {
                            f32 height = 1.5f + target->getPosVector()->y;
                            int keepHeight = 0;
                            if ((static_cast<cf::CtrlAct*>(mCtrl)->mStateFlags & cf::CtrlAct::STATE_CLEAR_LINE) == 0) {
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
                                if (targetAnim != nullptr) {
                                    if ((targetAnim->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) != 0) {
                                        height = 3.0f + target->getPosVector()->y;
                                    } else if (!targetAnim->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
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
                if ((mMoveFlags & MOVE_LEANS) != 0) {
                    anim->mFlags.set(CActParamAnim::ANIM_LEAN);
                } else if ((mMoveFlags & MOVE_LEANS_ALONG_HEADING) != 0) {
                    anim->mFlags.set(CActParamAnim::ANIM_LEAN_ALONG_HEADING);
                }
            }
            if ((mMoveFlags & MOVE_SWIMS) != 0) {
                anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_NO_DRIFT;
            }

            f32 frameStep = obj->getFrameStep();
            int inAttack = 0;
            if (acting != 0) {
                obj->mColi.mFlags |= COLI_NODE_IGNORE_NO_MOVE;
                cf::CAttackParam* attack = obj->getSelectedMove()->mArts;
                if (attack != nullptr) {
                    int kind = attack->mAtkType;
                    inAttack = 1;
                    if (kind != 1 && kind != 2) {
                        inAttack = 0;
                    }
                }
            } else {
                obj->mColi.mFlags &= ~COLI_NODE_IGNORE_NO_MOVE;
            }

            // Ease the speed scale; a stuck enemy gets its full target speed for a while.
            if ((mStateFlags & STATE_STUCK) != 0) {
                f32 scale;
                if ((anim->mMoveFlags & cf::CActParamAnimGame::MOVE_PUSHED) != 0) {
                    mStationaryFrames = 0.0f;
                    scale = 0.7f;
                } else {
                    mStationaryFrames += frameStep;
                    if (mStationaryFrames >= 90.0f) {
                        if (mStationaryFrames >= 150.0f) {
                            mStateFlags &= ~STATE_STUCK;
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
                } else if ((anim->mMoveFlags & cf::CActParamAnimGame::MOVE_PUSHED) != 0) {
                    if (checkStationary(frameStep) != 0) {
                        mStateFlags |= STATE_STUCK;
                    }
                } else {
                    mStationaryFrames -= frameStep;
                    if (mStationaryFrames < 0.0f) {
                        mStationaryFrames = 0.0f;
                    }
                }
            }
            mTurnRate = 0.1f;

            if ((mMoveFlags & MOVE_NEVER_RETURNS) != 0) {
                mStateFlags &= ~STATE_LEAVE_BATTLE;
                return;
            }
            if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
                return;
            }
            if (cf::CBattleManager::getInstance()->mChain.isActive() != 0) {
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
            if ((mStateFlags & STATE_LEAVE_BATTLE) != 0) {
                mStateFlags &= ~STATE_LEAVE_BATTLE;
                chasing = 0;
                forced = 1;
            } else {
                if ((anim->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) != 0 &&
                    (obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_DAMAGE_FLOOR_SAFE) == 0) {
                    return;
                }
                if ((mStateFlags & STATE_IN_GROUP) != 0) {
                    // Follow the party leader out of battle.
                    cf::CfPartyInfo* party = findPartyInfo(obj->mPopSerial);
                    if (party != nullptr) {
                        cf::CfObjectActor* leader = party->getLeader();
                        if (leader != nullptr && leader->mTarget[0] != nullptr) {
                            cf::CtrlEnemy* leaderCtrl =
                                static_cast<cf::CtrlEnemy*>(leader->getController());
                            if (leaderCtrl != nullptr) {
                                if ((leaderCtrl->mMove.mStateFlags & STATE_IN_BATTLE) != 0) {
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
                if ((mStateFlags & STATE_FELL) != 0) {
                    mFallFrames += battleStep;
                    if (mFallFrames >= 90.0f && mFallFrames <= 900.0f) {
                        mFallFrames = 0.0f;
                        mStateFlags &= ~STATE_FELL;
                    }
                    return;
                }
            }

            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != nullptr && player->mTarget[0] != nullptr &&
                (player->mTarget[0]->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) != 0) {
                chasing = 0;
            }
            if ((mMoveFlags & MOVE_SWIMS) != 0) {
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
            if ((getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_ARTS) != 0) {
                chasing = 0;
            }

            if (chasing != 0) {
                // Give up once the home point and every player are out of range.
                ml::CVec3 diff;
                diff.sub(mReturnPos, *obj->getPosVector());
                f32 limitSq;
                int range;
                if ((mStateFlags & STATE_STAYS_NEAR) != 0) {
                    if ((mStateFlags & STATE_CALLED) != 0) {
                        limitSq = 10000.0f;
                        range = 1;
                    } else {
                        limitSq = 2500.0f;
                        range = 0;
                    }
                } else if ((mStateFlags & STATE_CALLED) != 0) {
                    limitSq = 57600.0f;
                    range = 1;
                } else {
                    range = 0;
                    limitSq = mAvoidDistSq;
                }
                if ((mMoveFlags & MOVE_ANY_DISTANCE) != 0 || diff.lenSq() < limitSq) {
                    int inRange = 0;
                    if (range != 1) {
                        if ((mMoveFlags & MOVE_AVOID_FC) != 0) {
                            range = 2;
                        }
                        f32 rangeSq = sPartyRangeSq[range];
                        if ((mMoveFlags & MOVE_AVOID_FB) != 0) {
                            rangeSq = mAvoidDistSq;
                        }
                        for (int i = 0; i < 3; i++) {
                            cf::CfObjectActor* member =
                                static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                            if (member != nullptr && member->getHp() > 0.0f) {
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
                            if (member != nullptr && member->getHp() > 0.0f) {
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
        u32 grouped = mStateFlags & STATE_IN_GROUP;
        int spread = !grouped;
        if (forced == 0 && grouped != 0) {
            spread = 1;
        }
        if (spread != 0) {
            cf::CfPartyInfo* party = findPartyInfo(obj->mPopSerial);
            if (party != nullptr) {
                for (int i = 0; i < party->mMemberCount; i++) {
                    cf::CfObjectActor* member = party->getMember(i);
                    if (member != nullptr) {
                        cf::CtrlEnemy* memberCtrl =
                            static_cast<cf::CtrlEnemy*>(member->getController());
                        if (memberCtrl != nullptr && (memberCtrl->mMove.mStateFlags & STATE_IN_BATTLE) != 0) {
                            memberCtrl->mMove.mStateFlags |= STATE_LEAVE_BATTLE;
                        }
                    }
                }
            }
        }
        startReturn(obj, 1);
        if (anim != nullptr && (obj->hasActorStatus(cf::ACTOR_STATE_CAST) || obj->hasActorStatus(cf::ACTOR_STATE_ARTS) ||
            obj->hasActorStatus(cf::ACTOR_STATE_ATTACK))) {
            obj->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        }
        cf::CBattleManager::getInstance()->unregisterBattleActor(obj);
    } else if ((mStateFlags & STATE_RESET_AT_HOME) != 0) {
        mStateFlags &= ~STATE_RESET_AT_HOME;
        cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
        if (obj->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) == 0) {
            obj->mActorFlags &= ~cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE;
            mStateFlags &= ~STATE_RETURNING;
        }
    }
}


cf::CActorMove* cf::CActorParam::getSelectedMove() { return &this->mSelectedMove; }

void cf::CtrlMoveEne::updateBattleMove() {
    syncPosition();
    u32 flags = mStateFlags & ~STATE_ENDED_BY_BATTLE;
    mStateFlags = flags;
    if ((flags & STATE_RETURNING) != 0) return;
    if ((flags & STATE_IN_BATTLE) == 0) {
        // Not in battle before: the course is where the enemy looks.
        f32 cz = nw4r::math::CosRad(mCtrl->mMoveObj->getRotY());
        mVelocity.x = nw4r::math::SinRad(mCtrl->mMoveObj->getRotY());
        mVelocity.y = 0.0f;
        mVelocity.z = cz;
    }
    u32 stateFlags = mStateFlags | STATE_IN_BATTLE;
    mBattleFrames = mBattleFrames + 1;
    mStateFlags = stateFlags;
    if (mBattleFrames > 300) {
        mBattleFrames = 300;
    }
    cf::CActParamAnimGame* target;
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
    target = obj->mTarget[0];
    if (obj->isDead() != 0 && obj->getHp() <= 0.0f) {
        if (target == nullptr) return;
        if ((mMoveFlags & MOVE_FLIES) == 0) return;
        mStateFlags &= ~STATE_ON_PART;
        target->setSnapFlags(0, 1, 0.0f);
        obj->setGravityOff(0);
        return;
    }
    if (target == nullptr) return;
    updateAnimFlags(obj, 1, 0);
    if ((mMoveFlags & (MOVE_FLIES | MOVE_LEANS | MOVE_LEANS_ALONG_HEADING)) != 0) {
        if ((mMoveFlags & MOVE_FLIES) != 0) {
            // Defeated, down or getting up brings a flyer to the ground.
            mStateFlags &= ~STATE_ON_PART;
            if (obj->hasActorStatus(cf::ACTOR_STATE_DEFEATED) != 0) {
                target->setSnapFlags(0, 1, 0.0f);
                obj->setGravityOff(0);
            } else {
                if (obj->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN) != 0 ||
                    obj->hasActorStatus(cf::ACTOR_STATE_GET_UP) != 0) {
                    target->setSnapFlags(0, 1, 0.0f);
                    obj->setGravityOff(0);
                }
            }
        }
        if ((mMoveFlags & MOVE_LEANS) != 0) {
            target->mFlags.set(CActParamAnim::ANIM_LEAN);
        } else if ((mMoveFlags & MOVE_LEANS_ALONG_HEADING) != 0) {
            target->mFlags.set(CActParamAnim::ANIM_LEAN_ALONG_HEADING);
        }
    }
    u32 moveFlags = target->mMoveFlags;
    if ((moveFlags & cf::CActParamAnimGame::MOVE_FATAL) != 0 &&
        (moveFlags & cf::CActParamAnimGame::MOVE_FALLING) != 0) {
        // Fell to its death.
        obj->addHp(-obj->getHp());
    } else if ((moveFlags & cf::CActParamAnimGame::MOVE_FALLING_DEEP) != 0) {
        mFallFrames = 0.0f;
        mStateFlags |= STATE_FELL;
        if (target->mFallDamage >= 100) {
            obj->addHp(-obj->getHp());
        }
    }
    obj->mColi.mFlags &= ~COLI_NODE_IGNORE_NO_MOVE;
    mTurnRate = 0.10000000149011612f;
}

void cf::CtrlMoveEne::releaseMoveNode() { this->releaseWalkNode(); }

// Has the enemy run to its call point to call others against `targetId`. Returns nonzero when it
// has no call point.
int cf::CtrlMoveEne::tryStartCall(int targetId) {
    if (mStateFlags & STATE_HAS_CALL_POINT) {
        mStateFlags = mStateFlags | STATE_CALLING;
        mCallTargetId = targetId;
        return 0;
    }
    return 1;
}

void cf::CtrlMoveEne::requestLeaveBattle() {
    if (mStateFlags & STATE_IN_BATTLE) {
        mStateFlags |= STATE_LEAVE_BATTLE;
    }
}

// Nonzero, once, when the enemy was called and the target it was called to exists.
int cf::CtrlMoveEne::takeCalledTarget() {
    if (mStateFlags & STATE_CALL_WAITING) {
        mStateFlags = mStateFlags & ~STATE_CALL_WAITING;
        if (findObjectById(mCallTargetId) != nullptr) {
            return 1;
        }
    }
    return 0;
}

// Picks a random point between `distMin` and `distRange` from `center`, or straight ahead when
// `arg` is set, and makes it the goal. Points too near to the enemy are rejected, and so are
// points a walking or swimming enemy can't stand on. `out` gets the direction to it.

int cf::CtrlMoveEne::pickPointAround(ml::CVec3* out,
                                       const ml::CVec3* center, f32 distRange,
                                       f32 distMin, int isAhead) {
    cf::CfObjectMove* sub =
        mCtrl->mMoveObj;
    // Random distance.
    f32 dist = distMin + distRange * (sProbeRandScale * (f32)ml::math::mtRand(201));
    // Own heading, or a random one.
    f32 ang;
    if (isAhead != 0) {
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
        if ((mMoveFlags & MOVE_FLIES) != 0) {
            // A flyer needs no ground.
            mPosition = pos;
            mStateFlags |= STATE_HAS_GOAL;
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
                if ((mMoveFlags & MOVE_SWIMS) != 0) {
                    if (sub->mTarget[0] != nullptr) {
                        lim = sub->mTarget[0]->getSwimDepth() * 0.5f;
                    }
                    if (span <= lim) {
                        return 0;
                    }
                } else {
                    if (sub->mTarget[0] != nullptr) {
                        lim = sub->mTarget[0]->getSwimDepth() * 1.5f;
                    }
                    if (span > lim) {
                        return 0;
                    }
                }
            } else if ((mMoveFlags & MOVE_SWIMS) != 0) {
                return 0;
            }
            if (any) {
                pos.y = lo;
                if (queryWalkPair(&pos) != 0 && updateMove(out, &pos, 0, 0) != 0) {
                    mPosition = pos;
                    mStateFlags |= STATE_HAS_GOAL;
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
    cf::CActParamAnimGame* targetActor;
    int level = (int)(2.0f * obj->getColiRadius());
    if (level > 19) {
        level = 19;
    }
    targetActor = obj->mTarget[0];
    int mode = 10;
    int canMove = 1;
    int locked = 0;
    int keepFlag = (keep == 0);
    if ((mStateFlags & STATE_SIZE_READ) == 0) {
        mStateFlags |= STATE_SIZE_READ;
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
        if ((mMoveFlags & MOVE_LEAVES_EARLY) != 0) {
            mStateFlags |= STATE_STAYS_NEAR;
        }
        if ((mStateFlags & STATE_PUT_IN_FORMATION) != 0) {
            int done = 1;
            cf::CfPartyInfo* party = findPartyInfo(obj->mPopSerial);
            if (party != nullptr) {
                cf::CfObjectActor* player = party->getLeader();
                if (player != nullptr) {
                    if (player->mTarget[0] != nullptr && targetActor != nullptr) {
                        int esc = obj->mFormation;
                        if (esc == 0) esc = 1;
                        f32 spawnDist = party->mFormationRange;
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
                        info.mSettle = 0;
                        info.place(&target);
                        mFormationFlags &= ~FORMATION_PUT_ON_PLACE;
                        obj->setPos(&target);
                    } else {
                        done = 0;
                    }
                }
            }
            if (done != 0) {
                mStateFlags &= ~STATE_PUT_IN_FORMATION;
            }
        }
        if ((mMoveFlags & MOVE_FLIES) != 0) {
            if (obj->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN) || obj->hasActorStatus(cf::ACTOR_STATE_GET_UP)) {
                mStateFlags |= STATE_FLYER_GROUNDED;
                canMove = 1;
            } else {
                canMove = 0;
            }
        } else if ((targetActor->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) != 0) {
            canMove = 0;
        } else {
            if (obj->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK)) {
                mStateFlags &= ~STATE_AT_EDGE;
                mode = 1;
                canMove = 0;
                locked = 1;
            }
        }
        if ((mMoveFlags & (MOVE_FLIES | MOVE_SWIMS)) == 0 && canMove != 0 &&
            mCtrl->mMoveRate >= 0.1f) {
            if ((mStateFlags & STATE_AT_EDGE) != 0) {
                if (--mEdgeHoldTimer <= 0) {
                    mEdgeHoldTimer = 0;
                    mStateFlags &= ~STATE_AT_EDGE;
                }
                if ((targetActor->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING) == 0) {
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
                if ((mMoveFlags & MOVE_AVOIDS_STEPS) != 0 && fall == 0) {
                    f32 ground = ScnColi_GetHitPos(0)->y;
                    if (obj->getPosVector()->y - ground >= 1.1f) {
                        fall = 1;
                    }
                }
                if (fall != 0) {
                    if ((targetActor->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING) == 0) {
                        mStateFlags |= STATE_AT_EDGE;
                        mEdgeHoldTimer = 15;
                        keepFlag = 0;
                    }
                    mCtrl->setMoveRate(0.0f);
                } else if ((mMoveFlags & MOVE_AVOID_FC) != 0 &&
                           ScnColi_GetHitNormal(0)->y < 0.89f) {
                    mCtrl->setMoveRate(0.0f);
                }
            }
        }
    } else if ((mMoveFlags & MOVE_FLIES) != 0 ||
        (targetActor->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) != 0) {
        canMove = 0;
    }
    if (canMove != 0) {
        targetActor->mMoveFlags |= cf::CActParamAnimGame::MOVE_HOLD_AT_EDGE;
    } else {
        targetActor->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_HOLD_AT_EDGE;
    }
    if (keepFlag != 0) {
        targetActor->mMoveFlags |= cf::CActParamAnimGame::MOVE_EDGE_GRACE;
    } else {
        targetActor->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_EDGE_GRACE;
    }
    targetActor->mOffGroundFramesMax = mode;
    if (locked != 0) {
        targetActor->mFlags.set(CActParamAnim::ANIM_FINE_STEPS);
    } else {
        targetActor->mFlags.reset(CActParamAnim::ANIM_FINE_STEPS);
    }
    targetActor->mCollisionRadius = mSpeedScaleSmoothed;
    targetActor->mCollisionHeight = 2.0f * mSpeedScaleSmoothed;
    if ((mStateFlags & STATE_FIXED) != 0) {
        obj->mColi.mLevel = 0x10E;
    } else if ((mStateFlags & STATE_IN_GROUP) != 0 &&
        (targetActor->mMoveFlags & cf::CActParamAnimGame::MOVE_HELD_AT_EDGE) == 0) {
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
    if ((mStateFlags & STATE_IN_BATTLE) != 0 &&
        (mStateFlags & STATE_RETURNING) == 0 &&
        mBattleFrames >= 90 && (mMoveFlags & MOVE_NEVER_RETURNS) == 0) {
        startReturn(obj, 0);
    }
    u32 newFlags = mStateFlags & ~(STATE_LEAVE_BATTLE | STATE_IN_BATTLE | STATE_MOVING | STATE_FELL) & ~STATE_AT_EDGE;
    mStateFlags = newFlags;
    mBattleFrames = 0;
    mPlayersAwayFrames = 0;
    if (obj->mTarget[0] != nullptr) {
        cf::CActParamAnimGame* target = obj->mTarget[0];
        updateAnimFlags(obj, 0, (newFlags >> 12) & 1u);
        if ((mMoveFlags & (MOVE_FLIES | MOVE_LEANS | MOVE_LEANS_ALONG_HEADING)) != 0) {
            if ((mMoveFlags & MOVE_FLIES) != 0) {
                if ((mStateFlags & STATE_ON_PART) == 0) {
                    target->setSnapFlags(1, 1, mTargetHeight);
                    this->setNodeSpeed(20.0f);
                } else {
                    target->setSnapFlags(0, 1, 0.0f);
                }
            }
            if ((mMoveFlags & MOVE_LEANS) != 0) {
                target->mFlags.set(CActParamAnim::ANIM_LEAN);
            } else if ((mMoveFlags & MOVE_LEANS_ALONG_HEADING) != 0) {
                target->mFlags.set(CActParamAnim::ANIM_LEAN_ALONG_HEADING);
            }
        }
        if ((mMoveFlags & MOVE_SWIMS) != 0) {
            target->mMoveFlags |= cf::CActParamAnimGame::MOVE_NO_DRIFT;
        }
    }
}

// Direction to the goal mPosition, or to mDetourPos while on a detour. When something is in the
// way it looks for a detour to the sides. Returns 1 when it turned to a new detour.
int cf::CtrlMoveEne::walkWithDetour(ml::CVec3* out, f32 dist) {
    ml::CVec3* target = &mPosition;
    cf::CfObjectMove* sub = mCtrl->mMoveObj;
    if ((mStateFlags & STATE_ON_DETOUR) != 0) {
        f32 dx = mDetourPos.x - sub->getPosVector()->x;
        f32 dz = mDetourPos.z - sub->getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            mStateFlags &= ~STATE_ON_DETOUR;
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
    if ((mStateFlags & STATE_SEEKS_DETOUR) != 0) {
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
                mStateFlags = (mStateFlags | STATE_ON_DETOUR) & ~STATE_SEEKS_DETOUR;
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
        if ((mStateFlags & STATE_CHECKS_STUCK) != 0) {
            // Stuck: sweep straight down from just above the position.
            if (sColiManager->isPointInside(&sub->mColi,
                                             mPosition + ml::CVec3(0.0f, 0.5f, 0.0f), 2, 1) != 0) {
                mWalkFrames = 600;
            }
            mStateFlags &= ~STATE_CHECKS_STUCK;
            mDetourTimer = 15;
        } else {
            // Probe straight ahead along the move direction.
            ml::CVec3 base(sub->getPosVector()->x,
                           0.5f + sub->getPosVector()->y,
                           sub->getPosVector()->z);
            if (sColiManager->hitSegment(&sub->mColi, base, base + *out * dist, 2, 1, &sEneColiProbeBuffer) != 0) {
                mStateFlags |= STATE_SEEKS_DETOUR;
                mDetourTimer = 9;
            } else {
                mDetourTimer = 15;
            }
            if (mWalkFrames >= 100) {
                mStateFlags |= STATE_CHECKS_STUCK;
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
        mStateFlags &= ~STATE_DETOUR_ALL;
    }
    return 0;
}

// Direction to `src`, by way of a detour when something is in the way.
void cf::CtrlMoveEne::walkToGoalWithDetour(ml::CVec3* out, const ml::CVec3* src, f32 dist) {
    cf::CfObjectMove* sub = mCtrl->mMoveObj;
    if ((mStateFlags & STATE_ON_DETOUR) != 0) {
        // On a detour: stay on it until it is reached, blocked or timed out.
        f32 dx = mDetourPos.x - sub->getPosVector()->x;
        f32 dz = mDetourPos.z - sub->getPosVector()->z;
        if (dx * dx + dz * dz <= 1.0f) {
            mStateFlags &= ~STATE_DETOUR_ALL;
            mDetourTimer = 60;
        } else {
            if (updateMove(out, &mDetourPos, 0, 0) != 0) {
                if (mDetourTimer-- == 0) {
                    mStateFlags &= ~STATE_DETOUR_ALL;
                    mDetourTimer = 60;
                }
            } else {
                mStateFlags &= ~STATE_DETOUR_ALL;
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
    if ((mStateFlags & STATE_SEEKS_DETOUR) != 0) {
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
                mStateFlags = (mStateFlags | STATE_ON_DETOUR) & ~STATE_SEEKS_DETOUR;
                mDetourTimer = 150;
                return;
            }
        }
        if (++mDetourTimer >= 3) {
            mStateFlags &= ~STATE_DETOUR_ALL;
            mDetourTimer = 60;
        }
    } else if (mDetourTimer-- == 0) {
        // Probe straight ahead along the move direction.
        ml::CVec3 base(sub->getPosVector()->x,
                       0.5f + sub->getPosVector()->y,
                       sub->getPosVector()->z);
        if (sColiManager->hitSegment(&sub->mColi, base, base + *out * dist, 2, 1, &sEneColiProbeBuffer) != 0) {
            mStateFlags |= STATE_SEEKS_DETOUR;
            mDetourTimer = 0;
        } else {
            mDetourTimer = 30;
        }
    }
}

// Sends the enemy home (updateReturn).
void cf::CtrlMoveEne::startReturn(cf::CfObjectEne* obj, int flag) {
    mGiveUpTimer = 0.0f;
    mStateFlags = (mStateFlags | STATE_RETURNING) & ~(STATE_CALLED | STATE_STAYS_NEAR | STATE_CALL_WAITING |
        STATE_STUCK | STATE_LEAVE_BATTLE | STATE_FELL);
    mFallFrames = 0.0f;
    mStationaryFrames = 0.0f;
    mStuckFrames = 0;
    mPlayersAwayFrames = 0;
    mApproachHeightTimer = 0;
    mLeaderLeftFrames = 0;
    this->clearNodeFlags();
    if (flag != 0) {
        obj->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
    } else {
        mStateFlags |= STATE_RESET_AT_HOME;
    }
    obj->mActorFlags |= cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE;
    obj->mColi.mFlags &= ~COLI_NODE_IGNORE_NO_MOVE;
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
    mStateFlags |= STATE_AT_HOME;
    clearHate(obj);
    obj->setTargetId(0);
    if (obj->isDead() == 0) {
        obj->setActorStatus(cf::ACTOR_STATE_IDLE);
    }
    mGiveUpTimer = 0.0f;
    if ((mMoveFlags & MOVE_FLIES) != 0 && mPartsMode != 0) {
        cf::CActParamAnimGame* anim = obj->mTarget[0];
        if (anim != nullptr) {
            anim->setSnapFlags(0, 1, 0.0f);
            anim->setAnimVelocity(&ml::CVec3::zero);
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
    if ((mStateFlags & STATE_PLAYS_ACTION) != 0 && anim != nullptr) {
        if (anim->getCurrentActionId() != 0x66) {
            mStateFlags &= ~STATE_PLAYS_ACTION;
        } else {
            keepMoving = 0;
        }
    }
    if ((mStateFlags & STATE_RETURNING) != 0) {
        if ((mStateFlags & STATE_AT_HOME) != 0) {
            // Back at the goal: hold there for 150 frames, then drop the return state.
            mCtrl->setMoveRate(0.0f);
            if (anim != nullptr && (mMoveFlags & MOVE_FLIES) != 0) {
                if (mPartsMode != 0) {
                    anim->setSnapFlags(0, 1, 0.0f);
                    anim->setAnimVelocity(&ml::CVec3::zero);
                    obj->setGravityOff(1);
                    obj->setPos(&mReturnPos);
                } else {
                    anim->setSnapFlags(1, 0, mReturnPos.y);
                }
            }
            CScn* scene = gmScene;
            mGiveUpTimer += scene->getFrameDelta() * obj->getActSpeed();
            if (mGiveUpTimer >= 150.0f) {
                mStateFlags &= ~(STATE_STAYS_NEAR | STATE_RETURNING | STATE_RESET_AT_HOME | STATE_STUCK |
                    STATE_AT_HOME);
                obj->mActorFlags &= ~cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE;
                clearHate(obj);
                obj->setTargetId(0);
                if (obj->isDead() == 0) {
                    obj->setActorStatus(cf::ACTOR_STATE_IDLE);
                }
                mGiveUpTimer = 0.0f;
                clearNodeFlags();
                mStationaryFrames = 0.0f;
                mStuckFrames = 0;
                CfPopManager::resetPointOf(obj);
                mCtrl->setMoveRate(0.0f);
            }
        } else {
            mGiveUpTimer = 0.0f;
            if (anim != nullptr) {
                mSpeedScaleSmoothed += 0.1f * (0.7f - mSpeedScaleSmoothed);
                mStateFlags &= ~STATE_CALLING;
                obj->mColi.mLevel = 249;
                obj->mActorFlags |= cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE;
                ml::CVec3 dir(0.0f, 0.0f, 0.0f);
                if (mStuckFrames++ >= 300 || (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_FALLING) != 0) {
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
                    } else if ((mMoveFlags & MOVE_FLIES) != 0) {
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
            obj->setTargetId(0);
        }
        keepMoving = 0;
    } else {
        // Not returning: remember the position and ease the speed scale.
        mReturnPos = *obj->getPosVector();
        mSpeedScaleSmoothed += 0.1f * (mSpeedScaleTarget - mSpeedScaleSmoothed);
    }
    // Play the entry's waiting animation once, after a random delay.
    if ((mStateFlags & STATE_IDLE_WANTED) != 0) {
        if ((mStateFlags & STATE_IDLE_DELAYED) != 0) {
            if (--mAnimDelayTimer <= 0) {
                mStateFlags &= ~(STATE_IDLE_WANTED | STATE_IDLE_DELAYED);
                if (anim != nullptr) {
                    anim->startAnimSlot(1, 0, 2, 0);
                }
            }
        } else {
            mStateFlags |= STATE_IDLE_DELAYED;
            mAnimDelayTimer = (ml::math::mtRand(60) + 30) * 30;
            if (anim != nullptr) {
                anim->startAnimSlot(1, 0, 0, 0);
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
            mRateFlags |= WANDER_STARTED;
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
    startMoveList();
    BdatValue value = ene->getEneBdatColumn("routeID");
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
            if ((flags & cf::CfMoveSubEntry::POINT_CALL) != 0) {
                // The call point.
                value = ene->getEneBdatByIndex("posX", i);
                mGoalPos.x = (f32)value.s;
                value = ene->getEneBdatByIndex("posY", i);
                mGoalPos.y = (f32)value.s;
                value = ene->getEneBdatByIndex("posZ", i);
                mGoalPos.z = (f32)value.s;
                mStateFlags |= STATE_HAS_CALL_POINT;
                mListFlags |= LIST_HAS_CALL_POINT;
                if ((flags & cf::CfMoveSubEntry::POINT_ACTION) != 0) {
                    mListFlags |= LIST_CALL_ACTION;
                }
                if ((flags & cf::CfMoveSubEntry::POINT_IDLE) != 0) {
                    mListFlags |= LIST_CALL_IDLE;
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
                    entry->mFlags |= cf::CfMoveSubEntry::POINT_WEAVE;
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
    return findPartyLeaderOf(enemy) == nullptr;
}

// Picks the movement state: group members keep their formation, the others follow the
// "pop_type" column (1 wander, 4 route). Then reads height, home range and spawn flags.
void cf::CtrlMoveEne::initMove() {
    cf::CfObject* sub = this->mCtrl->getMove();
    cf::CfObjectEne* obj = static_cast<cf::CfObjectEne*>(sub);
    int active;
    if ((obj->CfObject::mKindFlags & cf::CfObject::KIND_PARTY_LEADER) != 0) {
        active = 1;
    } else {
        active = hasNoParty(obj);
    }
    this->mStateFlags = 0;
    this->mMoveMode = 0;
    if ((obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_FIXED) != 0) {
        this->mStateFlags |= STATE_FIXED;
    }
    if (obj->getEneBdatColumn("snap").b == 0) {
        this->mMoveFlags |= MOVE_NO_SNAP;
    }
    if (active != 0) {
        if ((this->mStateFlags & STATE_FIXED) != 0) {
            this->startMoveHeading();
            this->mMoveFlags &= ~MOVE_AT_PLACE;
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
        cf::CfPartyInfo* party = findPartyInfo(obj->mPopSerial);
        if (party != nullptr) {
            cf::CfObjectActor* player = party->getLeader();
            if (player != nullptr) {
                {
                    f32 h = player->getRotY();
                    obj->setRotY(h);
                }
                int esc = obj->mFormation;
                if (esc == 0) esc = 1;
                f32 spawnDist = party->mFormationRange;
                u32 seedOrCount = obj->mGroupSlot;
                if (esc == 1) {
                    seedOrCount = this->mSpotSeed;
                } else {
                    spawnDist += obj->mColi.mBodySize.x;
                }
                ml::CVec3 playerPos = *player->getPosVector();
                f32 playerHead = player->getRotY();
                f32 sum = obj->mColi.mBodySize.x + player->mColi.mBodySize.x;
                cf::CfSpawnPose info(playerPos, playerHead, esc, seedOrCount, spawnDist, sum);
                if ((this->mMoveFlags & MOVE_NO_SNAP) != 0) info.mSettle = 0;
                int r = info.place(&this->mPosition);
                if ((obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) != 0) {
                    this->mFormationFlags |= FORMATION_PUT_ON_PLACE;
                    this->mPosition.y = obj->getPosVector()->y;
                    obj->setPos(&this->mPosition);
                } else if (r != 0) {
                    this->mFormationFlags |= FORMATION_PUT_ON_PLACE;
                    obj->setPos(&this->mPosition);
                }
                if ((this->mMoveFlags & MOVE_NO_SNAP) != 0) this->mStateFlags |= STATE_PUT_IN_FORMATION;
            }
        }
        this->mStallPos = *obj->getPosVector();
        f32 moveRate = this->getMoveRate();
        this->mOwnRate = moveRate;
        this->mFollowRate = 0.0f;
        this->mStallTimer = 0;
        this->mTurnTimer = 0;
        this->mGoalTries = 0;
        this->mStateFlags |= STATE_IN_GROUP | STATE_FIRST_PLACE;
        this->mMoveMode = 3;
    }
    this->mPartsMode = 0;
    u32 mode = obj->getEneBdatColumn("posATR").b;
    if ((obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) != 0) {
        this->mMoveFlags |= MOVE_FLIES;
        s16 m = (s16)this->mMoveMode;
        if (m != 1 && m != 2) {
            CfPopPoint* p = CfPopManager::getInstance()->findPointOf(obj);
            if (p != nullptr && (p->mPopType & (CfPopPoint::POP_APPEAR | CfPopPoint::POP_ACT_1 |
                CfPopPoint::POP_ACT_1_LOOP)) != 0) {
                this->mStateFlags |= STATE_ON_PART;
                u8 popType = p->mPopType;
                if ((popType & CfPopPoint::POP_APPEAR) != 0) this->mPartsMode = 1;
                else if ((popType & CfPopPoint::POP_ACT_1) != 0) this->mPartsMode = 2;
                else this->mPartsMode = 3;
            }
        }
        this->mTargetHeight = obj->getEneBdatColumn("posY").s;
        if (mode == 1) this->mTargetHeight *= 0.1f;
        else if (mode == 2) this->mTargetHeight *= 0.01f;
        this->mApproachHeight = this->mTargetHeight;
    }
    if (mode == 5) this->mMoveFlags |= MOVE_AVOIDS_STEPS;
    if ((obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SWIMS) != 0) this->mMoveFlags |= MOVE_SWIMS;
    BdatHeader* fp = CBdat::getFP(obj->mObjectName);
    u8 v = getBdatStringColumnValue(fp, "avoid", obj->mDataIndex).b;
    this->mAvoidDistSq = (f32)v;
    if (mode == 3 || v == 0xFF) this->mMoveFlags |= MOVE_NEVER_RETURNS;
    else if (v == 0xFE) this->mMoveFlags |= MOVE_ANY_DISTANCE;
    else if (v == 0xFD) this->mMoveFlags |= MOVE_LEAVES_EARLY;
    else if (v == 0xFC) {
        this->mMoveFlags |= MOVE_AVOID_FC;
        this->mAvoidDistSq = 70.0f;
    } else if (v == 0xFB) {
        this->mMoveFlags |= MOVE_AVOID_FB;
        this->mAvoidDistSq = 80.0f;
    }
    f32 avoidDist = this->mAvoidDistSq;
    if (avoidDist >= 5.0f) this->mAvoidDistSq = avoidDist * avoidDist;
    else this->mAvoidDistSq = 2500.0f;
    if ((obj->mActorFlags & 0x200u) != 0) this->mMoveFlags |= MOVE_LEANS;
    if ((obj->mActorFlags & 0x400u) != 0) this->mMoveFlags |= MOVE_LEANS_ALONG_HEADING;
    this->mHomePos = *obj->getPosVector();
    if ((this->mMoveFlags & MOVE_SWIMS) != 0) {
        this->mHomePos.y = obj->getEneBdatColumn("posY").s;
        if (mode == 1) this->mHomePos.y *= 0.1f;
        else if (mode == 2) this->mHomePos.y *= 0.01f;
    }
    this->mReturnPos = this->mHomePos;
    if (mode == 4) {
        static_cast<cf::CtrlAct*>(this->mCtrl)->mStateFlags |= cf::CtrlAct::STATE_NEVER_MOVES;
    }
}


// Nonzero while a talk holds the enemy; plays its idle animation again afterwards.
inline int cf::CtrlMoveEne::checkTalkHold() {
    if ((mStateFlags & STATE_HOLD) != 0) {
        cf::CfObjectMove* sub = mCtrl->mMoveObj;
        CScnItemModelNw4r* model = sub->mModel;
        if (model != nullptr && model->mFlags.test(SCN_MODEL_CULLED)) {
            if (sub->mTarget[0] != nullptr) {
                sub->mTarget[0]->startAnimSlot(1, 0, -1, 0);
            }
        } else if (sub->mTarget[0] != nullptr && sub->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
            mCtrl->setMoveRate(0.0f);
            return 1;
        }
        mStateFlags &= ~STATE_HOLD;
    }
    return 0;
}

void cf::CtrlMoveEne::UpdateMoveHeading() {
    // Placed on a part: hover there.
    if (mPartsMode != 0 && (this->mMoveFlags & MOVE_FLIES) != 0 &&
        (this->mStateFlags & STATE_ON_PART) == 0) {
        cf::CActParamAnimGame* anim =
            this->mCtrl->mMoveObj->mTarget[0];
        if (anim != nullptr) {
            anim->setSnapFlags(0, 1, 0.0f);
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
            s16 mode = mPartsMode;
            if (mode != 0 && (this->mStateFlags & STATE_ON_PART) == 0 &&
                (this->mCtrl->mMoveObj)
                        ->mTarget[0] != nullptr) {
                this->mStateFlags |= STATE_ON_PART;
                if (mode == 2) {
                    this->mCtrl->mMoveObj->startAct(cf::ACTION_IDLE, 0, 0, 1);
                    (this->mCtrl->mMoveObj)
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & MOVE_FLIES) != 0) {
                        this->mCtrl->mMoveObj->setGravityOff(1);
                    }
                } else if (mode == 3) {
                    this->mCtrl->mMoveObj->startAct(cf::ACTION_IDLE, 0, 1, 1);
                    (this->mCtrl->mMoveObj)
                        ->mTarget[0]->setSnapFlags(0, 1, 0.0f);
                    if ((this->mMoveFlags & MOVE_FLIES) != 0) {
                        this->mCtrl->mMoveObj->setGravityOff(1);
                    }
                }
            }
        }
        // Stand still; the course is where the enemy looks.
        f32 c = nw4r::math::CosRad(this->mCtrl->mMoveObj->getRotY());
        f32 s = nw4r::math::SinRad(this->mCtrl->mMoveObj->getRotY());
        mVelocity.x = s;
        mVelocity.z = c;
        mVelocity.y = 0.0f;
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
    if (sub->mTarget[0] == nullptr || !sub->isMoveAllowed()) {
        return;
    }
    if ((this->mRateFlags & WANDER_STARTED) != 0) {
        this->mRateFlags = (this->mRateFlags & ~WANDER_STARTED) | WANDER_AHEAD;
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
    if ((this->mStateFlags & STATE_HAS_GOAL) == 0) {
        if (this->mRateTimer-- > 0) {
            return;
        }
        this->mRateTimer = 0;
        int retry = 0;
        if ((this->mRateFlags & WANDER_AHEAD) != 0) {
            this->mRateFlags &= ~WANDER_AHEAD;
            retry = 1;
        }
        ml::CVec3 dir;
        if (this->pickPointAround(&dir, &mHomePos, this->mProbeRadius, 0.0f,
                                           retry) != 0) {
            if ((this->mMoveFlags & MOVE_FLIES) != 0 || this->followRoute(&this->mPosition, 1) != 0) {
                calcGoalDirection(&dir);
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                faceAngle(ang);
                this->mVelocity = dir;
            } else {
                // No straight way: turn on the spot first.
                this->mRateTimer = 12;
                this->mStateFlags |= STATE_TURNS_FIRST;
            }
        }
        this->mCtrl->setMoveRate(0.0f);
        this->mStuckFrames = 0;
        return;
    }
    if ((this->mStateFlags & STATE_TURNS_FIRST) != 0) {
        ml::CVec3 dir;
        this->updateMove(&dir, &this->mPosition, 0, 0);
        if (this->mRateTimer-- <= 0) {
            f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
            faceAngle(ang);
            this->mVelocity = dir;
            this->mStateFlags &= ~STATE_TURNS_FIRST;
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
    this->mStateFlags &= ~(STATE_HAS_GOAL | STATE_SEEKS_DETOUR | STATE_ON_DETOUR | STATE_TURNS_FIRST);
    this->mCtrl->setMoveRate(0.0f);
}

// name-guess: bit 8 of the action flags, or nonzero without an animation.
int cf::CfObjectMove::isMoveAllowed() {
    if (mTarget[0] != nullptr) {
        return mTarget[0]->mData.mMain.mFlags.bit(8);
    }
    return 1;
}

// Circles around a random point near home for a random time, then picks the next one.
void cf::CtrlMoveEne::UpdateCircleWander() {
    cf::CfObjectMove* sub = mCtrl->getMove();
    if (sub->mTarget[0] == nullptr || !sub->isMoveAllowed()) {
        return;
    }
    if ((mStateFlags & STATE_HAS_GOAL) == 0) {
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
        mRateFlags &= ~WANDER_CIRCLE_ALL;
        return;
    }

    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    int cont = 1;
    if ((mRateFlags & WANDER_ON_CIRCLE) != 0) {
        // Aim an eighth of a turn ahead on the circle.
        f32 dx = mCtrl->getMove()->getPosVector()->x - mPosition.x;
        f32 dz = mCtrl->getMove()->getPosVector()->z - mPosition.z;
        f32 ang = nw4r::math::Atan2Rad(dx, dz);
        if ((mRateFlags & WANDER_LEFT) != 0) {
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
            mRateFlags |= WANDER_ON_CIRCLE;
            mRateTimer = ml::math::mtRand(300) + 450;
            if ((mRateTimer & 1u) != 0) {
                mRateFlags |= WANDER_LEFT;
            }
        }
    }
    setFacing(&dir, mRate);
    if (cont != 0 && isStuckAtPos() == 0) {
        return;
    }
    mWalkFrames = 0;
    mStuckFrames = 0;
    mStateFlags &= ~(STATE_HAS_GOAL | STATE_SEEKS_DETOUR | STATE_ON_DETOUR);
}

// Starts the run to the call point when the enemy is to call others. (name-guess)
int cf::CtrlMoveEne::checkCall() {
    if ((mStateFlags & STATE_CALLING) != 0) {
        mMoveHook = &cf::CtrlMoveEne::RunToCallPoint;
        mListTimer = 0;
        mStepTimer = 0;
        mListFlags &= ~LIST_AT_ENTRY;
        mPosition = mGoalPos;
        if ((mMoveFlags & MOVE_FLIES) != 0) {
            mTargetHeight = mPosition.y;
        }
        mStateFlags &= ~STATE_HAS_GOAL;
        mCtrl->setMoveRate(0.0f);
        return 1;
    }
    return 0;
}

// Walks a route: waits at an entry, then walks to the next one.
void cf::CtrlMoveEne::StepMoveList() {
    if (checkCall()) return;

    CfMoveSubEntry* entry = mMoveEntries;
    if ((mStateFlags & STATE_HAS_GOAL) == 0) {
        // Waited long enough: head for the next entry.
        if (mStepTimer-- <= 0) {
            mListTimer = 0;
            mStepTimer = 0;
            if ((entry[mCurrMoveEntryIndex].mFlags & cf::CfMoveSubEntry::POINT_NO_DETOUR) != 0) {
                mListFlags |= LIST_NO_DETOUR;
            } else {
                mListFlags &= ~LIST_NO_DETOUR;
            }
            mPosition = entry[mCurrMoveEntryIndex].mPos;
            mStateFlags |= STATE_HAS_GOAL;
            if ((mMoveFlags & MOVE_FLIES) != 0) {
                mTargetHeight = mPosition.y;
                mSlowTurnTimer = 60;
                mListFlags |= LIST_SLOW_TURN;
            } else {
                ml::CVec3 dir(0.0f, 0.0f, 0.0f);
                if ((mListFlags & LIST_NO_DETOUR) != 0) {
                    calcGoalDirection(&dir);
                    mVelocity = dir;
                    faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
                } else if ((mListFlags & LIST_NO_WAIT) != 0) {
                    mSlowTurnTimer = 10;
                    mListFlags |= LIST_SLOW_TURN;
                } else if (mCtrl->getMove()->getColiRadius() >= 10.0f) {
                    // Large body: turn on the spot first.
                    updateMove(&dir, &mPosition, 0, 0);
                    mStateFlags |= STATE_TURNS_FIRST;
                    mStepTimer = 12;
                } else {
                    updateMove(&dir, &mPosition, 0, 0);
                    calcGoalDirection(&dir);
                    mVelocity = dir;
                    faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
                }
                // Never true: the negation binds first. Probably a mistake.
                if (!mListFlags & LIST_NO_WAIT) {
                    mCtrl->setMoveRate(0.0f);
                    return;
                }
            }
        } else {
            return;
        }
    } else if ((mStateFlags & STATE_TURNS_FIRST) != 0) {
        ml::CVec3 dir;
        updateMove(&dir, &mPosition, 0, 0);
        if (mStepTimer-- <= 0) {
            faceAngle(nw4r::math::Atan2Rad(dir.x, dir.z));
            mVelocity = dir;
            mStateFlags &= ~STATE_TURNS_FIRST;
        }
        mCtrl->setMoveRate(0.0f);
        return;
    }

    if (checkTalkHold() != 0) return;

    mStateFlags |= STATE_MOVING;
    if ((mListFlags & LIST_SLOW_TURN) != 0) {
        mTurnRate = 0.05f;
        if (mSlowTurnTimer-- <= 0) {
            mListFlags &= ~LIST_SLOW_TURN;
        }
    }
    f32 dx = mPosition.x - mCtrl->getMove()->getPosVector()->x;
    f32 dz = mPosition.z - mCtrl->getMove()->getPosVector()->z;
    f32 distSq = dx * dx + dz * dz;
    bool outOfReach = distSq > (mCtrl->getMove()->getColiRadius() >= 10.0f ? 16.0f : 1.0f);
    ml::CVec3 dir(0.0f, 0.0f, 0.0f);
    if ((mMoveFlags & MOVE_FLIES) != 0 || (mListFlags & LIST_NO_DETOUR) != 0) {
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
            mStateFlags |= STATE_TURNS_FIRST;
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
    if ((entry[mCurrMoveEntryIndex].mFlags & cf::CfMoveSubEntry::POINT_WEAVE) != 0 && distSq > 9.0f) {
        // Weave from side to side on the way.
        if (mListTimer == 0) {
            if ((mListFlags & LIST_WEAVES) != 0) {
                mListTimer = 10;
                mListFlags &= ~LIST_WEAVES;
                mWeaveTarget = 0.0f;
            } else {
                mListTimer = 40;
                mListFlags |= LIST_WEAVES;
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
        if ((mMoveFlags & MOVE_FLIES) != 0) {
            // Flying: ease the height toward the goal's.
            cf::CfObjectMove* sub = mCtrl->getMove();
            if (sub->mTarget[0] == nullptr || sub->mModel == nullptr) {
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
    mStateFlags &= ~(STATE_HAS_GOAL | STATE_TURNS_FIRST);
    if ((entry[mCurrMoveEntryIndex].mFlags & cf::CfMoveSubEntry::POINT_ACTION) != 0) {
        if (mCtrl->getMove()->mTarget[0] != nullptr) {
            mCtrl->getMove()->startAct(0x66, 0, -1, 1);
            mStateFlags |= STATE_PLAYS_ACTION;
        }
    } else if ((entry[mCurrMoveEntryIndex].mFlags & cf::CfMoveSubEntry::POINT_IDLE) != 0) {
        mStateFlags |= STATE_IDLE_WANTED;
    }
    if ((entry[mCurrMoveEntryIndex].mFlags & cf::CfMoveSubEntry::POINT_STAY) != 0) {
        startMoveHeading();
        mCtrl->setMoveRate(0.0f);
        return;
    }
    CfMoveSubEntry* cur = &entry[mCurrMoveEntryIndex];
    if ((cur->mFlags & cf::CfMoveSubEntry::POINT_WANDER) != 0) {
        mMoveHook = &cf::CtrlMoveEne::StepMoveEntry;
        mListTimer = cur->mPatTime * 30;
        mListFlags |= LIST_AT_ENTRY;
        mCtrl->setMoveRate(0.0f);
        return;
    }
    if ((cur->mFlags & cf::CfMoveSubEntry::POINT_TURN_BACK) != 0) {
        mListFlags |= LIST_BACKWARDS;
    }
    (this->*sRateSelectors[mListSel])(&mStepTimer, &mListRate);
    mStepTimer = cur->mWaitTime * 30;
    if ((mListFlags & LIST_BACKWARDS) != 0) {
        if (--mCurrMoveEntryIndex < 0) {
            mCurrMoveEntryIndex = 1;
            mListFlags &= ~LIST_BACKWARDS;
        }
    } else {
        if (++mCurrMoveEntryIndex >= mMoveEntryCount) {
            mCurrMoveEntryIndex = 0;
        }
    }
    if ((f32)mStepTimer == 0.0f) {
        mListFlags |= LIST_NO_WAIT;
    } else {
        mCtrl->setMoveRate(0.0f);
        mListFlags &= ~LIST_NO_WAIT;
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
        mListFlags &= ~LIST_AT_ENTRY;
        if ((entry->mFlags & cf::CfMoveSubEntry::POINT_TURN_BACK) != 0) {
            mListFlags |= LIST_BACKWARDS;
        }
        (this->*sRateSelectors[mListSel])(&mStepTimer, &mListRate);
        mStepTimer = entry->mWaitTime * 30;
        if ((mListFlags & LIST_BACKWARDS) != 0) {
            if (--mCurrMoveEntryIndex < 0) {
                mCurrMoveEntryIndex = 1;
                mListFlags &= ~LIST_BACKWARDS;
            }
        } else {
            if (++mCurrMoveEntryIndex >= mMoveEntryCount) {
                mCurrMoveEntryIndex = 0;
            }
        }
        mStepTimer = 0;
        mStateFlags &= ~(STATE_HAS_GOAL | STATE_SEEKS_DETOUR | STATE_ON_DETOUR | STATE_TURNS_FIRST);
        mCtrl->setMoveRate(0.0f);
        mStuckFrames = 0;
        return;
    }

    mListTimer--;
    cf::CfObjectMove* sub = mCtrl->mMoveObj;
    if ((mStateFlags & STATE_HAS_GOAL) == 0) {
        if (mStepTimer-- > 0) return;
        mStepTimer = 0;
        ml::CVec3 dir;
        if (pickPointAround(&dir, &entry->mPos, entry->mPatR, 0.0f, 0) != 0) {
            if ((mMoveFlags & MOVE_FLIES) != 0 || followRoute(&mPosition, 1) != 0) {
                // Turn toward the adopted point.
                calcGoalDirection(&dir);
                f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
                faceAngle(ang);
                mVelocity = dir;
            } else {
                // Route blocked: retry after a short delay.
                mStepTimer = 12;
                mStateFlags |= STATE_TURNS_FIRST;
            }
        }
        mCtrl->setMoveRate(0.0f);
        mStuckFrames = 0;
        return;
    }

    if ((mStateFlags & STATE_TURNS_FIRST) != 0) {
        ml::CVec3 dir;
        updateMove(&dir, &mPosition, 0, 0);
        if (mStepTimer-- <= 0) {
            mStepTimer = 0;
            f32 ang = nw4r::math::Atan2Rad(dir.x, dir.z);
            faceAngle(ang);
            mVelocity = dir;
            mStateFlags &= ~STATE_TURNS_FIRST;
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
    mStateFlags &= ~(STATE_HAS_GOAL | STATE_SEEKS_DETOUR | STATE_ON_DETOUR | STATE_TURNS_FIRST);
    mCtrl->setMoveRate(0.0f);
}


// Has the enemy come to the target of a call; with `flag` it may not go far from home.
inline void cf::CtrlMoveEne::callToTarget(int flag, int actorId) {
    if (mCtrl->mMoveObj->mTarget[0] != nullptr) {
        mStateFlags |= STATE_CALLED | STATE_CALL_WAITING;
        mCallTargetId = actorId;
        if (flag != 0) {
            mStateFlags |= STATE_STAYS_NEAR;
        }
    }
}

void cf::CtrlMoveEne::RunToCallPoint() {
    if ((this->mStateFlags & STATE_CALLING) != 0) {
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
            if ((this->mListFlags & LIST_CALL_ACTION) != 0) {
                if ((this->mCtrl->mMoveObj)
                        ->mTarget[0] != nullptr) {
                    this->mCtrl->mMoveObj->startAct(0x66, 0, -1, 1);
                    this->mStateFlags |= STATE_PLAYS_ACTION;
                }
            } else if ((this->mListFlags & LIST_CALL_IDLE) != 0) {
                this->mStateFlags |= STATE_IDLE_WANTED;
            }
        }
        this->mStateFlags |= STATE_MOVING;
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
                    if (t != nullptr) {
                        t->mMove.callToTarget((this->mMoveFlags >> 7) & 1, this->mCallTargetId);
                    }
                }
            }
            callToTarget(0, mCallTargetId);
            this->mStateFlags &= ~STATE_CALLING;
        } else {
            mCtrl->setMoveRate(0.0f);
            return;
        }
    }
    // Back to the route.
    this->mMoveHook = &cf::CtrlMoveEne::StepMoveList;
    this->mListTimer = 0;
    this->mStepTimer = 0;
    this->mStateFlags &= ~STATE_HAS_GOAL;
    mCtrl->setMoveRate(0.0f);
}

// Formation movement: keeps this enemy near its party leader. Picks a goal around the
// leader, matches the leader's speed by distance band, halts when it makes no progress,
// and turns to the leader's heading on arrival.
void cf::CtrlMoveEne::UpdateFormation() {
    cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mCtrl->mMoveObj);
    if (ene->mTarget[0] == nullptr) {
        mCtrl->setMoveRate(0.0f);
        return;
    }

    cf::CfPartyInfo* party = findPartyInfo(ene->mPopSerial);
    if (party != nullptr) {
        cf::CfObjectActor* leader = party->getLeader();
        if (leader != nullptr) {
            if ((mFormationFlags & FORMATION_HAS_PLACE) != 0) {
                mReturnPos = mPosition;
            }
            if (checkTalkHold() != 0) {
                return;
            }
            if (leader->mTarget[0] == nullptr) {
                mCtrl->setMoveRate(0.0f);
                return;
            }

            bool leaderActive = false;
            cf::CtrlEnemy* leaderCtrl =
                static_cast<cf::CtrlEnemy*>(leader->getController());
            if (leaderCtrl != nullptr) {
                u32 active = leaderCtrl->mMove.mStateFlags & STATE_MOVING;
                leaderActive = active != 0;
            }

            ml::CVec3 goal;
            int adopted = 0;
            if ((mFormationFlags & FORMATION_KEEPS_GOAL) != 0) {
                // Keep the adopted goal for a few frames.
                if (mGoalHoldFrames++ > 15) {
                    mFormationFlags &= ~FORMATION_KEEPS_GOAL;
                    mGoalHoldFrames = 0;
                }
                goal = mPosition;
                if ((mMoveFlags & MOVE_FLIES) != 0) {
                    if ((leader->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) != 0) {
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
                    if ((mFormationFlags & FORMATION_SPOT_FREE) == 0) {
                        f32 heading = leader->getRotY() + ml::math::degToRad((s32)mSpotSeed % 360);
                        f32 dist = 0.01f * (f32)((s32)mSpotSeed % 100) * radius +
                               ene->getColi()->mBodySize.x + leader->getColi()->mBodySize.x;
                        ml::CVec3 spot(*leader->getPosVector());
                        spot.x += dist * nw4r::math::SinRad(heading);
                        spot.z += dist * nw4r::math::CosRad(heading);

                        // Draw a new seed while another member already holds the spot.
                        int taken = 0;
                        for (int i = ene->mGroupSlot - 1; i >= 0; i--) {
                            cf::CfObjectActor* member = party->getMember(i);
                            if (member == nullptr) {
                                continue;
                            }
                            cf::CtrlEnemy* memberCtrl =
                                static_cast<cf::CtrlEnemy*>(member->getController());
                            if (memberCtrl == nullptr) {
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
                            mFormationFlags |= FORMATION_SPOT_FREE;
                            mSpotTimer = 600;
                        }
                    } else if (mSpotTimer-- < 0) {
                        mSpotSeed = (u16)ml::math::mtRand();
                        mFormationFlags &= ~FORMATION_SPOT_FREE;
                    }
                } else {
                    radius += ene->mColi.mBodySize.x;
                }

                cf::CfSpawnPose pose(ml::CVec3(*leader->getPosVector()),
                                leader->getRotY(), formation, slot, radius,
                                ene->mColi.mBodySize.x + leader->mColi.mBodySize.x);
                if ((mMoveFlags & MOVE_NO_SNAP) != 0) {
                    pose.mSettle = 0;
                }
                if ((mMoveFlags & MOVE_FLIES) != 0) {
                    pose.mSettle = 0;
                    if ((leader->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) != 0) {
                        mTargetHeight = leader->getPosVector()->y;
                    } else {
                        mTargetHeight = 1.5f + leader->getPosVector()->y;
                    }
                }

                int rejected = 1;
                if (pose.place(&goal) != 0) {
                    int reachable = 1;
                    if ((mStateFlags & STATE_FIRST_PLACE) != 0 && formation == 1 && mGoalTries++ <= 6) {
                        if (isSegmentBlocked(*leader->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f),
                                             goal + ml::CVec3(0.0f, 1.0f, 0.0f), 0x44A11)) {
                            reachable = 0;
                        }
                    }
                    if (reachable != 0) {
                        rejected = 0;
                        adopted = 1;
                        mReturnPos = mPosition = goal;
                        mFormationFlags |= FORMATION_KEEPS_GOAL | FORMATION_HAS_PLACE;
                        if ((mFormationFlags & FORMATION_PUT_ON_PLACE) != 0 && (mStateFlags & STATE_FIRST_PLACE) != 0) {
                            ene->setPos(&mPosition);
                        }
                        mStateFlags &= ~STATE_FIRST_PLACE;
                    }
                }
                if (rejected != 0) {
                    if ((mFormationFlags & FORMATION_HAS_PLACE) != 0) {
                        goal = mPosition;
                    } else {
                        goal = *leader->getPosVector();
                    }
                }
                mFormationFlags &= ~FORMATION_PUT_ON_PLACE;
                mStateFlags &= ~STATE_PUT_IN_FORMATION;
            }

            // Follow the leader's speed, scaled to this enemy's own rate.
            f32 speed = 0.0f;
            if (leader->getController() != nullptr &&
                *ene->getRunSpeed() &&
                *leader->getRunSpeed()) {
                if (static_cast<cf::CtrlEnemy*>(leader->getController())->getMoveRate() &&
                    !leader->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK) && leader->hasActorStatus(cf::ACTOR_STATE_IDLE)) {
                    speed = static_cast<cf::CtrlEnemy*>(leader->getController())->getMoveRate() *
                            (*leader->getRunSpeed() / *ene->getRunSpeed());
                    mLeaderRate = speed;
                    mFormationFlags |= FORMATION_LEADER_RATE;
                    mLeaderRateTimer = 120;
                } else if ((mFormationFlags & FORMATION_LEADER_RATE) != 0) {
                    speed = mLeaderRate;
                    if (--mLeaderRateTimer <= 0) {
                        mFormationFlags &= ~FORMATION_LEADER_RATE;
                    }
                }
            }

            int faster = 0;
            if (speed > mOwnRate) {
                faster = 1;
            }
            if ((mFormationFlags & FORMATION_HALTED) != 0) {
                // Halted: wait until the leader moves or the timer runs out.
                int release = 0;
                mStallPos = *ene->getPosVector();
                mStallTimer--;
                if (faster != 0) {
                    release = 1;
                } else if ((mFormationFlags & FORMATION_STUCK) != 0) {
                    if (mStallTimer < 0) {
                        if (speed) {
                            release = 1;
                        } else {
                            mStallTimer = 60;
                            mFormationFlags &= ~FORMATION_STUCK;
                        }
                    }
                } else if (speed) {
                    release = 1;
                } else if (mStallTimer < 0) {
                    release = 1;
                }
                if (release != 0) {
                    mStallTimer = 0;
                    mFormationFlags &= ~(FORMATION_HALTED | FORMATION_STUCK | FORMATION_CATCHES_UP);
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
                    mStateFlags &= ~STATE_ON_PART;
                    f32 pace = speed * *ene->getRunSpeed();
                    f32 nearDist;
                    f32 farDist;
                    if ((mFormationFlags & FORMATION_CATCHES_UP) != 0) {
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
                            mFormationFlags |= FORMATION_CATCHES_UP;
                        } else if (distSq > farDist * farDist) {
                            speed += 0.1f * (nw4r::math::FSqrt(distSq) - farDist);
                            if (speed > 1.0f) {
                                speed = 1.0f;
                            }
                            mFormationFlags |= FORMATION_CATCHES_UP;
                        } else {
                            mFormationFlags &= ~FORMATION_CATCHES_UP;
                        }
                    } else if (leaderActive && distSq > nearDist * nearDist) {
                        speed *= 2.0f;
                        mFormationFlags |= FORMATION_CATCHES_UP;
                    } else if (distSq > farDist * farDist) {
                        speed *= 2.0f;
                        mFormationFlags |= FORMATION_CATCHES_UP;
                    } else {
                        mFormationFlags &= ~FORMATION_CATCHES_UP;
                    }

                    if (faster != 0) {
                        mFollowRate = speed;
                        mFormationFlags &= ~(FORMATION_ARRIVED | FORMATION_REST_NOT_SET);
                    } else {
                        if ((mFormationFlags & FORMATION_ARRIVED) != 0) {
                            f32 restart = 1.0f + reach;
                            if (leaderActive && distSq >= restart * restart) {
                                mFollowRate = speed;
                                mFormationFlags &= ~(FORMATION_ARRIVED | FORMATION_REST_NOT_SET | FORMATION_CATCHES_UP);
                            } else if (distSq >= 2.25f) {
                                if ((mFormationFlags & FORMATION_REST_NOT_SET) != 0) {
                                    mRestTimer = ml::math::mtRand(120) + 60;
                                    mFormationFlags &= ~FORMATION_REST_NOT_SET;
                                    speed = 0.0f;
                                } else if (mRestTimer-- < 0) {
                                    mFormationFlags &= ~(FORMATION_ARRIVED | FORMATION_REST_NOT_SET |
                                        FORMATION_CATCHES_UP);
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

                    if ((mFormationFlags & FORMATION_SLOW_TURN) != 0) {
                        mTurnRate = 0.05f;
                        if (mTurnTimer-- <= 0) {
                            mFormationFlags &= ~FORMATION_SLOW_TURN;
                        }
                    }

                    if (speed) {
                        ml::CVec3 dir;
                        ml::CVec3 savedVelocity(mVelocity);
                        if ((mMoveFlags & MOVE_FLIES) != 0) {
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
                                    mFormationFlags &= ~FORMATION_SLOW_TURN;
                                } else if ((mFormationFlags & FORMATION_SLOW_TURN) == 0) {
                                    mFormationFlags |= FORMATION_SLOW_TURN;
                                    mTurnTimer = 30;
                                }
                            }
                        }
                        if (adopted != 0) {
                            mPosition = goal;
                            mFormationFlags |= FORMATION_KEEPS_GOAL;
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
                                    mFormationFlags |= FORMATION_HALTED | FORMATION_STUCK;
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
                    if ((mFormationFlags & FORMATION_ARRIVED) == 0) {
                        mFormationFlags |= FORMATION_ARRIVED | FORMATION_REST_NOT_SET;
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
        } else if ((mMoveFlags & MOVE_FLIES) != 0) {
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

void cf::CtrlMoveEne::rateRunWait300(s32* out1, f32* out2) {
    *out1 = 0x12C;
    *out2 = 1.0f;
}

void cf::CtrlMoveEne::rateRunWait600(s32* out1, f32* out2) {
    *out1 = 0x258;
    *out2 = 1.0f;
}

void cf::CtrlMoveEne::rateRunWait900(s32* out1, f32* out2) {
    *out1 = 0x384;
    *out2 = 1.0f;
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
        this->mStateFlags |= STATE_IDLE_WANTED;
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
        this->mStateFlags |= STATE_IDLE_WANTED;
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

const f32 sMoveAlignCosThreshold = 0.923799991607666f;
