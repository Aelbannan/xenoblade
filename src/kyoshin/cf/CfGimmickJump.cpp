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


// Motion-state handlers, indexed by mState.
static void (cf::CfGimmickJump::*sStateFuncs[])() = {
    &cf::CfGimmickJump::waitArmed,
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
    if (player != nullptr) {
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
        if (CfSoundMan::getSlotById(mSoundHandle) != nullptr) {
            ml::CVec3 pos;
            pos.set(mPos);
            calcLiftSoundPos(&pos);
            CfSoundMan::setSlotPosition(mSoundHandle, &pos);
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
        mStateFlags |= FLAG_HAS_LANDING;
    } else {
        mLandPos = mPos;
    }

    BdatValue recType = getBdatStringColumnValue(holder, "rectype", row);
    mRectype = recType.b;
    BdatValue msgId = getBdatStringColumnValue(holder, gGimmickBdatColumns[12], row);
    mMsgId = msgId.h;
    BdatValue gimId = getBdatStringColumnValue(holder, gGimmickBdatColumns[11], row);
    mGimId = gimId.h;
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
    mState = STATE_WAIT_ARMED;
    updateColliderMatrix();
}

CfGimmickJump::~CfGimmickJump() {
    releaseEffectObj();
    mMarker.remove();
}

void CfGimmickJump::updateColliderMatrix() {
    mLiftCollider = mCollider;
    mCollider.BuildColliderMtx(&mPos, &mRot);
    // The lift collider spans the whole rise.
    mLiftCollider.extents[1] = mTop;
    mLiftCollider.BuildColliderMtx(&mPos, &mRot);
    mClCollider.BuildColliderMtx(&mPos, &mRot);
}

void CfGimmickJump::update() {
    if ((gmGameFlags & GAME_FLAG_VISION_EVENT) == 0) {
        mTimer += gmScene->getFrameDelta();
        (this->*sStateFuncs[mState])();
        moveRiders();
    }

    if ((mStateFlags & FLAG_SHOW_MARKER) != 0) {
        if ((mRectype & RECT_TOUCH) != 0) {
            mMarker.updateNearPlayer(&mPos, mMsgId, 5.0f, 0, 0);
        }
        mStateFlags &= ~FLAG_SHOW_MARKER;
    } else {
        mMarker.remove();
    }
}

// Pull the players who have reached the top towards the landing point and turn them to face it.
void CfGimmickJump::moveRiders() {
    if ((mStateFlags & FLAG_LANDS_ALL) != 0) {
        for (int i = 0; i < 3; i++) {
            if ((mStateFlags & (FLAG_RIDER1_LANDS << i)) != 0) {
                bool done = true;
                if (i == 0) {
                    CfGimmick::forbidControl();
                }
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != nullptr) {
                    CActParamAnimGame* anim = getRiderAnim(actor);
                    if (anim != nullptr && !anim->mFlags.test(CActParamAnim::ANIM_ON_GROUND) &&
                        (anim->getMoveFlags() & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
                        anim->mMoveFlags = (anim->mMoveFlags & ~(cf::CActParamAnimGame::MOVE_GROUNDED |
                            cf::CActParamAnimGame::MOVE_LANDED)) | cf::CActParamAnimGame::MOVE_FALLING;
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
                    mStateFlags &= ~(FLAG_RIDER1_LANDS << i);
                }
            }
        }
    }
}

// State 0: wait until the pad is armed.
void CfGimmickJump::waitArmed() {
    mTimer = 0.0f;
    if ((mRectype & RECT_TOUCH) != 0) {
        if ((mStateFlags & FLAG_MESSAGE) != 0) {
            if (CfGimmick::isMessageSystemBusy()) {
                return;
            }
            mStateFlags &= ~FLAG_MESSAGE;
        } else if (isTouched(mMarker.mObject)) {
            CfGimmick::postName(mMsgId);
            mStateFlags |= FLAG_MESSAGE;
            return;
        }
    }

    mStateFlags |= FLAG_SHOW_MARKER;
    if (mGimId == 0 || CfGimmick::isFlagSet(mGimId)) {
        mState = STATE_START_LIFT;
        mTimer = 0.0f;
    }
}

// State 1: the leading player stands on the pad; charge, then launch.
void CfGimmickJump::startLift() {
    CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(0));
    if (actor == nullptr) {
        return;
    }

    if (gGimmickCheckers[mClCollider.kind](&mClCollider, actor->getPosVector(), &mPos) == 0) {
        mTimer = 0.0f;
        mStateFlags &= ~FLAG_STOOD_LONG_ENOUGH;
        return;
    }

    if (!testFlag(FLAG_STOOD_LONG_ENOUGH)) {
        if (mTimer >= mRiseWait) {
            mTimer = 0.0f;
            mStateFlags |= FLAG_STOOD_LONG_ENOUGH;
        } else {
            return;
        }
    }

    if (!testFlag(FLAG_LAUNCHING)) {
        mStateFlags |= FLAG_SHOW_MARKER;
        if ((mRectype & RECT_NO_TRIGGER) == 0 &&
            CfGimmick::checkTriggerGated(mRectype, &mCollider, &mPos, &mRot.x, mMarker.mObject) == 0) {
            mTimer = 0.0f;
            return;
        }
        mStateFlags |= FLAG_LAUNCHING;
    }

    if (mTimer >= (f32)(mWait * 30)) {
        mTimer = mWait * 30;
        mEffectObj = static_cast<CfObjectEff*>(cf::CfGameManager::createMapEffect(mJumpEffect, 0));
        if (mEffectObj != nullptr) {
            mEffectObj->mListener = this;
            if ((mEffectAttr & EFFECT_AT_GIMMICK) != 0) {
                mEffectObj->setPos(&mPos);
                mEffectObj->setRotY(mRot.y);
            }
        } else {
            return;
        }

        if (mSoundHandle != 0) {
            CfSoundMan::stopSlot(CfSoundMan::RECORD_MAP, mSoundHandle, 10);
        }
        if (mJumpSe != 0) {
            ml::CVec3 pos;
            pos.set(mPos);
            calcLiftSoundPos(&pos);
            mSoundHandle = CfGimmick::playSoundAtPosInRange(mJumpSe, &pos, 150.0f);
        }
        mStateFlags &= ~FLAG_LAUNCHING;
        mState = STATE_WAIT_LIFT;
    }
}

// State 2: hold before the rise.
void CfGimmickJump::waitLift() {
    updateLiftSound();
    if (mTimer >= (f32)(mJumpS + mWait * 30)) {
        mState = STATE_RUN_LIFT;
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
            if ((mStateFlags & (FLAG_RIDER1_ON << i)) == 0) {
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != nullptr && getRiderAnim(actor) != nullptr &&
                    gGimmickCheckers[mLiftCollider.kind](&mLiftCollider, actor->getPosVector(),
                                                              &mPos) != 0 &&
                    actor->getPosVector()->y <= mLiftOffset + mPos.y) {
                    mStateFlags |= FLAG_RIDER1_ON << i;
                    mRiderY[i] = actor->getPosVector()->y;
                }
            }
        }
    } else if (mEffectObj == nullptr) {
        finished = true;
    }

    // Carry the riders up.
    for (int i = 0; i < 3; i++) {
        if ((mStateFlags & (FLAG_RIDER1_ON << i)) != 0 && (mStateFlags & (FLAG_RIDER1_AT_TOP << i)) == 0) {
            finished = false;
            CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
            if (actor != nullptr) {
                mRiderY[i] += step;
                CActParamAnimGame* anim = getRiderAnim(actor);
                if (anim != nullptr) {
                    ml::CVec3 pos(actor->getPosVector()->x, mRiderY[i],
                                  actor->getPosVector()->z);
                    actor->setPos(&pos);
                    anim->setVelocityY(0.0f);
                    anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_ON_JUMP_GIMMICK;
                    if (i == 0) {
                        CfGimmick::forbidControl();
                    }

                    if (mRiderY[i] >= mTop + mPos.y) {
                        mStateFlags |= FLAG_RIDER1_AT_TOP << i;
                        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_ON_JUMP_GIMMICK;
                        if (testFlag(FLAG_HAS_LANDING)) {
                            // Head for the landing point.
                            mStateFlags |= FLAG_RIDER1_LANDS << i;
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
                        anim->mMoveFlags |= cf::CActParamAnimGame::MOVE_ON_JUMP_GIMMICK;
                    }
                }
            }
        }
    }

    if (finished) {
        mState = STATE_START_LIFT;
        mTimer = 0.0f;
        if (mSoundHandle != 0) {
            CfSoundMan::stopSlot(CfSoundMan::RECORD_MAP, mSoundHandle, 10);
            mSoundHandle = 0;
        }
        for (int i = 0; i < 3; i++) {
            if ((mStateFlags & (FLAG_RIDER1_ON << i)) != 0 && (mStateFlags & (FLAG_RIDER1_AT_TOP << i)) == 0) {
                CfObjectMove* player = CfGameManager::getPlayer(i);
                if (player != nullptr) {
                    CActParamAnimGame* anim = player->mTarget[0];
                    if (anim != nullptr) {
                        anim->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_ON_JUMP_GIMMICK;
                    }
                }
            }
        }
        mStateFlags &= ~(FLAG_RIDER1_ON | FLAG_RIDER2_ON | FLAG_RIDER3_ON | FLAG_RIDER1_AT_TOP | FLAG_RIDER2_AT_TOP |
            FLAG_RIDER3_AT_TOP);
    }
}

} // namespace cf
