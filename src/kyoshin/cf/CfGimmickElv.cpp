#include "kyoshin/cf/CfGimmickElv.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScn.hpp"
#include "nw4r/math/math_types.h"
#include "monolib/scn/CScnColiHandle.hpp"


// Motion-state handlers, indexed by mState.
static void (cf::CfGimmickElv::*sStateFuncs[])() = {
    &cf::CfGimmickElv::waitArmed,
    &cf::CfGimmickElv::waitCall,
    &cf::CfGimmickElv::setDestA,
    &cf::CfGimmickElv::setDestB,
    &cf::CfGimmickElv::openShutter,
    &cf::CfGimmickElv::closeShutters,
    &cf::CfGimmickElv::moveLift,
    &cf::CfGimmickElv::waitLeave,
};

namespace cf {

CfGimmickElv::CfGimmickElv(int row) {
    mGimmickType = GIMMICK_ELV;

    CBdat* bdat = CBdat::getInstance();
    BdatHeader* holder = CfBdat::spCurElvGmFileData;
    mRowId = row;
    // Read as const: retail loads a patched name again after the write.
    const char* const* columns = gGimmickBdatColumns;

    BdatValue gimId = getBdatStringColumnValue(holder, columns[11], row);
    mGimId = gimId.h;
    BdatValue msgId = getBdatStringColumnValue(holder, columns[12], row);
    mMsgId = msgId.h;

    // The rectype column name starts with the area letter.
    gGimmickBdatColumns[10][0] = 'A';
    BdatValue recTypeA = getBdatStringColumnValue(holder, columns[10], row);
    mRectype = recTypeA.b;
    gGimmickBdatColumns[10][0]++;
    BdatValue recTypeB = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeB = recTypeB.b;
    gGimmickBdatColumns[10][0]++;
    BdatValue recTypeC = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeC = recTypeC.b;
    gGimmickBdatColumns[10][0]++;
    BdatValue recTypeD = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeD = recTypeD.b;

    LoadBdatAreaPosIndexed(&mPos.x, bdat, &holder, 0);
    LoadBdatAreaRotationIndexed(&mRot.x, bdat, &holder, 0);
    LoadBdatAreaExtentsIndexed(&mCollider, bdat, &holder, 0);
    LoadBdatAreaPosIndexed(&mPosB.x, bdat, &holder, 1);
    LoadBdatAreaRotationIndexed(&mRotB.x, bdat, &holder, 1);
    LoadBdatAreaExtentsIndexed(&mColliderB, bdat, &holder, 1);
    LoadBdatAreaPosIndexed(&mPosC.x, bdat, &holder, 2);
    LoadBdatAreaRotationIndexed(&mRotC.x, bdat, &holder, 2);
    LoadBdatAreaExtentsIndexed(&mColliderC, bdat, &holder, 2);
    LoadBdatAreaPosIndexed(&mPosD.x, bdat, &holder, 3);
    LoadBdatAreaRotationIndexed(&mRotD.x, bdat, &holder, 3);
    LoadBdatAreaExtentsIndexed(&mColliderD, bdat, &holder, 3);

    updateColliderMatrix();

    BdatValue mapObj = getBdatStringColumnValue(holder, "mapObj", row);
    mMapObjId = mapObj.h;
    BdatValue liftLod = getBdatStringColumnValue(holder, "LIFTLOD", row);
    mLod[0] = liftLod.b;
    BdatValue shutterALod = getBdatStringColumnValue(holder, "shtALOD", row);
    mLod[1] = shutterALod.b;
    BdatValue shutterBLod = getBdatStringColumnValue(holder, "shtBLOD", row);
    mLod[2] = shutterBLod.b;
    BdatValue switchLod = getBdatStringColumnValue(holder, "swtLOD", row);
    mLod[3] = switchLod.b;
    if (mLod[0] != 0) {
        gGimmickLodSeenBits[mLod[0] >> 5] &= ~(1 << (mLod[0] & 31));
    }

    BdatValue switchEf = getBdatStringColumnValue(holder, "switchEF", row);
    mSwitchEffect = switchEf.b;
    BdatValue switchSe = getBdatStringColumnValue(holder, "switchSE", row);
    mSwitchSe = switchSe.h;
    BdatValue shutterSe = getBdatStringColumnValue(holder, "shtSE", row);
    mShutterSe = shutterSe.h;
    BdatValue startSe = getBdatStringColumnValue(holder, "LSSE", row);
    mLiftStartSe = startSe.h;
    BdatValue loopSe = getBdatStringColumnValue(holder, "LLSE", row);
    mLiftLoopSe = loopSe.h;
    BdatValue endSe = getBdatStringColumnValue(holder, "LESE", row);
    mLiftEndSe = endSe.h;
    BdatValue lodStop = getBdatStringColumnValue(holder, "LODSTOP", row);
    u16 stop = lodStop.h;
    if (stop != 0 && mLod[0] != 0) {
        CTaskLOD::setLODEndFrame(mLod[0], stop);
    }

    for (int i = 0; i < 3; i++) {
        if (mLod[i] != 0) {
            CTaskLOD::setLODFrame(mLod[i], 0.0f);
        }
    }
    if (mLod[0] != 0) {
        CTaskLOD::setLODPlaying(mLod[0], 0);
        CTaskLOD::setLODLoop(mLod[0], 0);
    }

    // A shutter that fades plays its animation all the time, the others play it once to open.
    u8 shutterA = mLod[1];
    if (shutterA != 0) {
        int loops = 0;
        if (mRectypeC & RECT_SHUTTER_FADES) {
            loops = 1;
            getScnHandle()->enableVolume(shutterA);
            CTaskLOD::setLODAlpha(mLod[1], 1.0f);
            CTaskLOD::showLOD(mLod[1]);
        }
        CTaskLOD::setLODPlaying(mLod[1], loops);
        CTaskLOD::setLODLoop(mLod[1], loops);
    }
    u8 shutterB = mLod[2];
    if (shutterB != 0) {
        int loops = 0;
        if (mRectypeD & RECT_SHUTTER_FADES) {
            loops = 1;
            getScnHandle()->enableVolume(shutterB);
            CTaskLOD::setLODAlpha(mLod[2], 1.0f);
            CTaskLOD::showLOD(mLod[2]);
        }
        CTaskLOD::setLODPlaying(mLod[2], loops);
        CTaskLOD::setLODLoop(mLod[2], loops);
    }

    if (mRectype & RECT_LIFT_STARTS_AT_B) {
        if (mLod[0] != 0) {
            CTaskLOD::setLODLastFrame(mLod[0]);
        }
        mStateFlags |= FLAG_LIFT_AT_B;
    } else {
        mStateFlags |= FLAG_LIFT_AT_A;
    }
    if (mRectype & RECT_LIFT_NO_MESSAGE) {
        mStateFlags |= FLAG_NO_MESSAGE;
    }
    if (mRectype & RECT_LIFT_FAST) {
        mStateFlags |= FLAG_FAST;
    }
    if (mLod[1] == 0) {
        mStateFlags |= FLAG_SHUTTER_C_OPEN;
    }
    if (mLod[2] == 0) {
        mStateFlags |= FLAG_SHUTTER_D_OPEN;
    }

    mState = STATE_WAIT_ARMED;
    mTimer = 0.0f;
    mMarkerD.mObject = nullptr;
    mMarkerC.mObject = nullptr;
    mMarkerB.mObject = nullptr;
    mSwitchLod = 0;
}

CfGimmickElv::~CfGimmickElv() {
    releaseEffectObj();
    mMarker.remove();
    mMarkerB.remove();
    mMarkerC.remove();
    mMarkerD.remove();
}

void CfGimmickElv::update() {
    if (gGimmickPartyFlags & GIMMICK_PARTY_PLAYER_READY) {
        (this->*sStateFuncs[mState])();
        updateMarkers();
    }
}

// Put the lift model at call point B or A.
void CfGimmickElv::setLiftAtB(int atB) {
    u8 lod = mLod[0];
    if (lod != 0) {
        mStateFlags &= ~(FLAG_LIFT_AT_A | FLAG_LIFT_AT_B | FLAG_LIFT_MOVES | FLAG_LOOP_SE_WAITING);
        if (atB != 0) {
            mStateFlags |= FLAG_LIFT_AT_B;
            CTaskLOD::setLODLastFrame(lod);
        } else {
            mStateFlags |= FLAG_LIFT_AT_A;
            CTaskLOD::setLODFrame(lod, 0.0f);
        }
        CTaskLOD::updateLOD(mLod[0]);
    }
}

void CfGimmickElv::updateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos, &mRot);
    mColliderB.BuildColliderMtx(&mPosB, &mRotB);
    mColliderC.BuildColliderMtx(&mPosC, &mRotC);
    mColliderD.BuildColliderMtx(&mPosD, &mRotD);
}

// Keep the call-point markers spawned, and the shutter markers while the
// lift is waiting for a call.
void CfGimmickElv::updateMarkers() {
    if ((mRectype & RECT_TOUCH) && mMarker.mObject == nullptr) {
        mMarker.mObject = CfGimmick::spawnNamedObject(CfGimmick::lookupName(mMsgId, 0), 0xF, &mPos);
    }
    if ((mRectypeB & RECT_TOUCH) && mMarkerB.mObject == nullptr) {
        mMarkerB.mObject = CfGimmick::spawnNamedObject(CfGimmick::lookupName(mMsgId, 0), 0xF, &mPosB);
    }
    if (mStateFlags & FLAG_SHOW_MARKERS) {
        if ((mRectypeC & RECT_TOUCH) && (mStateFlags & FLAG_MARKER_C)) {
            mMarkerC.updateNearPlayer(&mPosC, mMsgId, 5.0f, 1, 0);
        }
        if ((mRectypeD & RECT_TOUCH) && (mStateFlags & FLAG_MARKER_D)) {
            mMarkerD.updateNearPlayer(&mPosD, mMsgId, 5.0f, 1, 0);
        }
    } else {
        mMarkerC.remove();
        mMarkerD.remove();
    }
    mStateFlags &= ~FLAG_MARKERS_ALL;
}

// State 0: wait for the lift to be armed (message, markers, event flag).
void CfGimmickElv::waitArmed() {
    if (!testFlag(FLAG_NO_MESSAGE)) {
        mStateFlags |= FLAG_MARKERS_ALL;
        if (mStateFlags & FLAG_MESSAGE) {
            if (CfGimmick::isMessageSystemBusy()) {
                return;
            }
            mStateFlags &= ~FLAG_MESSAGE;
        } else {
            bool touched = false;
            if (mRectype & RECT_TOUCH) {
                touched |= isTouched(mMarker.mObject);
            }
            if (mRectypeB & RECT_TOUCH) {
                touched |= isTouched(mMarkerB.mObject);
            }
            if (mRectypeC & RECT_TOUCH) {
                touched |= isTouched(mMarkerC.mObject);
            }
            if (mRectypeD & RECT_TOUCH) {
                touched |= isTouched(mMarkerD.mObject);
            }
            if (touched) {
                CfGimmick::postName(mMsgId);
                mStateFlags |= FLAG_MESSAGE;
                return;
            }
        }
    }
    if (mGimId == 0 || CfGimmick::isFlagSet(mGimId)) {
        mState = STATE_WAIT_CALL;
    }
}

inline void CfGimmickElv::spawnSwitchEffect(const ml::CVec3* pos, f32 angle) {
    if (mSwitchEffect != 0) {
        releaseEffectObj();
        switchEffect() = static_cast<CfObjectEff*>(cf::CfGameManager::createMapEffect(mSwitchEffect, 0));
        if (switchEffect() != nullptr) {
            switchEffect()->mListener = this;
            switchEffect()->setPos(pos);
            switchEffect()->setRotY(angle);
        }
    }
}

// State 1: wait for someone to call the lift at a call point or a shutter.
void CfGimmickElv::waitCall() {
    mStateFlags |= FLAG_SHOW_MARKERS;
    if (mStateFlags & FLAG_SHUTTER_C_OPEN) {
        if (mStateFlags & FLAG_LIFT_AT_A) {
            mStateFlags |= FLAG_MARKER_C;
            if (CfGimmick::checkTriggerGated(mRectypeC, &mColliderC, &mPosC, &mRotC.x, mMarkerC.mObject) != 0) {
                mState = STATE_SET_DEST_B;
                mStateFlags &= ~FLAG_CALLED;
                if (mSwitchSe != 0) {
                    CfGimmick::playSoundAtPos(mSwitchSe, &mPosC);
                }
            }
        }
    } else {
        mStateFlags |= FLAG_MARKER_A;
        if (CfGimmick::checkTriggerGated(mRectype, &mCollider, &mPos, &mRot.x, mMarker.mObject) != 0) {
            mState = STATE_SET_DEST_A;
            mStateFlags |= FLAG_CALLED;
            if (mSwitchSe != 0) {
                CfGimmick::playSoundAtPos(mSwitchSe, &mPos);
            }
            spawnSwitchEffect(&mPos, mRot.y);
        }
    }

    if (testFlag(FLAG_SHUTTER_D_OPEN)) {
        if (testFlag(FLAG_LIFT_AT_B)) {
            mStateFlags |= FLAG_MARKER_D;
            if (CfGimmick::checkTriggerGated(mRectypeD, &mColliderD, &mPosD, &mRotD.x, mMarkerD.mObject) != 0) {
                mState = STATE_SET_DEST_A;
                mStateFlags &= ~FLAG_CALLED;
                if (mSwitchSe != 0) {
                    CfGimmick::playSoundAtPos(mSwitchSe, &mPosD);
                }
            }
        }
    } else {
        mStateFlags |= FLAG_MARKER_B;
        if (CfGimmick::checkTriggerGated(mRectypeB, &mColliderB, &mPosB, &mRotB.x, mMarkerB.mObject) != 0) {
            mState = STATE_SET_DEST_B;
            mStateFlags |= FLAG_CALLED;
            if (mSwitchSe != 0) {
                CfGimmick::playSoundAtPos(mSwitchSe, &mPosB);
            }
            spawnSwitchEffect(&mPosB, mRotB.y);
        }
    }
}

// State 2: send the lift to call point A.
void CfGimmickElv::setDestA() {
    mDest = 0;
    if (mStateFlags & FLAG_LIFT_AT_A) {
        mState = STATE_OPEN_SHUTTER;
    } else {
        mState = STATE_CLOSE_SHUTTERS;
    }
}

// State 3: send the lift to call point B.
void CfGimmickElv::setDestB() {
    mDest = 1;
    if (mStateFlags & FLAG_LIFT_AT_B) {
        mState = STATE_OPEN_SHUTTER;
    } else {
        mState = STATE_CLOSE_SHUTTERS;
    }
}

// State 4: open the shutter at the lift's current call point.
void CfGimmickElv::openShutter() {
    mTimer += gmScene->getFrameDelta();
    bool done = true;
    u32 open = FLAG_SHUTTER_C_OPEN << mDest;
    if (!testFlag(open)) {
        u8 lod = mLod[mDest + 1];
        if (lod != 0) {
            done = false;
            u8 rectype = mDest != 0 ? mRectypeD : mRectypeC;
            if (testFlag(FLAG_SHUTTER_C_MOVES << mDest)) {
                if (rectype & RECT_SHUTTER_FADES) {
                    if (mTimer >= 30.0f) {
                        CTaskLOD::hideLOD(lod);
                        getScnHandle()->disableVolume(lod);
                        mStateFlags &= ~(FLAG_SHUTTER_C_MOVES << mDest);
                        mStateFlags |= FLAG_SHUTTER_C_OPEN << mDest;
                    } else {
                        CTaskLOD::setLODAlpha(lod, 1.0f - mTimer / 30.0f);
                    }
                } else if (CTaskLOD::getLODFrame(lod) >= mLodEndFrame) {
                    CTaskLOD::setLODPlaying(lod, 0);
                    mStateFlags &= ~(FLAG_SHUTTER_C_MOVES << mDest);
                    mStateFlags |= FLAG_SHUTTER_C_OPEN << mDest;
                }
            } else {
                if (rectype & RECT_SHUTTER_FADES) {
                    CTaskLOD::setLODAlpha(lod, 1.0f);
                } else {
                    CTaskLOD::setLODPlaying(lod, 1);
                    CTaskLOD::setLODReverse(lod, 0);
                }
                mLodEndFrame = CTaskLOD::getLODEndFrame(lod);
                mStateFlags |= FLAG_SHUTTER_C_MOVES << mDest;
                mTimer = 0.0f;
                if (mShutterSe != 0) {
                    CfGimmick::playSoundAtPos(mShutterSe, mDest != 0 ? &mPosB : &mPos);
                }
            }
        } else {
            mStateFlags &= ~open;
        }
    }
    if (done) {
        mState = STATE_WAIT_LEAVE;
    }
}

// State 5: close both shutters before the lift moves.
void CfGimmickElv::closeShutters() {
    mTimer += gmScene->getFrameDelta();
    bool done = true;
    for (int i = 0; i < 2; i++) {
        u32 moves;
        u32 open = FLAG_SHUTTER_C_OPEN << i;
        if (testFlag(open)) {
            done = false;
            u8 lod = mLod[i + 1];
            if (lod != 0) {
                u8 rectype;
                if (i != 0) {
                    rectype = mRectypeD;
                } else {
                    rectype = mRectypeC;
                }
                moves = FLAG_SHUTTER_C_MOVES << i;
                if (testFlag(moves)) {
                    if (rectype & RECT_SHUTTER_FADES) {
                        if (mTimer >= 30.0f) {
                            getScnHandle()->enableVolume(lod);
                            CTaskLOD::setLODAlpha(lod, 1.0f);
                            mStateFlags &= ~moves;
                            mStateFlags &= ~open;
                        } else {
                            CTaskLOD::setLODAlpha(lod, mTimer / 30.0f);
                        }
                    } else if (CTaskLOD::getLODFrame(lod) <= 0.0f) {
                        mStateFlags &= ~moves;
                        mStateFlags &= ~open;
                        CTaskLOD::setLODPlaying(lod, 0);
                    }
                } else {
                    if (rectype & RECT_SHUTTER_FADES) {
                        CTaskLOD::showLOD(lod);
                        CTaskLOD::setLODAlpha(lod, 0.0f);
                    } else {
                        CTaskLOD::setLODPlaying(lod, 1);
                        CTaskLOD::setLODReverse(lod, 1);
                    }
                    mStateFlags |= moves;
                    if (mShutterSe != 0) {
                        CfGimmick::playSoundAtPos(mShutterSe, i != 0 ? &mPosB : &mPos);
                    }
                    mTimer = 0.0f;
                }
            } else {
                mStateFlags &= ~open;
            }
        }
    }
    if (!testFlag(FLAG_CALLED)) {
        CfGimmick::forbidControl();
    }
    if (done) {
        mState = STATE_MOVE_LIFT;
        if (!testFlag(FLAG_CALLED)) {
            mTimer = 30.0f;
        } else {
            mTimer = 0.0f;
        }
    }
}

// State 6: move the lift to mDest, with its sounds and the switch model.
void CfGimmickElv::moveLift() {
    bool done = true;
    if (!testFlag(FLAG_LIFT_AT_A << mDest)) {
        mTimer -= gmScene->getFrameDelta();
        if (mTimer > 0.0f) {
            CfGimmick::forbidControl();
        } else {
            mTimer = 0.0f;
        }

        u8 lod = mLod[0];
        if (lod != 0) {
            done = false;
            if (mStateFlags & FLAG_LIFT_MOVES) {
                bool arrived = false;
                f32 frame = CTaskLOD::getLODFrame(lod);
                if (mDest != 0) {
                    if (frame >= mLodEndFrame) {
                        arrived = true;
                    }
                    if (mStateFlags & FLAG_EMPTY) {
                        f32 next;
                        if (mStateFlags & FLAG_FAST) {
                            next = frame + 4.0f * gmScene->getFrameDelta();
                        } else {
                            next = frame + gmScene->getFrameDelta();
                        }
                        if (next > mLodEndFrame) {
                            next = mLodEndFrame;
                        }
                        CTaskLOD::setLODFrame(lod, next);
                    }
                } else {
                    if (frame <= 0.0f) {
                        arrived = true;
                    }
                    if (mStateFlags & FLAG_EMPTY) {
                        f32 next;
                        if (mStateFlags & FLAG_FAST) {
                            next = frame - 4.0f * gmScene->getFrameDelta();
                        } else {
                            next = frame - gmScene->getFrameDelta();
                        }
                        if (next < 0.0f) {
                            next = 0.0f;
                        }
                        CTaskLOD::setLODFrame(lod, next);
                    }
                }

                if (arrived) {
                    if (mStateFlags & FLAG_SWITCH_BLINKS) {
                        CTaskLOD::setLODGroup(mLod[3], mSwitchLod);
                    }
                    mStateFlags = (mStateFlags & ~(FLAG_LIFT_AT_A | FLAG_LIFT_AT_B | FLAG_LIFT_MOVES |
                        FLAG_SWITCH_BLINKS | FLAG_SWITCH_BLINK_ON | FLAG_LOOP_SE_WAITING | FLAG_EMPTY)) |
                        (FLAG_LIFT_AT_A << mDest);
                    CTaskLOD::setLODPlaying(lod, 0);
                    if (mLiftEndSe != 0) {
                        CfGimmick::playSoundAtPos(mLiftEndSe, mDest != 0 ? &mPosB : &mPos);
                    }
                    if (mSoundHandle != 0) {
                        CfSoundMan::stopSlot(CfSoundMan::RECORD_MAP, mSoundHandle, 10);
                        mSoundHandle = 0;
                    }
                } else {
                    if ((mStateFlags & FLAG_LOOP_SE_WAITING) && CfSoundMan::isRecordActive(CfSoundMan::RECORD_MAP)) {
                        mStateFlags &= ~FLAG_LOOP_SE_WAITING;
                        const CColiMtx* mtx = getScnHandle()->getMoverMatrix(mSoundSource);
                        if (mtx != nullptr) {
                            ml::CVec3 pos(mtx->m[0][3], mtx->m[1][3], mtx->m[2][3]);
                            mSoundHandle = CfGimmick::playSoundAtPosInRange(mLiftLoopSe, &pos, 200.0f);
                            if (mSoundHandle != 0) {
                                CfSoundMan::setSlotFlags(CfSoundMan::RECORD_MAP, mSoundHandle, CfSoundSlot::SLOT_LOOPS);
                            }
                        } else {
                            mSoundHandle = CfSoundMan::playSound(CfSoundMan::RECORD_MAP, mLiftLoopSe, 0, 0, 1.0f);
                            mSoundSource = 0xFFFF;
                        }
                    }
                    if (mSoundHandle != 0 && mSoundSource != -1) {
                        const CColiMtx* mtx = getScnHandle()->getMoverMatrix(mSoundSource);
                        if (mtx != nullptr) {
                            ml::CVec3 pos(mtx->m[0][3], mtx->m[1][3], mtx->m[2][3]);
                            CfSoundMan::setSlotPosition(mSoundHandle, &pos);
                        }
                    }
                    if (mStateFlags & FLAG_SWITCH_BLINKS) {
                        mSwitchTimer += gmScene->getFrameDelta();
                        if (mSwitchTimer >= 30.0f) {
                            mSwitchTimer = 0.0f;
                            if (mStateFlags & FLAG_SWITCH_BLINK_ON) {
                                CTaskLOD::setLODGroup(mLod[3], mSwitchLod);
                                mStateFlags &= ~FLAG_SWITCH_BLINK_ON;
                                if (mSwitchSe != 0) {
                                    f32 distA = (gGimmickPlayerPos - mPos).lenSq();
                                    f32 distB = (gGimmickPlayerPos - mPosB).lenSq();
                                    if (distA >= distB) {
                                        if (distB <= 900.0f) {
                                            CfGimmick::playSoundAtPos(mSwitchSe, &mPosB);
                                        }
                                    } else if (distA <= 900.0f) {
                                        CfGimmick::playSoundAtPos(mSwitchSe, &mPos);
                                    }
                                }
                            } else {
                                CTaskLOD::setLODGroup(mLod[3], LOD_GROUP_SWITCH_LIT);
                                mStateFlags |= FLAG_SWITCH_BLINK_ON;
                            }
                        }
                    }
                }
            } else {
                CTaskLOD::setLODPlaying(lod, 1);
                if (mDest != 0) {
                    CTaskLOD::setLODReverse(lod, 0);
                    mLodEndFrame = CTaskLOD::getLODEndFrame(lod);
                } else {
                    CTaskLOD::setLODReverse(lod, 1);
                }
                mStateFlags |= FLAG_LIFT_MOVES;
                if (mLiftStartSe != 0) {
                    CfGimmick::playSoundAtPos(mLiftStartSe, mDest == 0 ? &mPosB : &mPos);
                }
                if (mLiftLoopSe != 0) {
                    if (mSoundHandle != 0) {
                        CfSoundMan::stopSlot(CfSoundMan::RECORD_MAP, mSoundHandle, 10);
                        mSoundHandle = 0;
                    }
                    mSoundSource = getScnHandle()->findMover(lod);
                    mStateFlags |= FLAG_LOOP_SE_WAITING;
                }
                if (mStateFlags & FLAG_CALLED) {
                    if (mLod[3] != 0) {
                        mSwitchLod = CTaskLOD::getLODGroup(mLod[3]);
                        mSwitchTimer = 30.0f;
                        mStateFlags |= FLAG_SWITCH_BLINKS;
                    }
                    mStateFlags = (mStateFlags & ~FLAG_CALLED) | FLAG_EMPTY;
                }
            }
        } else {
            mStateFlags &= ~(FLAG_LIFT_AT_A << mDest);
        }
    }
    if (done) {
        mTimer = 0.0f;
        mState = STATE_OPEN_SHUTTER;
    }
}

// State 7: wait for the party to leave the arrival shutter area.
void CfGimmickElv::waitLeave() {
    if (mStateFlags & FLAG_LIFT_AT_A) {
        if (!(mRectypeC & (RECT_TOUCH | RECT_FACING)) &&
            gGimmickCheckers[mColliderC.kind](&mColliderC, &gGimmickPlayerPos, &mPosC) != 0) {
            return;
        }
    } else if (!(mRectypeD & (RECT_TOUCH | RECT_FACING)) &&
               gGimmickCheckers[mColliderD.kind](&mColliderD, &gGimmickPlayerPos, &mPosD) != 0) {
        return;
    }
    mState = STATE_WAIT_CALL;
}

} // namespace cf
