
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


// name-guess: take a move task from the game manager's pool unless one is held. The result is a bool that both callers
// test.
inline bool cf::CtrlMovePC::ensureTask() {
    if (mTask == nullptr) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm != nullptr) {
            CWalkerSet* pool = &gm->mNodePool;
            if (pool != nullptr && pool->mData != nullptr) {
                mTask = pool->allocFreeNode();
                if (mTask != nullptr) {
                    return true;
                }
            }
        }
    } else {
        return true;
    }
    return false;
}

// name-guess: give the held move-task node back to the game manager's pool.
// Inline: the same expansion appears at each reset.
inline void cf::CtrlMovePC::releaseTask() {
    if (mTask != nullptr) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm != nullptr) {
            CWalkerSet* p = &gm->mNodePool;
            if (p != nullptr) {
                p->releaseNode(mTask);
            }
        }
        mTask = nullptr;
    }
}

// name-guess: once per tick, look for ground half a unit ahead of our object (WAY_NO_GROUND: none, WAY_GROUND_ATTR:
// the ground found carries attribute 0x20000).
inline void cf::CtrlMovePC::probeGroundAhead(const ml::CVec3& dir) {
    if (!(mWayFlags & WAY_PROBED)) {
        mWayFlags |= WAY_PROBED;
        ml::CVec3 probe(mCtrl->mMoveObj->getPosVector()->x + 0.5f * dir.x,
                        2.0f + mCtrl->mMoveObj->getPosVector()->y,
                        mCtrl->mMoveObj->getPosVector()->z + 0.5f * dir.z);
        if (ScnColi_QueryVertical(&probe, -4.0f, 0.0f, 0x4a05, 0, 0) != 0) {
            if (ScnColi_HitHasFlag(0x20000, 0) != 0) {
                mWayFlags |= WAY_GROUND_ATTR;
            }
        } else {
            mWayFlags |= WAY_NO_GROUND;
        }
    }
}

// Constructor
CtrlMovePC::CtrlMovePC(CtrlPc* owner, CfObjectMove* obj) : CtrlMoveBase(owner) {

    mStateFunc = nullptr;
    this->resetState();

    mMoveFlags = MOVE_FIRST_TICK;
    mWayFlags = 0;

    mPos   = ml::CVec3::zero;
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
    mTask = nullptr;
}


// resetState - restart the state machine at the approach state.
void cf::CtrlMovePC::resetState() {
    this->clearMoveFlags();
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    this->releaseWalkNode();
}

// top-level tick: query object, gate on battle state, run the
// state-machine dispatch loop (0xAC).
// ============================================================================
void cf::CtrlMovePC::topTickDispatch() {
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

    if (updateTop() == 0) {
        return;
    }
    if (!mStateFunc) {
        return;
    }
    while ((this->*mStateFunc)()) {
    }
}

// Drops the active task and the walk node.
void cf::CtrlMovePC::releaseTaskReset() {
    releaseTask();
    this->releaseWalkNode();
}

// condFullReset - conditional full reset + task release (0x198)
void cf::CtrlMovePC::condFullReset(int flag) {
    if (flag != 0) {
        this->resetState();
        mMoveFlags = MOVE_FIRST_TICK;
        mWayFlags = 0;

        mPos   = ml::CVec3::zero;
        mPrevLeaderPos = ml::CVec3::zero;
        mStillPos = ml::CVec3::zero;
        mFarPos = ml::CVec3::zero;
        mLeaderStillPos = ml::CVec3::zero;
        mFacing = ml::CVec3::zero;
        mLeaderRotY = 0.0f;
        clearCounters();
        releaseTask();
        mMoveFlags = MOVE_WARP_REQUEST | MOVE_FIRST_TICK;
    } else {
        mMoveFlags |= MOVE_WARP_REQUEST;
    }
}

// resetAndSetPos - reset (gated on flag bit) then set position (0x1B0)
void cf::CtrlMovePC::resetAndSetPos(const ml::CVec3* pos) {
    if (mMoveFlags & MOVE_INITIALIZED) {
        this->resetState();
        mMoveFlags = MOVE_FIRST_TICK;
        mWayFlags = 0;

        mPos   = ml::CVec3::zero;
        mPrevLeaderPos = ml::CVec3::zero;
        mStillPos = ml::CVec3::zero;
        mFarPos = ml::CVec3::zero;
        mLeaderStillPos = ml::CVec3::zero;
        mFacing = ml::CVec3::zero;
        mLeaderRotY = 0.0f;
        clearCounters();
        releaseTask();
    }
    mPrevLeaderPos = *pos;
    mPos   = *pos;
}
// ============================================================================
// updateTop - top-level movement update for the controlled character (0x9BC)
//
// One-shot init (state fn, party-index detection), then per-tick: update the
// goal position / facing from the player object, drive the move-state machine
// transitions (mode gates + timers) and finally decide the camera-facing
// side. Returns 1 when the actor is ready to move this tick.
// ============================================================================
int cf::CtrlMovePC::updateTop() {

    if ((mMoveFlags & MOVE_INITIALIZED) == 0) {
        mMoveFlags |= MOVE_INITIALIZED;
        this->clearNodeFlags();
        releaseTask();
        mFarPos = *mObject->getPosVector();
        mClearance = 32.0f;      // 32.0
        mObject->mColi.setLevel(100);
        static_cast<cf::CtrlAct*>(mCtrl)->resetApproach();
        clearCounters();
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    // Detect which party slot holds this character, and the last other slot in use.
    cf::CtrlObjectParamSlots* party = CtrlObjectParamWork::getSlots();
    int i;
    u16 charId = mObject->mDataIndex;
    int mine = 0;
    int other = 0;
    for (i = 1; i < 3; i++) {
        int id = party->ids.arr1[i];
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

    mPlayer = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (mPlayer != nullptr && mine != 0 && mObject->getMainAnimTarget() != nullptr && mPlayer->getMainAnimTarget() != nullptr) {
        mPrevLeaderPos = mPos;
        mPos = *mPlayer->getPosVector();
        mLeaderRotY = mPlayer->getRotY();
        if (mMoveFlags & MOVE_FIRST_TICK) {
            mPrevLeaderPos = mPos;
            mMoveFlags &= ~MOVE_FIRST_TICK;
        }

        // --- direction and distance to the leader ---
        mLeaderDelta.sub(mPos, *mObject->getPosVector());
        mLeaderDist = mLeaderDelta.length();
        if (mLeaderDist) {
            mLeaderDir = mLeaderDelta / mLeaderDist;
        } else {
            mLeaderDir.set(0.0f, 0.0f, 1.0f);
        }

        mTurnRate = 0.1f;
        mMoveFlags &= 0xFFE3E15Fu;
        mWayFlags &= ~(WAY_CLIMBING | WAY_ONE_CLIMBS | WAY_PROBED | WAY_NO_GROUND | WAY_GROUND_ATTR | WAY_PAIR_WAITS |
                      WAY_AT_PAIR_SPOT | WAY_SLOW_DOWN | WAY_NO_ROUTE);

        cf::CActParamAnimGame* lead = mPlayer->getMainAnimTarget();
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
                    mClimbPos = mPos;
                } else if (lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_OFF_TOP) {
                    mClimbPos = mPos;
                    mClimbPos.y += 1.0f;
                } else if (lead->mClimbFlags & cf::CActParamAnimGame::CLIMB_OFF_BOTTOM) {
                    mClimbPos = mPos;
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
                    mClimbPos = mPos;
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
                    mClimbPos = mPos;
                    if (lead->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
                        mWayFlags |= WAY_CLIMB_POS_SET;
                        mClimbPos.y -= 2.0f;
                    }
                } else if (!(mWayFlags & WAY_CLIMB_HEIGHT_SET) && (lead->mFlags.test(CActParamAnim::ANIM_ON_GROUND))) {
                    mWayFlags |= WAY_CLIMB_HEIGHT_SET;
                    mClimbPos.y = mPos.y - 2.0f;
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
                    mFixedGoal = mPos;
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
                        mFixedGoal = mPos;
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
                        mFixedGoal = mPos;
                    }
                }
            }
        }

        if (own->mFlags.test(CActParamAnim::ANIM_WAS_SLIPPERY)) {
            mMoveFlags |= MOVE_BLOWN_ALONG | MOVE_DRIFTING;
        } else if (own->mDrift.x * own->mDrift.x + own->mDrift.z * own->mDrift.z >= 25.0f) {
            mMoveFlags |= MOVE_DRIFTING;
        }

        cf::CtrlPc* leadCtrl = (cf::CtrlPc*)mPlayer->getController();
        if (leadCtrl != nullptr) {
            f32 speed = leadCtrl->mMoveRate;
            if (speed >= 0.6f) {
                mMoveFlags |= MOVE_LEADER_FAST;
            }
            if (speed < 0.1f) {
                mMoveFlags |= MOVE_LEADER_SLOW;
            }
        }

        updatePairFollow();

        if (mObject->hasActorStatus(cf::ACTOR_STATE_JUMP)) {
            mMoveFlags |= MOVE_JUMPS;
        }
        if (mPlayer->hasActorStatus(cf::ACTOR_STATE_JUMP)) {
            if (++mCounters[11] > 60) {
                mCounters[11] = 60;
            }
        } else {
            mCounters[11] = 0;
        }
        if (--mCounters[17] < 0) {
            mCounters[17] = 0;
        }

        // --- ticks we have stood still ---
        ml::CVec3 diff;
        diff.sub(mStillPos, *mObject->getPosVector());
        if (diff.lenSq() <= 1.0f) {
            if (++mCounters[0] >= 1000) {
                mCounters[0] = 1000;
            }
        } else {
            mStillPos = *mObject->getPosVector();
            mCounters[0] = 0;
            mCounters[1] = 0;
            mCounters[2] = 0;
        }

        // --- has the leader stood still? ---
        diff.sub(mLeaderStillPos, mPos);
        if (diff.lenSq() <= 1.0f) {
            mMoveFlags |= MOVE_LEADER_STILL;
        } else {
            mMoveFlags &= ~MOVE_LEADER_STILL;
            mLeaderStillPos = mPos;
            mCounters[1] = 0;
            mCounters[2] = 0;
        }

        // --- reasons to warp next to the leader ---
        if (!(mMoveFlags & MOVE_REPOSITION)) {
            if ((own->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) && mPlayer->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) != 0) {
                requestReposition();
            } else if ((mMoveFlags & MOVE_WARP_REQUEST) || mLeaderDist >= 100.0f) {
                requestReposition();
            } else if ((mWayFlags & WAY_ONE_CLIMBS) && mLeaderDist >= 10.0f) {
                requestReposition();
            } else {
                ml::CVec3 step;
                step.sub(mPos, mPrevLeaderPos);
                if (step.lenSq() >= 16.0f) {
                    requestReposition();
                } else if ((mMoveFlags & MOVE_JUMPS) && mLeaderDist >= 40.0f) {
                    requestReposition();
                } else if (mLeaderDist >= ((mMoveFlags & MOVE_TO_PAIR_SPOT) ? 20.0f : 15.0f)) {
                    if (++mCounters[9] >= 1200) {
                        mCounters[9] = 0;
                        requestReposition();
                    } else {
                        ml::CVec3 moved;
                        moved.sub(mFarPos, *mObject->getPosVector());
                        if (moved.lenSq() <= 225.0f) {
                            if (++mCounters[10] >= 300) {
                                mCounters[10] = 0;
                                requestReposition();
                            }
                        } else {
                            mFarPos = *mObject->getPosVector();
                            mCounters[10] = 0;
                        }
                    }
                } else {
                    mCounters[9] = 0;
                    mCounters[10] = 0;
                }
            }
        }

        // --- which side of the leader to walk on ---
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
            && cf::CBattleManager::getInstance()->mChainState.mState == cf::CChainState::STATE_IDLE
            && cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0
            && !mObject->hasActorStatus(cf::ACTOR_STATE_BATTLE_END)
            && mObject->getHp() > 0.0f) {
            return 1;
        }
    }

    mCtrl->setMoveRate(0.0f);
    return 0;
}

// Checks for a character that is stuck. Dead-stripped from retail, only inlined into updateApproach. Evidence: the
// member pointers of tickCounterWrap, flagTransitionReset and updateReposition stand in .data between those of
// updateTop and enterApproach.
bool cf::CtrlMovePC::checkSlowStall() {
    if (mCounters[0] >= 10) {
        if (!(mMoveFlags & MOVE_JUMPS) && !(mWayFlags & WAY_ONE_CLIMBS)) {
            if (mCounters[1]++ >= 10) {
                mCounters[1] = 0;
                mStateFunc = &cf::CtrlMovePC::tickCounterWrap;
                return true;
            }
        } else {
            mCounters[1] = 0;
        }
    }
    return false;
}

bool cf::CtrlMovePC::checkLongStall() {
    if (mCounters[0] >= 0x78) {
        s16 c = mCounters[2];
        mCounters[2] = (s16)(c + 1);
        if (c >= 0x1e) {
            mCounters[2] = 0;
            mStateFunc = &cf::CtrlMovePC::flagTransitionReset;
            return true;
        }
    }
    return false;
}

void cf::CtrlMovePC::requestReposition() {
    if (mCounters[17] <= 0) {
        mMoveFlags &= ~MOVE_WARP_REQUEST;
        mMoveFlags |= MOVE_REPOSITION;
        mStateFunc = &cf::CtrlMovePC::updateReposition;
        mCounters[7] = 0;
    }
}

// ============================================================================
// tickBattle - main per-tick movement controller (0xB14 bytes)
//
// One-shot reset (MOVE_INITIALIZED): release the move task, clear the counters
// and check the distance to the leader. Then every tick: refresh the leader's
// position and heading, mirror the status queries into the animation flags,
// count the ticks we stand still far from the leader and, when stuck, too far
// away or asked to, warp to a free spot next to the leader.
// ============================================================================
void cf::CtrlMovePC::tickBattle() {
    mPlayer = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));

    if (mMoveFlags & MOVE_INITIALIZED) {
        // --- one-shot reset ---
        this->clearNodeFlags();
        releaseTask();
        mClearance = 4.0f;
        mCounters[0] = 0;
        mCounters[1] = 0;
        mCounters[2] = 0;
        mCounters[3] = 0;
        mLeaderRotY = 0.0f;
        mCounters[9] = 0;
        mCounters[10] = 0;
        mCounters[13] = 0;
        mWayFlags = 0;
        mObject->mColi.setLevel(100);
        mTurnRate = 0.25f;
        mMoveFlags &= 0xE1634F1Fu;

        // Too far from the leader, and from the object it is tied to: ask for a new spot.
        if (mPlayer != nullptr) {
            ml::CVec3 diff;
            diff.sub(*mPlayer->getPosVector(), *mObject->getPosVector());
            if (400.0f <= diff.lenSq() || 8.0f <= ml::math::abs(diff.y)) {
                if (mPlayer->getTargetId() != 0) {
                    cf::CfObjectActor* tied = getObjectActor(
                        findObjectById(mPlayer->getTargetId()));
                    if (tied != nullptr) {
                        diff.sub(*tied->getPosVector(), *mObject->getPosVector());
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

    if (mPlayer == nullptr) {
        return;
    }
    if (mObject->getMainAnimTarget() == nullptr) {
        return;
    }

    mPrevLeaderPos = mPos;
    mPos = *mPlayer->getPosVector();
    mLeaderRotY = mPlayer->getRotY();
    if (mMoveFlags & MOVE_FIRST_TICK) {
        mPrevLeaderPos = mPos;
        mMoveFlags &= ~MOVE_FIRST_TICK;
    }

    // --- status queries on our own object ---
    int condA = 1;
    int condB = 0;
    bool condC = mObject->hasActorStatus(cf::ACTOR_STATE_ARTS) || mObject->hasActorStatus(cf::ACTOR_STATE_ATTACK);
    if (mObject->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY) || mObject->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK)) {
        condA = 0;
    } else if (condC != 0) {
        condB = 1;
    }

    // --- mirror the results into the animation controller's flag word ---
    cf::CActParamAnimGame* anim = mObject->getMainAnimTarget();
    if (condA != 0) {
        anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_STOP_AT_EDGE;
    } else {
        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_STOP_AT_EDGE;
    }
    anim = mObject->getMainAnimTarget();
    if (condB != 0) {
        anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_HOLD_AT_EDGE;
    } else {
        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_HOLD_AT_EDGE;
    }
    anim = mObject->getMainAnimTarget();
    if (condC == 0) {
        anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_EDGE_GRACE;
    } else {
        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_EDGE_GRACE;
    }

    // --- event camera or battle chain: hold the anchor on our own position ---
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0
        || cf::CBattleManager::getInstance()->mChain.isActive()
        || cf::CBattleManager::isChainRunning()) {
        mStillPos = *mObject->getPosVector();
        mCounters[8] = 0;
        return;
    }

    // --- count the ticks we stand still while far from the leader ---
    ml::CVec3 diff;
    diff.sub(mStillPos, *mObject->getPosVector());
    cf::CtrlPc* ctrl = (cf::CtrlPc*)mObject->getController();
    if (diff.lenSq() <= 1.0f && ctrl->mMoveRate >= 0.1f && condC == 0) {
        diff.sub(mPos, *mObject->getPosVector());
        if (diff.lenSq() >= 2500.0f) {
            mCounters[8]++;
        } else {
            mStillPos = *mObject->getPosVector();
            mCounters[8] = 0;
        }
    } else {
        mStillPos = *mObject->getPosVector();
        mCounters[8] = 0;
    }

    if ((getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_LOCK_ACTIVE) && !(mMoveFlags & MOVE_IN_LOCK_AREA)) {
        if (getGimmickGlobal()->probeLockAccept(mObject->getPosVector()) != 0) {
            mMoveFlags |= MOVE_IN_LOCK_AREA;
        } else {
            mMoveFlags |= MOVE_BATTLE_WARP;
        }
    }

    // --- warp next to the leader when stuck, too far away or asked to ---
    diff.sub(mPos, *mObject->getPosVector());
    if (mCounters[8] >= 210 || diff.lenSq() >= 10000.0f || (mMoveFlags & (MOVE_BATTLE_WARP | MOVE_WARP_REQUEST))) {
        if (mObject->getHp() <= 0.0f) {
            return;
        }
        mCounters[8] = 0;
        cf::CfSpawnPose pose(ml::CVec3(mPos), mLeaderRotY, 1, (u16)ml::math::mtRand(), 2.0f, 4.0f);
        ml::CVec3 spot;
        if (pose.place(&spot) == 0) {
            if (sColiManager->hitSegment(&mPlayer->mColi,
                    mPos + ml::CVec3(0.0f, 2.0f, 0.0f),
                    mPos + ml::CVec3(0.0f, -2.0f, 0.0f), 2, 1, nullptr) != 0) {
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
            if (ensureTask() && mTask->findNodeAt(&mPos, 0.0f, 0.0f) != 0) {
                if (mTask->updateWalker(&mPos, &spot, 0.0f, 0.0f, 1) == 0) {
                    return;
                }
            }
        }

        if (isSegmentBlocked(mPos + ml::CVec3(0.0f, 0.8f, 0.0f),
                spot + ml::CVec3(0.0f, 0.8f, 0.0f), 0x44a05) != 0) {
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
        releaseTask();
    }
}
// ============================================================================
// updateWalk - walk-state update (0x2A0 bytes)
//
// Two entry modes keyed on MOVE_DETOUR:
//  - clear: steering update. If the stored facing is degenerate, reset the
//    tick counter; otherwise probe a ray from the object forward and either
//    rotate the stored facing (counter-gated) or steer to a spot beside the
//    object (moveBaseRoute).
//  - set: timed nudge of mDetourPos toward a fixed step with arrival gates,
//    then a two-iteration candidate-spot search around the object (probe
//    point + facing offset) committing through moveBaseRoute.
// Common tail drives the move task contact handling (wall slide) or the
// steering helper moveBaseUpdate.
// ============================================================================
int cf::CtrlMovePC::updateWalk() {
    u16 level;
    u16 pathLevel;
    const ml::CVec3* goal = &mGoal;

    if (mMoveFlags & MOVE_DETOUR) {
        // ---- detour: walk to the side spot in mDetourPos ----
        goal = &mDetourPos;
        if (mMoveFlags & (MOVE_DETOUR_BACK | MOVE_DETOUR_SIDE)) {
            mCounters[3]++;
            if (mCounters[3] >= 30 && (mCounters[3] & 0xF) == 15) {
                if (sColiManager->isPointInside(mObject->getColi(),
                        *goal + ml::CVec3(0.0f, 0.5f, 0.0f), 0, 0) != 0) {
                    mCounters[3] = 120;
                }
            }
            if (mCounters[3] >= 120) {
                mMoveFlags &= ~MOVE_DETOUR_ALL;
                mCounters[3] = 0;
            } else {
                ml::CVec3 diff;
                diff.sub(*mObject->getPosVector(), mDetourPos);
                if (mMoveFlags & MOVE_DETOUR_BACK) {
                    if (diff.x * diff.x + diff.z * diff.z <= 2.25f) {
                        mCounters[3] = 0;
                        mMoveFlags |= MOVE_DETOUR_SEARCH;
                        mMoveFlags &= ~MOVE_DETOUR_BACK;
                    }
                } else {
                    if (diff.x * diff.x + diff.z * diff.z <= 1.0f) {
                        mCounters[3] = 0;
                        mMoveFlags &= ~MOVE_DETOUR_ALL;
                    }
                }
            }
        }

        if (mMoveFlags & MOVE_DETOUR_SEARCH) {
            // Look for a free spot 5.0 ahead, left then right of our heading.
            level = mPlayer->mColi.mLevel;
            mPlayer->mColi.setLevel(level - 3);
            int blocked = 1;
            for (int i = 0; i < 2; i++) {
                f32 side = (i & 1) ? 1.0f : -1.0f;
                f32 angle = mDetourRotY
                          + side * (ml::quarterpi + 0.5f * ml::quarterpi * (mCounters[3] & 1));
                ml::CVec3 dir(ml::math::sin(angle), 0.0f, ml::math::cos(angle));
                ml::CVec3 from(mObject->getPosVector()->x,
                               0.5f + mObject->getPosVector()->y,
                               mObject->getPosVector()->z);
                ml::CVec3 spot = from + dir * 5.0f;
                if (sColiManager->hitSegment(&mObject->mColi, from, spot, 0, 0,
                        &sEneColiProbeBuffer) == 0) {
                    if (this->followRoute(&spot, 1) != 0) {
                        mMoveFlags &= ~MOVE_DETOUR_SEARCH;
                        mMoveFlags |= MOVE_DETOUR_SIDE;
                        mCounters[3] = 0;
                        blocked = 0;
                        mDetourPos = spot;
                        break;
                    }
                }
            }
            mPlayer->mColi.setLevel(level);
            if (blocked != 0) {
                if (++mCounters[3] >= 2) {
                    mMoveFlags &= ~MOVE_DETOUR_ALL;
                    mCounters[3] = -60;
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
        // ---- direct path: start a detour after 15 blocked ticks ----
        pathLevel = mPlayer->mColi.mLevel;
        mPlayer->mColi.setLevel(pathLevel - 3);
        if (mFacing.x || mFacing.z) {
            ml::CVec3 from(mObject->getPosVector()->x,
                           0.5f + mObject->getPosVector()->y,
                           mObject->getPosVector()->z);
            if (sColiManager->hitSegment(&mObject->mColi, from,
                    from + mFacing * 2.0f, 0, 0, &sEneColiProbeBuffer) != 0) {
                if (mCounters[3]++ >= 15) {
                    mCounters[3] = 0;
                    mDetourRotY = ml::math::atan2Rad(mFacing.x, mFacing.z);
                    f32 angle = mDetourRotY + ml::pi;
                    ml::CVec3 back(ml::math::sin(angle), 0.0f, ml::math::cos(angle));
                    mDetourPos = *mObject->getPosVector() + back * 3.0f;
                    if (this->followRoute(&mDetourPos, 1) != 0) {
                        goal = &mDetourPos;
                        mMoveFlags |= MOVE_DETOUR | MOVE_DETOUR_BACK;
                        mMoveFlags &= ~MOVE_GOAL_IS_LEADER;
                    }
                }
            } else {
                mCounters[3] = 0;
            }
        } else {
            mCounters[3] = 0;
        }
        mPlayer->mColi.setLevel(pathLevel);
    }

    // ---- common tail: follow the route node while one is held ----
    if (mWalker != nullptr) {
        if (mWalker->updateWalker(mCtrl->mMoveObj->getPosVector(), goal,
                0.0f, 0.0f, 1) != 0) {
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
// ============================================================================
// enterApproach - approach-state entry (0x1D8 bytes)
//
// If the pair-move flag is set, switch to the paired-walk state and run the
// reposition step. Otherwise pick a goal position: reuse the stored goal when
// slope-locked, else query the party-info planner for one. When the planner
// succeeds and the task is missing, allocate a move task through the game
// manager's node pool and start it toward the goal. Finally advance to the
// walk-update state.
// ============================================================================
int cf::CtrlMovePC::enterApproach() {
    mCounters[7] = 0;
    mMoveFlags &= ~MOVE_GOAL_IS_LEADER;
    if (mWayFlags & WAY_CLIMBING) {
        // Paired movement: delegate to the reposition state handler.
        mStateFunc = &cf::CtrlMovePC::steerToGoal;
        mCounters[15] = 0;
        steerToGoal();
    } else {
        if (mMoveFlags & MOVE_FIXED_GOAL) {
            // Slope/height locked: keep the previous target.
            mGoal = mFixedGoal;
        } else {
            ml::CVec3 pos = mPos;
            cf::CfSpawnPose info(pos, mLeaderRotY, 6, mLeaderSide, 2.0f, 0.0f);
            if (info.place(&mGoal) != 0) {
                if (!(mMoveFlags & MOVE_GOAL_IS_LEADER)) {
                    if (ensureTask() && mTask->updateWalker(&mPos, &mGoal, 0.0f, 0.0f, 1) == 0) {
                        mGoal = mPos;
                        mMoveFlags |= MOVE_GOAL_IS_LEADER;
                    }
                }
            } else {
                mGoal = mPos;
                mMoveFlags |= MOVE_GOAL_IS_LEADER;
            }
        }

        if (updateWalk() == 0 && !(mMoveFlags & MOVE_FIXED_GOAL)) {
            mGoal = mPos;
            mMoveFlags |= MOVE_GOAL_IS_LEADER;
        }
        mStateFunc = &cf::CtrlMovePC::updateApproach;
        mMoveFlags |= MOVE_WALK_UPDATED;
        updateApproach();
        mMoveFlags &= ~MOVE_WALK_UPDATED;
    }
    return 0;
}
// ============================================================================
// updateApproach - approach-state update (0x9D8 bytes)
//
// Counts ticks in the state; on timeout transitions. Depending on the mode
// flags it either scans the party for a member blocking the path (bail out
// toward updateFollow) or runs the walk-speed selection, obstacle probe and
// steering (setMoveFacing) logic below.
// ============================================================================
int cf::CtrlMovePC::updateApproach() {
    if (mCounters[7]++ > 12) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    // Arrival radius for this tick; inside the limit the walk state takes over.
    u32 moveFlags = mMoveFlags;
    f32 radius;
    if (moveFlags & MOVE_FIXED_GOAL) {
        if (mWayFlags & WAY_LEADER_CLIMBS) {
            // Follow mode: hand over to updateFollow when we are close to the
            // goal, or when the first other member is closer to us than the goal
            // and within 3.5 of our object.
            radius = 0.4f;
            int follow = 0;
            if (mLeaderDist > 3.5f) {
                ml::CVec3 diff;
                for (int i = 1; i < 3; i++) {
                    cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
                    if (p == nullptr || mPartySlot == i) {
                        continue;
                    }
                    if (diff.sub(*p->getPosVector(), mPos).lenSq() <= mLeaderDist * mLeaderDist) {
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
            if (moveFlags & MOVE_TO_PAIR_SPOT) {
                mTurnRate = 0.25f;
                radius = 0.5f;
            } else {
                radius = 0.1f;
            }
            if (mLeaderDist <= 0.8f) {
                mStateFunc = &cf::CtrlMovePC::tickState;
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
            mStateFunc = &cf::CtrlMovePC::tickState;
        }
    } else if (moveFlags & MOVE_GOAL_IS_LEADER) {
        radius = 4.0f * mPartySlot;
        if (mLeaderDist <= radius) {
            mStateFunc = &cf::CtrlMovePC::tickState;
        }
    } else {
        radius = 1.0f;
        if (mLeaderDist <= 2.0f) {
            mStateFunc = &cf::CtrlMovePC::tickState;
        }
    }

    // --- goal distance bookkeeping ---
    ml::CVec3 delta;
    delta.sub(*mObject->getPosVector(), mGoal);
    f32 dist2;
    if (delta.y * delta.y <= 9.0f || (mWayFlags & WAY_LEADER_CLIMBS)) {
        dist2 = delta.x * delta.x + delta.z * delta.z;      // horizontal only
    } else {
        dist2 = delta.lenSq();
    }

    if (dist2 >= radius * radius) {
        // --- pick the walk speed for this tick ---
        u32 flags = mMoveFlags;
        f32 spd = 1.0f;
        if (!(flags & MOVE_FIXED_GOAL)) {
            if (dist2 < (4.0f + radius) * (4.0f + radius)) {
                if (!(flags & MOVE_WAS_FAR)) {
                    if (flags & MOVE_NEAR_FAST) {
                        spd = 0.4f;
                        if (++mCounters[5] > 30) {
                            mCounters[5] = 30;
                            if (dist2 < (1.0f + radius) * (1.0f + radius)) {
                                mCounters[5] = 0;
                                mMoveFlags = flags & ~MOVE_NEAR_FAST;
                            }
                        }
                    } else {
                        if (dist2 > (3.0f + radius) * (3.0f + radius)) {
                            mMoveFlags = flags | MOVE_NEAR_FAST;
                        }
                        mCounters[5] = 0;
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

        // --- hold the start of a move for 15 or 30 ticks ---
        if (mWayFlags & WAY_BEHIND_OTHER) {
            if (spd) {
                mCounters[4]++;
                if (mMoveFlags & MOVE_LEADER_FAST) {
                    if (mCounters[4] < 15) {
                        spd = 0.0f;
                    } else {
                        mCounters[4] = 30;
                    }
                } else {
                    if (mCounters[4] < 30) {
                        spd = 0.0f;
                    } else {
                        mCounters[4] = 30;
                    }
                }
            } else {
                mCounters[4] = 0;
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
                if (mCounters[11] < 50) {
                    if (mWayFlags & WAY_NO_GROUND) {
                        spd = 0.0f;
                        if (++mCounters[12] >= 90) {
                            mCounters[12] = 0;
                            if (mCounters[17] <= 0) {
                                mMoveFlags &= ~MOVE_WARP_REQUEST;
                                mMoveFlags |= MOVE_REPOSITION;
                                mStateFunc = &cf::CtrlMovePC::updateReposition;
                                mCounters[7] = 0;
                            }
                        }
                    } else {
                        mCounters[12] = 0;
                    }
                }
            } else {
                mCounters[12] = 0;
            }

            if ((mWayFlags & WAY_GROUND_ATTR) && !(mWayFlags & WAY_PAIR_WAITS)
                && !(mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))
                && (mPlayer->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))) {
                mCtrl->setMoveRate(0.0f);
                return 0;
            }

            if (spd >= 0.5f) {
                if (checkSlowStall()) {
                    spd = 0.0f;
                }
            } else {
                mCounters[1] = 0;
            }
            if (checkLongStall()) {
                spd = 0.0f;
            }

            this->setFacing(&mFacing, spd);
            return 0;
        }
    } else {
        // Inside the radius: turn towards the goal angle, or latch arrival.
        if (mWayFlags & WAY_LEADER_CLIMBS) {
            f32 ang = probeGoalAngle();
            mFacing.x = ml::math::sin(ang);
            mFacing.z = ml::math::cos(ang);
            this->setFacing(&mFacing, 0.2f);
            return 0;
        }
        mMoveFlags |= MOVE_ARRIVED;
        mCounters[4] = 0;
    }

    // Arrived: reset counters and idle the move task.
    mCounters[2] = 0;
    mCounters[1] = 0;
    mCounters[3] = 0;
    mMoveFlags |= MOVE_STOPPED;
    mMoveFlags &= ~MOVE_DETOUR_ALL;
    mCtrl->setMoveRate(0.0f);
    return 0;
}

// facingSinCosUpdate - facing sin/cos update or ptmf transition (0xC4)
int cf::CtrlMovePC::facingSinCosUpdate() {
    if (mMoveFlags & MOVE_JUMPS) {
        mFacing.y = 0.0f;      // 0x94 = 0.0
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

// ============================================================================
// steerToGoal - state update: reposition / steer toward the goal (0x63C)
//
// Picks the goal from mFixedGoal/mPos, computes the delta to the object position,
// scans the party for the closest member (to bail toward), then applies the
// distance-gated state transitions and finally steers the facing direction
// toward the movement vector (setMoveFacing).
// ============================================================================
int cf::CtrlMovePC::steerToGoal() {
    if (!(mWayFlags & WAY_CLIMBING)) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        mCounters[15] = 0;
        return 1;
    }

    // Goal selection: freeze on the stored goal while slope-locked.
    ml::CVec3 goalSel;
    if (mMoveFlags & MOVE_FIXED_GOAL) {
        goalSel = mFixedGoal;
    } else {
        goalSel = mPos;
    }
    ml::CVec3 goal;
    goal = goalSel;

    ml::CVec3 dGoal;
    dGoal.sub(*mObject->getPosVector(), goal);
    int act = 0;
    ml::CVec3 dSelf;
    dSelf.sub(*mObject->getPosVector(), mPos);
    f32 dist = dSelf.lenSq();

    // First non-this party member; take it when it is at least as close as we
    // are (ties go to slot 2).
    cf::CfObjectMove* best = nullptr;
    for (int i = 1; i < 3; i++) {
        cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
        if (p == nullptr || mPartySlot == i) {
            continue;
        }
        ml::CVec3 diff;
        diff.sub(*p->getPosVector(), mPos);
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

    f32 spd = 1.0f;      // move speed fed to the steer helper
    f32 slopeK = 0.333f; // side-slip scale
    if (mWayFlags & WAY_ADJUST) {
        if (mWayFlags & WAY_ADJUST_CLOSER) {
            if (dist >= 9.0f) {
                if (!(mMoveFlags & MOVE_FIXED_GOAL) && best != nullptr) {
                    dGoal = dSelf;
                }
                act = 1;
            } else {
                mWayFlags &= ~(WAY_ADJUST | WAY_ADJUST_CLOSER);
            }
        } else if (dist <= 9.0f) {
            // Too close: aim the opposite way from the goal.
            dGoal = -dSelf;
            spd = 1.2f;
            slopeK = 0.6f;
            act = 1;
        } else {
            mWayFlags &= ~WAY_ADJUST;
        }
    } else if (dist >= 3.3f * 3.3f) {
        if (!(mMoveFlags & MOVE_FIXED_GOAL) && best != nullptr) {
            dGoal = dSelf;
        }
        mWayFlags |= WAY_ADJUST | WAY_ADJUST_CLOSER;
        act = 1;
    } else if (!(mMoveFlags & MOVE_LEADER_SLOW)) {
        if (dist <= 2.3f * 2.3f) {
            mWayFlags |= WAY_ADJUST;
            dGoal = -dSelf;
            spd = 1.2f;
            slopeK = 0.6f;
            act = 1;
        }
    }

    if (act != 0) {
        if (!(mWayFlags & WAY_LEADER_CLIMBS)) {
            if (mCounters[0] >= 30) {
                if (mCounters[15]++ >= 60) {
                    mCounters[15] = 0;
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
            // Wall-slide hold: reuse the cached direction until the counter
            // runs out.
            work = mHeldSteerDir;
            if (--mCounters[14] <= 0) {
                mCounters[14] = 0;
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
                // Slope case: climb straight up the surface toward the goal.
                int hit = 1;
                work.x = work.z = 0.0f;
                ml::CVec3 dir = work;
                dir.normalizeSub();
                ml::CVec3 from = *mObject->getPosVector() - dir * 0.3f;
                if (isSegmentBlocked(from - facing, from + facing, 0, 0x2000) == 0) {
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
                    mCounters[14] = 60;
                }
            } else {
                // Flat case: run around the goal keeping its height offset.
                int hit = 1;
                work.y = 0.0f;
                ml::CVec3 dir = work;
                dir.normalizeSub();
                ml::CVec3 from = *mObject->getPosVector() - dir * 0.3f;
                if (isSegmentBlocked(from - facing, from + facing, 0, 0x2000) == 0) {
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
                    mCounters[14] = 60;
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

    mCounters[15] = 0;
    mCounters[2] = 0;
    mCounters[1] = 0;
    mCounters[3] = 0;
    mMoveFlags |= MOVE_STOPPED;
    mMoveFlags &= ~MOVE_DETOUR_ALL;
    mCtrl->setMoveRate(0.0f);
    return 0;
}
// updateFollow - state update: scan the other party members for one inside
// our personal space (within mLeaderDist of mPos), aim the goal at it, and run
// the distance-gated flag transitions / steering helper.
int cf::CtrlMovePC::updateFollow() {
    if ((mMoveFlags & MOVE_FIXED_GOAL) && !(mWayFlags & WAY_CLIMBING)) {
        ml::CVec3 goal = mLeaderDir;
        f32 bestLen = mLeaderDist;

        for (int i = 1; i < 3; i++) {
            cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
            if (p != nullptr && mPartySlot != i) {
                ml::CVec3 d;
                if (d.sub(*p->getPosVector(), mPos).lenSq() <= mLeaderDist * mLeaderDist) {
                    // Keep to the far side of the first member in range.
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
                    if (this->followRoute(&dir, 1) != 0) {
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

            mCounters[2] = 0;
            mCounters[1] = 0;
            mCounters[3] = 0;
            mMoveFlags |= MOVE_STOPPED;
            mMoveFlags &= ~MOVE_DETOUR_ALL;
            mCtrl->setMoveRate(0.0f);
            return 0;
        }
    }

    mMoveFlags &= ~MOVE_STEP_ASIDE;
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    return 0;
}
// updateReposition - reposition state update: pick a spot beside the party
// leader (or in front), steer the candidate toward it, and commit the move
// (0x9BC bytes). Returns 0 on every path.
int cf::CtrlMovePC::updateReposition() {
    mMoveFlags |= MOVE_REPOSITION;
    mCtrl->setMoveRate(0.0f);

    // Bail out while the move-state reports an active condition/anim lock.
    cf::CActParamAnimGame* sub = (mObject)->getMainAnimTarget();
    if (sub != nullptr) {
        u16 fl = sub->mClimbFlags;
        if ((fl & cf::CActParamAnimGame::CLIMB_ON) != 0 || (fl & cf::CActParamAnimGame::CLIMB_OFF) != 0) {
            return 0;
        }
    }

    int flag = 0;          // height-clamp enable (set only in follow branch)
    f32 radius;
    f32 height;            // candidate ground height from party info
    ml::CVec3 goal;

    if (mWayFlags & WAY_LEADER_CLIMBS) {
        // Follow mode: aim at a spot offset around the leader.
        ml::CVec3 target = mPos;
        f32 angle;
        if (!(mMoveFlags & MOVE_REPOSITION_RETRY)) {
            mMoveFlags |= MOVE_REPOSITION_RETRY;
            if (mLeaderSide == 1) {
                angle = ml::quarterpi;
            } else {
                angle = -ml::quarterpi;
            }
            radius = 1.7999999523162842f;
        } else {
            angle = ml::math::degToRad(ml::math::mtRand(0x168));
            radius = 3.0f * (0.10000000149011612f * (f32)ml::math::mtRand(0xa))
                     + 2.4000000953674316f;
        }

        // Rotate the local up vector into world space by facing yaw, then by
        // the approach angle, to get the lateral offset direction.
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
        if (isSegmentBlocked(target - facing, target + facing, 0, 0x2000) != 0) {

        // Reject spots overlapping another party member's personal space.
        int clear = 1;
        for (int i = 1; i < 3; i++) {
            cf::CfObjectActor* p = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
            if (p == nullptr || mObject == p) {
                continue;
            }
            ml::CVec3* pp = p->getPosVector();
            v.sub(*pp, target);
            if (v.x * v.x + v.z * v.z < 0.4899999797344208f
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
        mCounters[9] = 0;
        mStateFunc = &cf::CtrlMovePC::counterFacingUpdate;
        mCounters[15] = 0;
        } else {
            return 0;
        }
        } else {
            return 0;
        }
    } else {
        // Normal mode: query the party-spot builder for a candidate.
        if (!(mMoveFlags & MOVE_REPOSITION_RETRY)) {
            mMoveFlags |= MOVE_REPOSITION_RETRY;
            cf::CfSpawnPose sidePose(ml::CVec3(mPos), mLeaderRotY, 6, mLeaderSide, 2.0f, 0.0f);
            mCounters[9] = 0;
            sidePose.mCheckSlope = 1;
            if (sidePose.place(&goal) == 0) {
                return 0;
            }
            if (sidePose.mOnWater != 0) {
                height = sidePose.mFloorY;
                flag = 1;
            }
        } else {
            cf::CfSpawnPose nearPose(ml::CVec3(mPos), mLeaderRotY, 1, (u16)ml::math::mtRand(), 2.0f, 4.0f);
            s16 cnt = mCounters[9];
            mCounters[9] = (s16)(cnt + 1);
            if (cnt <= 3) {
                nearPose.mCheckSlope = 1;
            } else {
                mCounters[9] = 5;
            }
            if (nearPose.place(&goal) == 0) {
                // No candidate: probe straight down/up for walkable floor.
                if (sColiManager->hitSegment(&mPlayer->mColi,
                        mPos + ml::CVec3(0.0f, 2.0f, 0.0f),
                        mPos + ml::CVec3(0.0f, -2.0f, 0.0f), 2, 1, nullptr) != 0) {
                    ml::CVec3 hit = sColiManager->mHitPos;
                    goal.y = hit.y + 0.2f;
                } else {
                    return 0;
                }
            } else if (nearPose.mOnWater != 0) {
                height = nearPose.mFloorY;
                flag = 1;
            }
        }
        // Reject a candidate the player cannot walk straight to.
        if (isSegmentBlocked(mPos + ml::CVec3(0.0f, 0.8f, 0.0f),
                goal + ml::CVec3(0.0f, 0.8f, 0.0f), 0x44a05) != 0) {
            return 0;
        }
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    mObject->mColi.setLevel(0x64);
    if (flag != 0) {
        if (goal.y - height >= 1.7999999523162842f) {
            goal.y -= 1.7999999523162842f;
        } else {
            goal.y = height;
        }
    }
    mCounters[9] = 0;
    mCounters[10] = 0;
    mCounters[11] = 0;
    mCounters[1] = 0;
    mCounters[0] = 0;
    mCounters[17] = 30;
    mStillPos = goal;
    mFarPos = goal;

    // Reset the embedded move object: query handle, apply facing angle and
    // state, then clear the move-sub velocity.
    mObject->warp(&goal);
    mObject->snapRotY(mLeaderRotY);
    mObject->setTransparency(1.0f);
    mObject->fadeIn(20.0f);

    if (mObject->getMainAnimTarget() != nullptr) {
        mObject->getMainAnimTarget()->setAnimVelocity(&ml::CVec3::zero);
        mObject->getMainAnimTarget()->mDrift = ml::CVec3::zero;
    }
    this->clearNodeFlags();
    releaseTask();
    mMoveFlags &= ~(MOVE_REPOSITION | MOVE_NO_ROOM | MOVE_WARP_REQUEST | MOVE_REPOSITION_RETRY);
    return 0;
}
// ============================================================================
// tickState - per-tick movement state update (0x69C bytes)
//
// Chooses a new state-fn ptmf from mMoveFlags/mWayFlags and the current approach
// distance; when no transition happened (flag stays 1) it runs the steering
// logic: turn toward the target, collision-check the goal, and lerp the
// velocity toward the facing direction (moveBaseLerp).
// ============================================================================
int cf::CtrlMovePC::tickState() {
    int hold = 1;

    if (mWayFlags & WAY_AT_PAIR_SPOT) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        hold = 0;
    } else if (mMoveFlags & MOVE_FIXED_GOAL) {
        if ((mMoveFlags & MOVE_TO_PAIR_SPOT) && !(mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))
                && (mPlayer->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))) {
            if (mLeaderDist > 20.0f) {
                mStateFunc = &cf::CtrlMovePC::enterApproach;
                hold = 0;
            }
        } else if (mLeaderDist > 1.0f) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            hold = 0;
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
                        if (ScnColi_QueryVertical(&probe, -3.0f, ScnColi_slopeCos45, 0x44a05, 0, 0) != 0
                            && ScnColi_HitHasFlag(0x400, 0) != 0) {
                            dir = -dir;
                            this->lerpVelocity(&dir);
                            mFacing = dir;
                            this->setFacing(&mFacing, 1.0f);
                            hold = 0;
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
            hold = 0;
        }
    } else if (mMoveFlags & MOVE_GOAL_IS_LEADER) {
        if (mLeaderDist > 4.0f * mPartySlot + 3.0f) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            hold = 0;
        }
    } else if (mLeaderDist > 4.0f) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        hold = 0;
    }

    if (hold) {
        if (mLeaderDist < 2.0f) {
            if (mMoveFlags & MOVE_STEP_ASIDE) {
                ml::CVec3 dir = *mObject->getPosVector() - mLeaderDir;
                this->chaseTarget(&mFacing, &dir);
                dir = *mObject->getPosVector() + mFacing * 0.8f;
                dir.y += 2.0f;
                int clear = 0;
                if (ScnColi_QueryVertical(&dir, -4.0f, ScnColi_slopeCos45, 0x4a05, 0, 0) != 0) {
                    if (ScnColi_HitHasFlag(0x20000, 0) == 0
                        || (mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))) {
                        clear = 1;
                    }
                }
                if (clear) {
                    this->setFacing(&mFacing, 0.2f);
                    hold = 0;
                    mCounters[13] = 0;
                    mMoveFlags &= ~MOVE_NO_ROOM;
                } else if (mCounters[13]++ >= 60) {
                    mMoveFlags &= ~MOVE_NO_ROOM;
                    mCounters[13] = 60;
                } else {
                    mMoveFlags |= MOVE_NO_ROOM;
                }
            } else if (mLeaderDist < 1.5f) {
                mCounters[13] = 0;
                mMoveFlags |= MOVE_STEP_ASIDE;
            }
        } else {
            mMoveFlags &= ~MOVE_STEP_ASIDE;
            mCounters[13] = 0;
        }
    } else {
        mMoveFlags &= ~MOVE_STEP_ASIDE;
        mCounters[13] = 0;
    }

    int idle = 1;
    if (mObject->getMainAnimTarget() != nullptr) {
        u32 moving = mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_IN_WATER);
        idle = !moving;
    }
    if ((mMoveFlags & MOVE_NO_ROOM) && idle) {
        mObject->mColi.setLevel(101);
    } else {
        mObject->mColi.setLevel(100);
    }

    mCounters[4] = 0;
    if (hold) {
        mCounters[2] = 0;
        mCounters[1] = 0;
        mCounters[3] = 0;
        mMoveFlags |= MOVE_STOPPED;
        mMoveFlags &= ~MOVE_DETOUR_ALL;
        mCtrl->setMoveRate(0.0f);
    }
    return 0;
}

// tickCounterWrap - tick counter; on wrap set data flag + transition (0x5C)
int cf::CtrlMovePC::tickCounterWrap() {
    s16 v = mCounters[1];          // 0x126
    mCounters[1] = (s16)(v + 1);
    if (v >= 8) {
        mCounters[1] = 0;
        mCtrl->mInputFlags |= CActInput::INPUT_JUMP;
        mStateFunc = &cf::CtrlMovePC::facingSinCosUpdate;
    }
    mCtrl->setMoveRate(0.0f);
    return 0;
}

// flagTransitionReset - flag-driven state transition + counter reset (0xB0)
int cf::CtrlMovePC::flagTransitionReset() {
    if ((mMoveFlags & MOVE_LEADER_STILL) == 0) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    } else {
        if (mLeaderDist >= 36.0f && mCounters[17] <= 0) {
            mMoveFlags = (mMoveFlags & ~MOVE_WARP_REQUEST) | MOVE_REPOSITION;
            mStateFunc = &cf::CtrlMovePC::updateReposition;
            mCounters[7] = 0;      // 0x132
        }
    }
    u32 g = mMoveFlags;
    mCounters[2] = 0;              // 0x128
    g |= MOVE_STOPPED;
    mCounters[1] = 0;              // 0x126
    g &= ~MOVE_DETOUR_ALL;
    mCounters[3] = 0;              // 0x12a
    mMoveFlags = g;
    mCtrl->setMoveRate(0.0f);
    return 0;
}

// counterFacingUpdate
int cf::CtrlMovePC::counterFacingUpdate() {
    s16 old = mCounters[15];               // 0x142
    mCounters[15] = (s16)(old + 1);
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
    mCounters[15] = 0;
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    return 0;
}
// ============================================================================
// probeGoalAngle - ground-probe angle search around the goal (0x310)
//
// From a point just above the stored goal position, cast short rays outward
// in four directions (starting at the object's facing, stepping pi/2 per
// retry) at two heights (dropping the start point each pass). On the first
// hit, return the surface normal converted to degrees (negated components
// on the first pass). If no ray hits anything, return the facing angle.
// ============================================================================
f32 cf::CtrlMovePC::probeGoalAngle() {
    ml::CVec3 goal = mGoal;
    goal.y += 1.0f;
    for (int i = 0; i < 2; i++) {
        f32 ang = mObject->getRotY();
        for (int j = 0; j < 4; j++) {
            ml::CVec3 dir(2.0f * ml::math::sin(ang), 0.0f, 2.0f * ml::math::cos(ang));
            ml::CVec3 normal;
            ml::CVec3 start = goal - dir;
            ml::CVec3 end = goal + dir;
            if (isSegmentBlocked(start, end, 0, 0x2000) != 0) {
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
// ============================================================================
// updatePairFollow - pair-follow mode update (0x2A8 bytes)
//
// Runs each tick from updateTop. When follow mode (WAY_PAIR_SPOT_ACTIVE)
// is active it either cancels it (too far / spot occupied but arrived) or
// re-targets the stored candidate spot. Otherwise it maintains the follow
// request bits from distance thresholds. Finally, if a reposition is pending,
// it walks an angle/ring probe grid around the character (index mCounters[16],
// low 3 bits = direction step, high bits = ring radius), raycasts each
// candidate, and on a valid free ground spot commits it via moveBaseRoute.
// ============================================================================
void cf::CtrlMovePC::updatePairFollow() {
    if (mWayFlags & WAY_PAIR_SPOT_ACTIVE) {
        if (mLeaderDist >= 20.0f || (!(mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR))
                && !(mPlayer->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)))) {
            // Too far from the leader, or neither is fighting: drop the spot.
            mWayFlags &= ~(WAY_PAIR_SPOT_FOUND | WAY_PAIR_SPOT_ACTIVE);
            mWayFlags |= WAY_PAIR_TOO_FAR | WAY_PAIR_WAITS;
            mCounters[16] = 0;
        } else {
            int hold = 1;
            if (mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)) {
                ml::CVec3 diff;
                diff.sub(*mObject->getPosVector(), mPairSpot);
                if (diff.lenSq() <= 0.36f) {
                    hold = 0;
                    mWayFlags &= ~WAY_PAIR_SPOT_FOUND;
                    mWayFlags |= WAY_AT_PAIR_SPOT;
                }
            }
            mMoveFlags |= MOVE_FIXED_GOAL;
            mFixedGoal = mPairSpot;
            if (hold) {
                mMoveFlags |= MOVE_TO_PAIR_SPOT;
                mFixedGoal = mPairSpot;
                return;
            }
        }
    } else if (mWayFlags & WAY_PAIR_TOO_FAR) {
        mWayFlags |= WAY_PAIR_WAITS;
        if (mLeaderDist <= 5.0f) {
            mWayFlags &= ~WAY_PAIR_TOO_FAR;
        }
    } else if (mLeaderDist >= 8.0f) {
        mWayFlags |= WAY_PAIR_TOO_FAR | WAY_PAIR_WAITS;
    }

    if ((mObject->getMainAnimTarget()->mMoveFlags.test(cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)) && !(mWayFlags & WAY_PAIR_TOO_FAR)) {
        if (mWayFlags & WAY_PAIR_SPOT_FOUND) {
            ml::CVec3 diff;
            diff.sub(mPos, mPairSpot);
            if (diff.lenSq() <= 400.0f) {
                mCounters[16] = 0;
                if (!(mMoveFlags & MOVE_FIXED_GOAL)) {
                    mMoveFlags |= MOVE_TO_PAIR_SPOT | MOVE_FIXED_GOAL;
                    mFixedGoal = mPairSpot;
                }
                return;
            }
            mWayFlags &= ~WAY_PAIR_SPOT_FOUND;
        }

        // Probe rings around the character until a reachable ground spot appears.
        for (int i = 0; i < 4; i++) {
            if (mCounters[16] < 0xF0) {
                ml::CVec3 probe(*mObject->getPosVector());
                probe.y += 5.0f;
                f32 angle = (mCounters[16] & 7) * ml::quarterpi;
                f32 radius = 1.0f + (mCounters[16] >> 4);
                probe.x += radius * ml::math::sin(angle);
                probe.z += radius * ml::math::cos(angle);
                if (ScnColi_QueryVertical(&probe, -10.0f, 0.7071f, 0x4a05, 0, 0) != 0
                    && ScnColi_HitHasFlag(0x20000, 0) == 0) {
                    f32 reach = 19.0f;
                    ml::CVec3 spot;
                    ScnColi_CopyHitPos(&spot, 0);
                    ml::CVec3 diff;
                    diff.sub(mPos, spot);
                    if (diff.lenSq() <= reach * reach && this->followRoute(&spot, 0) != 0) {
                        mPairSpot = spot;
                        mWayFlags |= WAY_PAIR_SPOT_FOUND | WAY_PAIR_SPOT_ACTIVE;
                        mCounters[16] = 0;
                        return;
                    }
                }
                mCounters[16]++;
            } else {
                mCounters[16] = 0;
            }
        }
    } else {
        mCounters[16] = 0;
        mWayFlags &= ~WAY_PAIR_SPOT_FOUND;
    }
}
