
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "monolib/coli/ColiShape.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

#include "kyoshin/cf/CtrlMovePC.hpp"
#include "kyoshin/cf/CtrlPc.hpp"

#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/math/CMat34.hpp"
#include <nw4r/math/math_types.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "monolib/scn/CWalker.hpp"

using cf::CtrlMovePC;


// name-guess: makes sure that there is a walk node for the leader; false when the map has none to give.
inline bool cf::CtrlMovePC::ensureLeaderWalker() {
    if (mLeaderWalker == nullptr) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm != nullptr) {
            CWalkerSet* pool = &gm->mNodePool;
            if (pool != nullptr && pool->mData != nullptr) {
                mLeaderWalker = pool->allocFreeNode();
                if (mLeaderWalker != nullptr) {
                    return true;
                }
            }
        }
    } else {
        return true;
    }
    return false;
}

// name-guess: gives the walk node of the leader back to the map's pool.
inline void cf::CtrlMovePC::releaseLeaderWalker() {
    if (mLeaderWalker != nullptr) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm != nullptr) {
            CWalkerSet* p = &gm->mNodePool;
            if (p != nullptr) {
                p->releaseNode(mLeaderWalker);
            }
        }
        mLeaderWalker = nullptr;
    }
}

// name-guess: once per update, looks for ground half a unit ahead of us (WAY_NO_GROUND: none, WAY_DAMAGE_FLOOR: ground
// that hurts).
inline void cf::CtrlMovePC::probeGroundAhead(const ml::CVec3& dir) {
    if (!(mWayFlags & WAY_PROBED)) {
        mWayFlags |= WAY_PROBED;
        ml::CVec3 probe(mCtrl->mMoveObj->getPosVector()->x + 0.5f * dir.x,
                        2.0f + mCtrl->mMoveObj->getPosVector()->y,
                        mCtrl->mMoveObj->getPosVector()->z + 0.5f * dir.z);
        if (ScnColi_QueryVertical(&probe, -4.0f, 0.0f, SCN_COLI_SKIP_PC, 0, 0) != 0) {
            if (ScnColi_HitHasFlag(SCN_COLI_DAMAGE, 0)) {
                mWayFlags |= WAY_DAMAGE_FLOOR;
            }
        } else {
            mWayFlags |= WAY_NO_GROUND;
        }
    }
}

CtrlMovePC::CtrlMovePC(CtrlPc* owner, CfObjectMove* obj) : CtrlMoveBase(owner) {

    mStateFunc = nullptr;
    this->resetState();

    mMoveFlags = MOVE_FIRST_TICK;
    mWayFlags = 0;

    mLeaderPos   = ml::CVec3::zero;
    mPrevLeaderPos = ml::CVec3::zero;
    mStillPos = ml::CVec3::zero;
    mFarPos = ml::CVec3::zero;
    mLeaderStillPos = ml::CVec3::zero;
    mFacing = ml::CVec3::zero;

    mLeaderRotY = 0.0f;

    clearCounters();

    mObject = getObjectActor(obj);
    mLeaderSide = 1;
    mPartySlot = 1;
    mLeaderWalker = nullptr;
}


// Starts again on the way to the leader.
void cf::CtrlMovePC::resetState() {
    this->clearMoveFlags();
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    this->releaseWalkNode();
}

// Stands still; the next walk starts anew. name-guess
inline void cf::CtrlMovePC::stopWalk() {
    mLongStallTicks = 0;
    mShortStallTicks = 0;
    mDetourTicks = 0;
    mMoveFlags |= MOVE_STOPPED;
    mMoveFlags &= ~MOVE_DETOUR_ALL;
    mCtrl->setMoveRate(0.0f);
}

// Update outside battle: looks at the leader, then runs the state. A state returns nonzero to run the next one at once.
void cf::CtrlMovePC::update() {
    f32 v = mObject->getActSpeed();
    if (0.0f == v) {
        return;
    }

    // The bool is needed, a direct test changes the code.
    int battleState = cf::CBattleManager::getInstance()->mChain.mHead.mState;
    bool inBattle = (u32)battleState >= 1 && (u32)battleState <= 0x18;
    if (inBattle) {
        return;
    }

    if (updateLeader() == 0) {
        return;
    }
    if (!mStateFunc) {
        return;
    }
    while ((this->*mStateFunc)()) {
    }
}

// Gives both walk nodes back.
void cf::CtrlMovePC::releaseWalkers() {
    releaseLeaderWalker();
    this->releaseWalkNode();
}

// Back to the state after the construction: no walk nodes, no goal, all counters 0. name-guess
inline void cf::CtrlMovePC::startOver() {
    resetState();
    mMoveFlags = MOVE_FIRST_TICK;
    mWayFlags = 0;

    mLeaderPos   = ml::CVec3::zero;
    mPrevLeaderPos = ml::CVec3::zero;
    mStillPos = ml::CVec3::zero;
    mFarPos = ml::CVec3::zero;
    mLeaderStillPos = ml::CVec3::zero;
    mFacing = ml::CVec3::zero;
    mLeaderRotY = 0.0f;
    clearCounters();
    releaseLeaderWalker();
}

// Has the member put next to the leader; `startsOver` forgets the walk before.
void cf::CtrlMovePC::requestWarp(int startsOver) {
    if (startsOver != 0) {
        startOver();
        mMoveFlags = MOVE_WARP_REQUEST | MOVE_FIRST_TICK;
    } else {
        mMoveFlags |= MOVE_WARP_REQUEST;
    }
}

// Starts over with the leader at `pos`.
void cf::CtrlMovePC::startAt(const ml::CVec3* pos) {
    if (mMoveFlags & MOVE_INITIALIZED) {
        startOver();
    }
    mPrevLeaderPos = *pos;
    mLeaderPos   = *pos;
}

// Update of what the member knows: where the leader is and what he does, which goal is fixed for now (climbing, gimmicks,
// the damage floor), how long both have stood still, whether a warp is due and on which side to walk. Returns nonzero when
// the member may move.
int cf::CtrlMovePC::updateLeader() {

    if ((mMoveFlags & MOVE_INITIALIZED) == 0) {
        mMoveFlags |= MOVE_INITIALIZED;
        this->clearNodeFlags();
        releaseLeaderWalker();
        mFarPos = *mObject->getPosVector();
        mClearance = 32.0f;      // 32.0
        mObject->mColi.setLevel(100);
        static_cast<cf::CtrlAct*>(mCtrl)->resetApproach();
        clearCounters();
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    // Our place in the party, and the last other place in use.
    cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
    int i;
    u16 charId = mObject->mDataIndex;
    int mine = 0;
    int other = 0;
    for (i = 1; i < 3; i++) {
        int id = party->ids.battle[i];
        if (id == 0) {
            break;
        }
        if (charId == id) {
            mine = i;
            mPartySlot = i;
        }
        if (charId != id) {
            other = i;
        }
    }

    mLeader = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (mLeader != nullptr && mine != 0 && mObject->getMainAnimTarget() != nullptr && mLeader->getMainAnimTarget() != nullptr) {
        mPrevLeaderPos = mLeaderPos;
        mLeaderPos = *mLeader->getPosVector();
        mLeaderRotY = mLeader->getRotY();
        if (mMoveFlags & MOVE_FIRST_TICK) {
            mPrevLeaderPos = mLeaderPos;
            mMoveFlags &= ~MOVE_FIRST_TICK;
        }

        // --- direction and distance to the leader ---
        mLeaderDelta.sub(mLeaderPos, *mObject->getPosVector());
        mLeaderDist = mLeaderDelta.length();
        if (mLeaderDist) {
            mLeaderDir = mLeaderDelta / mLeaderDist;
        } else {
            mLeaderDir.set(0.0f, 0.0f, 1.0f);
        }

        mTurnRate = 0.1f;
        mMoveFlags &= ~(MOVE_IN_LOCK_AREA | MOVE_BATTLE_WARP | MOVE_BLOWN_ALONG | MOVE_DRIFTING | MOVE_TO_SAFE_SPOT |
                        MOVE_FIXED_GOAL | MOVE_JUMPS | MOVE_LEADER_FAST | MOVE_LEADER_SLOW);
        mWayFlags &= ~(WAY_CLIMBING | WAY_ONE_CLIMBS | WAY_PROBED | WAY_NO_GROUND | WAY_DAMAGE_FLOOR | WAY_SAFE_WAITS |
                      WAY_AT_SAFE_SPOT | WAY_SLOW_DOWN | WAY_NO_ROUTE);

        cf::CActParamAnimGame* lead = mLeader->getMainAnimTarget();
        cf::CActParamAnimGame* own = mObject->getMainAnimTarget();
        own->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_STOP_AT_EDGE;
        own->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_HOLD_AT_EDGE;
        own->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_EDGE_GRACE;

        // --- where the leader started to climb or swim (mClimbPos) ---
        if (lead->mClimbFlags.test(cf::CActParamAnimGame::CLIMB_ON) ||
            lead->mClimbFlags.test(cf::CActParamAnimGame::CLIMB_OFF)) {
            if (!(mWayFlags & WAY_CLIMB_POS_SET)) {
                if ((lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_ON_BELOW) ||
                    (lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_ON_ABOVE)) {
                    mClimbPos = mLeaderPos;
                } else if (lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_OFF_TOP) {
                    mClimbPos = mLeaderPos;
                    mClimbPos.y += 1.0f;
                } else if (lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_OFF_BOTTOM) {
                    mClimbPos = mLeaderPos;
                    mClimbPos.y -= 1.0f;
                }
                mWayFlags |= WAY_CLIMB_POS_SET | WAY_CLIMB_HEIGHT_SET;
            }
        }

        if (lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) {
            if (own->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) {
                mWayFlags |= WAY_CLIMBING;
                if (!(lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_ON) &&
                    !(lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_OFF)) {
                    mWayFlags &= ~(WAY_CLIMB_POS_SET | WAY_CLIMB_HEIGHT_SET);
                }
            } else {
                if (!(mWayFlags & WAY_CLIMB_POS_SET)) {
                    mClimbPos = mLeaderPos;
                    mClimbPos.y = mObject->getPosVector()->y;
                    if (own->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
                        mWayFlags |= WAY_CLIMB_POS_SET;
                    }
                }
                mFixedGoal = mClimbPos;
                mMoveFlags |= MOVE_FIXED_GOAL;
                mWayFlags &= ~WAY_HOLD_STEER_DIR;
            }
            mWayFlags |= WAY_LEADER_CLIMBS | WAY_ONE_CLIMBS;
        } else {
            if (own->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) {
                if (!(mWayFlags & WAY_CLIMB_POS_SET)) {
                    mClimbPos = mLeaderPos;
                    if (lead->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
                        mWayFlags |= WAY_CLIMB_POS_SET;
                        mClimbPos.y -= 2.0f;
                    }
                } else if (!(mWayFlags & WAY_CLIMB_HEIGHT_SET) && (lead->mFlags.test(CActParamAnim::ANIM_ON_GROUND))) {
                    mWayFlags |= WAY_CLIMB_HEIGHT_SET;
                    mClimbPos.y = mLeaderPos.y - 2.0f;
                }
                mFixedGoal = mClimbPos;
                mMoveFlags |= MOVE_FIXED_GOAL;
                mWayFlags |= WAY_CLIMBING | WAY_ONE_CLIMBS;
            } else {
                mWayFlags &= ~(WAY_CLIMB_POS_SET | WAY_CLIMB_HEIGHT_SET | WAY_HOLD_STEER_DIR);
            }
            mWayFlags &= ~WAY_LEADER_CLIMBS;
        }

        // --- fixed goal (mFixedGoal) from the map gimmick or the animation flags ---
        if (!(mMoveFlags & MOVE_FIXED_GOAL)) {
            if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_LOCK_ACTIVE) {
                if (getGimmickGlobal()->probeLockAccept(mObject->getPosVector()) == 0) {
                    mMoveFlags |= MOVE_FIXED_GOAL;
                    mFixedGoal = mLeaderPos;
                }
            }
            if (!(mMoveFlags & MOVE_FIXED_GOAL)) {
                if (lead->mMoveFlags.test(cf::CActParamAnimGame::MOVE_ON_VOLUME)) {
                    if (own->mMoveFlags.test(cf::CActParamAnimGame::MOVE_ON_VOLUME)) {
                        mMoveFlags &= ~(MOVE_AT_FIXED_GOAL | MOVE_KEEP_FIXED_GOAL);
                    } else {
                        if (!(mMoveFlags & MOVE_KEEP_FIXED_GOAL)) {
                            mFixedGoal = mPrevLeaderPos;
                        }
                        mMoveFlags |= MOVE_FIXED_GOAL | MOVE_KEEP_FIXED_GOAL;
                    }
                } else if (own->mMoveFlags.test(cf::CActParamAnimGame::MOVE_ON_VOLUME)) {
                    if (!(mMoveFlags & MOVE_KEEP_FIXED_GOAL)) {
                        mFixedGoal = mLeaderPos;
                    }
                    mMoveFlags |= MOVE_FIXED_GOAL | MOVE_KEEP_FIXED_GOAL;
                } else {
                    mMoveFlags &= ~(MOVE_AT_FIXED_GOAL | MOVE_KEEP_FIXED_GOAL);
                }
                if (mMoveFlags & MOVE_FIXED_GOAL) {
                    f32 dx = mFixedGoal.x - mObject->getPosVector()->x;
                    f32 dz = mFixedGoal.z - mObject->getPosVector()->z;
                    if (dx * dx + dz * dz <= 0.25f) {
                        mMoveFlags |= MOVE_AT_FIXED_GOAL;
                        mFixedGoal = mLeaderPos;
                    }
                }
            }
        }

        if (own->mFlags.test(CActParamAnim::ANIM_WAS_SLIPPERY)) {
            mMoveFlags |= MOVE_BLOWN_ALONG | MOVE_DRIFTING;
        } else if (own->mDrift.x * own->mDrift.x + own->mDrift.z * own->mDrift.z >= 25.0f) {
            mMoveFlags |= MOVE_DRIFTING;
        }

        cf::CtrlPc* leadCtrl = (cf::CtrlPc*)mLeader->getController();
        if (leadCtrl != nullptr) {
            f32 speed = leadCtrl->mMoveRate;
            if (speed >= 0.6f) {
                mMoveFlags |= MOVE_LEADER_FAST;
            }
            if (speed < 0.1f) {
                mMoveFlags |= MOVE_LEADER_SLOW;
            }
        }

        updateSafeSpot();

        if (mObject->hasActorStatus(cf::ACTOR_STATE_JUMP)) {
            mMoveFlags |= MOVE_JUMPS;
        }
        if (mLeader->hasActorStatus(cf::ACTOR_STATE_JUMP)) {
            if (++mLeaderJumpTicks > 60) {
                mLeaderJumpTicks = 60;
            }
        } else {
            mLeaderJumpTicks = 0;
        }
        if (--mWarpPause < 0) {
            mWarpPause = 0;
        }

        // --- ticks we have stood still ---
        ml::CVec3 diff;
        diff.sub(mStillPos, *mObject->getPosVector());
        if (diff.lenSq() <= 1.0f) {
            if (++mStillTicks >= 1000) {
                mStillTicks = 1000;
            }
        } else {
            mStillPos = *mObject->getPosVector();
            mStillTicks = 0;
            mShortStallTicks = 0;
            mLongStallTicks = 0;
        }

        // --- has the leader stood still? ---
        diff.sub(mLeaderStillPos, mLeaderPos);
        if (diff.lenSq() <= 1.0f) {
            mMoveFlags |= MOVE_LEADER_STILL;
        } else {
            mMoveFlags &= ~MOVE_LEADER_STILL;
            mLeaderStillPos = mLeaderPos;
            mShortStallTicks = 0;
            mLongStallTicks = 0;
        }

        // --- reasons to warp next to the leader ---
        if (!(mMoveFlags & MOVE_REPOSITION)) {
            if ((own->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) && mLeader->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) != 0) {
                requestReposition();
            } else if ((mMoveFlags & MOVE_WARP_REQUEST) || mLeaderDist >= 100.0f) {
                requestReposition();
            } else if ((mWayFlags & WAY_ONE_CLIMBS) && mLeaderDist >= 10.0f) {
                requestReposition();
            } else {
                ml::CVec3 step;
                step.sub(mLeaderPos, mPrevLeaderPos);
                if (step.lenSq() >= 16.0f) {
                    requestReposition();
                } else if ((mMoveFlags & MOVE_JUMPS) && mLeaderDist >= 40.0f) {
                    requestReposition();
                } else if (mLeaderDist >= ((mMoveFlags & MOVE_TO_SAFE_SPOT) ? 20.0f : 15.0f)) {
                    if (++mFarTicks >= 1200) {
                        mFarTicks = 0;
                        requestReposition();
                    } else {
                        ml::CVec3 moved;
                        moved.sub(mFarPos, *mObject->getPosVector());
                        if (moved.lenSq() <= 225.0f) {
                            if (++mFarStillTicks >= 300) {
                                mFarStillTicks = 0;
                                requestReposition();
                            }
                        } else {
                            mFarPos = *mObject->getPosVector();
                            mFarStillTicks = 0;
                        }
                    }
                } else {
                    mFarTicks = 0;
                    mFarStillTicks = 0;
                }
            }
        }

        // --- which side of the leader to walk on: the member in front chooses, the other takes the other side ---
        if (other == 0 || other > mine) {
            f32 angle = mLeaderRotY + ml::halfpi;
            f32 s = ml::math::sin(angle);
            f32 c = ml::math::cos(angle);
            f32 side = mLeaderDir.x * s + mLeaderDir.z * c;
            if (mLeaderSide == 1) {
                if (side > 0.7f) {
                    mLeaderSide = 2;
                } else {
                    mLeaderSide = 1;
                }
            } else {
                if (side < -0.7f) {
                    mLeaderSide = 1;
                } else {
                    mLeaderSide = 2;
                }
            }
            mWayFlags &= ~WAY_BEHIND_OTHER;
        } else {
            cf::CtrlPc* otherCtrl =
                (cf::CtrlPc*)cf::CfGameManager::getPlayer(other)->getController();
            if (otherCtrl != nullptr) {
                if (otherCtrl->mMovePc.mLeaderSide == 2) {
                    mLeaderSide = 1;
                } else {
                    mLeaderSide = 2;
                }
            }
            mWayFlags |= WAY_BEHIND_OTHER;
        }

        if (mWalker != nullptr) {
            own->mFlags.reset(CActParamAnim::ANIM_MET_WALL);
            mWalker->mLimit = 6;
        }

        if (mMoveFlags & MOVE_REPOSITION) {
            if (mPartySlot == 1) {
                getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_PC1_MOVES;
            } else {
                getGimmickGlobal()->mFlags |= CGimmickGlobal::FLAG_PC2_MOVES;
            }
        }

        if (!(gmPauseFlags & PAUSE_FLAG_TIME_SKIP)
            && cf::CBattleManager::getInstance()->mVisionTell.mState == cf::CVisionTell::STATE_IDLE
            && !cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)
            && !mObject->hasActorStatus(cf::ACTOR_STATE_BATTLE_END)
            && mObject->getHp() > 0.0f) {
            return 1;
        }
    }

    mCtrl->setMoveRate(0.0f);
    return 0;
}

// After ten updates against something that holds us: jump. Dead-stripped from retail, only inlined into updateApproach.
// Evidence: the member pointers of waitToJump, waitForLeader and updateReposition stand in .data between those of
// updateLeader and enterApproach.
bool cf::CtrlMovePC::checkShortStall() {
    if (mStillTicks >= 10) {
        if (!(mMoveFlags & MOVE_JUMPS) && !(mWayFlags & WAY_ONE_CLIMBS)) {
            if (mShortStallTicks++ >= 10) {
                mShortStallTicks = 0;
                mStateFunc = &cf::CtrlMovePC::waitToJump;
                return true;
            }
        } else {
            mShortStallTicks = 0;
        }
    }
    return false;
}

// After two seconds: wait until the leader moves on.
bool cf::CtrlMovePC::checkLongStall() {
    if (mStillTicks >= 0x78) {
        s16 c = mLongStallTicks;
        mLongStallTicks = (s16)(c + 1);
        if (c >= 0x1e) {
            mLongStallTicks = 0;
            mStateFunc = &cf::CtrlMovePC::waitForLeader;
            return true;
        }
    }
    return false;
}

// Looks for a new spot next to the leader from now on, unless the last one was found just now.
void cf::CtrlMovePC::requestReposition() {
    if (mWarpPause <= 0) {
        mMoveFlags &= ~MOVE_WARP_REQUEST;
        mMoveFlags |= MOVE_REPOSITION;
        mStateFunc = &cf::CtrlMovePC::updateReposition;
        mApproachTicks = 0;
    }
}

// Update in battle, where CtrlAct moves the member: tells the animation what to do at an edge, and puts the member next to
// the leader when it is stuck far from him, too far away or asked to.
void cf::CtrlMovePC::updateBattle() {
    mLeader = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));

    if (mMoveFlags & MOVE_INITIALIZED) {
        // --- one-shot reset ---
        this->clearNodeFlags();
        releaseLeaderWalker();
        mClearance = 4.0f;
        mStillTicks = 0;
        mShortStallTicks = 0;
        mLongStallTicks = 0;
        mDetourTicks = 0;
        mLeaderRotY = 0.0f;
        mFarTicks = 0;
        mFarStillTicks = 0;
        mNoRoomTicks = 0;
        mWayFlags = 0;
        mObject->mColi.setLevel(100);
        mTurnRate = 0.25f;
        mMoveFlags &= ~(MOVE_IN_LOCK_AREA | MOVE_NO_ROOM | MOVE_BATTLE_WARP | MOVE_FIXED_GOAL | MOVE_AT_FIXED_GOAL |
                        MOVE_KEEP_FIXED_GOAL | MOVE_JUMPS | MOVE_LEADER_FAST | MOVE_LEADER_SLOW | MOVE_INITIALIZED |
                        MOVE_DETOUR_ALL);

        // Too far from the leader and from his target: warp.
        if (mLeader != nullptr) {
            ml::CVec3 diff;
            diff.sub(*mLeader->getPosVector(), *mObject->getPosVector());
            if (400.0f <= diff.lenSq() || 8.0f <= ml::math::abs(diff.y)) {
                if (mLeader->getTargetId() != 0) {
                    cf::CfObjectActor* target = getObjectActor(
                        findObjectById(mLeader->getTargetId()));
                    if (target != nullptr) {
                        diff.sub(*target->getPosVector(), *mObject->getPosVector());
                        if (400.0f <= diff.lenSq() || 8.0f <= ml::math::abs(diff.y)) {
                            mMoveFlags |= MOVE_BATTLE_WARP;
                        }
                    } else {
                        mMoveFlags |= MOVE_BATTLE_WARP;
                    }
                } else {
                    mMoveFlags |= MOVE_BATTLE_WARP;
                }
            }
        }
    }

    if (mLeader == nullptr) {
        return;
    }
    if (mObject->getMainAnimTarget() == nullptr) {
        return;
    }

    mPrevLeaderPos = mLeaderPos;
    mLeaderPos = *mLeader->getPosVector();
    mLeaderRotY = mLeader->getRotY();
    if (mMoveFlags & MOVE_FIRST_TICK) {
        mPrevLeaderPos = mLeaderPos;
        mMoveFlags &= ~MOVE_FIRST_TICK;
    }

    int stopsAtEdge = 1;
    int holdsAtEdge = 0;
    bool acting = mObject->hasActorStatus(cf::ACTOR_STATE_ARTS) || mObject->hasActorStatus(cf::ACTOR_STATE_ATTACK);
    if (mObject->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY) || mObject->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK)) {
        stopsAtEdge = 0;
    } else if (acting != 0) {
        holdsAtEdge = 1;
    }

    cf::CActParamAnimGame* anim = mObject->getMainAnimTarget();
    if (stopsAtEdge != 0) {
        anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_STOP_AT_EDGE;
    } else {
        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_STOP_AT_EDGE;
    }
    anim = mObject->getMainAnimTarget();
    if (holdsAtEdge != 0) {
        anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_HOLD_AT_EDGE;
    } else {
        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_HOLD_AT_EDGE;
    }
    anim = mObject->getMainAnimTarget();
    if (acting == 0) {
        anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_EDGE_GRACE;
    } else {
        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_EDGE_GRACE;
    }

    // --- nobody moves during a vision or a chain ---
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)
        || cf::CBattleManager::getInstance()->mChain.isRunning()
        || cf::CBattleManager::isVisionTellRunning()) {
        mStillPos = *mObject->getPosVector();
        mBattleStillTicks = 0;
        return;
    }

    // --- count the ticks we stand still while far from the leader ---
    ml::CVec3 diff;
    diff.sub(mStillPos, *mObject->getPosVector());
    cf::CtrlPc* ctrl = (cf::CtrlPc*)mObject->getController();
    if (diff.lenSq() <= 1.0f && ctrl->mMoveRate >= 0.1f && acting == 0) {
        diff.sub(mLeaderPos, *mObject->getPosVector());
        if (diff.lenSq() >= 2500.0f) {
            mBattleStillTicks++;
        } else {
            mStillPos = *mObject->getPosVector();
            mBattleStillTicks = 0;
        }
    } else {
        mStillPos = *mObject->getPosVector();
        mBattleStillTicks = 0;
    }

    if ((getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_LOCK_ACTIVE) && !(mMoveFlags & MOVE_IN_LOCK_AREA)) {
        if (getGimmickGlobal()->probeLockAccept(mObject->getPosVector()) != 0) {
            mMoveFlags |= MOVE_IN_LOCK_AREA;
        } else {
            mMoveFlags |= MOVE_BATTLE_WARP;
        }
    }

    // --- warp next to the leader when stuck, too far away or asked to ---
    diff.sub(mLeaderPos, *mObject->getPosVector());
    if (mBattleStillTicks >= 210 || diff.lenSq() >= 10000.0f || (mMoveFlags & (MOVE_BATTLE_WARP | MOVE_WARP_REQUEST))) {
        if (mObject->getHp() <= 0.0f) {
            return;
        }
        mBattleStillTicks = 0;
        cf::CfSpawnPose pose(ml::CVec3(mLeaderPos), mLeaderRotY, 1, (u16)ml::math::mtRand(), 2.0f, 4.0f);
        ml::CVec3 spot;
        if (pose.place(&spot) == 0) {
            if (sColiManager->hitSegment(&mLeader->mColi,
                    mLeaderPos + ml::CVec3(0.0f, 2.0f, 0.0f),
                    mLeaderPos + ml::CVec3(0.0f, -2.0f, 0.0f), 2, 1, nullptr)) {
                ml::CVec3 hit = sColiManager->mHitPos;
                spot.y = hit.y + 0.2f;
            } else {
                return;
            }
        }

        if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_LOCK_ACTIVE) {
            if (getGimmickGlobal()->probeLockAccept(&spot) == 0) {
                return;
            }
            if (ensureLeaderWalker() && mLeaderWalker->findNodeAt(&mLeaderPos, 0.0f, 0.0f)) {
                if (!mLeaderWalker->updateWalker(&mLeaderPos, &spot, 0.0f, 0.0f, 1)) {
                    return;
                }
            }
        }

        if (probeSegment(mLeaderPos + ml::CVec3(0.0f, 0.8f, 0.0f),
                spot + ml::CVec3(0.0f, 0.8f, 0.0f), SCN_COLI_SKIP_PC | SCN_COLI_WATER) != 0) {
            return;
        }
        mMoveFlags &= ~(MOVE_BATTLE_WARP | MOVE_WARP_REQUEST);
        mObject->warp(&spot);
        mObject->setTransparency(1.0f);
        mObject->fadeIn(20.0f);
        if (mObject->getMainAnimTarget() != nullptr) {
            mObject->getMainAnimTarget()->mDrift = ml::CVec3::zero;
        }
        this->clearNodeFlags();
        releaseLeaderWalker();
    }
}

// Direction of the walk to mGoal, with a detour when something is in the way for 15 updates: back off three units, then
// look for a free spot five units to the side and walk there. 0 when the walk map knows no way.
int cf::CtrlMovePC::updateWalk() {
    u16 level;
    u16 pathLevel;
    const ml::CVec3* goal = &mGoal;

    if (mMoveFlags & MOVE_DETOUR) {
        // ---- detour: walk to the side spot in mDetourPos ----
        goal = &mDetourPos;
        if (mMoveFlags & (MOVE_DETOUR_BACK | MOVE_DETOUR_SIDE)) {
            mDetourTicks++;
            if (mDetourTicks >= 30 && (mDetourTicks & 0xF) == 15) {
                if (sColiManager->isPointInside(mObject->getColi(),
                        *goal + ml::CVec3(0.0f, 0.5f, 0.0f), 0, 0)) {
                    mDetourTicks = 120;
                }
            }
            if (mDetourTicks >= 120) {
                mMoveFlags &= ~MOVE_DETOUR_ALL;
                mDetourTicks = 0;
            } else {
                ml::CVec3 diff;
                diff.sub(*mObject->getPosVector(), mDetourPos);
                if (mMoveFlags & MOVE_DETOUR_BACK) {
                    if (diff.x * diff.x + diff.z * diff.z <= 2.25f) {
                        mDetourTicks = 0;
                        mMoveFlags |= MOVE_DETOUR_SEARCH;
                        mMoveFlags &= ~MOVE_DETOUR_BACK;
                    }
                } else {
                    if (diff.x * diff.x + diff.z * diff.z <= 1.0f) {
                        mDetourTicks = 0;
                        mMoveFlags &= ~MOVE_DETOUR_ALL;
                    }
                }
            }
        }

        if (mMoveFlags & MOVE_DETOUR_SEARCH) {
            // Look for a free spot 5.0 ahead, left then right of our heading.
            level = mLeader->mColi.mLevel;
            mLeader->mColi.setLevel(level - 3);
            int blocked = 1;
            for (int i = 0; i < 2; i++) {
                f32 side = (i & 1) ? 1.0f : -1.0f;
                f32 angle = mDetourRotY
                          + side * (ml::quarterpi + 0.5f * ml::quarterpi * (mDetourTicks & 1));
                ml::CVec3 dir(ml::math::sin(angle), 0.0f, ml::math::cos(angle));
                ml::CVec3 from(mObject->getPosVector()->x,
                               0.5f + mObject->getPosVector()->y,
                               mObject->getPosVector()->z);
                ml::CVec3 spot = from + dir * 5.0f;
                if (!sColiManager->hitSegment(&mObject->mColi, from, spot, 0, 0,
                        &sEneColiProbeBuffer)) {
                    if (this->followRoute(&spot, 1)) {
                        mMoveFlags &= ~MOVE_DETOUR_SEARCH;
                        mMoveFlags |= MOVE_DETOUR_SIDE;
                        mDetourTicks = 0;
                        blocked = 0;
                        mDetourPos = spot;
                        break;
                    }
                }
            }
            mLeader->mColi.setLevel(level);
            if (blocked != 0) {
                if (++mDetourTicks >= 2) {
                    mMoveFlags &= ~MOVE_DETOUR_ALL;
                    mDetourTicks = -60;
                }
                ml::CVec3 diff;
                diff.sub(*mObject->getPosVector(), mDetourPos);
                if (diff.x * diff.x + diff.z * diff.z <= 0.25f) {
                    goal = &mGoal;
                }
            }
        }
        mMoveFlags &= ~MOVE_GOAL_IS_LEADER;
    } else {
        // ---- direct way: start a detour after 15 blocked updates ----
        pathLevel = mLeader->mColi.mLevel;
        mLeader->mColi.setLevel(pathLevel - 3);
        if (mFacing.x || mFacing.z) {
            ml::CVec3 from(mObject->getPosVector()->x,
                           0.5f + mObject->getPosVector()->y,
                           mObject->getPosVector()->z);
            if (sColiManager->hitSegment(&mObject->mColi, from,
                    from + mFacing * 2.0f, 0, 0, &sEneColiProbeBuffer)) {
                if (mDetourTicks++ >= 15) {
                    mDetourTicks = 0;
                    mDetourRotY = ml::math::atan2Rad(mFacing.x, mFacing.z);
                    f32 angle = mDetourRotY + ml::pi;
                    ml::CVec3 back(ml::math::sin(angle), 0.0f, ml::math::cos(angle));
                    mDetourPos = *mObject->getPosVector() + back * 3.0f;
                    if (this->followRoute(&mDetourPos, 1)) {
                        goal = &mDetourPos;
                        mMoveFlags |= MOVE_DETOUR | MOVE_DETOUR_BACK;
                        mMoveFlags &= ~MOVE_GOAL_IS_LEADER;
                    }
                }
            } else {
                mDetourTicks = 0;
            }
        } else {
            mDetourTicks = 0;
        }
        mLeader->mColi.setLevel(pathLevel);
    }

    // ---- straight to the goal when the walk node can go there ----
    if (mWalker != nullptr) {
        if (mWalker->updateWalker(mCtrl->mMoveObj->getPosVector(), goal,
                0.0f, 0.0f, 1)) {
            mMoveFlags &= ~MOVE_STOPPED;
            ml::CVec3 dir;
            dir = *goal - *mCtrl->mMoveObj->getPosVector();
            if (dir.x || dir.y || dir.z) {
                dir.normalizeSub();
            }
            ml::CVec3 out;
            out.x = mTurnRate * (dir.x - mVelocity.x) + mVelocity.x;
            out.z = mTurnRate * (dir.z - mVelocity.z) + mVelocity.z;
            out.y = 0.0f;
            if (out.x || out.y || out.z) {
                out.normalizeSub();
                if (mTurnRate <= 0.15f) {
                    probeGroundAhead(out);
                    if (mWayFlags & WAY_NO_GROUND) {
                        // No ground ahead: turn faster and slow down.
                        out.x = 0.6f * (dir.x - mVelocity.x) + mVelocity.x;
                        out.z = 0.6f * (dir.z - mVelocity.z) + mVelocity.z;
                        out.y = 0.0f;
                        mWayFlags |= WAY_SLOW_DOWN;
                        if (out.x || out.y || out.z) {
                            out.normalizeSub();
                        }
                    }
                }
            }
            mVelocity = out;
            mFacing = out;
            return 1;
        }
    }

    if (mMoveFlags & MOVE_STOPPED) {
        mMoveFlags &= ~MOVE_STOPPED;
        if (this->updateMove(&mFacing, goal, 0, 0) != 0) {
            return 1;
        }
        mWayFlags |= WAY_NO_ROUTE;
        return 0;
    } else {
        if (this->updateMove(&mFacing, goal, 1, 1) != 0) {
            return 1;
        }
        mWayFlags |= WAY_NO_ROUTE;
        return 0;
    }
}

// State: picks the goal of the walk, a free spot on our side of the leader or his own position, and goes on with
// updateApproach.
int cf::CtrlMovePC::enterApproach() {
    mApproachTicks = 0;
    mMoveFlags &= ~MOVE_GOAL_IS_LEADER;
    if (mWayFlags & WAY_CLIMBING) {
        mStateFunc = &cf::CtrlMovePC::steerToGoal;
        mClimbTicks = 0;
        steerToGoal();
    } else {
        if (mMoveFlags & MOVE_FIXED_GOAL) {
            mGoal = mFixedGoal;
        } else {
            ml::CVec3 pos = mLeaderPos;
            cf::CfSpawnPose info(pos, mLeaderRotY, 6, mLeaderSide, 2.0f, 0.0f);
            if (info.place(&mGoal) != 0) {
                if (!(mMoveFlags & MOVE_GOAL_IS_LEADER)) {
                    if (ensureLeaderWalker() && !mLeaderWalker->updateWalker(&mLeaderPos, &mGoal, 0.0f, 0.0f, 1)) {
                        mGoal = mLeaderPos;
                        mMoveFlags |= MOVE_GOAL_IS_LEADER;
                    }
                }
            } else {
                mGoal = mLeaderPos;
                mMoveFlags |= MOVE_GOAL_IS_LEADER;
            }
        }

        if (updateWalk() == 0 && !(mMoveFlags & MOVE_FIXED_GOAL)) {
            mGoal = mLeaderPos;
            mMoveFlags |= MOVE_GOAL_IS_LEADER;
        }
        mStateFunc = &cf::CtrlMovePC::updateApproach;
        mMoveFlags |= MOVE_WALK_UPDATED;
        updateApproach();
        mMoveFlags &= ~MOVE_WALK_UPDATED;
    }
    return 0;
}

// State: walks to the goal and picks a new one every 12 updates. The speed depends on the distance, on how the leader walks
// and on the ground ahead.
int cf::CtrlMovePC::updateApproach() {
    if (mApproachTicks++ > 12) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    // Distance that counts as arrival; near the leader himself stayNearLeader takes over.
    u32 moveFlags = mMoveFlags;
    f32 radius;
    if (moveFlags & MOVE_FIXED_GOAL) {
        if (mWayFlags & WAY_LEADER_CLIMBS) {
            // He climbs: wait below (updateFollow) when we are near him, or near the other member who is nearer to him.
            radius = 0.4f;
            int follow = 0;
            if (mLeaderDist > 3.5f) {
                ml::CVec3 diff;
                for (int i = 1; i < 3; i++) {
                    cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
                    if (p == nullptr || mPartySlot == i) {
                        continue;
                    }
                    if (diff.sub(*p->getPosVector(), mLeaderPos).lenSq() <= mLeaderDist * mLeaderDist) {
                        if (diff.sub(*p->getPosVector(), *mObject->getPosVector()).lenSq() <= 12.25f) {
                            follow = 1;
                        }
                    }
                    break;
                }
            } else {
                follow = 1;
            }
            if (follow) {
                mStateFunc = &cf::CtrlMovePC::updateFollow;
                updateFollow();
                return 0;
            }
        } else {
            if (moveFlags & MOVE_TO_SAFE_SPOT) {
                mTurnRate = 0.25f;
                radius = 0.5f;
            } else {
                radius = 0.1f;
            }
            if (mLeaderDist <= 0.8f) {
                mStateFunc = &cf::CtrlMovePC::stayNearLeader;
            }
        }
    } else if (moveFlags & MOVE_DRIFTING) {
        radius = 1.0f;
        f32 limit;
        if (moveFlags & MOVE_BLOWN_ALONG) {
            limit = 6.0f * 1.2f;
        } else {
            limit = 6.0f;
        }
        if (mLeaderDist <= limit) {
            mStateFunc = &cf::CtrlMovePC::stayNearLeader;
        }
    } else if (moveFlags & MOVE_GOAL_IS_LEADER) {
        radius = 4.0f * mPartySlot;
        if (mLeaderDist <= radius) {
            mStateFunc = &cf::CtrlMovePC::stayNearLeader;
        }
    } else {
        radius = 1.0f;
        if (mLeaderDist <= 2.0f) {
            mStateFunc = &cf::CtrlMovePC::stayNearLeader;
        }
    }

    // --- distance to the goal ---
    ml::CVec3 delta;
    delta.sub(*mObject->getPosVector(), mGoal);
    f32 dist2;
    if (delta.y * delta.y <= 9.0f || (mWayFlags & WAY_LEADER_CLIMBS)) {
        dist2 = delta.x * delta.x + delta.z * delta.z;      // horizontal only
    } else {
        dist2 = delta.lenSq();
    }

    if (dist2 >= radius * radius) {
        // --- speed of this update ---
        u32 flags = mMoveFlags;
        f32 spd = 1.0f;
        if (!(flags & MOVE_FIXED_GOAL)) {
            if (dist2 < (4.0f + radius) * (4.0f + radius)) {
                if (!(flags & MOVE_WAS_FAR)) {
                    if (flags & MOVE_NEAR_FAST) {
                        spd = 0.4f;
                        if (++mNearFastTicks > 30) {
                            mNearFastTicks = 30;
                            if (dist2 < (1.0f + radius) * (1.0f + radius)) {
                                mNearFastTicks = 0;
                                mMoveFlags = flags & ~MOVE_NEAR_FAST;
                            }
                        }
                    } else {
                        if (dist2 > (3.0f + radius) * (3.0f + radius)) {
                            mMoveFlags = flags | MOVE_NEAR_FAST;
                        }
                        mNearFastTicks = 0;
                        spd = 0.2f;
                    }
                } else if (flags & MOVE_LEADER_SLOW) {
                    f32 range = 2.0f + radius;
                    if (dist2 < range * range) {
                        spd = 0.3f * (nw4r::math::FSqrt(dist2) / range) + 0.1f;
                    }
                }
            } else {
                mMoveFlags = flags | MOVE_WAS_FAR;
                if (dist2 > 64.0f) {
                    spd = 0.1f * (nw4r::math::FSqrt(dist2) - 8.0f) + 1.0f;
                    mTurnRate = 0.25f;
                    if (spd > 1.5f) {
                        spd = 1.5f;
                    }
                }
            }

            // Arrived earlier: stand still until the goal moves away again.
            if (mMoveFlags & MOVE_ARRIVED) {
                spd = 0.0f;
                if (dist2 >= (1.0f + radius) * (1.0f + radius)) {
                    mMoveFlags &= ~(MOVE_ARRIVED | MOVE_NEAR_FAST | MOVE_WAS_FAR);
                }
            }
        }

        // --- the second member starts 15 or 30 updates later ---
        if (mWayFlags & WAY_BEHIND_OTHER) {
            if (spd) {
                mStartDelay++;
                if (mMoveFlags & MOVE_LEADER_FAST) {
                    if (mStartDelay < 15) {
                        spd = 0.0f;
                    } else {
                        mStartDelay = 30;
                    }
                } else {
                    if (mStartDelay < 30) {
                        spd = 0.0f;
                    } else {
                        mStartDelay = 30;
                    }
                }
            } else {
                mStartDelay = 0;
            }
        }

        if (spd) {
            if (!(mMoveFlags & MOVE_WALK_UPDATED)) {
                updateWalk();
            }
            if (mWayFlags & WAY_SLOW_DOWN) {
                spd = 0.1f;
            }
            probeGroundAhead(mFacing);

            // No ground ahead: wait, then look for a new spot.
            if (mWayFlags & WAY_NO_ROUTE) {
                if (mLeaderJumpTicks < 50) {
                    if (mWayFlags & WAY_NO_GROUND) {
                        spd = 0.0f;
                        if (++mNoGroundTicks >= 90) {
                            mNoGroundTicks = 0;
                            requestReposition();
                        }
                    } else {
                        mNoGroundTicks = 0;
                    }
                }
            } else {
                mNoGroundTicks = 0;
            }

            if ((mWayFlags & WAY_DAMAGE_FLOOR) && !(mWayFlags & WAY_SAFE_WAITS)
                && !(mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))
                && (mLeader->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))) {
                mCtrl->setMoveRate(0.0f);
                return 0;
            }

            if (spd >= 0.5f) {
                if (checkShortStall()) {
                    spd = 0.0f;
                }
            } else {
                mShortStallTicks = 0;
            }
            if (checkLongStall()) {
                spd = 0.0f;
            }

            this->setFacing(&mFacing, spd);
            return 0;
        }
    } else {
        // Arrived: at the climbing wall go on into it.
        if (mWayFlags & WAY_LEADER_CLIMBS) {
            f32 ang = findWallAngle();
            mFacing.x = ml::math::sin(ang);
            mFacing.z = ml::math::cos(ang);
            this->setFacing(&mFacing, 0.2f);
            return 0;
        }
        mMoveFlags |= MOVE_ARRIVED;
        mStartDelay = 0;
    }

        stopWalk();
    return 0;
}

// State: moves on straight ahead during the jump.
int cf::CtrlMovePC::jumpAhead() {
    if (mMoveFlags & MOVE_JUMPS) {
        mFacing.y = 0.0f;
        f32 s = mObject->getRotY();
        mFacing.x = ml::math::sin(s);
        f32 c = mObject->getRotY();
        mFacing.z = ml::math::cos(c);
        this->setFacing(&mFacing, 1.0f);
    } else {
        mStateFunc = &cf::CtrlMovePC::updateApproach;
        mCtrl->setMoveRate(0.0f);
    }
    return 0;
}

// State while we climb: keeps two to three units away from the leader, or from the other member when that one is between us.
// Climbs level or straight up and down, and changes over where the wall ends.
int cf::CtrlMovePC::steerToGoal() {
    if (!(mWayFlags & WAY_CLIMBING)) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        mClimbTicks = 0;
        return 1;
    }

    ml::CVec3 goalSel;
    if (mMoveFlags & MOVE_FIXED_GOAL) {
        goalSel = mFixedGoal;
    } else {
        goalSel = mLeaderPos;
    }
    ml::CVec3 goal;
    goal = goalSel;

    ml::CVec3 dGoal;
    dGoal.sub(*mObject->getPosVector(), goal);
    int moves = 0;
    ml::CVec3 dSelf;
    dSelf.sub(*mObject->getPosVector(), mLeaderPos);
    f32 dist = dSelf.lenSq();

    // The other member, when it is nearer to the leader; of two equal ones the second one gives way.
    cf::CfObjectMove* best = nullptr;
    for (int i = 1; i < 3; i++) {
        cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
        if (p == nullptr || mPartySlot == i) {
            continue;
        }
        ml::CVec3 diff;
        diff.sub(*p->getPosVector(), mLeaderPos);
        f32 other = diff.lenSq();
        if (dist > other || (dist == other && mPartySlot == 2)) {
            best = p;
        }
        break;
    }

    if (best != nullptr) {
        ml::CVec3 diff;
        f32 other = diff.sub(*mObject->getPosVector(), *best->getPosVector()).lenSq();
        if (dist > other) {
            dist = other;
            dSelf = diff;
        }
    }

    f32 spd = 1.0f;
    f32 slopeK = 0.333f; // climbs level while the way up or down is this much shorter
    if (mWayFlags & WAY_ADJUST) {
        if (mWayFlags & WAY_ADJUST_CLOSER) {
            if (dist >= 9.0f) {
                if (!(mMoveFlags & MOVE_FIXED_GOAL) && best != nullptr) {
                    dGoal = dSelf;
                }
                moves = 1;
            } else {
                mWayFlags &= ~(WAY_ADJUST | WAY_ADJUST_CLOSER);
            }
        } else if (dist <= 9.0f) {
            // Too close: aim the opposite way from the goal.
            dGoal = -dSelf;
            spd = 1.2f;
            slopeK = 0.6f;
            moves = 1;
        } else {
            mWayFlags &= ~WAY_ADJUST;
        }
    } else if (dist >= 3.3f * 3.3f) {
        if (!(mMoveFlags & MOVE_FIXED_GOAL) && best != nullptr) {
            dGoal = dSelf;
        }
        mWayFlags |= WAY_ADJUST | WAY_ADJUST_CLOSER;
        moves = 1;
    } else if (!(mMoveFlags & MOVE_LEADER_SLOW)) {
        if (dist <= 2.3f * 2.3f) {
            mWayFlags |= WAY_ADJUST;
            dGoal = -dSelf;
            spd = 1.2f;
            slopeK = 0.6f;
            moves = 1;
        }
    }

    if (moves != 0) {
        if (!(mWayFlags & WAY_LEADER_CLIMBS)) {
            if (mStillTicks >= 30) {
                if (mClimbTicks++ >= 60) {
                    mClimbTicks = 0;
                    requestReposition();
                    return 1;
                }
            }
        }

        // --- steer: rotate the facing toward the approach vector ---
        ml::CVec3 facing(ml::math::sin(mObject->getRotY()), 0.0f,
                         ml::math::cos(mObject->getRotY()));
        ml::CVec3 right;
        facing.cross(right, ml::CVec3(0.0f, 1.0f, 0.0f));
        // Right vector is flattened onto the XZ plane before normalizing.
        right.y = 0.0f;
        right.normalizeSub();

        ml::CVec3 work = dGoal;
        f32 flat = dGoal.x * dGoal.x + dGoal.z * dGoal.z;   // horizontal length^2
        if (0.25f >= flat) {
            work.x = work.z = 0.0f;
            mWayFlags &= ~WAY_HOLD_STEER_DIR;
        } else if (mWayFlags & WAY_HOLD_STEER_DIR) {
            // The wall ended in the other direction: keep this one for a while.
            work = mHeldSteerDir;
            if (--mHoldSteerTicks <= 0) {
                mHoldSteerTicks = 0;
                mWayFlags &= ~WAY_HOLD_STEER_DIR;
            }
        } else {
            f32 k;
            if (mWayFlags & WAY_STEER_LEVEL) {
                k = 1.0f;
            } else {
                k = slopeK;
                slopeK = 1.0f;
            }
            f32 run = nw4r::math::FSqrt(flat);
            if (run * k < slopeK * ml::math::abs(dGoal.y)) {
                // Straight up or down; level when there is no wall.
                int hit = 1;
                work.x = work.z = 0.0f;
                ml::CVec3 dir = work;
                dir.normalizeSub();
                ml::CVec3 from = *mObject->getPosVector() - dir * 0.3f;
                if (probeSegment(from - facing, from + facing, 0, SCN_COLI_CLIMB) == 0) {
                    if (dGoal.x || dGoal.z) {
                        hit = 0;
                        work.x = dGoal.x;
                        work.z = dGoal.z;
                        work.y = 0.0f;
                    }
                }
                mWayFlags &= ~WAY_STEER_LEVEL;
                if (hit == 0) {
                    mHeldSteerDir = work;
                    mWayFlags |= WAY_HOLD_STEER_DIR;
                    mHoldSteerTicks = 60;
                }
            } else {
                // Level; up or down when there is no wall.
                int hit = 1;
                work.y = 0.0f;
                ml::CVec3 dir = work;
                dir.normalizeSub();
                ml::CVec3 from = *mObject->getPosVector() - dir * 0.3f;
                if (probeSegment(from - facing, from + facing, 0, SCN_COLI_CLIMB) == 0) {
                    if (dGoal.y) {
                        hit = 0;
                        work.x = work.z = 0.0f;
                        work.y = dGoal.y;
                    }
                }
                mWayFlags |= WAY_STEER_LEVEL;
                if (hit == 0) {
                    mHeldSteerDir = work;
                    mWayFlags |= WAY_HOLD_STEER_DIR;
                    mHoldSteerTicks = 60;
                }
            }
        }

        // --- commit the steer direction ---
        work.normalizeSub();
        mFacing.y = 0.0f;
        mFacing.x = facing.x * -work.y;
        mFacing.z = facing.z * -work.y;
        f32 side = nw4r::math::FSqrt(work.x * work.x + work.z * work.z);
        if (work.x * right.x + work.z * right.z >= 0.0f) {
            side = -side;
        }
        mFacing.x += right.x * side;
        mFacing.z += right.z * side;
        this->setFacing(&mFacing, spd);
        return 0;
    }

    mClimbTicks = 0;
    stopWalk();
    return 0;
}

// State while the leader climbs: waits for him, and steps back from him or the other member when they come too near.
int cf::CtrlMovePC::updateFollow() {
    if ((mMoveFlags & MOVE_FIXED_GOAL) && !(mWayFlags & WAY_CLIMBING)) {
        ml::CVec3 goal = mLeaderDir;
        f32 bestLen = mLeaderDist;

        for (int i = 1; i < 3; i++) {
            cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
            if (p != nullptr && mPartySlot != i) {
                ml::CVec3 d;
                if (d.sub(*p->getPosVector(), mLeaderPos).lenSq() <= mLeaderDist * mLeaderDist) {
                    // The other member is nearer to him: keep away from that one.
                    bestLen = nw4r::math::FSqrt(
                        d.sub(*p->getPosVector(), *mObject->getPosVector()).lenSq());
                    if (bestLen) {
                        goal = d / bestLen;
                    }
                }
                break;
            }
        }

        if (bestLen < 4.0f) {
            if (bestLen < 3.0f) {
                if (mMoveFlags & MOVE_STEP_ASIDE) {
                    ml::CVec3 dir = *mObject->getPosVector() - goal;
                    if (this->followRoute(&dir, 1)) {
                        this->chaseTarget(&mFacing, &dir);
                        this->setFacing(&mFacing, 0.2f);
                        return 0;
                    }
                } else if (bestLen < 2.2f) {
                    mMoveFlags |= MOVE_STEP_ASIDE;
                }
            } else {
                mMoveFlags &= ~MOVE_STEP_ASIDE;
            }

            stopWalk();
            return 0;
        }
    }

    mMoveFlags &= ~MOVE_STEP_ASIDE;
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    return 0;
}

// State: puts the member on a free spot next to the leader, on the wall when he climbs. The first try is our side of him, the
// next ones are random.
int cf::CtrlMovePC::updateReposition() {
    mMoveFlags |= MOVE_REPOSITION;
    mCtrl->setMoveRate(0.0f);

    // Not while it starts or ends a climb.
    cf::CActParamAnimGame* sub = (mObject)->getMainAnimTarget();
    if (sub != nullptr) {
        u16 fl = sub->mClimbFlags;
        if ((fl & cf::CActParamAnimGame::CLIMB_ON) != 0 || (fl & cf::CActParamAnimGame::CLIMB_OFF) != 0) {
            return 0;
        }
    }

    int onWater = 0;
    f32 radius;
    f32 height;            // ground under the water
    ml::CVec3 goal;

    if (mWayFlags & WAY_LEADER_CLIMBS) {
        // He climbs: a spot on the wall around him.
        ml::CVec3 target = mLeaderPos;
        f32 angle;
        if (!(mMoveFlags & MOVE_REPOSITION_RETRY)) {
            mMoveFlags |= MOVE_REPOSITION_RETRY;
            if (mLeaderSide == 1) {
                angle = ml::quarterpi;
            } else {
                angle = -ml::quarterpi;
            }
            radius = 1.8f;
        } else {
            angle = ml::math::degToRad(ml::math::mtRand(360));
            radius = 3.0f * (0.1f * (f32)ml::math::mtRand(10))
                     + 2.4f;
        }

        // From below him, turned by `angle` on the wall.
        ml::CVec3 v(0.0f, -1.0f, 0.0f);
        ml::CMat34 mat;
        mat.setRotY(mLeaderRotY);
        mat.addRotZ(angle);
        nw4r::math::VEC3TransformNormal(v, mat, v);
        v *= radius;
        target += v;

        f32 leaderCos = ml::math::cos(mLeaderRotY);
        f32 leaderSin = ml::math::sin(mLeaderRotY);
        ml::CVec3 facing(leaderSin, 0.0f, leaderCos);
        if (probeSegment(target - facing, target + facing, 0, SCN_COLI_CLIMB) != 0) {

        // The other member may not be there.
        int clear = 1;
        for (int i = 1; i < 3; i++) {
            cf::CfObjectActor* p = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
            if (p == nullptr || mObject == p) {
                continue;
            }
            ml::CVec3* pp = p->getPosVector();
            v.sub(*pp, target);
            if (v.x * v.x + v.z * v.z < 0.7f * 0.7f
                && ml::math::abs(v.y) < 2.0f) {
                clear = 0;
            }
            break;
        }
        if (clear != 0) {

        ScnColi_CopyHitNormal(&v, 0);
        v.y = 0.0f;
        v.normalizeSub();
        ScnColi_CopyHitPos(&goal, 0);
        goal += v * 0.4f;
        mFarTicks = 0;
        mStateFunc = &cf::CtrlMovePC::climbOn;
        mClimbTicks = 0;
        } else {
            return 0;
        }
        } else {
            return 0;
        }
    } else {
        if (!(mMoveFlags & MOVE_REPOSITION_RETRY)) {
            mMoveFlags |= MOVE_REPOSITION_RETRY;
            cf::CfSpawnPose sidePose(ml::CVec3(mLeaderPos), mLeaderRotY, 6, mLeaderSide, 2.0f, 0.0f);
            mFarTicks = 0;
            sidePose.mCheckSlope = 1;
            if (sidePose.place(&goal) == 0) {
                return 0;
            }
            if (sidePose.mOnWater != 0) {
                height = sidePose.mFloorY;
                onWater = 1;
            }
        } else {
            cf::CfSpawnPose nearPose(ml::CVec3(mLeaderPos), mLeaderRotY, 1, (u16)ml::math::mtRand(), 2.0f, 4.0f);
            s16 cnt = mFarTicks;
            mFarTicks = (s16)(cnt + 1);
            if (cnt <= 3) {
                nearPose.mCheckSlope = 1;
            } else {
                mFarTicks = 5;
            }
            if (nearPose.place(&goal) == 0) {
                // No free spot: the ground under the leader.
                if (sColiManager->hitSegment(&mLeader->mColi,
                        mLeaderPos + ml::CVec3(0.0f, 2.0f, 0.0f),
                        mLeaderPos + ml::CVec3(0.0f, -2.0f, 0.0f), 2, 1, nullptr)) {
                    ml::CVec3 hit = sColiManager->mHitPos;
                    goal.y = hit.y + 0.2f;
                } else {
                    return 0;
                }
            } else if (nearPose.mOnWater != 0) {
                height = nearPose.mFloorY;
                onWater = 1;
            }
        }
        // Nothing may be between the leader and the spot.
        if (probeSegment(mLeaderPos + ml::CVec3(0.0f, 0.8f, 0.0f),
                goal + ml::CVec3(0.0f, 0.8f, 0.0f), SCN_COLI_SKIP_PC | SCN_COLI_WATER) != 0) {
            return 0;
        }
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    mObject->mColi.setLevel(100);
    if (onWater != 0) {
        if (goal.y - height >= 1.8f) {
            goal.y -= 1.8f;
        } else {
            goal.y = height;
        }
    }
    mFarTicks = 0;
    mFarStillTicks = 0;
    mLeaderJumpTicks = 0;
    mShortStallTicks = 0;
    mStillTicks = 0;
    mWarpPause = 30;
    mStillPos = goal;
    mFarPos = goal;

    mObject->warp(&goal);
    mObject->snapRotY(mLeaderRotY);
    mObject->setTransparency(1.0f);
    mObject->fadeIn(20.0f);

    if (mObject->getMainAnimTarget() != nullptr) {
        mObject->getMainAnimTarget()->setAnimVelocity(&ml::CVec3::zero);
        mObject->getMainAnimTarget()->mDrift = ml::CVec3::zero;
    }
    this->clearNodeFlags();
    releaseLeaderWalker();
    mMoveFlags &= ~(MOVE_REPOSITION | MOVE_NO_ROOM | MOVE_WARP_REQUEST | MOVE_REPOSITION_RETRY);
    return 0;
}

// State near the leader: stands still until he is too far away again, and steps aside when he comes too close.
int cf::CtrlMovePC::stayNearLeader() {
    int stands = 1;

    if (mWayFlags & WAY_AT_SAFE_SPOT) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        stands = 0;
    } else if (mMoveFlags & MOVE_FIXED_GOAL) {
        if ((mMoveFlags & MOVE_TO_SAFE_SPOT) && !(mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))
                && (mLeader->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))) {
            if (mLeaderDist > 20.0f) {
                mStateFunc = &cf::CtrlMovePC::enterApproach;
                stands = 0;
            }
        } else if (mLeaderDist > 1.0f) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            stands = 0;
        }
    } else if (mMoveFlags & MOVE_DRIFTING) {
        f32 limit;
        if (mMoveFlags & MOVE_BLOWN_ALONG) {
            // Being pushed by the animation while away from the leader: turn back at slopes.
            if (mLeaderDist >= 2.0f) {
                cf::CActParamAnimGame* anim = mObject->getMainAnimTarget();
                if (anim->mDrift.x * anim->mDrift.x + anim->mDrift.z * anim->mDrift.z >= 9.0f) {
                    ml::CVec3 dir;
                    dir.x = anim->mDrift.x;
                    dir.z = anim->mDrift.z;
                    dir.y = 0.0f;
                    if (dir.x || dir.y || dir.z) {
                        dir.normalizeSub();
                        ml::CVec3 probe = *mObject->getPosVector() + dir;
                        probe.y += 1.0f;
                        if (ScnColi_QueryVertical(&probe, -3.0f, ScnColi_slopeCos45, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0) != 0
                            && ScnColi_HitHasFlag(SCN_COLI_SLIPPERY, 0)) {
                            dir = -dir;
                            this->lerpVelocity(&dir);
                            mFacing = dir;
                            this->setFacing(&mFacing, 1.0f);
                            stands = 0;
                        }
                    }
                }
            }
            limit = 12.0f;
        } else {
            limit = 11.0f;
        }
        if (mLeaderDist > limit) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            stands = 0;
        }
    } else if (mMoveFlags & MOVE_GOAL_IS_LEADER) {
        if (mLeaderDist > 4.0f * mPartySlot + 3.0f) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            stands = 0;
        }
    } else if (mLeaderDist > 4.0f) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        stands = 0;
    }

    if (stands) {
        if (mLeaderDist < 2.0f) {
            if (mMoveFlags & MOVE_STEP_ASIDE) {
                ml::CVec3 dir = *mObject->getPosVector() - mLeaderDir;
                this->chaseTarget(&mFacing, &dir);
                dir = *mObject->getPosVector() + mFacing * 0.8f;
                dir.y += 2.0f;
                int clear = 0;
                if (ScnColi_QueryVertical(&dir, -4.0f, ScnColi_slopeCos45, SCN_COLI_SKIP_PC, 0, 0) != 0) {
                    if (!ScnColi_HitHasFlag(SCN_COLI_DAMAGE, 0)
                        || (mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))) {
                        clear = 1;
                    }
                }
                if (clear) {
                    this->setFacing(&mFacing, 0.2f);
                    stands = 0;
                    mNoRoomTicks = 0;
                    mMoveFlags &= ~MOVE_NO_ROOM;
                } else if (mNoRoomTicks++ >= 60) {
                    mMoveFlags &= ~MOVE_NO_ROOM;
                    mNoRoomTicks = 60;
                } else {
                    mMoveFlags |= MOVE_NO_ROOM;
                }
            } else if (mLeaderDist < 1.5f) {
                mNoRoomTicks = 0;
                mMoveFlags |= MOVE_STEP_ASIDE;
            }
        } else {
            mMoveFlags &= ~MOVE_STEP_ASIDE;
            mNoRoomTicks = 0;
        }
    } else {
        mMoveFlags &= ~MOVE_STEP_ASIDE;
        mNoRoomTicks = 0;
    }

    int isDry = 1;
    if (mObject->getMainAnimTarget() != nullptr) {
        u32 moving = mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_IN_WATER);
        isDry = !moving;
    }
    if ((mMoveFlags & MOVE_NO_ROOM) && isDry) {
        mObject->mColi.setLevel(101);
    } else {
        mObject->mColi.setLevel(100);
    }

    mStartDelay = 0;
    if (stands) {
        stopWalk();
    }
    return 0;
}

// State: stands for eight updates, then jumps.
int cf::CtrlMovePC::waitToJump() {
    s16 v = mShortStallTicks;
    mShortStallTicks = (s16)(v + 1);
    if (v >= 8) {
        mShortStallTicks = 0;
        mCtrl->mInputFlags |= CActInput::INPUT_JUMP;
        mStateFunc = &cf::CtrlMovePC::jumpAhead;
    }
    mCtrl->setMoveRate(0.0f);
    return 0;
}

// State: stands still until the leader moves, or a new spot next to him is due when he is 36 units away.
int cf::CtrlMovePC::waitForLeader() {
    if ((mMoveFlags & MOVE_LEADER_STILL) == 0) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    } else {
        if (mLeaderDist >= 36.0f) {
            requestReposition();
        }
    }
    stopWalk();
    return 0;
}

// State after a warp to the wall: walks on for up to 30 updates until it climbs.
int cf::CtrlMovePC::climbOn() {
    s16 old = mClimbTicks;
    mClimbTicks = (s16)(old + 1);
    if (old < 30) {
        cf::CActParamAnimGame* sub = mObject->getMainAnimTarget();
        u16 flag = sub->mClimbFlags;
        if ((flag & cf::CActParamAnimGame::CLIMB_ACTIVE) == 0) {
            f32 a = mObject->getRotY();
            mFacing.x = ml::math::sin(a);
            f32 b = mObject->getRotY();
            mFacing.z = ml::math::cos(b);
            this->setFacing(&mFacing, 1.0f);
            return 0;
        }
    }
    mClimbTicks = 0;
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    return 0;
}

// Heading to the wall at the goal, looked for in four directions at two heights; our own heading when there is none. At the
// lower height it is the other way round.
f32 cf::CtrlMovePC::findWallAngle() {
    ml::CVec3 goal = mGoal;
    goal.y += 1.0f;
    for (int i = 0; i < 2; i++) {
        f32 ang = mObject->getRotY();
        for (int j = 0; j < 4; j++) {
            ml::CVec3 dir(2.0f * ml::math::sin(ang), 0.0f, 2.0f * ml::math::cos(ang));
            ml::CVec3 normal;
            ml::CVec3 start = goal - dir;
            ml::CVec3 end = goal + dir;
            if (probeSegment(start, end, 0, SCN_COLI_CLIMB) != 0) {
                ScnColi_CopyHitNormal(&normal, 0);
                if (i != 0) {
                    return ml::math::atan2Rad(normal.x, normal.z);
                }
                return ml::math::atan2Rad(-normal.x, -normal.z);
            }
            ang = ang + ml::halfpi;
        }
        goal.y -= 3.0f;
    }
    return mObject->getRotY();
}

// While the leader or the member stands on a damage floor: looks for a spot off it, in rings of eight directions around the
// member, 1 to 15 units wide and four probes per update, and makes it the fixed goal.
void cf::CtrlMovePC::updateSafeSpot() {
    if (mWayFlags & WAY_SAFE_SPOT_ACTIVE) {
        if (mLeaderDist >= 20.0f || (!(mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))
                && !(mLeader->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)))) {
            // Too far from the leader, or both are off the damage floor: drop the spot.
            mWayFlags &= ~(WAY_SAFE_SPOT_FOUND | WAY_SAFE_SPOT_ACTIVE);
            mWayFlags |= WAY_SAFE_TOO_FAR | WAY_SAFE_WAITS;
            mSafeSpotProbe = 0;
        } else {
            int hold = 1;
            if (mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)) {
                ml::CVec3 diff;
                diff.sub(*mObject->getPosVector(), mSafeSpot);
                if (diff.lenSq() <= 0.36f) {
                    hold = 0;
                    mWayFlags &= ~WAY_SAFE_SPOT_FOUND;
                    mWayFlags |= WAY_AT_SAFE_SPOT;
                }
            }
            mMoveFlags |= MOVE_FIXED_GOAL;
            mFixedGoal = mSafeSpot;
            if (hold) {
                mMoveFlags |= MOVE_TO_SAFE_SPOT;
                mFixedGoal = mSafeSpot;
                return;
            }
        }
    } else if (mWayFlags & WAY_SAFE_TOO_FAR) {
        mWayFlags |= WAY_SAFE_WAITS;
        if (mLeaderDist <= 5.0f) {
            mWayFlags &= ~WAY_SAFE_TOO_FAR;
        }
    } else if (mLeaderDist >= 8.0f) {
        mWayFlags |= WAY_SAFE_TOO_FAR | WAY_SAFE_WAITS;
    }

    if ((mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)) && !(mWayFlags & WAY_SAFE_TOO_FAR)) {
        if (mWayFlags & WAY_SAFE_SPOT_FOUND) {
            ml::CVec3 diff;
            diff.sub(mLeaderPos, mSafeSpot);
            if (diff.lenSq() <= 400.0f) {
                mSafeSpotProbe = 0;
                if (!(mMoveFlags & MOVE_FIXED_GOAL)) {
                    mMoveFlags |= MOVE_TO_SAFE_SPOT | MOVE_FIXED_GOAL;
                    mFixedGoal = mSafeSpot;
                }
                return;
            }
            mWayFlags &= ~WAY_SAFE_SPOT_FOUND;
        }

        // mSafeSpotProbe: direction in the low 3 bits, ring from bit 4 on.
        for (int i = 0; i < 4; i++) {
            if (mSafeSpotProbe < 15 << 4) {
                ml::CVec3 probe(*mObject->getPosVector());
                probe.y += 5.0f;
                f32 angle = (mSafeSpotProbe & 7) * ml::quarterpi;
                f32 radius = 1.0f + (mSafeSpotProbe >> 4);
                probe.x += radius * ml::math::sin(angle);
                probe.z += radius * ml::math::cos(angle);
                if (ScnColi_QueryVertical(&probe, -10.0f, 0.7071f, SCN_COLI_SKIP_PC, 0, 0) != 0
                    && !ScnColi_HitHasFlag(SCN_COLI_DAMAGE, 0)) {
                    f32 reach = 19.0f;
                    ml::CVec3 spot;
                    ScnColi_CopyHitPos(&spot, 0);
                    ml::CVec3 diff;
                    diff.sub(mLeaderPos, spot);
                    if (diff.lenSq() <= reach * reach && this->followRoute(&spot, 0)) {
                        mSafeSpot = spot;
                        mWayFlags |= WAY_SAFE_SPOT_FOUND | WAY_SAFE_SPOT_ACTIVE;
                        mSafeSpotProbe = 0;
                        return;
                    }
                }
                mSafeSpotProbe++;
            } else {
                mSafeSpotProbe = 0;
            }
        }
    } else {
        mSafeSpotProbe = 0;
        mWayFlags &= ~WAY_SAFE_SPOT_FOUND;
    }
}
