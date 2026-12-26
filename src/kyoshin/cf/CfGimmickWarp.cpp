#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfGimmickWarp.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CfSpawnPose.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CtrlPc.hpp"


// Motion-state handlers, indexed by mState.
static void (cf::CfGimmickWarp::*sStateFuncs[])() = {
    &cf::CfGimmickWarp::waitArmed,
    &cf::CfGimmickWarp::checkTrigger,
    &cf::CfGimmickWarp::armWarp,
    &cf::CfGimmickWarp::checkLaunch,
    &cf::CfGimmickWarp::gatherParty,
    &cf::CfGimmickWarp::waitEffects,
    &cf::CfGimmickWarp::doWarp,
    &cf::CfGimmickWarp::finishWarp,
    &cf::CfGimmickWarp::checkReady,
    &cf::CfGimmickWarp::checkReadyBoth,
};

namespace cf {

CfGimmickWarp::CfGimmickWarp(int row) {
    mGimmickType = GIMMICK_WARP;

    CBdat* bdat = CBdat::getInstance();
    BdatHeader* holder = CfBdat::spCurWarpGmFileData;
    mRowId = row;
    // Read as const: retail loads a patched name again after the write.
    const char* const* columns = gGimmickBdatColumns;

    BdatValue gimId = getBdatStringColumnValue(holder, columns[11], row);
    mGimId = gimId.h;
    BdatValue warpEF = getBdatStringColumnValue(holder, "warpEF", row);
    mWarpEffect = warpEF.b;
    BdatValue warpSE = getBdatStringColumnValue(holder, "warpSE", row);
    mWarpSe = warpSE.h;
    BdatValue msgId = getBdatStringColumnValue(holder, columns[12], row);
    mMsgId = msgId.h;

    LoadBdatAreaPosIndexed(&mPos.x, bdat, &holder, 0);
    LoadBdatAreaRotationIndexed(&mRot.x, bdat, &holder, 0);
    LoadBdatAreaExtentsIndexed(&mCollider, bdat, &holder, 0);
    LoadBdatAreaPosIndexed(&mPosB.x, bdat, &holder, 1);
    LoadBdatAreaRotationIndexed(&mRotB.x, bdat, &holder, 1);
    LoadBdatAreaExtentsIndexed(&mColliderB, bdat, &holder, 1);

    // The rectype column name starts with the side letter.
    gGimmickBdatColumns[10][0] = 'A';
    BdatValue recTypeA = getBdatStringColumnValue(holder, columns[10], row);
    mRectype = recTypeA.b;
    gGimmickBdatColumns[10][0]++;
    BdatValue recTypeB = getBdatStringColumnValue(holder, columns[10], row);
    mRectypeB = recTypeB.b;
    BdatValue rotYA = getBdatStringColumnValue(holder, "A_roty", row);
    mRotYA = rotYA.s;
    BdatValue rotYB = getBdatStringColumnValue(holder, "B_roty", row);
    mRotYB = rotYB.s;
    BdatValue questId = getBdatStringColumnValue(holder, columns[15], row);
    mQuestId = questId.h;
    BdatValue questMin = getBdatStringColumnValue(holder, columns[16], row);
    mQuestMin = questMin.h;
    BdatValue storyMin = getBdatStringColumnValue(holder, columns[13], row);
    mStoryMin = storyMin.h;
    BdatValue storyMax = getBdatStringColumnValue(holder, columns[14], row);
    mStoryMax = storyMax.h;

    if ((mRectype & RECT_NO_ENTRY) == 0) {
        mStateFlags |= FLAG_FROM_A;
    }
    if ((mRectypeB & RECT_NO_ENTRY) == 0) {
        mStateFlags |= FLAG_FROM_B;
    }

    updateColliderMatrix();

    mState = STATE_WAIT_ARMED;
    mSide = 0;
    mTimer = 0.0f;
    mMarkerB.mObject = nullptr;
    mEffect2 = nullptr;
    mEffect1 = nullptr;
    mStateFlags |= FLAG_FIRST;
}

CfGimmickWarp::~CfGimmickWarp() {
    releaseEffectObj();
    mMarker.remove();
    mMarkerB.remove();
}

void CfGimmickWarp::update() {
    (this->*sStateFuncs[mState])();
    if ((mStateFlags & FLAG_SHOW_MARKERS) != 0) {
        if ((mRectype & RECT_TOUCH) != 0) {
            mMarker.updateNearPlayer(&mPos, mMsgId, 5.0f, 0, 0);
        }
        if ((mRectypeB & RECT_TOUCH) != 0) {
            mMarkerB.updateNearPlayer(&mPosB, mMsgId, 5.0f, 0, 0);
        }
        mStateFlags &= ~FLAG_SHOW_MARKERS;
    } else {
        mMarker.remove();
        mMarkerB.remove();
    }
}

// One of the effects goes: forget all three.
void CfGimmickWarp::releaseEffect(CfObjectEff* eff) {
    mEffect2 = nullptr;
    mEffect1 = nullptr;
    mEffectObj = nullptr;
    mStateFlags &= ~FLAG_EFFECTS;
}

void CfGimmickWarp::updateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos, &mRot);
    mColliderB.BuildColliderMtx(&mPosB, &mRotB);
}

inline void CfGimmickWarp::releaseEffects() {
    if (mEffectObj != nullptr) {
        mEffectObj->setSignal(1);
        mEffectObj->mListener = nullptr;
        mEffectObj = nullptr;
    }
    if (mEffect1 != nullptr) {
        mEffect1->setSignal(1);
        mEffect1->mListener = nullptr;
        mEffect1 = nullptr;
    }
    if (mEffect2 != nullptr) {
        mEffect2->setSignal(1);
        mEffect2->mListener = nullptr;
        mEffect2 = nullptr;
    }
}

// Restart the warp effect on every player, and the warp sound.
inline void CfGimmickWarp::spawnEffects() {
    if (mWarpEffect != 0) {
        releaseEffects();
        if (mSoundHandle != 0) {
            CfSoundMan::stopSlot(CfSoundMan::RECORD_MAP, mSoundHandle, 0xa);
            mSoundHandle = 0;
        }
        mStateFlags &= ~FLAG_EFFECTS;

        mEffectObj = static_cast<CfObjectEff*>(cf::CfGameManager::createMapEffect(mWarpEffect, 0));
        if (mEffectObj != nullptr) {
            mEffectObj->setCaster(CfGameManager::getPlayer(0), nullptr);
        }
        mEffect1 = static_cast<CfObjectEff*>(cf::CfGameManager::createMapEffect(mWarpEffect, 0));
        if (mEffect1 != nullptr) {
            mEffect1->setCaster(CfGameManager::getPlayer(1), nullptr);
        }
        mEffect2 = static_cast<CfObjectEff*>(cf::CfGameManager::createMapEffect(mWarpEffect, 0));
        if (mEffect2 != nullptr) {
            mEffect2->setCaster(CfGameManager::getPlayer(2), nullptr);
        }

        if (mEffectObj != nullptr) {
            mEffectObj->mListener = this;
        }
        if (mEffect1 != nullptr) {
            mEffect1->mListener = this;
        }
        if (mEffect2 != nullptr) {
            mEffect2->mListener = this;
        }
        if (mWarpSe != 0) {
            mSoundHandle = CfGimmick::playSoundAtPos(mWarpSe, &gGimmickPlayerPos);
        }
        mStateFlags |= FLAG_EFFECTS;
    }
}

// Start the warp: hold the party while the leader is still busy (state 4),
// otherwise play the warp effects (state 5).
inline void CfGimmickWarp::startWarp() {
    CfGimmick::forbidControl();
    CfGimmick::forbidArtsAndMenu();
    CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
            if (!actor->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END)) {
                actor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
            }
            mState = STATE_GATHER_PARTY;
            mTimer = 0.0f;
            return;
        }
    }
    mState = STATE_WAIT_EFFECTS;
    spawnEffects();
    CfGimmick::fadeOutParty(10.0f);
}

// State 0: wait until the story, the quest and the gimmick of gimID allow the warp; a touch shows the message.
void CfGimmickWarp::waitArmed() {
    if ((gGimmickPartyFlags & GIMMICK_PARTY_PLAYER_READY) == 0) {
        return;
    }

    bool first = testFlag(FLAG_FIRST);
    mStateFlags &= ~FLAG_FIRST;
    if ((mStateFlags & FLAG_MESSAGE) != 0) {
        if (CfGimmick::isMessageSystemBusy()) {
            return;
        }
        mStateFlags &= ~FLAG_MESSAGE;
    } else {
        bool touched = false;
        if ((mRectype & RECT_TOUCH) != 0) {
            touched |= isTouched(mMarker.mObject);
        }
        if ((mRectypeB & RECT_TOUCH) != 0) {
            touched |= isTouched(mMarkerB.mObject);
        }
        if (touched) {
            CfGimmick::postName(mMsgId);
            mStateFlags |= FLAG_MESSAGE;
            return;
        }
    }

    mStateFlags |= FLAG_SHOW_MARKERS;
    if (mStoryMax != 0) {
        u32 progress = CfGameManager::getStoryProgress();
        if (mStoryMin > progress || progress > mStoryMax) {
            return;
        }
    }
    if (mQuestId != 0 && cf::CfGameManager::getQuestProgress(mQuestId) < mQuestMin) {
        return;
    }
    if (mGimId != 0 && !CfGimmick::isFlagSet(mGimId)) {
        return;
    }
    if (first) {
        mState = STATE_CHECK_READY_BOTH;
    } else {
        mState = STATE_CHECK_TRIGGER;
    }
}

// State 1: wait for the party to step into either end.
void CfGimmickWarp::checkTrigger() {
    mStateFlags |= FLAG_SHOW_MARKERS;
    if ((mStateFlags & FLAG_FROM_A) != 0 &&
        CfGimmick::checkTriggerGated(mRectype, &mCollider, &mPos, &mRot.x, mMarker.mObject) != 0) {
        mSide = 0;
        if ((mRectype & RECT_TOUCH) != 0) {
            startWarp();
        } else {
            mState = STATE_ARM_WARP;
            mTimer = 30.0f;
        }
    } else if ((mStateFlags & FLAG_FROM_B) != 0 &&
               CfGimmick::checkTriggerGated(mRectypeB, &mColliderB, &mPosB, &mRotB.x, mMarkerB.mObject) != 0) {
        mSide = 1;
        if ((mRectypeB & RECT_TOUCH) != 0) {
            startWarp();
        } else {
            mState = STATE_ARM_WARP;
            mTimer = 30.0f;
        }
    }
}

// State 2: the leader must stand on the warp for a second. A chain attack or the telling of a vision starts it anew.
void CfGimmickWarp::armWarp() {
    if (CBattleManager::getInstance()->isChainActive() || CBattleManager::getInstance()->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) {
        mTimer = 30.0f;
        return;
    }

    bool inside = false;
    if (mSide != 0) {
        if (gGimmickCheckers[mColliderB.kind](&mColliderB, &gGimmickPlayerPos, &mPosB) != 0) {
            inside = true;
        }
    } else if (gGimmickCheckers[mCollider.kind](&mCollider, &gGimmickPlayerPos, &mPos) != 0) {
        inside = true;
    }
    if (inside) {
        CfGimmick::forbidMapJump();
        mTimer -= gmScene->getFrameDelta();
        if (mTimer <= 0.0f) {
            startWarp();
        }
    } else {
        mState = STATE_CHECK_TRIGGER;
    }
}

// State 3: wait for the effects to finish, or for the leader to step off. No other state leads here.
void CfGimmickWarp::checkLaunch() {
    bool inside = false;
    if (mSide != 0) {
        if (gGimmickCheckers[mColliderB.kind](&mColliderB, &gGimmickPlayerPos, &mPosB) != 0) {
            inside = true;
        }
    } else if (gGimmickCheckers[mCollider.kind](&mCollider, &gGimmickPlayerPos, &mPos) != 0) {
        inside = true;
    }
    if (inside) {
        if ((mStateFlags & FLAG_EFFECTS) == 0) {
            mState = STATE_DO_WARP;
        }
        return;
    }

    releaseEffects();
    if (mSoundHandle != 0) {
        CfSoundMan::stopSlot(CfSoundMan::RECORD_MAP, mSoundHandle, 0xa);
        mSoundHandle = 0;
    }
    u32 flags = mStateFlags;
    mState = STATE_CHECK_TRIGGER;
    mStateFlags = flags & ~FLAG_EFFECTS;
}

// State 4: wait for the party to be free (or time out), then start the warp.
void CfGimmickWarp::gatherParty() {
    bool ready = true;
    for (int i = 0; i < 3; i++) {
        CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
        if (actor != nullptr) {
            if (actor->hasActorStatus(cf::ACTOR_STATE_BATTLE_END)
                || actor->hasActorStatus(cf::ACTOR_STATE_BATTLE_START)) {
                ready = false;
                break;
            }
        }
    }

    mTimer += gmScene->getFrameDelta();
    if (mTimer >= 120.0f || (ready && mTimer >= 10.0f)) {
        CfGimmick::forbidControl();
        CfGimmick::forbidArtsAndMenu();
        mState = STATE_WAIT_EFFECTS;
        spawnEffects();
        CfGimmick::fadeOutParty(10.0f);
    } else {
        CfGimmick::forbidControl();
        CfGimmick::forbidArtsAndMenu();
    }
}

// State 5: hold the party until the effects have played.
void CfGimmickWarp::waitEffects() {
    CfGimmick::forbidControl();
    CfGimmick::forbidArtsAndMenu();
    if ((mStateFlags & FLAG_EFFECTS) == 0) {
        mState = STATE_DO_WARP;
    }
}

// State 6: fade out, then move the party to the far end.
void CfGimmickWarp::doWarp() {
    CfGimmick::forbidControl();
    CfGimmick::forbidArtsAndMenu();
    if (testFlag(FLAG_FADING)) {
        mTimer -= gmScene->getFrameDelta();
        if (mTimer <= 0.0f) {
            mStateFlags &= ~FLAG_FADING;
            CfCam::syncFollowDistance();

            CfObjectMove* leader = CfGameManager::getPlayer(0);
            ml::CVec3 pos;
            f32 yaw;
            ml::CVec3 dest;
            if (mSide != 0) {
                pos = mPos;
                yaw = mRotYA * ml::deg2rad;
            } else {
                pos = mPosB;
                yaw = mRotYB * ml::deg2rad;
            }

            ml::CVec3 probe = pos + ml::CVec3(0.0f, 2.0f, 0.0f);
            if (ScnColi_QueryVertical(&probe, -4.0f, ScnColi_slopeCos45, 0, 0, 0)) {
                ScnColi_CopyHitPos(&pos, 0);
            }
            leader->warp(&pos);
            leader->snapRotY(yaw);

            for (int i = 1; i < 3; i++) {
                CfObjectActor* actor = static_cast<CfObjectActor*>(CfGameManager::getPlayer(i));
                if (actor != nullptr) {
                    CfSpawnPose record(ml::CVec3(pos), yaw, 6, i, 2.0f, 0.0f);
                    if (record.place(&dest) != 0) {
                        actor->warp(&dest);
                        actor->snapRotY(yaw);
                        cf::CtrlPc* ctrl = (cf::CtrlPc*)actor->getController();
                        if (ctrl != nullptr) {
                            ctrl->mMovePc.startAt(&pos);
                        }
                    }
                }
            }

            CfCam* camera = CfGameManager::getCamera();
            if (camera != nullptr) {
                camera->resetView(0);
            }
            mState = STATE_FINISH_WARP;
            mTimer = 10.0f;
        }
    } else {
        mTimer = 20.0f;
        mStateFlags |= FLAG_FADING;
        CfGameManager::startFade(0x14, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), 1);
    }
}

// State 7: fade back in, replaying the effects at the far end.
void CfGimmickWarp::finishWarp() {
    CfGimmick::forbidControl();
    CfGimmick::forbidArtsAndMenu();
    if ((mStateFlags & FLAG_FADING) != 0) {
        mTimer -= gmScene->getFrameDelta();
        if (!testFlag(FLAG_FADED_IN)) {
            if (mTimer <= 5.0f) {
                mStateFlags |= FLAG_FADED_IN;
                CfGimmick::fadeInParty(5.0f);
            } else {
                if (mTimer <= 30.0f && !testFlag(FLAG_ARRIVAL_EFFECTS)) {
                    spawnEffects();
                    mStateFlags |= FLAG_ARRIVAL_EFFECTS;
                }
                for (int i = 0; i < 3; i++) {
                    CfObjectMove* player = CfGameManager::getPlayer(i);
                    if (player != nullptr) {
                        player->setTransparency(1.0f);
                    }
                }
            }
        }
        if (mTimer <= 0.0f) {
            mTimer = 0.0f;
            if (!testFlag(FLAG_EFFECTS)) {
                mState = STATE_CHECK_READY;
                mStateFlags &= ~(FLAG_FADING | FLAG_FADED_IN | FLAG_ARRIVAL_EFFECTS);
            }
        }
    } else {
        mTimer -= gmScene->getFrameDelta();
        if (mTimer <= 0.0f) {
            mStateFlags |= FLAG_FADING;
            mTimer = 35.0f;
            ml::CCol4 fade(0.0f, 0.0f, 0.0f, 0.0f);
            CfGameManager::startFade(0x14, fade, 1);
        }
    }
}

// State 8: wait until the party has left the arrival end.
void CfGimmickWarp::checkReady() {
    bool clear = false;
    if (mSide != 0) {
        if ((mRectype & RECT_TOUCH) != 0) {
            clear = true;
        } else if (gGimmickCheckers[mCollider.kind](&mCollider, &gGimmickPlayerPos, &mPos) == 0) {
            clear = true;
        }
    } else if ((mRectypeB & RECT_TOUCH) != 0) {
        clear = true;
    } else if (gGimmickCheckers[mColliderB.kind](&mColliderB, &gGimmickPlayerPos, &mPosB) == 0) {
        clear = true;
    }
    if (clear) {
        mState = STATE_CHECK_TRIGGER;
    }
}

// State 9: first frame after load; wait until the party is clear of both ends.
void CfGimmickWarp::checkReadyBoth() {
    bool clearA = false;
    bool clearB = false;
    if ((mRectype & RECT_TOUCH) != 0) {
        clearA = true;
    } else if (gGimmickCheckers[mCollider.kind](&mCollider, &gGimmickPlayerPos, &mPos) == 0) {
        clearA = true;
    }
    if ((mRectypeB & RECT_TOUCH) != 0) {
        clearB = true;
    } else if (gGimmickCheckers[mColliderB.kind](&mColliderB, &gGimmickPlayerPos, &mPosB) == 0) {
        clearB = true;
    }
    if (clearA && clearB) {
        mState = STATE_CHECK_TRIGGER;
    }
}

} // namespace cf
