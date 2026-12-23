// Translation unit for kyoshin/cf/CtrlMovePC
//
// CtrlMovePC - player-character movement controller. A state machine driven
// by a pointer-to-member-function (ptmf) at +0x108, dispatched each tick.
// Reconstructed from retail assembly (build/us/asm/kyoshin/cf/CtrlMovePC.s).
//
// All 20 functions use placeholder retail symbols (extern "C") so hexdiff /
// objdiff can pair them exactly with the retail object.

#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/cf/CfSpawnPose.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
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
#include "kyoshin/code_800B06A4.hpp"
#include "monolib/scn/UnkClass_8047D2AC.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

using cf::CtrlMovePC;


// ---- external runtime / engine symbols (exact retail names) ----
extern "C" {




// Engine helpers (allocFreeNode / dispatchScnCommand / updateWalker come
// from kyoshin/cf/CtrlMoveBase.hpp).





// Kept label spellings in fully matched functions: turning these frozen
// constant-pool references into literals gives anonymous reloc targets there.
}

// name-guess: take a move-task node from the game manager's pool unless one is held.
// Inline: retail builds the bool result (li 1 / li 0) and tests it in both callers.
inline bool cf::CtrlMovePC::ensureTask() {
    if (mTask == NULL) {
        cf::CfObjectMap* gm = cf::CfGameManager::getGameSubManager();
        if (gm != NULL) {
            UnkClass_8047CD0C* pool = &gm->field_0x2F2C;
            if (pool != NULL && pool->mData != NULL) {
                mTask = pool->allocFreeNode();
                if (mTask != NULL) {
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
    if (mTask != 0) {
        cf::CfObjectMap* gm = cf::CfGameManager::getGameSubManager();
        if (gm != 0) {
            UnkClass_8047CD0C* p = &gm->field_0x2F2C;
            if (p != 0) {
                p->releaseNode(mTask);
            }
        }
        mTask = 0;
    }
}

// name-guess: once per tick, look for ground half a unit ahead of our object
// (flag 0x800: none, 0x1000: the ground found carries attribute 0x20000).
// Inline: updateWalk and updateApproach hold the same expansion, with the
// probe point below every other temporary of the caller.
inline void cf::CtrlMovePC::probeGroundAhead(const ml::CVec3& dir) {
    if (!(mFlags50 & 0x400u)) {
        mFlags50 |= 0x400u;
        ml::CVec3 probe(mpDataPtr->mField28->CfObject_getPosVector()->x + 0.5f * dir.x,
                        2.0f + mpDataPtr->mField28->CfObject_getPosVector()->y,
                        mpDataPtr->mField28->CfObject_getPosVector()->z + 0.5f * dir.z);
        if (ScnRes_VertRayForward_E398(&probe, -4.0f, 0.0f, 0x4a05, 0, 0) != 0) {
            if (ScnRes_EntryFlagThunk_E5A4(0x20000, 0) != 0) {
                mFlags50 |= 0x1000u;
            }
        } else {
            mFlags50 |= 0x800u;
        }
    }
}

// ============================================================================
// CtrlMovePC::CtrlMovePC - constructor
// ============================================================================
CtrlMovePC::CtrlMovePC(CtrlPc* owner, CfObjectMove* obj) : CtrlMoveBase(owner) {

    mStateFunc = 0;
    this->resetState();

    mFlags4C = 0x80000000u;
    mFlags50 = 0;

    mPos   = ml::CVec3::zero;
    mVec6C = ml::CVec3::zero;
    mVecA8 = ml::CVec3::zero;
    mVecD8 = ml::CVec3::zero;
    mVecB4 = ml::CVec3::zero;
    mVec90 = ml::CVec3::zero;

    mFloat100 = 0.0f;

    mArr124[17] = 0;
    mArr124[16] = 0;
    mArr124[15] = 0;
    mArr124[14] = 0;
    mArr124[13] = 0;
    mArr124[12] = 0;
    mArr124[11] = 0;
    mArr124[10] = 0;
    mArr124[9]  = 0;
    mArr124[8]  = 0;
    mArr124[7]  = 0;
    mArr124[6]  = 0;
    mArr124[5]  = 0;
    mArr124[4]  = 0;
    mArr124[3]  = 0;
    mArr124[2]  = 0;
    mArr124[1]  = 0;
    mArr124[0]  = 0;

    mObject = MapFx_ResolveOwner(obj);
    mShort120 = 1;
    mShort122 = 1;
    mTask = 0;
}


// ============================================================================
// resetState - restart the state machine at the approach state.
// ============================================================================
void cf::CtrlMovePC::resetState() {
    this->clearMoveFlags();
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    this->releaseWalkNode();
}

// releaseTaskReset - release active task, reset base (0x60 bytes)
// ============================================================================
void cf::CtrlMovePC::releaseTaskReset() {
    releaseTask();
    this->releaseWalkNode();
}



// topTickDispatch - top-level tick: query object, gate on battle state, run the
// state-machine dispatch loop (0xAC).
// ============================================================================
void cf::CtrlMovePC::topTickDispatch() {
    f32 v = mObject->CfObject_getMoveSpeedRate();
    if (0.0f == v) {
        return;
    }

    // Ternary materialization: MWCC emits li 0 / cmplwi / blt / cmplwi /
    // bgt / li 1 for the nested ternary form (avoids the range-fold).
    int battleState = ((cf::CBattleManager*)cf::CBattleManager::getInstance())->mChain.unk0[2];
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

// Zero the 18-short array at 0x124..0x146 (retail emits 18 explicit sth).
static inline void zeroArr(CtrlMovePC* s) {
    s->mArr124[17]=0; s->mArr124[16]=0; s->mArr124[15]=0; s->mArr124[14]=0;
    s->mArr124[13]=0; s->mArr124[12]=0; s->mArr124[11]=0; s->mArr124[10]=0;
    s->mArr124[9]=0;  s->mArr124[8]=0;  s->mArr124[7]=0;  s->mArr124[6]=0;
    s->mArr124[5]=0;  s->mArr124[4]=0;  s->mArr124[3]=0;  s->mArr124[2]=0;
    s->mArr124[1]=0;  s->mArr124[0]=0;
}



// ============================================================================
// condFullReset - conditional full reset + task release (0x198)
// ============================================================================
void cf::CtrlMovePC::condFullReset(int flag) {
    if (flag != 0) {
        this->resetState();
        mFlags4C = 0x80000000u;
        mFlags50 = 0;

        mPos   = ml::CVec3::zero;
        mVec6C = ml::CVec3::zero;
        mVecA8 = ml::CVec3::zero;
        mVecD8 = ml::CVec3::zero;
        mVecB4 = ml::CVec3::zero;
        mVec90 = ml::CVec3::zero;
        mFloat100 = 0.0f;
        zeroArr(this);
        releaseTask();
        mFlags4C = 0x80000100u;
    } else {
        mFlags4C |= 0x100u;
    }
}

// ============================================================================
// resetAndSetPos - reset (gated on flag bit) then set position (0x1B0)
// ============================================================================
void cf::CtrlMovePC::resetAndSetPos(const ml::CVec3* pos) {
    if (mFlags4C & 0x00800000u) {        // rlwinm. bit 8
        this->resetState();
        mFlags4C = 0x80000000u;
        mFlags50 = 0;

        mPos   = ml::CVec3::zero;
        mVec6C = ml::CVec3::zero;
        mVecA8 = ml::CVec3::zero;
        mVecD8 = ml::CVec3::zero;
        mVecB4 = ml::CVec3::zero;
        mVec90 = ml::CVec3::zero;
        mFloat100 = 0.0f;
        zeroArr(this);
        releaseTask();
    }
    mVec6C = *pos;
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

    if ((mFlags4C & 0x800000u) == 0) {
        mFlags4C |= 0x00800000u;
        this->clearNodeFlags();
        releaseTask();
        ml::CVec3* pos = mObject->CfObject_getPosVector();
        mVecD8 = *pos;
        mFloatParam1 = 32.0f;      // 32.0
        (mObject)->mColi.mLevel = 100;
        static_cast<cf::CtrlAct*>(mpDataPtr)->updateData70();
        mArr124[17] = 0;
        mArr124[16] = 0;
        mArr124[15] = 0;
        mArr124[14] = 0;
        mArr124[13] = 0;
        mArr124[12] = 0;
        mArr124[11] = 0;
        mArr124[10] = 0;
        mArr124[9]  = 0;
        mArr124[8]  = 0;
        mArr124[7]  = 0;
        mArr124[6]  = 0;
        mArr124[5]  = 0;
        mArr124[4]  = 0;
        mArr124[3]  = 0;
        mArr124[2]  = 0;
        mArr124[1]  = 0;
        mArr124[0]  = 0;
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    // Detect which party slot holds this character, and the last other slot in use.
    cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
    u16 charId = mObject->unk8C_3;
    int mine = 0;
    int other = 0;
    for (int i = 1; i < 3; i++) {
        int id = party->ids.arr1[i];
        if (id == 0) {
            break;
        }
        if (charId == id) {
            mine = i;
            mShort122 = i;
        }
        if (charId != id) {
            other = i;
        }
    }

    mPlayer = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (mPlayer != 0 && mine != 0 && mObject->getMainAnimTarget() != 0 && mPlayer->getMainAnimTarget() != 0) {
        mVec6C = mPos;
        mPos = *mPlayer->CfObject_getPosVector();
        mFloat100 = mPlayer->CfObject_getMoveHeadAngle();
        if (mFlags4C & 0x80000000u) {
            mVec6C = mPos;
            mFlags4C &= ~0x80000000u;
        }

        // --- direction and distance to the leader ---
        mVec84.sub(mPos, *mObject->CfObject_getPosVector());
        f32 dist = mDistFC = nw4r::math::VEC3Len(mVec84);
        if (dist) {
            mVec78 = mVec84 / dist;
        } else {
            mVec78.set(0.0f, 0.0f, 1.0f);
        }

        mFloatParam2 = 0.1f;
        mFlags4C &= 0xFFE3E15Fu;
        mFlags50 &= 0xFFF862FDu;

        cf::CActParamAnimGame* own = mObject->getMainAnimTarget();
        cf::CActParamAnimGame* lead = mPlayer->getMainAnimTarget();
        own->field4EC &= ~0x20u;
        own->field4EC &= ~0x200u;
        own->field4EC &= ~0x800u;

        // --- where the leader started to climb or swim (mVec9C) ---
        if ((lead->field530 & 0xC) || (lead->field530 & 0x30)) {
            if (!(mFlags50 & 0x8u)) {
                if ((lead->field530 & 0x4) || (lead->field530 & 0x8)) {
                    mVec9C = mPos;
                } else if (lead->field530 & 0x10) {
                    mVec9C = mPos;
                    mVec9C.y += 1.0f;
                } else if (lead->field530 & 0x20) {
                    mVec9C = mPos;
                    mVec9C.y -= 1.0f;
                }
                mFlags50 |= 0x48u;
            }
        }

        if (lead->field530 & 1) {
            if (own->field530 & 1) {
                mFlags50 |= 0x2u;
                if (!(lead->field530 & 0xC) && !(lead->field530 & 0x30)) {
                    mFlags50 &= ~0x48u;
                }
            } else {
                if (!(mFlags50 & 0x8u)) {
                    mVec9C = mPos;
                    mVec9C.y = mObject->CfObject_getPosVector()->y;
                    if (own->field0C.test(0x2)) {
                        mFlags50 |= 0x8u;
                    }
                }
                mVecCC = mVec9C;
                mFlags4C |= 0x1000u;
                mFlags50 &= ~0x80u;
            }
            mFlags50 |= 0x101u;
        } else {
            if (own->field530 & 1) {
                if (!(mFlags50 & 0x8u)) {
                    mVec9C = mPos;
                    if (lead->field0C.test(0x2)) {
                        mFlags50 |= 0x8u;
                        mVec9C.y -= 2.0f;
                    }
                } else if (!(mFlags50 & 0x40u) && (lead->field0C.test(0x2))) {
                    mFlags50 |= 0x40u;
                    mVec9C.y = mPos.y - 2.0f;
                }
                mVecCC = mVec9C;
                mFlags4C |= 0x1000u;
                mFlags50 |= 0x102u;
            } else {
                mFlags50 &= ~0xC8u;
            }
            mFlags50 &= ~0x1u;
        }

        // --- fixed goal (0x1000, mVecCC) from the map gimmick or the animation flags ---
        if (!(mFlags4C & 0x1000u)) {
            if (getUnk80664658()->mFlags & 0x8000u) {
                const ml::CVec3* pos = mObject->CfObject_getPosVector();
                if (getUnk80664658()->probeLockAccept(pos) == 0) {
                    mFlags4C |= 0x1000u;
                    mVecCC = mPos;
                }
            }
            if (!(mFlags4C & 0x1000u)) {
                if (lead->field4EC & 0x1000000u) {
                    if (own->field4EC & 0x1000000u) {
                        mFlags4C &= ~0xA000u;
                    } else {
                        if (!(mFlags4C & 0x8000u)) {
                            mVecCC = mVec6C;
                        }
                        mFlags4C |= 0x9000u;
                    }
                } else if (own->field4EC & 0x1000000u) {
                    if (!(mFlags4C & 0x8000u)) {
                        mVecCC = mPos;
                    }
                    mFlags4C |= 0x9000u;
                } else {
                    mFlags4C &= ~0xA000u;
                }
                if (mFlags4C & 0x1000u) {
                    f32 dx = mVecCC.x - mObject->CfObject_getPosVector()->x;
                    f32 dz = mVecCC.z - mObject->CfObject_getPosVector()->z;
                    if (dx * dx + dz * dz <= 0.25f) {
                        mFlags4C |= 0x2000u;
                        mVecCC = mPos;
                    }
                }
            }
        }

        if (own->field0C.test(0x200000)) {
            mFlags4C |= 0x600u;
        } else if (own->mAnimOffset.x * own->mAnimOffset.x + own->mAnimOffset.z * own->mAnimOffset.z >= 25.0f) {
            mFlags4C |= 0x400u;
        }

        cf::CtrlPc* leadCtrl = (cf::CtrlPc*)mPlayer->CfObject_getCurrentTarget();
        if (leadCtrl != 0) {
            f32 speed = leadCtrl->mField14;
            if (speed >= 0.6f) {
                mFlags4C |= 0x80000u;
            }
            if (speed < 0.1f) {
                mFlags4C |= 0x100000u;
            }
        }

        updatePairFollow();

        if (mObject->hasActorStatus(4)) {
            mFlags4C |= 0x40000u;
        }
        if (mPlayer->hasActorStatus(4)) {
            if (++mArr124[11] > 60) {
                mArr124[11] = 60;
            }
        } else {
            mArr124[11] = 0;
        }
        if (--mArr124[17] < 0) {
            mArr124[17] = 0;
        }

        // --- ticks we have stood still ---
        ml::CVec3 diff;
        diff.sub(mVecA8, *mObject->CfObject_getPosVector());
        if (diff.lenSq() <= 1.0f) {
            if (++mArr124[0] >= 1000) {
                mArr124[0] = 1000;
            }
        } else {
            mVecA8 = *mObject->CfObject_getPosVector();
            mArr124[0] = 0;
            mArr124[1] = 0;
            mArr124[2] = 0;
        }

        // --- has the leader stood still? ---
        diff.sub(mVecB4, mPos);
        if (diff.lenSq() <= 1.0f) {
            mFlags4C |= 0x00200000u;
        } else {
            mFlags4C &= ~0x00200000u;
            mVecB4 = mPos;
            mArr124[1] = 0;
            mArr124[2] = 0;
        }

        // --- reasons to warp next to the leader ---
        if (!(mFlags4C & 0x8u)) {
            if ((own->field530 & 1) && mPlayer->checkStateFlags(0x100) != 0) {
                requestReposition();
            } else if ((mFlags4C & 0x100u) || mDistFC >= 100.0f) {
                requestReposition();
            } else if ((mFlags50 & 0x100u) && mDistFC >= 10.0f) {
                requestReposition();
            } else {
                ml::CVec3 step;
                step.sub(mPos, mVec6C);
                if (step.lenSq() >= 16.0f) {
                    requestReposition();
                } else if ((mFlags4C & 0x40000u) && mDistFC >= 40.0f) {
                    requestReposition();
                } else if (mDistFC >= ((mFlags4C & 0x800u) ? 20.0f : 15.0f)) {
                    if (++mArr124[9] >= 1200) {
                        mArr124[9] = 0;
                        requestReposition();
                    } else {
                        ml::CVec3 moved;
                        moved.sub(mVecD8, *mObject->CfObject_getPosVector());
                        if (moved.lenSq() <= 225.0f) {
                            if (++mArr124[10] >= 300) {
                                mArr124[10] = 0;
                                requestReposition();
                            }
                        } else {
                            mVecD8 = *mObject->CfObject_getPosVector();
                            mArr124[10] = 0;
                        }
                    }
                } else {
                    mArr124[9] = 0;
                    mArr124[10] = 0;
                }
            }
        }

        // --- which side of the leader to walk on ---
        if (other == 0 || other > mine) {
            f32 angle = mFloat100 + ml::halfpi;
            f32 s = ml::math::sin(angle);
            f32 c = ml::math::cos(angle);
            f32 side = mVec78.x * s + mVec78.z * c;
            if (mShort120 == 1) {
                if (side > 0.7f) {
                    mShort120 = 2;
                } else {
                    mShort120 = 1;
                }
            } else {
                if (side < -0.7f) {
                    mShort120 = 1;
                } else {
                    mShort120 = 2;
                }
            }
            mFlags50 &= ~0x80000u;
        } else {
            cf::CtrlPc* otherCtrl =
                (cf::CtrlPc*)cf::CfGameManager::getPlayer(other)->CfObject_getCurrentTarget();
            if (otherCtrl != 0) {
                if (otherCtrl->mMovePc.mShort120 == 2) {
                    mShort120 = 1;
                } else {
                    mShort120 = 2;
                }
            }
            mFlags50 |= 0x80000u;
        }

        if (mpSomePtr != 0) {
            own->field0C.reset(0x1000);
            mpSomePtr->mLimit = 6;
        }

        if (mFlags4C & 0x8u) {
            if (mShort122 == 1) {
                getUnk80664658()->mFlags |= 0x01000000u;
            } else {
                getUnk80664658()->mFlags |= 0x02000000u;
            }
        }

        if (!(gmPauseFlags & 0x04000000u)
            && cf::CBattleManager::getInstance()->unk20C8.field_0 == 0
            && cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) == 0
            && !mObject->hasActorStatus(8)
            && mObject->CActorParam_getHp() > 0.0f) {
            return 1;
        }
    }

    mpDataPtr->mField14 = 0.0f;
    return 0;
}

// ============================================================================
// Walk-stall checks (auto-inlined into updateApproach; dead-stripped).
// Retail keeps their ptmf constants (tickCounterWrap, flagTransitionReset,
// updateReposition) between updateTop's and enterApproach's in .data.
// ============================================================================
bool cf::CtrlMovePC::checkSlowStall() {
    if (mArr124[0] >= 10) {
        if (!(mFlags4C & 0x40000u) && !(mFlags50 & 0x100u)) {
            if (mArr124[1]++ >= 10) {
                mArr124[1] = 0;
                mStateFunc = &cf::CtrlMovePC::tickCounterWrap;
                return true;
            }
        } else {
            mArr124[1] = 0;
        }
    }
    return false;
}

bool cf::CtrlMovePC::checkLongStall() {
    if (mArr124[0] >= 0x78) {
        s16 c = mArr124[2];
        mArr124[2] = (s16)(c + 1);
        if (c >= 0x1e) {
            mArr124[2] = 0;
            mStateFunc = &cf::CtrlMovePC::flagTransitionReset;
            return true;
        }
    }
    return false;
}

void cf::CtrlMovePC::requestReposition() {
    if (mArr124[17] <= 0) {
        mFlags4C = (mFlags4C & ~0x100u) | 0x8u;
        mStateFunc = &cf::CtrlMovePC::updateReposition;
        mArr124[7] = 0;
    }
}

// ============================================================================
// func_8019A9C4 - main per-tick movement controller (0xB14 bytes)
//
// One-shot reset (flag 0x00800000): release the move task, clear the counters
// and check the distance to the leader. Then every tick: refresh the leader's
// position and heading, mirror the status queries into the animation flags,
// count the ticks we stand still far from the leader and, when stuck, too far
// away or asked to, warp to a free spot next to the leader.
// ============================================================================
void cf::CtrlMovePC::func_8019A9C4() {
    mPlayer = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));

    if (mFlags4C & 0x00800000u) {
        // --- one-shot reset ---
        this->clearNodeFlags();
        releaseTask();
        mFloatParam1 = 4.0f;
        mArr124[0] = 0;
        mArr124[1] = 0;
        mArr124[2] = 0;
        mArr124[3] = 0;
        mFloat100 = 0.0f;
        mArr124[9] = 0;
        mArr124[10] = 0;
        mArr124[13] = 0;
        mFlags50 = 0;
        mObject->mColi.mLevel = 100;
        mFloatParam2 = 0.25f;
        mFlags4C &= 0xE1634F1Fu;

        // Too far from the leader, and from the object it is tied to: ask for a new spot.
        if (mPlayer != 0) {
            const ml::CVec3* own = mObject->CfObject_getPosVector();
            ml::CVec3 diff;
            diff.sub(*mPlayer->CfObject_getPosVector(), *own);
            if (400.0f <= diff.lenSq() || 8.0f <= ml::math::abs(diff.y)) {
                if (mPlayer->CObjectParam_getSelfObjectId() != 0) {
                    cf::CfObjectActor* tied = MapFx_ResolveOwner(
                        findObjectById(mPlayer->CObjectParam_getSelfObjectId()));
                    if (tied != 0) {
                        own = mObject->CfObject_getPosVector();
                        diff.sub(*tied->CfObject_getPosVector(), *own);
                        if (400.0f <= diff.lenSq() || 8.0f <= ml::math::abs(diff.y)) {
                            mFlags4C |= 0x80u;
                        }
                    } else {
                        mFlags4C |= 0x80u;
                    }
                } else {
                    mFlags4C |= 0x80u;
                }
            }
        }
    }

    if (mPlayer == 0) {
        return;
    }
    if (mObject->getMainAnimTarget() == 0) {
        return;
    }

    mVec6C = mPos;
    mPos = *mPlayer->CfObject_getPosVector();
    mFloat100 = mPlayer->CfObject_getMoveHeadAngle();
    if (mFlags4C & 0x80000000u) {
        mVec6C = mPos;
        mFlags4C &= ~0x80000000u;
    }

    // --- status queries on our own object ---
    int condA = 1;
    int condB = 0;
    int condC = 1;
    if (!mObject->hasActorStatus(0xa) && !mObject->hasActorStatus(0x9)) {
        condC = 0;
    }
    if (mObject->hasActorStatus(0x1a) || mObject->hasActorStatus(0x19)) {
        condA = 0;
    } else if (condC != 0) {
        condB = 1;
    }

    // --- mirror the results into the animation controller's flag word ---
    cf::CActParamAnimGame* anim = mObject->getMainAnimTarget();
    if (condA != 0) {
        anim->field4EC |= 0x20u;
    } else {
        anim->field4EC &= ~0x20u;
    }
    anim = mObject->getMainAnimTarget();
    if (condB != 0) {
        anim->field4EC |= 0x200u;
    } else {
        anim->field4EC &= ~0x200u;
    }
    anim = mObject->getMainAnimTarget();
    if (condC == 0) {
        anim->field4EC |= 0x800u;
    } else {
        anim->field4EC &= ~0x800u;
    }

    // --- event camera or battle chain: hold the anchor on our own position ---
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0
        || cf::CBattleManager::getInstance()->mChain.isBattleType()
        || cf::CBattleManager::isChainRunning()) {
        mVecA8 = *mObject->CfObject_getPosVector();
        mArr124[8] = 0;
        return;
    }

    // --- count the ticks we stand still while far from the leader ---
    ml::CVec3 diff;
    diff.sub(mVecA8, *mObject->CfObject_getPosVector());
    cf::CtrlPc* ctrl = (cf::CtrlPc*)mObject->CfObject_getCurrentTarget();
    if (diff.lenSq() <= 1.0f && ctrl->mField14 >= 0.1f && condC == 0) {
        diff.sub(mPos, *mObject->CfObject_getPosVector());
        if (diff.lenSq() >= 2500.0f) {
            mArr124[8]++;
        } else {
            mVecA8 = *mObject->CfObject_getPosVector();
            mArr124[8] = 0;
        }
    } else {
        mVecA8 = *mObject->CfObject_getPosVector();
        mArr124[8] = 0;
    }

    if ((getUnk80664658()->mFlags & 0x8000u) && !(mFlags4C & 0x20u)) {
        const ml::CVec3* pos = mObject->CfObject_getPosVector();
        if (getUnk80664658()->probeLockAccept(pos) != 0) {
            mFlags4C |= 0x20u;
        } else {
            mFlags4C |= 0x80u;
        }
    }

    // --- warp next to the leader when stuck, too far away or asked to ---
    diff.sub(mPos, *mObject->CfObject_getPosVector());
    if (mArr124[8] >= 210 || diff.lenSq() >= 10000.0f || (mFlags4C & 0x180u)) {
        if (mObject->CActorParam_getHp() <= 0.0f) {
            return;
        }
        mArr124[8] = 0;
        cf::CfSpawnPose pose(ml::CVec3(mPos), mFloat100, 1, (u16)ml::math::mtRand(), 2.0f, 4.0f);
        ml::CVec3 spot;
        if (pose.ComputeSpawnPose(&spot) == 0) {
            if (sEneColiProbe->walkSegment(&mPlayer->mColi,
                    &(mPos + ml::CVec3(0.0f, 2.0f, 0.0f)),
                    &(mPos + ml::CVec3(0.0f, -2.0f, 0.0f)), 2, 1, 0) != 0) {
                ml::CVec3 hit = sEneColiProbe->mHitPos;
                spot.y = hit.y + 0.2f;
            } else {
                return;
            }
        }

        if (getUnk80664658()->mFlags & 0x8000u) {
            if (getUnk80664658()->probeLockAccept(&spot) == 0) {
                return;
            }
            if (ensureTask() && mTask->dispatchScnCommand(&mPos, 0.0f, 0.0f) != 0) {
                if (mTask->updateWalker(&mPos, &spot, 0.0f, 0.0f, 1) == 0) {
                    return;
                }
            }
        }

        if (isSegmentBlocked(mPos + ml::CVec3(0.0f, 0.8f, 0.0f),
                spot + ml::CVec3(0.0f, 0.8f, 0.0f), 0x44a05) != 0) {
            return;
        }
        mFlags4C &= ~0x180u;
        mObject->CfObject_syncMoveTarget(&spot);
        mObject->CfObject_syncModelRate(1.0f);
        mObject->setMoveSpeedGated(20.0f);
        if (mObject->getMainAnimTarget() != 0) {
            mObject->getMainAnimTarget()->mAnimOffset = ml::CVec3::zero;
        }
        this->clearNodeFlags();
        releaseTask();
    }
}
// ============================================================================
// updateWalk - walk-state update (0x2A0 bytes)
//
// Two entry modes keyed on flag 0x02000000:
//  - clear: steering update. If the stored facing is degenerate, reset the
//    tick counter; otherwise probe a ray from the object forward and either
//    rotate the stored facing (counter-gated) or steer to a spot beside the
//    object (moveBaseRoute).
//  - set: timed nudge of mVecC0 toward a fixed step with arrival gates,
//    then a two-iteration candidate-spot search around the object (probe
//    point + facing offset) committing through moveBaseRoute.
// Common tail drives the move task contact handling (wall slide) or the
// steering helper moveBaseUpdate.
// ============================================================================
int cf::CtrlMovePC::updateWalk() {
    const ml::CVec3* goal = &mVec54;

    if (mFlags4C & 0x02000000u) {
        // ---- detour: walk to the side spot in mVecC0 ----
        goal = &mVecC0;
        if (mFlags4C & 0x14000000u) {
            mArr124[3]++;
            if (mArr124[3] >= 30 && (mArr124[3] & 0xF) == 15) {
                if (sEneColiProbe->sweepSegNodes(&mObject->mColi,
                        &(*goal + ml::CVec3(0.0f, 0.5f, 0.0f)), 0, 0) != 0) {
                    mArr124[3] = 120;
                }
            }
            if (mArr124[3] >= 120) {
                mArr124[3] = 0;
                mFlags4C &= ~0x1E000000u;
            } else {
                ml::CVec3 diff;
                diff.sub(*mObject->CfObject_getPosVector(), mVecC0);
                if (mFlags4C & 0x04000000u) {
                    if (diff.x * diff.x + diff.z * diff.z <= 2.25f) {
                        mArr124[3] = 0;
                        mFlags4C |= 0x08000000u;
                        mFlags4C &= ~0x04000000u;
                    }
                } else {
                    if (diff.x * diff.x + diff.z * diff.z <= 1.0f) {
                        mArr124[3] = 0;
                        mFlags4C &= ~0x1E000000u;
                    }
                }
            }
        }

        if (mFlags4C & 0x08000000u) {
            // Look for a free spot 5.0 ahead, left then right of our heading.
            u16 level = mPlayer->mColi.mLevel;
            mPlayer->mColi.mLevel = level - 3;
            int blocked = 1;
            for (int i = 0; i < 2; i++) {
                f32 side = (i & 1) ? 1.0f : -1.0f;
                f32 angle = mFloat104
                          + side * (ml::quarterpi + 0.5f * ml::quarterpi * (mArr124[3] & 1));
                ml::CVec3 dir(ml::math::sin(angle), 0.0f, ml::math::cos(angle));
                ml::CVec3 from(mObject->CfObject_getPosVector()->x,
                               0.5f + mObject->CfObject_getPosVector()->y,
                               mObject->CfObject_getPosVector()->z);
                ml::CVec3 spot = from + dir * 5.0f;
                if (sEneColiProbe->walkSegment(&mObject->mColi, &from, &spot, 0, 0,
                        &sEneColiProbeBuffer) == 0) {
                    if (this->followRoute(&spot, 1) != 0) {
                        mArr124[3] = 0;
                        blocked = 0;
                        mFlags4C &= ~0x08000000u;
                        mFlags4C |= 0x10000000u;
                        mVecC0 = spot;
                        break;
                    }
                }
            }
            mPlayer->mColi.mLevel = level;
            if (blocked != 0) {
                if (++mArr124[3] >= 2) {
                    mArr124[3] = -60;
                    mFlags4C &= ~0x1E000000u;
                }
                ml::CVec3 diff;
                diff.sub(*mObject->CfObject_getPosVector(), mVecC0);
                if (diff.x * diff.x + diff.z * diff.z <= 0.25f) {
                    goal = &mVec54;
                }
            }
        }
        mFlags4C &= ~0x10000u;
    } else {
        // ---- direct path: start a detour after 15 blocked ticks ----
        u16 level = mPlayer->mColi.mLevel;
        mPlayer->mColi.mLevel = level - 3;
        if (mVec90.x || mVec90.z) {
            ml::CVec3 from(mObject->CfObject_getPosVector()->x,
                           0.5f + mObject->CfObject_getPosVector()->y,
                           mObject->CfObject_getPosVector()->z);
            if (sEneColiProbe->walkSegment(&mObject->mColi, &from,
                    &(from + mVec90 * 2.0f), 0, 0, &sEneColiProbeBuffer) != 0) {
                if (mArr124[3]++ >= 15) {
                    mArr124[3] = 0;
                    mFloat104 = ml::math::atan2Rad(mVec90.x, mVec90.z);
                    f32 angle = mFloat104 + ml::pi;
                    ml::CVec3 back(ml::math::sin(angle), 0.0f, ml::math::cos(angle));
                    mVecC0 = *mObject->CfObject_getPosVector() + back * 3.0f;
                    if (this->followRoute(&mVecC0, 1) != 0) {
                        goal = &mVecC0;
                        mFlags4C |= 0x06000000u;
                        mFlags4C &= ~0x10000u;
                    }
                }
            } else {
                mArr124[3] = 0;
            }
        } else {
            mArr124[3] = 0;
        }
        mPlayer->mColi.mLevel = level;
    }

    // ---- common tail: follow the route node while one is held ----
    if (mpSomePtr != 0) {
        if (mpSomePtr->updateWalker(mpDataPtr->mField28->CfObject_getPosVector(), goal,
                0.0f, 0.0f, 1) != 0) {
            mFlags4C &= ~0x01000000u;
            ml::CVec3 dir;
            dir = *goal - *mpDataPtr->mField28->CfObject_getPosVector();
            if (dir.x || dir.y || dir.z) {
                dir.normalizeSub();
            }
            ml::CVec3 out;
            out.x = mFloatParam2 * (dir.x - mVelocity.x) + mVelocity.x;
            out.z = mFloatParam2 * (dir.z - mVelocity.z) + mVelocity.z;
            out.y = 0.0f;
            if (out.x || out.y || out.z) {
                out.normalizeSub();
                if (mFloatParam2 <= 0.15f) {
                    probeGroundAhead(out);
                    if (mFlags50 & 0x800u) {
                        // No ground ahead: turn faster and slow down.
                        out.x = 0.6f * (dir.x - mVelocity.x) + mVelocity.x;
                        out.z = 0.6f * (dir.z - mVelocity.z) + mVelocity.z;
                        out.y = 0.0f;
                        mFlags50 |= 0x20000u;
                        if (out.x || out.y || out.z) {
                            out.normalizeSub();
                        }
                    }
                }
            }
            mVelocity = out;
            mVec90 = out;
            return 1;
        }
    }

    if (mFlags4C & 0x01000000u) {
        mFlags4C &= ~0x01000000u;
        if (this->updateMove(&mVec90, goal, 0, 0) != 0) {
            return 1;
        }
        mFlags50 |= 0x40000u;
        return 0;
    } else {
        if (this->updateMove(&mVec90, goal, 1, 1) != 0) {
            return 1;
        }
        mFlags50 |= 0x40000u;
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
    u32 f50 = mFlags50;
    mArr124[7] = 0;
    mFlags4C &= ~0x10000u;
    if (f50 & 2u) {
        // Paired movement: delegate to the reposition state handler.
        mStateFunc = &cf::CtrlMovePC::steerToGoal;
        mArr124[15] = 0;
        steerToGoal();
    } else {
        if (mFlags4C & 0x1000u) {
            // Slope/height locked: keep the previous target.
            mVec54 = mVecCC;
        } else {
            ml::CVec3 pos = mPos;
            cf::CfSpawnPose info(pos, mFloat100, 6, mShort120, 2.0f, 0.0f);
            if (info.ComputeSpawnPose(&mVec54) != 0) {
                if (!(mFlags4C & 0x10000u)) {
                    if (ensureTask() && mTask->updateWalker(&mPos, &mVec54, 0.0f, 0.0f, 1) == 0) {
                        mVec54 = mPos;
                        mFlags4C |= 0x10000u;
                    }
                }
            } else {
                mVec54 = mPos;
                mFlags4C |= 0x10000u;
            }
        }

        if (updateWalk() == 0 && !(mFlags4C & 0x1000u)) {
            mVec54 = mPos;
            mFlags4C |= 0x10000u;
        }
        mStateFunc = &cf::CtrlMovePC::updateApproach;
        mFlags4C |= 0x10u;
        updateApproach();
        mFlags4C &= ~0x10u;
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
    if (mArr124[7]++ > 12) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    }

    // Arrival radius for this tick; inside the limit the walk state takes over.
    u32 f4C = mFlags4C;
    f32 radius;
    if (f4C & 0x00001000u) {
        if (mFlags50 & 1u) {
            // Follow mode: hand over to updateFollow when we are close to the
            // goal, or when the first other member is closer to us than the goal
            // and within 3.5 of our object.
            radius = 0.4f;
            int follow = 0;
            if (mDistFC > 3.5f) {
                ml::CVec3 diff;
                for (int i = 1; i < 3; i++) {
                    cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
                    if (p == 0 || mShort122 == i) {
                        continue;
                    }
                    diff.sub(*p->CfObject_getPosVector(), mPos);
                    if (diff.lenSq() <= mDistFC * mDistFC) {
                        const ml::CVec3* own = mObject->CfObject_getPosVector();
                        diff.sub(*p->CfObject_getPosVector(), *own);
                        if (diff.lenSq() <= 12.25f) {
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
            if (f4C & 0x00000800u) {
                mFloatParam2 = 0.25f;
                radius = 0.5f;
            } else {
                radius = 0.1f;
            }
            if (mDistFC <= 0.8f) {
                mStateFunc = &cf::CtrlMovePC::tickState;
            }
        }
    } else if (f4C & 0x00000400u) {
        radius = 1.0f;
        f32 limit;
        if (f4C & 0x00000200u) {
            limit = 6.0f * 1.2f;
        } else {
            limit = 6.0f;
        }
        if (mDistFC <= limit) {
            mStateFunc = &cf::CtrlMovePC::tickState;
        }
    } else if (f4C & 0x00010000u) {
        radius = 4.0f * mShort122;
        if (mDistFC <= radius) {
            mStateFunc = &cf::CtrlMovePC::tickState;
        }
    } else {
        radius = 1.0f;
        if (mDistFC <= 2.0f) {
            mStateFunc = &cf::CtrlMovePC::tickState;
        }
    }

    // --- goal distance bookkeeping ---
    ml::CVec3 delta;
    delta.sub(*mObject->CfObject_getPosVector(), mVec54);
    f32 dist2;
    if (delta.y * delta.y <= 9.0f || (mFlags50 & 1u)) {
        dist2 = delta.x * delta.x + delta.z * delta.z;      // horizontal only
    } else {
        dist2 = delta.lenSq();
    }

    if (dist2 >= radius * radius) {
        // --- pick the walk speed for this tick ---
        u32 flags = mFlags4C;
        f32 spd = 1.0f;
        if (!(flags & 0x00001000u)) {
            if (dist2 < (4.0f + radius) * (4.0f + radius)) {
                if (!(flags & 0x4u)) {
                    if (flags & 0x2u) {
                        spd = 0.4f;
                        if (++mArr124[5] > 30) {
                            mArr124[5] = 30;
                            if (dist2 < (1.0f + radius) * (1.0f + radius)) {
                                mArr124[5] = 0;
                                mFlags4C = flags & ~0x2u;
                            }
                        }
                    } else {
                        if (dist2 > (3.0f + radius) * (3.0f + radius)) {
                            mFlags4C = flags | 0x2u;
                        }
                        mArr124[5] = 0;
                        spd = 0.2f;
                    }
                } else if (flags & 0x00100000u) {
                    f32 range = 2.0f + radius;
                    if (dist2 < range * range) {
                        spd = 0.3f * (nw4r::math::FSqrt(dist2) / range) + 0.1f;
                    }
                }
            } else {
                mFlags4C = flags | 0x4u;
                if (dist2 > 64.0f) {
                    spd = 0.1f * (nw4r::math::FSqrt(dist2) - 8.0f) + 1.0f;
                    mFloatParam2 = 0.25f;
                    if (spd > 1.5f) {
                        spd = 1.5f;
                    }
                }
            }

            // Arrived earlier: stand still until the goal moves away again.
            if (mFlags4C & 1u) {
                spd = 0.0f;
                if (dist2 >= (1.0f + radius) * (1.0f + radius)) {
                    mFlags4C &= ~0x7u;
                }
            }
        }

        // --- hold the start of a move for 15 or 30 ticks ---
        if (mFlags50 & 0x80000u) {
            if (spd) {
                mArr124[4]++;
                if (mFlags4C & 0x00080000u) {
                    if (mArr124[4] < 15) {
                        spd = 0.0f;
                    } else {
                        mArr124[4] = 30;
                    }
                } else {
                    if (mArr124[4] < 30) {
                        spd = 0.0f;
                    } else {
                        mArr124[4] = 30;
                    }
                }
            } else {
                mArr124[4] = 0;
            }
        }

        if (spd) {
            if (!(mFlags4C & 0x10u)) {
                updateWalk();
            }
            if (mFlags50 & 0x20000u) {
                spd = 0.1f;
            }
            probeGroundAhead(mVec90);

            // No ground ahead: wait, then look for a new spot.
            if (mFlags50 & 0x40000u) {
                if (mArr124[11] < 50) {
                    if (mFlags50 & 0x800u) {
                        spd = 0.0f;
                        if (++mArr124[12] >= 90) {
                            mArr124[12] = 0;
                            if (mArr124[17] <= 0) {
                                mFlags4C &= ~0x100u;
                                mFlags4C |= 0x8u;
                                mStateFunc = &cf::CtrlMovePC::updateReposition;
                                mArr124[7] = 0;
                            }
                        }
                    } else {
                        mArr124[12] = 0;
                    }
                }
            } else {
                mArr124[12] = 0;
            }

            u32 f50 = mFlags50;
            if ((f50 & 0x1000u) && !(f50 & 0x8000u)
                && !(mObject->getMainAnimTarget()->field4EC & 0x100u)
                && (mPlayer->getMainAnimTarget()->field4EC & 0x100u)) {
                mpDataPtr->mField14 = 0.0f;
                return 0;
            }

            if (spd >= 0.5f) {
                if (checkSlowStall()) {
                    spd = 0.0f;
                }
            } else {
                mArr124[1] = 0;
            }
            if (checkLongStall()) {
                spd = 0.0f;
            }

            this->setFacing(&mVec90, spd);
            return 0;
        }
    } else {
        // Inside the radius: turn towards the goal angle, or latch arrival.
        if (mFlags50 & 1u) {
            f32 ang = probeGoalAngle();
            mVec90.x = ml::math::sin(ang);
            mVec90.z = ml::math::cos(ang);
            this->setFacing(&mVec90, 0.2f);
            return 0;
        }
        mArr124[4] = 0;
        mFlags4C |= 1u;
    }

    // Arrived: reset counters and idle the move task.
    mArr124[2] = 0;
    mArr124[1] = 0;
    mArr124[3] = 0;
    mFlags4C |= 0x01000000u;
    mFlags4C &= ~0x1E000000u;
    mpDataPtr->mField14 = 0.0f;
    return 0;
}

// ============================================================================
// facingSinCosUpdate - facing sin/cos update or ptmf transition (0xC4)
// ============================================================================
int cf::CtrlMovePC::facingSinCosUpdate() {
    if (mFlags4C & 0x00040000u) {        // rlwinm. bit 13
        mVec90.y = 0.0f;      // 0x94 = 0.0
        cf::CfObjectActor* w = mObject;
        f32 s = w->CfObject_getMoveHeadAngle();                 // vtable 0x5b4
        mVec90.x = ml::math::sin(s);
        f32 c = mObject->CfObject_getMoveHeadAngle();
        mVec90.z = ml::math::cos(c);
        this->setFacing((const ml::CVec3*)&mVec90, 1.0f);
    } else {
        mStateFunc = &cf::CtrlMovePC::updateApproach;
        mpDataPtr->mField14 = 0.0f;
    }
    return 0;
}

// ============================================================================
// steerToGoal - state update: reposition / steer toward the goal (0x63C)
//
// Picks the goal from mVecCC/mPos, computes the delta to the object position,
// scans the party for the closest member (to bail toward), then applies the
// distance-gated state transitions and finally steers the facing direction
// toward the movement vector (setMoveFacing).
// ============================================================================
int cf::CtrlMovePC::steerToGoal() {
    if (!(mFlags50 & 0x2u)) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        mArr124[15] = 0;
        return 1;
    }

    // Goal selection: freeze on the stored goal while slope-locked.
    ml::CVec3 goalSel;
    if (mFlags4C & 0x1000u) {
        goalSel = mVecCC;
    } else {
        goalSel = mPos;
    }
    ml::CVec3 goal;
    goal = goalSel;

    ml::CVec3 dGoal;
    const ml::CVec3* pos = mObject->CfObject_getPosVector();
    dGoal.sub(*pos, goal);
    int act = 0;
    ml::CVec3 dSelf;
    dSelf.sub(*mObject->CfObject_getPosVector(), mPos);
    f32 dist = dSelf.lenSq();

    // First non-this party member; take it when it is at least as close as we
    // are (ties go to slot 2).
    cf::CfObjectMove* best = 0;
    for (int i = 1; i < 3; i++) {
        cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
        if (p == 0 || mShort122 == i) {
            continue;
        }
        ml::CVec3 diff;
        diff.sub(*p->CfObject_getPosVector(), mPos);
        f32 other = diff.lenSq();
        if (dist > other || (dist == other && mShort122 == 2)) {
            best = p;
        }
        break;
    }

    if (best != 0) {
        const ml::CVec3* bestPos = best->CfObject_getPosVector();
        ml::CVec3 diff;
        diff.sub(*mObject->CfObject_getPosVector(), *bestPos);
        f32 other = diff.lenSq();
        if (dist > other) {
            dist = other;
            dSelf = diff;
        }
    }

    f32 spd = 1.0f;      // move speed fed to the steer helper
    f32 slopeK = 0.333f; // side-slip scale
    if (mFlags50 & 0x4u) {
        if (mFlags50 & 0x20u) {
            if (dist >= 9.0f) {
                if (!(mFlags4C & 0x1000u) && best != 0) {
                    dGoal = dSelf;
                }
                act = 1;
            } else {
                mFlags50 &= ~0x24u;
            }
        } else if (dist <= 9.0f) {
            // Too close: aim the opposite way from the goal.
            dGoal = dSelf * -1.0f;
            spd = 1.2f;
            slopeK = 0.6f;
            act = 1;
        } else {
            mFlags50 &= ~0x4u;
        }
    } else if (dist >= 3.3f * 3.3f) {
        if (!(mFlags4C & 0x1000u) && best != 0) {
            dGoal = dSelf;
        }
        mFlags50 |= 0x24u;
        act = 1;
    } else if (!(mFlags4C & 0x100000u)) {
        if (dist <= 2.3f * 2.3f) {
            mFlags50 |= 0x4u;
            dGoal = dSelf * -1.0f;
            spd = 1.2f;
            slopeK = 0.6f;
            act = 1;
        }
    }

    if (act != 0) {
        if (!(mFlags50 & 1u)) {
            if (mArr124[0] >= 30) {
                if (mArr124[15]++ >= 60) {
                    mArr124[15] = 0;
                    requestReposition();
                    return 1;
                }
            }
        }

        // --- steer: rotate the facing toward the approach vector ---
        ml::CVec3 facing(ml::math::sin(mObject->CfObject_getMoveHeadAngle()), 0.0f,
                         ml::math::cos(mObject->CfObject_getMoveHeadAngle()));
        ml::CVec3 right;
        nw4r::math::VEC3Cross(right, facing, ml::CVec3(0.0f, 1.0f, 0.0f));
        // Right vector is flattened onto the XZ plane before normalizing.
        right.y = 0.0f;
        right.normalizeSub();

        ml::CVec3 work = dGoal;
        f32 flat = dGoal.x * dGoal.x + dGoal.z * dGoal.z;   // horizontal length^2
        if (0.25f >= flat) {
            work.x = work.z = 0.0f;
            mFlags50 &= ~0x80u;
        } else if (mFlags50 & 0x80u) {
            // Wall-slide hold: reuse the cached direction until the counter
            // runs out.
            work = mVecE4;
            if (--mArr124[14] <= 0) {
                mArr124[14] = 0;
                mFlags50 &= ~0x80u;
            }
        } else {
            f32 k;
            if (mFlags50 & 0x10u) {
                k = 1.0f;
            } else {
                k = slopeK;
                slopeK = 1.0f;
            }
            if (nw4r::math::FSqrt(flat) * k < slopeK * ml::math::abs(dGoal.y)) {
                // Slope case: climb straight up the surface toward the goal.
                int hit = 1;
                work.x = work.z = 0.0f;
                ml::CVec3 dir = work;
                dir.normalizeSub();
                ml::CVec3 from = *mObject->CfObject_getPosVector() - dir * 0.3f;
                if (isSegmentBlocked(from - facing, from + facing, 0, 0x2000) == 0) {
                    if (dGoal.x || dGoal.z) {
                        hit = 0;
                        work.x = dGoal.x;
                        work.z = dGoal.z;
                        work.y = 0.0f;
                    }
                }
                mFlags50 &= ~0x10u;
                if (hit == 0) {
                    mVecE4 = work;
                    mFlags50 |= 0x80u;
                    mArr124[14] = 60;
                }
            } else {
                // Flat case: run around the goal keeping its height offset.
                int hit = 1;
                work.y = 0.0f;
                ml::CVec3 dir = work;
                dir.normalizeSub();
                ml::CVec3 from = *mObject->CfObject_getPosVector() - dir * 0.3f;
                if (isSegmentBlocked(from - facing, from + facing, 0, 0x2000) == 0) {
                    if (dGoal.y) {
                        hit = 0;
                        work.x = work.z = 0.0f;
                        work.y = dGoal.y;
                    }
                }
                mFlags50 |= 0x10u;
                if (hit == 0) {
                    mVecE4 = work;
                    mFlags50 |= 0x80u;
                    mArr124[14] = 60;
                }
            }
        }

        // --- commit the steer direction ---
        work.normalizeSub();
        mVec90.y = 0.0f;
        mVec90.x = facing.x * -work.y;
        mVec90.z = facing.z * -work.y;
        f32 side = nw4r::math::FSqrt(work.x * work.x + work.z * work.z);
        if (work.x * right.x + work.z * right.z >= 0.0f) {
            side = -side;
        }
        mVec90.x += right.x * side;
        mVec90.z += right.z * side;
        this->setFacing(&mVec90, spd);
        return 0;
    }

    mArr124[15] = 0;
    mArr124[2] = 0;
    mArr124[1] = 0;
    mArr124[3] = 0;
    mFlags4C |= 0x01000000u;
    mFlags4C &= ~0x1E000000u;
    mpDataPtr->mField14 = 0.0f;
    return 0;
}
// ============================================================================
// updateFollow - state update: scan the other party members for one inside
// our personal space (within mDistFC of mPos), aim the goal at it, and run
// the distance-gated flag transitions / steering helper.
// ============================================================================
int cf::CtrlMovePC::updateFollow() {
    if ((mFlags4C & 0x1000u) && !(mFlags50 & 0x2u)) {
        ml::CVec3 goal = mVec78;
        f32 bestLen = mDistFC;

        for (int i = 1; i < 3; i++) {
            cf::CfObjectMove* p = cf::CfGameManager::getPlayer(i);
            if (p != NULL && mShort122 != i) {
                ml::CVec3 d;
                nw4r::math::VEC3Sub(d, *p->CfObject_getPosVector(), mPos);
                if (d.lenSq() <= mDistFC * mDistFC) {
                    // Keep to the far side of the first member in range.
                    nw4r::math::VEC3Sub(d, *p->CfObject_getPosVector(), *mObject->CfObject_getPosVector());
                    bestLen = nw4r::math::FSqrt(d.lenSq());
                    if (bestLen) {
                        goal = d / bestLen;
                    }
                }
                break;
            }
        }

        if (bestLen < 4.0f) {
            if (bestLen < 3.0f) {
                if (mFlags4C & 0x20000000u) {
                    ml::CVec3 dir = *mObject->CfObject_getPosVector() - goal;
                    if (this->followRoute(&dir, 1) != 0) {
                        this->chaseTarget(&mVec90, &dir);
                        this->setFacing(&mVec90, 0.2f);
                        return 0;
                    }
                } else if (bestLen < 2.2f) {
                    mFlags4C |= 0x20000000u;
                }
            } else {
                mFlags4C &= ~0x20000000u;
            }

            mArr124[2] = 0;
            mArr124[1] = 0;
            mArr124[3] = 0;
            mFlags4C |= 0x01000000u;
            mFlags4C &= ~0x1E000000u;
            mpDataPtr->mField14 = 0.0f;
            return 0;
        }
    }

    mFlags4C &= ~0x20000000u;
    mStateFunc = &cf::CtrlMovePC::enterApproach;
    return 0;
}
// ============================================================================
// updateReposition - reposition state update: pick a spot beside the party
// leader (or in front), steer the candidate toward it, and commit the move
// (0x9BC bytes). Returns 0 on every path.
// ============================================================================
int cf::CtrlMovePC::updateReposition() {
    mFlags4C |= 0x8;
    mpDataPtr->mField14 = 0.0f;

    // Bail out while the move-state reports an active condition/anim lock.
    cf::CActParamAnimGame* sub = (mObject)->getMainAnimTarget();
    if (sub != 0) {
        u16 fl = sub->field530;
        if ((fl & 0xC) != 0 || (fl & 0x30) != 0) {
            return 0;
        }
    }

    int flag = 0;          // height-clamp enable (set only in follow branch)
    f32 radius;
    f32 height;            // candidate ground height from party info
    ml::CVec3 goal;

    if (mFlags50 & 1) {
        // Follow mode: aim at a spot offset around the leader.
        u32 f4C = mFlags4C;
        ml::CVec3 target = mPos;
        f32 angle;
        if (!(f4C & 0x20000)) {
            mFlags4C |= 0x20000;
            if (mShort120 == 1) {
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
        mat.setRotY(mFloat100);
        mat.addRotZ(angle);
        nw4r::math::VEC3TransformNormal(v, mat, v);
        v *= radius;
        target += v;

        f32 c3 = ml::math::cos(mFloat100);
        f32 s3 = ml::math::sin(mFloat100);
        ml::CVec3 facing(s3, 0.0f, c3);
        if (isSegmentBlocked(target - facing, target + facing, 0, 0x2000) != 0) {

        // Reject spots overlapping another party member's personal space.
        int clear = 1;
        for (int i = 1; i < 3; i++) {
            cf::CfObjectActor* p = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
            if (p == 0 || mObject == p) {
                continue;
            }
            ml::CVec3* pp = p->CfObject_getPosVector();
            v.sub(*pp, target);
            if (v.x * v.x + v.z * v.z < 0.4899999797344208f
                && ml::math::abs(v.y) < 2.0f) {
                clear = 0;
            }
            break;
        }
        if (clear != 0) {

        ScnRes_CopyEntryMid(&v, 0);
        v.y = 0.0f;
        v.normalizeSub();
        ScnRes_CopyEntryHead(&goal, 0);
        goal += v * 0.4f;
        mArr124[9] = 0;
        mStateFunc = &cf::CtrlMovePC::counterFacingUpdate;
        mArr124[15] = 0;
        } else {
            return 0;
        }
        } else {
            return 0;
        }
    } else {
        // Normal mode: query the party-spot builder for a candidate.
        u32 f4C = mFlags4C;
        if (!(f4C & 0x20000)) {
            mFlags4C |= 0x20000;
            cf::CfSpawnPose p1(ml::CVec3(mPos), mFloat100, 6, mShort120, 2.0f, 0.0f);
            mArr124[9] = 0;
            p1.field_2E = 1;
            if (p1.ComputeSpawnPose(&goal) == 0) {
                return 0;
            }
            if (p1.field_2C != 0) {
                height = p1.field_24;
                flag = 1;
            }
        } else {
            cf::CfSpawnPose p2(ml::CVec3(mPos), mFloat100, 1, (u16)ml::math::mtRand(), 2.0f, 4.0f);
            s16 cnt = mArr124[9];
            mArr124[9] = (s16)(cnt + 1);
            if (cnt <= 3) {
                p2.field_2E = 1;
            } else {
                mArr124[9] = 5;
            }
            if (p2.ComputeSpawnPose(&goal) == 0) {
                // No candidate: probe straight down/up for walkable floor.
                if (sEneColiProbe->walkSegment(&mPlayer->mColi,
                        &(mPos + ml::CVec3(0.0f, 2.0f, 0.0f)),
                        &(mPos + ml::CVec3(0.0f, -2.0f, 0.0f)), 2, 1, 0) != 0) {
                    ml::CVec3 hit = sEneColiProbe->mHitPos;
                    goal.y = hit.y + 0.2f;
                } else {
                    return 0;
                }
            } else if (p2.field_2C != 0) {
                height = p2.field_24;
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

    mObject->mColi.mLevel = 0x64;
    if (flag != 0) {
        if (goal.y - height >= 1.7999999523162842f) {
            goal.y -= 1.7999999523162842f;
        } else {
            goal.y = height;
        }
    }
    mArr124[9] = 0;
    mArr124[10] = 0;
    mArr124[11] = 0;
    mArr124[1] = 0;
    mArr124[0] = 0;
    mArr124[17] = 30;
    mVecA8 = goal;
    mVecD8 = goal;

    // Reset the embedded move object: query handle, apply facing angle and
    // state, then clear the move-sub velocity.
    mObject->CfObject_syncMoveTarget((const ml::CVec3*)&goal);
    mObject->CfObject_setMoveYaw(mFloat100);
    mObject->CfObject_syncModelRate(1.0f);
    mObject->setMoveSpeedGated(20.0f);

    if (mObject->getMainAnimTarget() != 0) {
        setAnimPosVec(mObject->getMainAnimTarget(), &ml::CVec3::zero);
        mObject->getMainAnimTarget()->mAnimOffset = ml::CVec3::zero;
    }
    this->clearNodeFlags();
    releaseTask();
    mFlags4C &= 0xFFFDFEB7u;
    return 0;
}
// ============================================================================
// tickState - per-tick movement state update (0x69C bytes)
//
// Chooses a new state-fn ptmf from mFlags4C/mFlags50 and the current approach
// distance; when no transition happened (flag stays 1) it runs the steering
// logic: turn toward the target, collision-check the goal, and lerp the
// velocity toward the facing direction (moveBaseLerp).
// ============================================================================
int cf::CtrlMovePC::tickState() {
    int hold = 1;

    if (mFlags50 & 0x10000u) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        hold = 0;
    } else if (mFlags4C & 0x1000u) {
        if ((mFlags4C & 0x800u) && !(mObject->getMainAnimTarget()->field4EC & 0x100u) && (mPlayer->getMainAnimTarget()->field4EC & 0x100u)) {
            if (mDistFC > 20.0f) {
                mStateFunc = &cf::CtrlMovePC::enterApproach;
                hold = 0;
            }
        } else if (mDistFC > 1.0f) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            hold = 0;
        }
    } else if (mFlags4C & 0x400u) {
        f32 limit;
        if (mFlags4C & 0x200u) {
            // Being pushed by the animation while away from the leader: turn back at slopes.
            if (mDistFC >= 2.0f) {
                cf::CActParamAnimGame* anim = mObject->getMainAnimTarget();
                if (anim->mAnimOffset.x * anim->mAnimOffset.x + anim->mAnimOffset.z * anim->mAnimOffset.z >= 9.0f) {
                    ml::CVec3 dir;
                    dir.x = anim->mAnimOffset.x;
                    dir.z = anim->mAnimOffset.z;
                    dir.y = 0.0f;
                    if (dir.x || dir.y || dir.z) {
                        dir.normalizeSub();
                        ml::CVec3 probe = *mObject->CfObject_getPosVector() + dir;
                        probe.y += 1.0f;
                        if (ScnRes_VertRayForward_E398(&probe, -3.0f, ScnRes_slopeCos45, 0x44a05, 0, 0) != 0
                            && ScnRes_EntryFlagThunk_E5A4(0x400, 0) != 0) {
                            dir = dir * -1.0f;
                            this->lerpVelocity(&dir);
                            mVec90 = dir;
                            this->setFacing(&mVec90, 1.0f);
                            hold = 0;
                        }
                    }
                }
            }
            limit = 12.0f;
        } else {
            limit = 11.0f;
        }
        if (mDistFC > limit) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            hold = 0;
        }
    } else if (mFlags4C & 0x10000u) {
        if (mDistFC > 4.0f * mShort122 + 3.0f) {
            mStateFunc = &cf::CtrlMovePC::enterApproach;
            hold = 0;
        }
    } else if (mDistFC > 4.0f) {
        mStateFunc = &cf::CtrlMovePC::enterApproach;
        hold = 0;
    }

    if (hold) {
        if (mDistFC < 2.0f) {
            if (mFlags4C & 0x20000000u) {
                ml::CVec3 dir = *mObject->CfObject_getPosVector() - mVec78;
                this->chaseTarget(&mVec90, &dir);
                dir = *mObject->CfObject_getPosVector() + mVec90 * 0.8f;
                dir.y += 2.0f;
                int clear = 0;
                if (ScnRes_VertRayForward_E398(&dir, -4.0f, ScnRes_slopeCos45, 0x4a05, 0, 0) != 0) {
                    if (ScnRes_EntryFlagThunk_E5A4(0x20000, 0) == 0 || (mObject->getMainAnimTarget()->field4EC & 0x100u)) {
                        clear = 1;
                    }
                }
                if (clear) {
                    this->setFacing(&mVec90, 0.2f);
                    hold = 0;
                    mArr124[13] = 0;
                    mFlags4C &= ~0x40u;
                } else if (mArr124[13]++ >= 60) {
                    mFlags4C &= ~0x40u;
                    mArr124[13] = 60;
                } else {
                    mFlags4C |= 0x40u;
                }
            } else if (mDistFC < 1.5f) {
                mArr124[13] = 0;
                mFlags4C |= 0x20000000u;
            }
        } else {
            mFlags4C &= ~0x20000000u;
            mArr124[13] = 0;
        }
    } else {
        mFlags4C &= ~0x20000000u;
        mArr124[13] = 0;
    }

    int idle = 1;
    if (mObject->getMainAnimTarget() != NULL) {
        u32 moving = mObject->getMainAnimTarget()->field4EC & 2u;
        idle = !moving;
    }
    if ((mFlags4C & 0x40u) && idle) {
        mObject->mColi.mLevel = 101;
    } else {
        mObject->mColi.mLevel = 100;
    }

    mArr124[4] = 0;
    if (hold) {
        mArr124[2] = 0;
        mArr124[1] = 0;
        mArr124[3] = 0;
        mFlags4C |= 0x01000000u;
        mFlags4C &= ~0x1E000000u;
        mpDataPtr->mField14 = 0.0f;
    }
    return 0;
}

// ============================================================================
// tickCounterWrap - tick counter; on wrap set data flag + transition (0x5C)
// ============================================================================
int cf::CtrlMovePC::tickCounterWrap() {
    s16 v = mArr124[1];          // 0x126
    mArr124[1] = (s16)(v + 1);
    if (v >= 8) {
        mArr124[1] = 0;
        mpDataPtr->mField4 |= 1u;
        mStateFunc = &cf::CtrlMovePC::facingSinCosUpdate;
    }
    mpDataPtr->mField14 = 0.0f;
    return 0;
}

// ============================================================================
// flagTransitionReset - flag-driven state transition + counter reset (0xB0)
// ============================================================================
int cf::CtrlMovePC::flagTransitionReset() {
    u32 f = mFlags4C;
    if ((f & 0x00200000u) == 0) {      // rlwinm. bit 10
        mStateFunc = &cf::CtrlMovePC::enterApproach;
    } else {
        if (mDistFC >= 36.0f && mArr124[17] <= 0) {
            mFlags4C = (f & 0xFFFFFEFFu) | 0x8u;
            mStateFunc = &cf::CtrlMovePC::updateReposition;
            mArr124[7] = 0;      // 0x132
        }
    }
    u32 g = mFlags4C;
    mArr124[2] = 0;              // 0x128
    g |= 0x01000000u;                  // oris 0x100
    mArr124[1] = 0;              // 0x126
    g &= 0xE1FFFFFFu;                  // rlwinm 0,7,2
    mArr124[3] = 0;              // 0x12a
    mFlags4C = g;
    mpDataPtr->mField14 = 0.0f;
    return 0;
}

// ============================================================================
// counterFacingUpdate
// ============================================================================
int cf::CtrlMovePC::counterFacingUpdate() {
    s16 old = mArr124[15];               // 0x142
    mArr124[15] = (s16)(old + 1);
    if (old < 30) {
        cf::CfObjectActor* w = mObject;
        cf::CActParamAnimGame* sub = w->getMainAnimTarget();
        u16 flag = sub->field530;
        if ((flag & 1u) == 0) {                // clrlwi. bit 31
            f32 a = w->CfObject_getMoveHeadAngle();             // vtable 0x5b4
            mVec90.x = ml::math::sin(a);
            f32 b = mObject->CfObject_getMoveHeadAngle();
            mVec90.z = ml::math::cos(b);
            this->setFacing((const ml::CVec3*)&mVec90, 1.0f);
            return 0;
        }
    }
    mArr124[15] = 0;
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
    ml::CVec3 goal = mVec54;
    goal.y += 1.0f;
    for (int i = 0; i < 2; i++) {
        f32 ang = mObject->CfObject_getMoveHeadAngle();
        for (int j = 0; j < 4; j++) {
            ml::CVec3 dir(2.0f * ml::math::sin(ang), 0.0f, 2.0f * ml::math::cos(ang));
            ml::CVec3 normal;
            ml::CVec3 start = goal - dir;
            ml::CVec3 end = goal + dir;
            if (isSegmentBlocked(start, end, 0, 0x2000) != 0) {
                ScnRes_CopyEntryMid(&normal, 0);
                if (i != 0) {
                    return ml::math::atan2Rad(normal.x, normal.z);
                }
                return ml::math::atan2Rad(-normal.x, -normal.z);
            }
            ang = ang + ml::halfpi;
        }
        goal.y -= 3.0f;
    }
    return mObject->CfObject_getMoveHeadAngle();
}
// ============================================================================
// updatePairFollow - pair-follow mode update (0x2A8 bytes)
//
// Runs each tick from updateTop. When follow mode (mFlags50 bit 0x4000)
// is active it either cancels it (too far / spot occupied but arrived) or
// re-targets the stored candidate spot. Otherwise it maintains the follow
// request bits from distance thresholds. Finally, if a reposition is pending,
// it walks an angle/ring probe grid around the character (index mArr124[16],
// low 3 bits = direction step, high bits = ring radius), raycasts each
// candidate, and on a valid free ground spot commits it via moveBaseRoute.
// ============================================================================
void cf::CtrlMovePC::updatePairFollow() {
    if (mFlags50 & 0x4000u) {
        if (mDistFC >= 20.0f || (!(mObject->getMainAnimTarget()->field4EC & 0x100u) && !(mPlayer->getMainAnimTarget()->field4EC & 0x100u))) {
            // Too far from the leader, or neither is fighting: drop the spot.
            mArr124[16] = 0;
            mFlags50 = (mFlags50 & ~0x4200u) | 0xA000u;
        } else {
            int hold = 1;
            if (mObject->getMainAnimTarget()->field4EC & 0x100u) {
                ml::CVec3 diff;
                diff.sub(*mObject->CfObject_getPosVector(), mVecF0);
                if (diff.lenSq() <= 0.36f) {
                    hold = 0;
                    mFlags50 = (mFlags50 & ~0x200u) | 0x10000u;
                }
            }
            mFlags4C |= 0x1000u;
            mVecCC = mVecF0;
            if (hold) {
                mFlags4C |= 0x800u;
                mVecCC = mVecF0;
                return;
            }
        }
    } else if (mFlags50 & 0x2000u) {
        mFlags50 |= 0x8000u;
        if (mDistFC <= 5.0f) {
            mFlags50 &= ~0x2000u;
        }
    } else if (mDistFC >= 8.0f) {
        mFlags50 |= 0xA000u;
    }

    if ((mObject->getMainAnimTarget()->field4EC & 0x100u) && !(mFlags50 & 0x2000u)) {
        if (mFlags50 & 0x200u) {
            ml::CVec3 diff;
            diff.sub(mPos, mVecF0);
            if (diff.lenSq() <= 400.0f) {
                mArr124[16] = 0;
                if (!(mFlags4C & 0x1000u)) {
                    mFlags4C |= 0x1800u;
                    mVecCC = mVecF0;
                }
                return;
            }
            mFlags50 &= ~0x200u;
        }

        // Probe rings around the character until a reachable ground spot appears.
        for (int i = 0; i < 4; i++) {
            if (mArr124[16] < 0xF0) {
                ml::CVec3 probe(*mObject->CfObject_getPosVector());
                probe.y += 5.0f;
                f32 angle = (mArr124[16] & 7) * ml::quarterpi;
                f32 radius = 1.0f + (mArr124[16] >> 4);
                probe.x += radius * ml::math::sin(angle);
                probe.z += radius * ml::math::cos(angle);
                if (ScnRes_VertRayForward_E398(&probe, -10.0f, 0.7071f, 0x4a05, 0, 0) != 0
                    && ScnRes_EntryFlagThunk_E5A4(0x20000, 0) == 0) {
                    f32 reach = 19.0f;
                    ml::CVec3 spot;
                    ScnRes_CopyEntryHead(&spot, 0);
                    ml::CVec3 diff;
                    diff.sub(mPos, spot);
                    if (diff.lenSq() <= reach * reach && this->followRoute(&spot, 0) != 0) {
                        mVecF0 = spot;
                        mFlags50 |= 0x4200u;
                        mArr124[16] = 0;
                        return;
                    }
                }
                mArr124[16]++;
            } else {
                mArr124[16] = 0;
            }
        }
    } else {
        mArr124[16] = 0;
        mFlags50 &= ~0x200u;
    }
}
