#include "kyoshin/cf/CfGimmickJump.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene, gmGameFlags
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/math.h>

// C-linkage imports (retail symbol names).
void CfGimmick_SetGlobalFlagC0002();

// Motion-state handlers, indexed by mState.
static void (cf::CfGimmickJump::*sStateFuncs[])() = {
    &cf::CfGimmickJump::tryFire,
    &cf::CfGimmickJump::startLift,
    &cf::CfGimmickJump::waitLift,
    &cf::CfGimmickJump::runLift,
};

namespace cf {

// Primary animation target of a player standing on the pad.
static inline CActParamAnimGame* getRiderAnim(CfObjectActor* actor) {
    return actor->mTarget[0];
}

static inline f32 wrapRad(f32 angle) {
    while (ml::pi <= angle) {
        angle -= ml::tau;
    }
    while (angle < -ml::pi) {
        angle += ml::tau;
    }
    return angle;
}

// Lift sound position: the pad's position, at the leading player's height
// clamped to the lift's travel.
inline void CfGimmickJump::calcLiftSoundPos(ml::CVec3* pos) {
    CfObjectMove* player = CfGameManager::getPlayer(0);
    if (player != 0) {
        pos->y = player->getPosVector()->y;
    }
    if (pos->y > mTop + mPos.y) {
        pos->y = mTop + mPos.y;
    } else if (pos->y < mPos.y) {
        pos->y = mPos.y;
    }
}

inline void CfGimmickJump::updateLiftSound() {
    if (mSoundHandle != 0) {
        if (CfSoundMan_TouchSlotById(mSoundHandle) != 0) {
            ml::CVec3 pos;
            pos.set(mPos);
            calcLiftSoundPos(&pos);
            CfSoundMan_WriteSlotParam(mSoundHandle, &pos);
        } else {
            mSoundHandle = 0;
        }
    }
}

CfGimmickJump::CfGimmickJump(int row) {
    mGimmickType = GIMMICK_JUMP;

    CBdat* bdat = CBdat::getInstance();
    BdatHeader* holder = CfBdat::spCurJumpGmFileData;
    mRowId = row;

    LoadBdatAreaPos(&mPos.x, bdat, &holder);
    LoadBdatAreaExtents(&mCollider, bdat, &holder);
    LoadBdatAreaRotation(&mRot.x, bdat, &holder);
    LoadBdatClAreaExtents(&mClCollider, bdat, &holder);

    // Landing point (centimetres) and facing (degrees).
    mLandPos.x = 0.01f * (f32)(s32)getBdatStringColumnValue(holder, "lnPosX", row).w;
    mLandPos.y = 0.01f * (f32)(s32)getBdatStringColumnValue(holder, "lnPosY", row).w;
    mLandPos.z = 0.01f * (f32)(s32)getBdatStringColumnValue(holder, "lnPosZ", row).w;
    BdatValue rotY = getBdatStringColumnValue(holder, "lnRotY", row);
    mLandYaw = (f32)rotY.s * ml::deg2rad;
    if (mLandPos.x || mLandPos.y || mLandPos.z) {
        mStateFlags |= 0x1000;
    } else {
        mLandPos = mPos;
    }

    BdatValue recType = getBdatStringColumnValue(holder, "rectype", row);
    mRectype = recType.b;
    BdatValue msgId = getBdatStringColumnValue(holder, gGimmickBdatColumns[12], row);
    mMsgId = msgId.h;
    BdatValue gimId = getBdatStringColumnValue(holder, gGimmickBdatColumns[11], row);
    mEventFlag = gimId.h;
    BdatValue jpEF = getBdatStringColumnValue(holder, "jpEF", row);
    mJumpEffect = jpEF.b;
    BdatValue jpSE = getBdatStringColumnValue(holder, "jpSE", row);
    mJumpSe = jpSE.h;
    BdatValue jumpS = getBdatStringColumnValue(holder, "jumpS", row);
    mJumpS = jumpS.b;
    BdatValue wait = getBdatStringColumnValue(holder, "wait", row);
    mWait = wait.b;
    BdatValue efAttr = getBdatStringColumnValue(holder, "EFATR", row);
    mEffectAttr = efAttr.b;
    BdatValue rkWait = getBdatStringColumnValue(holder, "rkWait", row);
    mRiseWait = 30.0f * rkWait.b;
    BdatValue top = getBdatStringColumnValue(holder, "top", row);
    mTop = top.h;
    BdatValue time = getBdatStringColumnValue(holder, "time", row);
    mRiseFrames = 30.0f * time.b;
    if (mRiseFrames) {
        mRiseSpeed = mTop / mRiseFrames;
    } else {
        mRiseSpeed = 0.0f;
    }
    BdatValue exTime = getBdatStringColumnValue(holder, "exTime", row);
    f32 extra = 30.0f * exTime.b;
    if (mRiseFrames < extra) {
        mRiseFrames = extra;
    } else {
        mRiseFrames += 1.0f;
    }

    mTimer = 0.0f;
    mState = 0;
    CfGimmick_UpdateColliderMatrix();
}

CfGimmickJump::~CfGimmickJump() {
    releaseEffectObj();
    mMarker.UnregisterSpawnedObject();
}

void CfGimmickJump::CfGimmick_UpdateColliderMatrix() {
    mLiftCollider = mCollider;
    mCollider.BuildColliderMtx(&mPos.x, &mRot);
    // The lift collider spans the whole rise.
    mLiftCollider.extents[1] = mTop;
    mLiftCollider.BuildColliderMtx(&mPos.x, &mRot);
    mClCollider.BuildColliderMtx(&mPos.x, &mRot);
}

void CfGimmickJump::CfGimmick_Update() {
    if ((gmGameFlags & 0x4000000) == 0) {
        mTimer += gmScene->getFrameDelta();
        (this->*sStateFuncs[mState])();
        moveRiders();
    }

    if ((mStateFlags & 0x400) != 0) {
        if ((mRectype & 1) != 0) {
            mMarker.UpdateProximity(&mPos, mMsgId, 5.0f, 0, 0);
        }
        mStateFlags &= ~0x400;
    } else {
        mMarker.UnregisterSpawnedObject();
    }
}

// Pull landed players towards the landing point and turn them to face it.
void CfGimmickJump::moveRiders() {
    if ((mStateFlags & 0x380) != 0) {
        for (int i = 0; i < 3; i++) {
            if ((mStateFlags & (0x80 << i)) != 0) {
                bool done = true;
                if (i == 0) {
                    CfGimmick_SetGlobalFlagC0002();
                }
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != 0) {
                    CActParamAnimGame* anim = getRiderAnim(actor);
                    if (anim != 0 && !anim->mFlags.test(2) && (anim->getMoveFlags() & 2) == 0) {
                        anim->mMoveFlags = (anim->mMoveFlags & ~0xA0000) | 0x40000;
                        f32 step = 0.3f * gmScene->getFrameDelta();
                        f32 dx = step * mPullX[i];
                        f32 dz = step * mPullZ[i];
                        ml::CVec3 pos(dx + actor->getPosVector()->x,
                                      actor->getPosVector()->y,
                                      dz + actor->getPosVector()->z);
                        f32 ex = pos.x - mLandPos.x;
                        f32 ez = pos.z - mLandPos.z;
                        if (ex * ex + ez * ez >= 1.0f) {
                            done = false;
                            actor->setPos(&pos);
                            if (mLandYaw != actor->getRotY()) {
                                f32 diff = wrapRad(mLandYaw - actor->getRotY());
                                f32 yaw;
                                if (diff > 0.1f) {
                                    yaw = wrapRad(0.1f + actor->getRotY());
                                } else if (diff < -0.1f) {
                                    yaw = wrapRad(actor->getRotY() - 0.1f);
                                } else {
                                    yaw = wrapRad(mLandYaw);
                                }
                                actor->snapRotY(yaw);
                            }
                        }
                    }
                }
                if (done) {
                    mStateFlags &= ~(0x80 << i);
                }
            }
        }
    }
}

// State 0: wait until the pad is armed.
void CfGimmickJump::tryFire() {
    mTimer = 0.0f;
    if ((mRectype & 1) != 0) {
        if ((mStateFlags & 0x800) != 0) {
            if (CfGimmick_IsMessageSystemBusy() != 0) {
                return;
            }
            mStateFlags &= ~0x800;
        } else if (isTouched(mMarker.mObject) != 0) {
            CfGimmick_PostGimmickName(mMsgId);
            mStateFlags |= 0x800;
            return;
        }
    }

    mStateFlags |= 0x400;
    if (mEventFlag == 0 || CfGimmick_IsFlagSet(mEventFlag) != 0) {
        mState = 1;
        mTimer = 0.0f;
    }
}

// State 1: the leading player stands on the pad; charge, then launch.
void CfGimmickJump::startLift() {
    CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(0));
    if (actor == 0) {
        return;
    }

    if (gGimmickCheckers[mClCollider.kind](&mClCollider, actor->getPosVector(), &mPos) == 0) {
        mTimer = 0.0f;
        mStateFlags &= ~0x2000;
        return;
    }

    if (!testFlag(0x2000)) {
        if (mTimer >= mRiseWait) {
            mTimer = 0.0f;
            mStateFlags |= 0x2000;
        } else {
            return;
        }
    }

    if (!testFlag(1)) {
        mStateFlags |= 0x400;
        if ((mRectype & 8) == 0 &&
            CfGimmick_CheckTriggerGated(mRectype, &mCollider, &mPos, &mRot.x, mMarker.mObject) == 0) {
            mTimer = 0.0f;
            return;
        }
        mStateFlags |= 1;
    }

    if (mTimer >= (f32)(mWait * 30)) {
        mTimer = mWait * 30;
        mEffectObj = static_cast<CfObjectEff*>(cf::CfGameManager::createMapEffect(mJumpEffect, 0));
        if (mEffectObj != 0) {
            mEffectObj->mListener = this;
            if ((mEffectAttr & 0x10) != 0) {
                mEffectObj->setPos(&mPos);
                mEffectObj->setRotY(mRot.y);
            }
        } else {
            return;
        }

        if (mSoundHandle != 0) {
            CfSoundMan_ApplySlotStop(1, mSoundHandle, 10);
        }
        if (mJumpSe != 0) {
            ml::CVec3 pos;
            pos.set(mPos);
            calcLiftSoundPos(&pos);
            mSoundHandle = CfGimmick_PlaySoundAtPosScaled(mJumpSe, &pos, 150.0f);
        }
        mStateFlags &= ~1;
        mState = 2;
    }
}

// State 2: hold before the rise.
void CfGimmickJump::waitLift() {
    updateLiftSound();
    if (mTimer >= (f32)(mJumpS + mWait * 30)) {
        mState = 3;
        mTimer = 0.0f;
        mLiftOffset = 0.0f;
    }
}

// State 3: raise the players on the pad to the top, then release them.
void CfGimmickJump::runLift() {
    bool finished = false;
    updateLiftSound();

    f32 step = mRiseSpeed * gmScene->getFrameDelta();
    if (mTimer <= mRiseFrames) {
        mLiftOffset += step;
        if (mLiftOffset > mTop) {
            mLiftOffset = mTop;
        }

        // Pick up players inside the rising collider.
        for (int i = 0; i < 3; i++) {
            if ((mStateFlags & (2 << i)) == 0) {
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != 0 && getRiderAnim(actor) != 0 &&
                    gGimmickCheckers[mLiftCollider.kind](&mLiftCollider, actor->getPosVector(),
                                                              &mPos) != 0 &&
                    actor->getPosVector()->y <= mLiftOffset + mPos.y) {
                    mStateFlags |= 2 << i;
                    mRiderY[i] = actor->getPosVector()->y;
                }
            }
        }
    } else if (mEffectObj == 0) {
        finished = true;
    }

    // Carry the riders up.
    for (int i = 0; i < 3; i++) {
        if ((mStateFlags & (2 << i)) != 0 && (mStateFlags & (0x10 << i)) == 0) {
            finished = false;
            CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
            if (actor != 0) {
                mRiderY[i] += step;
                CActParamAnimGame* anim = getRiderAnim(actor);
                if (anim != 0) {
                    ml::CVec3 pos(actor->getPosVector()->x, mRiderY[i],
                                  actor->getPosVector()->z);
                    actor->setPos(&pos);
                    anim->setVelocityY(0.0f);
                    anim->mMoveFlags |= 0x4000000;
                    if (i == 0) {
                        CfGimmick_SetGlobalFlagC0002();
                    }

                    if (mRiderY[i] >= mTop + mPos.y) {
                        mStateFlags |= 0x10 << i;
                        anim->mMoveFlags &= ~0x4000000;
                        if (testFlag(0x1000)) {
                            // Head for the landing point.
                            mStateFlags |= 0x80 << i;
                            mPullX[i] = mLandPos.x - actor->getPosVector()->x;
                            mPullZ[i] = mLandPos.z - actor->getPosVector()->z;
                            f32 len = nw4r::math::FSqrt(mPullX[i] * mPullX[i] + mPullZ[i] * mPullZ[i]);
                            if (len) {
                                f32 inv = 1.0f / len;
                                mPullX[i] *= inv;
                                mPullZ[i] *= inv;
                            } else {
                                mPullX[i] = mPullZ[i] = 0.0f;
                            }
                        }
                    } else {
                        anim->mMoveFlags |= 0x4000000;
                    }
                }
            }
        }
    }

    if (finished) {
        mState = 1;
        mTimer = 0.0f;
        if (mSoundHandle != 0) {
            CfSoundMan_ApplySlotStop(1, mSoundHandle, 10);
            mSoundHandle = 0;
        }
        for (int i = 0; i < 3; i++) {
            if ((mStateFlags & (2 << i)) != 0 && (mStateFlags & (0x10 << i)) == 0) {
                CfObjectMove* player = CfGameManager::getPlayer(i);
                if (player != 0) {
                    CActParamAnimGame* anim = player->mTarget[0];
                    if (anim != 0) {
                        anim->mMoveFlags &= ~0x4000000;
                    }
                }
            }
        }
        mStateFlags &= ~0x7E;
    }
}

} // namespace cf
