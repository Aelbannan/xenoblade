#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CtrlBase.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

#include "kyoshin/action/CActParamData.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <math.h>
#include <monolib/math/CMat33.hpp>
#include <monolib/math/CQuat.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/math/Random.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/quat.h>
#include <revolution/mtx/vec.h>
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"

CActParamAnim::CActParamAnim() {}

CActParamAnim::~CActParamAnim() {}

void CActParamAnim::initAnimState() {
    mEventReceiver = 0;
    mInput = nullptr;
    mFlags.clear();
    mData.init(nullptr, nullptr, nullptr, nullptr);
    mAnimIndex = -1;
    mMoveState = MOVE_STATE_NORMAL;
    mSubIndex = 0;
    mActBranch = -1;
    mGravity = 9.8f;
    mFriction = 1.0f;
    mPlaySpeed = 1.0f;
    mPlaySpeedScale = 1.0f;
    mFrameStep = 1.0f;
    mMoveScale = 1.0f;
    mAirMoveScale = 1.0f;
    mFallSpeed = 0.0f;
    mModel = nullptr;
    mAnim = nullptr;
    mPos.x = 0.0f;
    mPos.y = 0.0f;
    mPos.z = 0.0f;
    mPrevPos.x = 0.0f;
    mPrevPos.y = 0.0f;
    mPrevPos.z = 0.0f;
    mVelocity.x = 0.0f;
    mVelocity.y = 0.0f;
    mVelocity.z = 0.0f;
    mInputMove.x = 0.0f;
    mInputMove.y = 0.0f;
    mInputMove.z = 0.0f;
    mFloorNormal.x = 0.0f;
    mFloorNormal.y = 1.0f;
    mFloorNormal.z = 0.0f;
    mFloorPos.x = 0.0f;
    mFloorPos.y = 0.0f;
    mFloorPos.z = 0.0f;
    mDrift.x = 0.0f;
    mDrift.y = 0.0f;
    mDrift.z = 0.0f;
    mWallDir.x = 0.0f;
    mWallDir.y = 0.0f;
    mWallDir.z = 0.0f;
    mUp.x = 0.0f;
    mUp.y = 1.0f;
    mUp.z = 0.0f;
    mSlopeRot.x = 0.0f;
    mSlopeRot.y = 0.0f;
    mSlopeRot.z = 0.0f;
    mSlopeRot.w = 1.0f;
    mDownhillDir.x = ml::CVec3::unitZ.x;
    mDownhillDir.y = ml::CVec3::unitZ.y;
    mDownhillDir.z = ml::CVec3::unitZ.z;
    mMaxSpeed = 35.0f;
    mRunSpeed = 14.0f;
    mSpeedRate = 1.0f;
    mMoveKmh = 35.0f;
    mHeading = 0.0f;
    mRotY = 0.0f;
    mMoveLength = 0.0f;
    mFramesNotMoveA = 0.0f;
    mFramesMoveA = 0.0f;
    mLastFramesMoveA = 0.0f;
    mIdleFrames = 0.0f;
    mFramesBeforeJump = 0.0f;
    mJumpHeight = 1.0f;
    mJumpStartY = 0.0f;
    mKnockBackSpeed = 6.5f;
    mKnockBackRotY = 0.0f;
    mBlowSpeed = 4.0f;
    mBlowSpeedUp = 4.0f;
    mBlowRotY = 0.0f;
    mFloorY = 0.0f;
    mHoverY = 0.0f;
    mCollisionOffset = 0.0f;
    mFallStartY = 0.0f;
    mAirStepMax = 0.0f;
    mCollisionHeight = 2.0f;
    mCollisionRadius = 0.699999988079071f;
    mLimitAirStep = false;
    mHeldPlaySpeed = 0.0f;
    f32 kScale = 17.0f * ml::deg2rad;
    mTurnStep = kScale;
    mDefaultTurnStep = kScale;
    mCollisionMask = SCN_COLI_WATER;
    mFloorAttr = 0;
    mDamageFloorAttr = 0;
    mActionNo = 0;
    mDodgeVariant = 2;
    field4BC = 0;
    mForceMain = 0;
    mIsActionLatched = 0;
    field4BF = 0;
    mLatchedActionNo = 0;
    mStartBranch = -1;
    mSlopeAngle = 0.0f;
    mTurnFrames = 0.0f;
    mTurnGuard = 0;
    mActionFrames = 0;
    mStartFrames = 0;
    mKnockAwayFrames = 0;
    mStraightenFrames = 0;
    mSavedEyeState = 0;
    mStartedActionNo = 0;
}

CActParamData* CActParamAnim::getActData() {
    return &mData;
}

f32 CActParamAnim::getFullSpeedKmh() {
    return mMoveKmh;
}

bool CActParamAnim::setModelPos(const ml::CVec3& value) {
    if (mModel != nullptr && !mFlags.test(ANIM_PLACED_BY_OWNER)) {
        mPos = value;
        mModel->getTransform()->mPos = value;
        return true;
    }
    return false;
}

bool CActParamAnim::teleport(const ml::CVec3& value) {
    mFallStartY = value.y;
    mFlags.set(ANIM_TELEPORTED);
    bool result;
    if (mModel != nullptr && !mFlags.test(ANIM_PLACED_BY_OWNER)) {
        mPos = value;
        mModel->getTransform()->mPos = value;
        result = true;
    } else {
        result = false;
    }
    return result;
}

bool CActParamAnim::setTurnAngle(f32 value) {
    if (getInput() != nullptr && !getInput()->isTurnAllowed()) {
        return true;
    }
    if (!mFlags.test(ANIM_NO_TURN)) {
        mHeading = value;
    }
    return true;
}


bool cf::CtrlBase::isTurnAllowed() {
    return true;
}

bool CActParamAnim::snapRotY(f32 value) {
    CActInput* input = mInput;
    if (input == nullptr || input->isTurnAllowed()) {
        if (!mFlags.test(ANIM_NO_TURN)) {
            mHeading = value;
        }
    }
    if (!mFlags.test(ANIM_NO_TURN)) {
        mRotY = value;
        if (mModel != nullptr) {
            mModel->getTransform()->setRot(ml::CVec3(0.0f, getRotY(), 0.0f));
        }
    }
    return true;
}


void CActParamAnim::attachAnimObj(CScnItemModel* model, CScnItemAnim* anim, ActParamStream* mca) {
    this->mModel = model;
    this->mAnim = anim;
    this->mFlags.set(ANIM_JUMP_BY_HEIGHT, 1);
    this->mData.init(this, this, anim, mca);
    startAnimSlot(cf::ACTION_IDLE, 0, -1, 0);
}

void CActParamAnim::pushAnimNode(CScnItemAnim* anim, ActParamStream* mca) {
    if (this->mAnim != nullptr) {
        this->mData.addStream(anim, mca);
    }
}

void CActParamAnim::releaseAnimObj(CScnItemAnim* anim) {
    if (this->mAnim != nullptr && this->mData.removeStream(anim)) {
        if (this->mAnim == anim) {
            this->mAnim = this->mData.mStreamAnims[0];
        }
        this->mMoveState = MOVE_STATE_NORMAL;
        this->mActBranch = -1;
    }
}

void CActParamAnim::setInput(CActInput* val) {
    this->mInput = val;
}

// name-guess. Dead-stripped from retail, only inlined into startFallAnim. Evidence: the += and * of CVec3 stand right
// behind setInput, so a function here was the first to use them.
void CActParamAnim::addMove(const ml::CVec3& dir) {
    mVelocity += dir * framesToSeconds(getStepFrames());
}

// Dead-stripped from retail. Evidence: retail emits CVec3's copy constructor
// between addMove's operators and getStepFrames, and the first function left
// that uses it (updateInputMove) comes much later. That it is the getter
// beside setAnimVelocity is a guess.
// name-guess
ml::CVec3 CActParamAnim::getVelocity() {
    return mVelocity;
}

f32 CActParamAnim::getStepFrames() {
    return mFrameStep;
}

void CActParamAnim::setAnimVelocity(const ml::CVec3* pos) {
    mVelocity = *pos;
}

void CActParamAnim::addVelocityY(f32 amount) {
    f32 animSpeed = mFrameStep;
    f32 frameSeconds = CDeviceVI::getSecPerFrame();
    f32 frameScale = animSpeed * frameSeconds;
    mVelocity.y = amount * frameScale + mVelocity.y;
}

void CActParamAnim::setVelocityY(f32 val) {
    mVelocity.y = val;
}

u32 CActParamAnim::isOnGround() const {
    return mFlags.test(ANIM_ON_GROUND);
}

float CActParamAnim::getAttachedAnimTime() {
    if (this->mModel) return this->mModel->getAnimFrame();
    return 0.0f;
}

float CActParamAnim::getAttachedAnimLength() {
    if (this->mModel != nullptr) return this->mModel->getAnimFrameNum();
    return 0.0f;
}

void CActParamAnim::setAttachedAnimFrame(f32 value) {
    if (mModel == nullptr)
        return;
    mModel->setAnimFrame(value);
}

float CActParamAnim::getAttachedAnimSpeed() {
    if (this->mModel != nullptr) return this->mModel->getAnimSpeed();
    return 0.0f;
}

void CActParamAnim::setHover(u32 hover, u32 gently, f32 height) {
    if (hover != 0) {
        mHoverY = height;
        mFlags.set(ANIM_HOVER);
        if (gently != 0) {
            mFlags.set(ANIM_HOVER_GENTLY);
        } else {
            mFlags.reset(ANIM_HOVER_GENTLY);
        }
    } else {
        mFlags.reset(ANIM_HOVER | ANIM_HOVER_GENTLY);
    }
}

int CActParamAnim::isAttachedAnimAtStart(int isOverlay) const {
    if (mModel == nullptr) return 0;
    if (isOverlay == 0) {
        return mModel->getAnimFrame() <= 1.0f;
    }
    if (mModel->mChrAnim.isSubPlaying()) {
        return mModel->getSubAnimFrame() <= 1.0f;
    }
    return 0;
}

bool CActParamAnim::isAttachedAnimAtEnd(u32 isOverlay) {
    if (this->mModel == nullptr)
        return false;
    if (isOverlay != 0)
        return this->mModel->isSubAnimAtEnd();
    return this->mModel->isAnimAtEnd();
}

u32 CActParamAnim::getActionNo() {
    if (mInput != nullptr) {
        return mInput->mActionNo;
    }
    return mActionNo;
}

// Starts `action` of the slots; `forceMain` is the value for mForceMain when that is still 0.
inline void CActParamAnim::startSlotAnim(u32 action, BOOL forceMain) {
    int animIndex;
    if (mForceMain == 0) {
        mForceMain = forceMain;
    }
    mFlags.reset(ANIM_NO_BLEND);
    u32 isOverlay = mData.startAction(&animIndex, action, mForceMain,
                              mData.getActionId() == cf::ACTION_IDLE && !mData.mMain.mFlags.test(ACT_FLAG_MOVE_B) &&
                                  !mData.mMain.mFlags.test(ACT_FLAG_MOVE_A));
    playActionAnim(animIndex, isOverlay, mData.mMain.mAnim, 0);
    mFlags.reset(ANIM_NO_BLEND);
}

// Starts slot action `action` (REPELLED and GUARD become ATTACK while an action waits for its frame). `noBlend` skips
// the blend-in, `branch` is the one that startIfActBranch sees while the action starts, `forceMain` the value for
// mForceMain when that is still 0. ACTION_TURN spreads the rest of the turn over 20 frames.
void CActParamAnim::startAnimSlot(u32 action, u32 noBlend, s32 branch, int forceMain) {
    if (action == 0) return;
    if (mFlags.test(ANIM_NO_BATTLE_START) && action == cf::ACTION_BATTLE_START) return;
    if (mIsActionLatched != 0 && action - cf::ACTION_REPELLED <= 1) {
        mData.clearActionWindow();
        startSlotAnim(cf::ACTION_ATTACK, !mData.hasOverlay());
        return;
    }
    mStartBranch = branch;
    if (action == cf::ACTION_TURN) {
        f32 delta = mHeading - getRotY();
        while (ml::pi <= delta) delta -= ml::tau;
        while (delta < -ml::pi) delta += ml::tau;
        mTurnFrames = 20.0f;
        mTurnStep = ml::math::abs(delta) / 20.0f;
    }
    mData.saveLeaving();
    if (mForceMain == 0) {
        mForceMain = forceMain;
    }
    if (noBlend != 0) {
        mFlags.set(ANIM_NO_BLEND);
    } else {
        mFlags.reset(ANIM_NO_BLEND);
    }
    mData.clearRecordLog();
    int animIndex;
    u32 isOverlay = mData.startAction(&animIndex, action, mForceMain,
                              mData.getActionId() == cf::ACTION_IDLE && !mData.mMain.mFlags.test(ACT_FLAG_MOVE_B) &&
                                  !mData.mMain.mFlags.test(ACT_FLAG_MOVE_A));
    playActionAnim(animIndex, isOverlay, mData.mMain.mAnim, noBlend);
    mFlags.reset(ANIM_NO_BLEND);
    mData.clearLeaving();
    mStartBranch = -1;
}

f32 wrapAnglePi(f32 value) {
    // Wrap an angle into [-pi, pi) by adding/subtracting 2*pi.
    while (ml::pi <= value) value -= ml::tau;
    while (value < -ml::pi) value += ml::tau;
    return value;
}

// name-guess: the character flies away from a blow, for 30 frames.
void CActParamAnim::setKnockedAway(s32 enable) {
    if (enable != 0) {
        mFlags.set(ANIM_KNOCKED_AWAY);
        mKnockAwayFrames = 30;
        return;
    }
    mFlags.reset(ANIM_KNOCKED_AWAY);
}

// Starts `action`: ids below ACTION_COUNT are slots, higher values point at a record of the action data, 0 does
// nothing. Defined ahead of the start conditions, which inline it.
void CActParamAnim::startActionOrRecord(u32 action) {
    int actionAnim;
    int recordAnim;
    if (action != 0) {
        if (action < CActParamData::ACTION_COUNT) {
            if (!(mFlags.test(ANIM_NO_BATTLE_START) && action == cf::ACTION_BATTLE_START)) {
                if (mForceMain == 0) {
                    mForceMain = 0;
                }
                mFlags.reset(ANIM_NO_BLEND);
                u32 isOverlay = mData.startAction(&actionAnim, action, mForceMain,
                                          mData.getActionId() == cf::ACTION_IDLE &&
                                              !mData.isMoveB() &&
                                              !mData.isMoveA());
                playActionAnim(actionAnim, isOverlay, mData.getAnim(), 0);
                mFlags.reset(ANIM_NO_BLEND);
            }
        } else {
            u32 isOverlay = mData.startRecord(&recordAnim, reinterpret_cast<CActParamRec*>(action),
                                     mData.mMain.mPrevActionId == cf::ACTION_IDLE && !mData.isMoveB() &&
                                         !mData.isMoveA(),
                                     0);
            playActionAnim(recordAnim, isOverlay, mData.getAnim(), mFlags.test(ANIM_NO_BLEND));
        }
    }
}

// Speed table values are km/h; the anim works in m/s.
static inline f32 kmhToMps(f32 kmh) { return 1000.0f * kmh / 3600.0f; }

// Plays the animation of an action that was just started, and sets what the action asks for: turn, speed, items, move
// state. `anim` is the resource that has the animation (null: that of the model), `isOverlay` plays it over the main
// one, `noBlend` starts it without a blend.
void CActParamAnim::playActionAnim(u32 animIndex, u32 isOverlay, CScnItemAnim* anim, u32 noBlend) {
    if ((s32)animIndex < 0) return;
    if (anim == nullptr) anim = this->mAnim;
    if (anim == nullptr) return;
    if ((s32)animIndex >= (s32)anim->mResFile.GetResAnmChrNumEntries())
        return;

    f32 blendFrames = 0.0f;
    f32 prevFrame = getAttachedAnimTime();
    f32 prevLength = getAttachedAnimLength();

    if (this->mFlags.test(ANIM_SPEED_HELD)) {
        if (this->mData.mMain.mFlags.test(ACT_FLAG_BACKWARDS))
            this->mModel->setAnimSpeed(-this->mHeldPlaySpeed);
        else
            this->mModel->setAnimSpeed(this->mHeldPlaySpeed);
        this->mFlags.reset(ANIM_SPEED_HELD);
    }

    this->mActBranch = -1;
    blendFrames = this->mData.getBlendFrames(isOverlay);
    if (noBlend != 0) blendFrames = 0.0f;

    f32 angle = (isOverlay != 0) ? this->mData.mOverlay.mPrevTurnAngle : this->mData.mMain.mPrevTurnAngle;
    if (angle) {
        // The last action turned the model by its animation: turn the actor by the same angle.
        angle = angle + this->getRotY();
        blendFrames = 0.0f;
        if (angle > ml::pi) {
            angle -= ml::tau;
            snapRotY(angle);
        } else if (angle < -ml::pi) {
            angle = ml::tau + angle;
            snapRotY(angle);
        } else {
            snapRotY(angle);
        }
        passRotYToObject();
    }

    if (isOverlay != 0) {
        this->mModel->crossfadeChrAnim(anim, animIndex, static_cast<u16>(blendFrames), this->mData.mOverlay.mStartFrame);
    } else {
        if (this->mData.getOverlayAnimName() == nullptr) this->mForceMain = 1;
        if (this->mForceMain | !this->mData.mMain.mFlags.test(ACT_FLAG_KEEP_OVERLAY)) {
            if (this->mData.hasOverlay()) {
                // The action on the overlay ends as well.
                this->mData.fireOverlayLeaveEvents();
                this->mData.resetOverlay();
            }
        }
        this->mModel->playChrAnim(anim, animIndex, static_cast<u16>(blendFrames),
                                  this->mData.mMain.mFlags.bit(6), // ACT_FLAG_CHAIN_BLEND
                                  this->mForceMain | !this->mData.mMain.mFlags.test(ACT_FLAG_KEEP_OVERLAY),
                                  (isOverlay != 0) ? this->mData.mOverlay.mStartFrame : this->mData.mMain.mStartFrame);
    }

    this->mAnimIndex = animIndex;
    f32 playSpeed = 1.0f;
    if (this->mData.mMain.mFlags.test(ACT_FLAG_SPEED_FROM_MOVE)) {
        playSpeed = this->getModelScale();
        f32 rate = this->getStepFrames();
        f32 kmh = this->mData.getAnimKmh();
        playSpeed = this->mMoveLength / (kmhToMps(kmh) * framesToSeconds(rate)) / playSpeed;
    }
    f32 speed = playSpeed * this->getPlaySpeed() * this->getPlaySpeedScale();
    if (this->mData.mMain.mFlags.test(ACT_FLAG_BACKWARDS)) speed = -speed;
    this->mModel->setAnimSpeed(speed);

    if ((this->mData.mMain.mPrevFlags.test(ACT_FLAG_MOVE_B) || this->mData.mMain.mPrevFlags.test(ACT_FLAG_MOVE_A)) &&
        (this->mData.mMain.mFlags.test(ACT_FLAG_MOVE_B) || this->mData.mMain.mFlags.test(ACT_FLAG_MOVE_A)) &&
        prevLength > 0.0f) {
        f32 length = getAttachedAnimLength();
        this->mModel->setAnimFrame(prevFrame * length / prevLength);
    }

    if (this->mAnimIndex == (s32)animIndex) {
        f32 modelScale = this->getModelScale();
        f32 moveSpeed = 1.0f;
        if (this->mData.mMain.mFlags.test(ACT_FLAG_SPEED_FROM_MOVE)) {
            f32 rate = this->getStepFrames();
            f32 kmh = this->mData.getAnimKmh();
            moveSpeed = this->mMoveLength / (kmhToMps(kmh) * framesToSeconds(rate)) / modelScale;
        }
        if (this->mData.mMain.mFlags.test(ACT_FLAG_BACKWARDS)) moveSpeed = -moveSpeed;
        this->mModel->setAnimSpeed(moveSpeed * this->getPlaySpeed() * this->getPlaySpeedScale());
    }

    if (this->mData.mMain.mFlags.test(ACT_FLAG_TURN_OVER_ANIM)) {
        // Spread the rest of the turn over the length of the animation.
        f32 diff = wrapAnglePi(this->mHeading - this->getRotY());
        f32 absDiff = ml::math::abs(diff);
        f32 turnLength = getAttachedAnimLength();
        this->mTurnStep = absDiff / turnLength;
        this->mTurnFrames = getAttachedAnimLength();
    } else if (0.0f == this->mTurnFrames) {
        this->mTurnStep = this->mDefaultTurnStep;
    }

    bool facesTarget = this->mData.mMain.mPrevFlags.test(ACT_FLAG_FACE_AFTER) && !this->mData.mMain.mFlags.test(ACT_FLAG_NO_FACE_AFTER);
    if (facesTarget) turnToTarget();

    if (this->mFlags.test(ANIM_SETS_EYES)) {
        if (this->mData.mEyeStateRec == nullptr) {
            if (this->mModel != nullptr) this->mModel->setEyeState(this->mSavedEyeState);
            this->mFlags.reset(ANIM_SETS_EYES);
        }
    } else if (this->mData.mEyeStateRec != nullptr) {
        this->mFlags.set(ANIM_SETS_EYES);
        if (this->mModel != nullptr) {
            this->mSavedEyeState = this->mModel->getEyeState();
            this->mModel->setEyeState(this->mData.mEyeStateRec[8]);
        }
    }

    if (this->mData.mStartMoveState >= 0) this->mMoveState = this->mData.mStartMoveState;

    bool leavesGround = !this->mData.mMain.mPrevFlags.test(ACT_FLAG_AIR) && this->mData.mMain.mFlags.test(ACT_FLAG_AIR);
    if (leavesGround && !this->mFlags.test(ANIM_KNOCKED_AWAY)) {
        this->mFramesBeforeJump = this->mFramesNotMoveA;
        this->mFlags.reset(ANIM_MET_WALL);
        this->mJumpStartY = this->mPos.y;
    }

    this->mData.fireLeaveItemMounts();
    this->mForceMain = 0;
    this->mActionFrames = 0;
    this->mIsActionLatched = 0;
    this->field4BF = 0;
    this->mLatchedActionNo = 0;
    if ((isOverlay != 0 || !this->mModel->mChrAnim.isSubAnimDifferent()) &&
        (isOverlay == 0 || !this->mModel->mChrAnim.isSameAnimPlaying())) {
        u32 track = 1;
        if (isOverlay == 0) track = 0;
        this->mData.notifyTransition(track);
    }
    this->mStartedActionNo = 0;
}

void CActParamAnim::turnToTarget() {}

u32 CActParamAnim::getCurrentActionId() {
    u32 p = this->mData.mOverlay.mActionId;
    if (p != 0)
        return p;
    return this->mData.mMain.mActionId;
}

// There is no controller, or it asks for less than 0.1 km/h.
inline bool CActParamAnim::isInputStopped() const {
    if (mInput == nullptr) return TRUE;
    f32 speed = mMoveScale;
    if (0.0f == speed) return TRUE;
    return mInput->mMoveRate * mMaxSpeed < 0.1f;
}

// Turns the input of the controller into the heading and the step of this frame. The heading is absolute, or
// relative to the direction the camera looks in.
void CActParamAnim::updateInputMove() {
    ml::CVec3 res(ml::CVec3::zero);
    this->mInputMove.set(ml::CVec3::zero);
    if (this->mInput == nullptr) return;
    this->mInput->updateInput();
    // The action holds the actor still.
    bool suppressed = this->mData.mMain.mPrevFlags.test(ACT_FLAG_FACE_AFTER) && !this->mData.mMain.mFlags.test(ACT_FLAG_NO_FACE_AFTER);
    if (suppressed) return;

    f32 saved = this->mInput->mMoveAngle;
    if (this->mInput->isMoveAngleAbsolute()) {
        // Head where the controller says; when it stops, ANIM_KEEP_HEADING ends a turn at once.
        if (!isInputStopped()) {
            this->mHeading = saved;
        } else if (this->mFlags.test(ANIM_KEEP_HEADING)) {
            this->mHeading = this->mRotY;
        }
    } else if (!isInputStopped()) {
        // Take the heading from the horizontal direction the camera looks in.
        CScnItemCamera* eye = this->mModel->mParent->findCamera(-1);
        CScnItemCamera* aim = this->mModel->mParent->findCamera(-1);
        ml::CVec3 dir = aim->mTarget - eye->mTransform.mPrevPos;
        dir.y = 0.0f;
        if (!dir.isZero()) {
            dir.normalizeSub();
            this->mHeading = ml::math::atan2Rad(dir.x, dir.z) - saved;
        }
    }

    if (this->mFlags.test(ANIM_KEEP_HEADING)) {
        this->mFlags.reset(ANIM_KEEP_HEADING);
    }
    // Wrap the heading into [-pi, pi].
    if (this->mHeading > ml::pi) this->mHeading -= ml::tau;
    if (this->mHeading < -ml::pi) this->mHeading += ml::tau;
    // The turn that is left.
    f32 d = wrapAnglePi(this->mHeading - this->getRotY());
    f32 m = (f32)__fabs((f64)(d * ml::rad2deg));
    if (m > 180.0f) m -= 180.0f;
    if (m <= 1.0f) {
        // Close enough: count the guard down.
        s16 g = this->mTurnGuard;
        if (g > 0) this->mTurnGuard = g - 1;
    } else {
        this->mTurnGuard = 3;
    }
    f32 speed = 0.0f;
    if (this->mInput->mMoveRate * this->mMaxSpeed >= 0.1f) {
        speed = this->mInput->mMoveRate * this->mMoveScale;
    }
    res.x = speed * ml::math::sin(this->mHeading) * (1000.0f * this->getFullSpeedKmh() / 3600.0f) *
            (this->getStepFrames() * CDeviceVI::getSecPerFrame());
    res.z = speed * ml::math::cos(this->mHeading) * (1000.0f * this->getFullSpeedKmh() / 3600.0f) *
            (this->getStepFrames() * CDeviceVI::getSecPerFrame());

    if (!this->mData.mMain.mFlags.test(ACT_FLAG_MAY_MOVE)) return;
    if (this->mFlags.test(ANIM_ON_GROUND)) {
        this->mInputMove = res;
    } else if (this->mData.isAirAction()) {
        // In the air: the input counts less and does not turn the actor.
        f32 amp = 0.45000002f * (speed * kmhToMps(this->mMoveKmh));
        this->mInputMove.x = amp * ml::math::sin(this->mHeading) * this->getAirMoveScale();
        this->mInputMove.z = amp * ml::math::cos(this->mHeading) * this->getAirMoveScale();
        nw4r::math::VEC3Scale(this->mInputMove, this->mInputMove, this->getStepFrames() * CDeviceVI::getSecPerFrame());
        this->mHeading = this->getRotY();
    } else {
        this->mInputMove = res;
    }
}


void CActParamAnim::updatePlaySpeed() {
    if (this->mData.mMain.mFlags.test(ACT_FLAG_MOVE_A)) {
        f32 v = this->mFramesMoveA + this->getStepFrames();
        this->mFramesNotMoveA = 0.0f;
        this->mFramesMoveA = v;
        this->mLastFramesMoveA = v;
    } else {
        f32 v = this->mFramesNotMoveA + this->getStepFrames();
        this->mFramesMoveA = 0.0f;
        this->mFramesNotMoveA = v;
        BOOL moving = v < 5.0f;
        if (!moving) {
            this->mLastFramesMoveA = 0.0f;
        }
    }
    if (isInputStopped()) {
        this->mIdleFrames = this->mIdleFrames + this->getStepFrames();
    } else {
        this->mIdleFrames = 0.0f;
    }
    if (this->mModel != nullptr) {
        if (this->mData.mMain.mFlags.test(ACT_FLAG_SPEED_FROM_MOVE)) {
            if (this->getStepFrames()) {
                f32 divisor;
                if (this->mFlags.test(ANIM_HOVER)) {
                    divisor = 1.0f;
                } else {
                    divisor = this->mModel->mScale.x;
                }
                f32 rate = this->mFrameStep;
                f32 kmh = this->mData.mAnimKmh;
                f32 scale = this->mPlaySpeed;
                f32 scale2 = this->mPlaySpeedScale;
                f32 step = rate * CDeviceVI::getSecPerFrame();
                f32 dist = kmhToMps(kmh);
                dist *= step;
                f32 value = scale2 * (scale * (this->mMoveLength / dist)) / divisor;
                if (this->mData.mMain.mFlags.test(ACT_FLAG_BACKWARDS)) {
                    this->mModel->setAnimSpeed(-value);
                } else {
                    this->mModel->setAnimSpeed(value);
                }
            } else {
                this->mModel->setAnimSpeed(0.0f);
            }
        } else if (this->mData.mMain.mFlags.test(ACT_FLAG_BACKWARDS)) {
            f32 scale = this->mPlaySpeed;
            f32 scale2 = this->mPlaySpeedScale;
            this->mModel->setAnimSpeed(-scale * scale2);
        } else {
            f32 scale2 = this->mPlaySpeedScale;
            f32 scale = this->mPlaySpeed;
            this->mModel->setAnimSpeed(scale * scale2);
        }
    }
}

void CActParamAnim::setMoveState(u32 value) {
    mMoveState = value;
}

void CActParamAnim::tickAnimFrame() {
    if (this->mFlags.test(ANIM_PAUSED)) return;
    if (this->mModel != nullptr) {
        // The frame loses its fraction here.
        f32 subFrame = (f32)(s32)this->mModel->getSubAnimFrame();
        f32 frame = (f32)(s32)this->mModel->getAnimFrame();
        this->mData.advanceFrames(frame, subFrame);
        f32 rate = this->mPlaySpeed;
        f32 t = this->mModel->mParent->getFrameDelta();
        this->mFrameStep = t * rate;
        this->mDamageFloorAttr = 0;
        if (this->mModel->mParent->getFrameDelta() > 0.0f && this->mStartFrames < 10) {
            this->mStartFrames++;
        }
    }
    updateInputMove();
    this->mData.saveLeaving();
    this->mData.updateTracks();
    this->mData.clearLeaving();
    updatePlaySpeed();
    stepAnimFrame();
    if (this->mFlags.test(ANIM_FALLEN_OFF) && !this->mData.mMain.mFlags.test(ACT_FLAG_AIR)) {
        this->mFlags.reset(ANIM_FALLEN_OFF);
    }
    this->mActionFrames++;
}

// Whether the anim has reached the last frame of the action (of the overlay with `isOverlay` set).
bool CActParamAnim::hasReachedEnd(u32 isOverlay) {
    if (isOverlay != 0) {
        bool result = true;
        if (!mModel->isSubAnimAtEnd()) {
            s32 v;
            if (isOverlay != 0)
                v = mData.mOverlay.mEndFrame;
            else
                v = mData.mMain.mEndFrame;
            float progress = mModel->getSubAnimFrame();
            if (!(progress >= (f32)v)) result = false;
        }
        return result;
    }
    bool result = true;
    if (!mModel->isAnimAtEnd()) {
        s32 v;
        if (isOverlay != 0)
            v = mData.mOverlay.mEndFrame;
        else
            v = mData.mMain.mEndFrame;
        float progress = mModel->getAnimFrame();
        if (!(progress >= (f32)v)) result = false;
    }
    return result;
}

int CActParamAnim::startNextAction(u32 action, u32 isOverlay) {
    int actionAnim;
    int recordAnim;
    // Goes on when the anim has ended or the action data asks for it.
    if (hasReachedEnd(isOverlay) ||
        mData.hasLooped(0)) {
        if (mData.mEndMoveState >= 0) {
            mMoveState = mData.mEndMoveState;
        }
        if (action < CActParamData::ACTION_COUNT) {
            if (!(mFlags.test(ANIM_NO_BATTLE_START) && action == cf::ACTION_BATTLE_START)) {
                if (mForceMain == 0) {
                    mForceMain = 1;
                }
                mFlags.reset(ANIM_NO_BLEND);
                u32 startedOverlay = mData.startAction(&actionAnim, action, mForceMain,
                                          mData.getActionId() == cf::ACTION_IDLE &&
                                              !mData.mMain.mFlags.test(ACT_FLAG_MOVE_B) &&
                                              !mData.mMain.mFlags.test(ACT_FLAG_MOVE_A));
                playActionAnim(actionAnim, startedOverlay, mData.mMain.mAnim, 0);
                mFlags.reset(ANIM_NO_BLEND);
            }
        } else {
            u32 startedOverlay = mData.startRecord(&recordAnim, reinterpret_cast<CActParamRec*>(action), 1, 0);
            playActionAnim(recordAnim, startedOverlay, mData.mMain.mAnim, mFlags.test(ANIM_NO_BLEND));
        }
        return 1;
    }
    return 0;
}

// The input moves the actor, the running action allows it (ACT_FLAG_MAY_MOVE) and no action is asked for.
int CActParamAnim::startIfMoving(u32 action) {
    if (!mData.mMain.mFlags.test(ACT_FLAG_MAY_MOVE)) return 0;
    if (!isInputStopped() && (mInput->mInputFlags & CActInput::INPUT_ACTION) == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The input does not move the actor and no action is asked for.
int CActParamAnim::startIfStopped(u32 action) {
    if (isInputStopped() && (mInput->mInputFlags & CActInput::INPUT_ACTION) == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfJump(u32 action) {
    int ok;
    if (mInput != nullptr) {
        ok = mInput->mInputFlags & CActInput::INPUT_JUMP;
    } else {
        ok = 0;
    }
    if (ok) {
        // Only from the ground, or while climbing.
        if (!((!mData.mMain.mFlags.test(ACT_FLAG_AIR) && mFlags.test(ANIM_ON_GROUND)) ||
            mMoveState == MOVE_STATE_CLIMB)) {
            return 0;
        }
        startActionOrRecord(action);
        mFlags.reset(ANIM_FALLEN_OFF);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfBattleEnd(u32 action) {
    if (mInput == nullptr) return 0;
    if ((mInput->mInputFlags & CActInput::INPUT_BATTLE_END) != 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The controller asks for an action.
int CActParamAnim::startIfAction(u32 action) {
    CActInput* input = mInput;
    if (input == nullptr) return 0;
    if ((input->mInputFlags & CActInput::INPUT_ACTION) != 0) {
        mStartBranch = input->mActBranch;
        startActionOrRecord(action);
        mStartBranch = -1;
        return 1;
    }
    return 0;
}

u32 CActParamAnim::getLatchedActionNo() {
    return this->mLatchedActionNo;
}

void CActParamAnim::clearLatchedAction() {
    this->mIsActionLatched = 0;
    this->field4BF = 0;
    this->mLatchedActionNo = 0;
}

inline s32 CActParamAnim::getRequestedActionNo() const {
    return mInput != nullptr ? mInput->mActionNo : mActionNo;
}

int CActParamAnim::startLatchedAction() {
    if (mActionFrames < 1) return 0;
    if (mIsActionLatched != 0 && getAttachedAnimTime() >= (f32)mData.getActionStartFrame()) {
        mData.clearActionWindow();
        startSlotAnim(cf::ACTION_ATTACK, !mData.hasOverlay());
        return 1;
    }
    if (mData.getActionStartFrame() < 0) return 0;
    if (mInput != nullptr && (mInput->mInputFlags & CActInput::INPUT_ACTION) == 0) return 0;
    if (getRequestedActionNo() < 7 || getRequestedActionNo() > 0x2F) return 0;
    if (mData.getActionLatchFrame() >= 0) {
        f32 time = getAttachedAnimTime();
        if ((f32)mData.getActionStartFrame() > time) {
            mIsActionLatched = 1;
            mLatchedActionNo = getRequestedActionNo();
        } else {
            mData.clearActionWindow();
            startSlotAnim(cf::ACTION_ATTACK, !mData.hasOverlay());
            return 1;
        }
    }
    return 0;
}

inline BOOL CActParamAnim::testInputFlag(u32 mask) const {
    CActInput* input = mInput;
    if (input == nullptr) return FALSE;
    return !isInputStopped() && (input->mInputFlags & mask) != 0;
}

// The next four start `action` when the input goes in the direction of their name, unless it asks for an
// action.
int CActParamAnim::startIfMoveForward(u32 action) {
    if (testInputFlag(CActInput::INPUT_FORWARD) && (mInput->mInputFlags & CActInput::INPUT_ACTION) == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfMoveLeft(u32 action) {
    if (testInputFlag(CActInput::INPUT_LEFT) && (mInput->mInputFlags & CActInput::INPUT_ACTION) == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfMoveRight(u32 action) {
    if (testInputFlag(CActInput::INPUT_RIGHT) && (mInput->mInputFlags & CActInput::INPUT_ACTION) == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfMoveBack(u32 action) {
    if (testInputFlag(CActInput::INPUT_BACK) && (mInput->mInputFlags & CActInput::INPUT_ACTION) == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// Moving slower than mRunSpeed.
int CActParamAnim::startIfNotRunning(u32 action) {
    if (!isRunning()) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfRunning(u32 action) {
    if (isRunning()) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// Runs, and did so less than 5 frames ago for more than 10 frames (ACT_FLAG_MOVE_A).
int CActParamAnim::startIfRunResumed(u32 action) {
    int blendLow = mFramesNotMoveA < 5.0f;
    if (blendLow) {
        int blendHigh = mLastFramesMoveA > 10.0f;
        if (blendHigh) {
            if (isRunning()) {
                startActionOrRecord(action);
                return 1;
            }
        }
    }
    return 0;
}

int CActParamAnim::restartMoveAnim(f32 from, f32 to) {
    if (from > mModel->getAnimFrame()) return 0;
    if ((f32)((mFlags.test(ANIM_ON_GROUND)) ? 0 : 0x7FFFFFFF) < to - from && mFlags.test(ANIM_SPEED_HELD)) {
        if (mData.mMain.mFlags.test(ACT_FLAG_BACKWARDS))
            mModel->setAnimSpeed(-mHeldPlaySpeed);
        else
            mModel->setAnimSpeed(mHeldPlaySpeed);
        mFlags.reset(ANIM_SPEED_HELD);
    }
    if (mFlags.test(ANIM_ON_GROUND)) {
        if (ml::math::sqrt(mInputMove.x * mInputMove.x + mInputMove.z * mInputMove.z) > 0.4f)
            startActionOrRecord(mData.mMain.mNextAction);
    }
    return 0;
}

// Ground steeper than this lets the actor fall (startFallAnim).
float sSteepGroundCos = ScnColi_slopeCos45;

// Starts `action` when the actor falls: it is off the ground and either well above the floor or already fast.
// Carries the speed of the run over into the fall.
int CActParamAnim::startFallAnim(u32 action) {
    if (mFlags.test(ANIM_NO_GRAVITY)) return 0;
    if (!mFlags.test(ANIM_ON_GROUND) && mStartFrames > 2) {
        // More than 1.2 above the floor, or falling fast from more than 0.5 below the height it left the ground at.
        f32 gap = mFallStartY - getAnimPos().y;
        f32 floorY = mFloorY;
        bool isHigh = mPos.y - floorY >= 1.2f;
        bool fallsFast = isFalling() && (gap <= 0.0f || gap >= 0.5f);
        if (isHigh || fallsFast) {
            startActionOrRecord(action);

            // Speed ahead: that of the run, less the longer the actor had been on the ground, plus the drift.
            ml::CVec3 v;
            v.set(ml::CVec3::zero);
            f32 vy = 0.002f;
            if (mVelocity.y < -0.01f) {
                vy = mVelocity.y;
            }
            if (mFramesBeforeJump < 10.0f) {
                f32 kmh = mMoveKmh;
                v.z = (10.0f - mFramesBeforeJump) * (1000.0f * kmh / 3600.0f) / 10.0f;
            }
            ml::CMat33 m;
            f32 heading = mRotY;
            m.setRotY(heading);
            ml::CVec3 r = m * v;
            addMove(r);
            mVelocity.y = vy;
            mVelocity += mDrift;
            f32 len = mVelocity.getLengthXZ();
            f32 minLen = 0.45000002f * kmhToMps(mMoveKmh);
            if (len < minLen) {
                len = minLen;
            }
            mAirStepMax = len * framesToSeconds(getStepFrames());
            mLimitAirStep = !(len > 1.1f * kmhToMps(mMoveKmh));
            mDrift = ml::CVec3::zero;
            mFlags.set(ANIM_FALLEN_OFF);
            return 1;
        }
    }
    return 0;
}

int CActParamAnim::startIfMoveState(u32 action, s32 val) {
    if (mMoveState == val) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfSubIndex(u32 action, s32 val) {
    if (mSubIndex == val) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startIfActBranch(u32 action, s32 val) {
    if (mActBranch < 0 && mStartBranch < 0) return 0;
    if (mActBranch == val || mStartBranch == val) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The attack that was dodged last has this variant: 0 to 2 by its blow, 0 or 1 at random for an arts.
int CActParamAnim::startIfDodgeVariant(u32 action, u32 variant) {
    if (mInput == nullptr) {
        if ((s32)mDodgeVariant == (s32)variant) {
            startActionOrRecord(action);
            return 1;
        }
        return 0;
    }
    if ((s32)variant == (s32)mInput->mDodgeVariant) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// Starts `action` and pushes the actor along mKnockBackRotY.
int CActParamAnim::startKnockBack(u32 action) {
    mFriction = 1.0f;
    startActionOrRecord(action);
    ml::CVec3 v;
    v.x = ml::CVec3::zero.x;
    v.y = ml::CVec3::zero.y;
    v.z = mKnockBackSpeed;
    ml::CMat33 m;
    m.setRotY(mKnockBackRotY);
    mVelocity = m * v;
    return 1;
}

// Starts `action` and throws the actor up and along mBlowRotY.
int CActParamAnim::startBlowAway(u32 action) {
    mFriction = 1.0f;
    startActionOrRecord(action);
    ml::CVec3 v = ml::CVec3::zero;
    v.y = mBlowSpeedUp;
    v.z = mBlowSpeed;
    ml::CMat33 m;
    m.setRotY(mBlowRotY);
    mVelocity = m * v;
    return 1;
}

// On the ground, more than 10 frames into the action.
int CActParamAnim::startIfLanded(u32 action) {
    if (mFlags.test(ANIM_ON_GROUND)) {
        if (getAttachedAnimTime() > 10.0f) {
            startActionOrRecord(action);
            return 1;
        }
    }
    return 0;
}

int CActParamAnim::startJump(u32 action) {
    mFriction = 10.0f;
    startActionOrRecord(action);
    if (!mFlags.test(ANIM_KNOCKED_AWAY)) {
        setJumpVelocity();
    }
    return 1;
}

// Velocity of a jump: up by the wanted height (or by the length of the anim), ahead by the speed of the run. A run
// uphill jumps lower. Also sets the longest step a frame of the jump may take.

void CActParamAnim::setJumpVelocity() {
    f32 rate = mJumpHeight;
    ml::CVec3 jumpVelocity;
    jumpVelocity.set(ml::CVec3::zero);
    ml::CMat33 m;
    m.setRotY(mHeading);

    if (mFlags.test(ANIM_JUMP_ALONG_SLOPE)) {
        if (updateSlopeRot(&mFloorNormal) != 0) {
            if (isRunning()) {
                f32 dot = nw4r::math::VEC3Dot(mDownhillDir, m * ml::CVec3::unitZ);
                if (dot < 0.0f) {
                    f32 t = 1.0f -
                            (30.0f - mSlopeAngle) /
                                45.0f;
                    if (t < 0.0f) {
                        t = 0.0f;
                    } else if (t > 1.0f) {
                        t = 1.0f;
                    }
                    rate = mJumpHeight +
                          0.30000001192092896f * (mJumpHeight * (dot * t));
                }
            }
        }
    }

    if (mFlags.test(ANIM_JUMP_BY_HEIGHT)) {
        f32 gravity = mGravity;
        f32 sq = rate * (2.0f * gravity);
        jumpVelocity.y = ml::math::sqrt(sq);
    } else {
        f32 gravity = mGravity;
        jumpVelocity.y = CDeviceVI::getSecPerFrame() * (gravity * getAttachedAnimLength()) / 2.0f;
    }

    if (mFramesBeforeJump < 10.0f) {
        if (mFlags.test(ANIM_ON_GROUND)) {
            if (isRunning()) {
                jumpVelocity.z = kmhToMps(mMoveKmh);
            } else {
                f32 left = 10.0f - mFramesBeforeJump;
                jumpVelocity.z = left * kmhToMps(mMoveKmh) / 10.0f;
            }
            jumpVelocity.z *= getMoveSpeedScale();
        }
    }

    mVelocity = m * jumpVelocity;
    mVelocity += mDrift;
    mDrift = ml::CVec3::zero;
    f32 minLen;
    f32 len = mVelocity.getLengthXZ();
    minLen = 0.45000002f * kmhToMps(mMoveKmh);
    if (len < minLen) {
        len = minLen;
    }
    mAirStepMax = len * framesToSeconds(getStepFrames());
    mLimitAirStep = !(len > 1.1f * kmhToMps(mMoveKmh));
}

// Dead-stripped from retail. Evidence: retail emits CVec3's static dot right
// after setJumpVelocity, which itself matches only with nw4r's dot, so another
// function here used it. What it measured is a guess.
// name-guess
f32 CActParamAnim::getDownhillDot(const ml::CVec3& dir) {
    return ml::CVec3::dot(mDownhillDir, dir);
}

// Vertical speed of a hovering actor: random steps towards mHoverY. ANIM_HOVER_GENTLY is the gentle version, limited to
// 4 far from that height and damped above 1 near it; the other takes steps 16 times as large, limited to 16.
void CActParamAnim::updateHover() {
    f32 diff = mHoverY - mPos.y;
    f32 step = 0.002f * ml::math::mtRand(40);
    if (mFlags.test(ANIM_HOVER_GENTLY)) {
        if (diff < 0.0f) {
            if (mVelocity.y <= 0.0f) {
                step = -step;
            } else if (diff < -0.25f) {
                step = -step;
            } else {
                step = step;
            }
        } else {
            if (mVelocity.y >= 0.0f) {
                step = step;
            } else if (diff > 0.25f) {
                step = step;
            } else {
                step = -step;
            }
        }
        mVelocity.y += step;
        if (diff >= 3.0f || diff <= -3.0f) {
            if (mVelocity.y > 4.0f) {
                mVelocity.y = 4.0f;
            } else if (mVelocity.y < -4.0f) {
                mVelocity.y = -4.0f;
            }
        } else {
            if (mVelocity.y > 1.2f) {
                mVelocity.y *= 0.9f;
            } else if (mVelocity.y > 1.0f) {
                mVelocity.y = 1.0f;
            }
            if (mVelocity.y < -1.2f) {
                mVelocity.y *= 0.9f;
            } else if (mVelocity.y < -1.0f) {
                mVelocity.y = -1.0f;
            }
        }
    } else {
        if (diff < 0.0f) {
            step = 16.0f * -step;
        } else {
            step = 16.0f * step;
        }
        mVelocity.y += step;
        if (diff <= 0.1f && diff >= -0.1f) {
            mVelocity.y = 0.0f;
        } else if (diff <= 2.0f && diff >= -2.0f) {
            if (mVelocity.y >= 2.0f || mVelocity.y <= -2.0f) {
                mVelocity.y *= 0.95f;
            }
        }
        if (mVelocity.y > 16.0f) {
            mVelocity.y = 16.0f;
        } else if (mVelocity.y < -16.0f) {
            mVelocity.y = -16.0f;
        }
    }
}

int CActParamAnim::startIfOnGround(u32 action) {
    if (mFlags.test(ANIM_ON_GROUND)) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// Action number `val` is asked for: the latched number first, then that of the controller, or mActionNo without one.
int CActParamAnim::startIfActionNo(u32 action, s32 val) {
    if (mLatchedActionNo != 0) {
        if ((s32)mLatchedActionNo == val) {
            mStartedActionNo = val;
            startActionOrRecord(action);
            return 1;
        }
        return 0;
    }
    if (mInput == nullptr) {
        if ((s32)mActionNo == val) {
            startActionOrRecord(action);
            return 1;
        }
        return 0;
    }
    if (val == (s32)mInput->mActionNo) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startByChance(u32 action, int rngArg) {
    if (ml::math::mtRand(rngArg) == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The heading is 20 to 90 degrees to the right.
int CActParamAnim::startIfTurnRight(u32 action) {
    f32 rotY = mRotY;
    f32 value = mHeading - rotY;
    while (ml::pi <= value) value -= ml::tau;
    while (value < -ml::pi) value += ml::tau;
    f32 scaled = value * ml::rad2deg;
    if (scaled <= -20.0f && scaled > -90.0f) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The heading is at least 90 degrees to the right.
int CActParamAnim::startIfTurnFarRight(u32 action) {
    f32 rotY = mRotY;
    f32 value = mHeading - rotY;
    while (ml::pi <= value) value -= ml::tau;
    while (value < -ml::pi) value += ml::tau;
    if (value * ml::rad2deg <= -90.0f) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The heading is 20 to 90 degrees to the left.
int CActParamAnim::startIfTurnLeft(u32 action) {
    f32 rotY = mRotY;
    f32 value = mHeading - rotY;
    while (ml::pi <= value) value -= ml::tau;
    while (value < -ml::pi) value += ml::tau;
    f32 scaled = value * ml::rad2deg;
    if (scaled >= 20.0f && scaled < 90.0f) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The heading is at least 90 degrees to the left.
int CActParamAnim::startIfTurnFarLeft(u32 action) {
    f32 rotY = mRotY;
    f32 value = mHeading - rotY;
    while (ml::pi <= value) value -= ml::tau;
    while (value < -ml::pi) value += ml::tau;
    if (value * ml::rad2deg >= 90.0f) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

int CActParamAnim::startAlways(u32 action) {
    startActionOrRecord(action);
    return 1;
}

int CActParamAnim::startAfterEndUpdates(u32 action, u16) {
    startActionOrRecord(action);
    return 1;
}

int CActParamAnim::startAfterUpdates(u32 action, u16) {
    startActionOrRecord(action);
    return 1;
}

int CActParamAnim::startIfTurning(u32 action) {
    if (mTurnGuard != 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

// The turn has been finished for some frames.
int CActParamAnim::startIfNotTurning(u32 action) {
    if (mTurnGuard == 0) {
        startActionOrRecord(action);
        return 1;
    }
    return 0;
}

void CActParamAnim::clearVelocityY() {
    this->mVelocity.y = 0.0f;
}

void CActParamAnim::setOnGround(u32 isOnGround) {
    if (isOnGround != 0) {
        mFlags.set(ANIM_ON_GROUND);
        return;
    }
    mFlags.reset(ANIM_ON_GROUND);
}

bool CActParamAnim::isWalking() {
    if (mInput == nullptr) return false;
    f32 scale = mMoveScale;
    if (0.0f == scale) return false;
    f32 kmh = mInput->mMoveRate * mMaxSpeed;
    bool result = false;
    if (kmh <= mRunSpeed && kmh >= 0.1f) {
        result = true;
    }
    return result;
}

bool CActParamAnim::isRunning() {
    if (mInput == nullptr) return false;
    f32 scale = mMoveScale;
    if (0.0f == scale) return false;
    f32 kmh = mInput->mMoveRate * mMaxSpeed;
    return kmh > mRunSpeed;
}

void CActParamAnim::setPcCollision() {
    this->mCollisionMask = SCN_COLI_SKIP_PC | SCN_COLI_WATER;
    this->mFlags.set(ANIM_FINE_STEPS);
}

void CActParamAnim::setPcCollisionRaised() {
    this->mCollisionMask = SCN_COLI_SKIP_PC | SCN_COLI_WATER;
    this->mCollisionOffset = 0.3f;
    this->mFlags.set(ANIM_FINE_STEPS);
}

void CActParamAnim::setNpcCollision() {
    this->mCollisionMask = SCN_COLI_SKIP_NPC | SCN_COLI_WATER;
    this->mCollisionOffset = 0.3f;
}

void CActParamAnim::setEneCollision() {
    this->mCollisionMask = SCN_COLI_SKIP_ENE | SCN_COLI_WATER;
    this->mCollisionOffset = 0.3f;
}

bool CActParamAnim::isStandingStill() {
    if (mInput == nullptr) return true;
    f32 scale = mMoveScale;
    if (0.0f == scale) return true;
    f32 kmh = mInput->mMoveRate * mMaxSpeed;
    return kmh < 0.1f;
}

void CActParamAnim::beginMove() {
    mPrevPos = mPos;
    if (mFlags.test(ANIM_ON_GROUND)) {
        mFlags.set(ANIM_WAS_ON_GROUND);
    } else {
        mFlags.reset(ANIM_WAS_ON_GROUND);
    }
    if (mFlags.test(ANIM_NO_GRAVITY)) {
        return;
    }
    if (mVelocity.y > 0.0f) {
        mFlags.reset(ANIM_ON_GROUND);
    }
}

void CActParamAnim::endMove() {
    mFlags.reset(ANIM_TELEPORTED);
    if (!mFlags.test(ANIM_ON_GROUND))
        return;
    mLimitAirStep = false;
    mFlags.reset(ANIM_NO_FALL_DAMAGE);
}

// Turns the actor towards its heading by at most mTurnStep a frame and hands the rotation to the model. Leans with
// the ground (ANIM_LEAN), or only along the heading (ANIM_LEAN_ALONG_HEADING), and straightens up again afterwards.
void CActParamAnim::updateRotation() {
    if (getActData()->isAirAction()) return;

    if (!getActData()->isTurnBlocked()) {
        // Angle step limit for this frame.
        f32 step = getTurnStep() * getStepFrames();
        f32 angle = getRotY(); // set in all the branches, never read
        if (getInput() != nullptr) {
            if (getInput()->isTurnAllowed() || mFlags.test(ANIM_TURN_TO_HEADING)) {
                // Turn towards the heading.
                f32 diff = wrapAnglePi(mHeading - getRotY());
                if (diff > step) {
                    mRotY = wrapAnglePi(getRotY() + step);
                } else if (diff < -step) {
                    mRotY = wrapAnglePi(getRotY() - step);
                } else {
                    mRotY = wrapAnglePi(mHeading);
                    mFlags.reset(ANIM_TURN_TO_HEADING);
                }
                angle = getRotY();
            } else if (!isStandingStill()) {
                // Turn towards the angle the controller wants to face.
                f32 diff = wrapAnglePi(getInput()->getFaceAngle() - getRotY());
                if (diff > step) {
                    mRotY = wrapAnglePi(getRotY() + step);
                } else if (diff < -step) {
                    mRotY = wrapAnglePi(getRotY() - step);
                } else {
                    mRotY = wrapAnglePi(getInput()->getFaceAngle());
                    mFlags.reset(ANIM_TURN_TO_HEADING);
                }
                mHeading = getRotY();
            }
        } else {
            f32 diff = wrapAnglePi(mHeading - getRotY());
            if (diff > step) {
                mRotY = wrapAnglePi(getRotY() + step);
            } else if (diff < -step) {
                mRotY = wrapAnglePi(getRotY() - step);
            } else {
                mRotY = wrapAnglePi(mHeading);
                mFlags.reset(ANIM_TURN_TO_HEADING);
            }
            angle = getRotY();
        }
    }

    f32 angle = getRotY();
    if (mFlags.test(ANIM_LEAN) || mData.isLeanAllowed()) {
        // Lean with the ground, at most 45 degrees.
        if (isOnGround()) {
            ml::CVec3 normal(mFloorNormal);
            if (mFloorNormal.y < ScnColi_slopeCos45) {
                f32 length = ml::math::sqrt(mFloorNormal.x * mFloorNormal.x + mFloorNormal.z * mFloorNormal.z);
                if (length) {
                    f32 inv = 1.0f / length;
                    normal.y = ScnColi_slopeCos45;
                    f32 side = ml::math::sqrt(1.0f - ScnColi_slopeCos45 * ScnColi_slopeCos45);
                    normal.x = side * (mFloorNormal.x * inv);
                    normal.z = side * (mFloorNormal.z * inv);
                }
            }
            if (mData.takeLeanNow()) {
                mUp = normal;
            } else {
                mUp += (mFloorNormal - mUp) * 0.1f;
            }
        } else {
            mUp += (ml::CVec3(0.0f, 1.0f, 0.0f) - mUp) * 0.1f;
        }
        if (mUp.x || mUp.y || mUp.z) {
            mUp.normalizeSub();
        } else {
            mUp = ml::CVec3::unitY;
        }
        ml::CVec3 up(ml::CVec3::unitY);
        ml::CQuat rot;
        ml::CQuat turn;
        rot.setFromTo(ml::CVec3::unitY, mUp);
        turn.setAxisAngle(ml::CVec3::unitY, angle);
        rot *= turn;
        if (mModel != nullptr) {
            mModel->getTransform()->setRotQuat(rot);
        }
        mStraightenFrames = 15;
    } else if (mFlags.test(ANIM_LEAN_ALONG_HEADING)) {
        // Lean only along the heading.
        if (isOnGround()) {
            ml::CVec3 normal(mFloorNormal);
            if (mFloorNormal.y < ScnColi_slopeCos45) {
                f32 length = ml::math::sqrt(mFloorNormal.x * mFloorNormal.x + mFloorNormal.z * mFloorNormal.z);
                if (length) {
                    f32 inv = 1.0f / length;
                    normal.y = ScnColi_slopeCos45;
                    f32 side = ml::math::sqrt(1.0f - ScnColi_slopeCos45 * ScnColi_slopeCos45);
                    normal.x = side * (mFloorNormal.x * inv);
                    normal.z = side * (mFloorNormal.z * inv);
                }
            }
            f32 height = normal.y;
            if (!height) height = 1.0f;
            ml::CVec3 ahead(ml::math::sin(angle), 0.0f, ml::math::cos(angle));
            ahead.y -= ml::CVec3::dot(normal, ahead) / height;
            ahead.normalizeSub();
            f32 sideAngle = ml::halfpi + ml::math::atan2Rad(ahead.x, ahead.z);
            ml::CVec3 side(ml::math::sin(sideAngle), 0.0f, ml::math::cos(sideAngle));
            ml::CVec3 up;
            ahead.cross(up, side);
            mUp += (up - mUp) * 0.1f;
        } else {
            mUp += (ml::CVec3(0.0f, 1.0f, 0.0f) - mUp) * 0.1f;
        }
        if (mUp.x || mUp.y || mUp.z) {
            mUp.normalizeSub();
        } else {
            mUp = ml::CVec3::unitY;
        }
        ml::CQuat rot;
        ml::CQuat turn;
        rot.setFromTo(ml::CVec3::unitY, mUp);
        turn.setAxisAngle(ml::CVec3::unitY, angle);
        rot *= turn;
        if (mModel != nullptr) {
            mModel->getTransform()->setRotQuat(rot);
        }
    } else if (mStraightenFrames > 0) {
        // Straighten up again for a few frames.
        mUp += (ml::CVec3::unitY - mUp) * 0.2f;
        if (mUp.x || mUp.y || mUp.z) {
            mUp.normalizeSub();
        } else {
            mUp = ml::CVec3::unitY;
        }
        ml::CVec3 up(ml::CVec3::unitY);
        ml::CQuat rot;
        ml::CQuat turn;
        rot.setFromTo(ml::CVec3::unitY, mUp);
        turn.setAxisAngle(ml::CVec3::unitY, angle);
        rot *= turn;
        if (mModel != nullptr) {
            mModel->getTransform()->setRotQuat(rot);
        }
        mStraightenFrames--;
    } else if (mModel != nullptr && !getActData()->isTurnBlocked()) {
        mModel->getTransform()->setRot(ml::CVec3(0.0f, angle, 0.0f));
    }

    if (!getActData()->isTurnBlocked() && mTurnFrames > 0.0f) {
        mTurnFrames -= mModel->getAnimSpeed();
        if (mTurnFrames <= 0.0f) {
            mTurnStep = mDefaultTurnStep;
            mTurnFrames = 0.0f;
        }
    }
}

// Slows the horizontal velocity by mFriction times gravity, down to a stop.
void CActParamAnim::applyFriction() {
    f32 speed = getStepFrames();
    f32 decel = mGravity;
    f32 step = mFriction * decel * (speed * CDeviceVI::getSecPerFrame());
    ml::CVec3 h(mVelocity.x, 0.0f, mVelocity.z);
    if (PSVECMag(h) > step) {
        h.normalizeSub();
        nw4r::math::VEC3Scale(h, h, -step);
        nw4r::math::VEC3Add(mVelocity, mVelocity, h);
    } else if (PSVECMag(h) < step) {
        mVelocity.x = 0.0f;
        mVelocity.z = 0.0f;
    }
}

void CActParamAnim::scaleVelocityY(f32 scale) {
    mVelocity.y *= scale;
}

// Move of a frame: gravity and friction, then the step (velocity, input, drift, the movement of the anim), limited in
// length, then the collision with the ground, or a free fall without a map.
void CActParamAnim::stepAnimFrame() {
    mPrevPos = mPos;
    mFlags.set(ANIM_WAS_ON_GROUND, mFlags.bit(1));
    if (!mFlags.test(ANIM_NO_GRAVITY) && mVelocity.y > 0.0f) {
        mFlags.reset(ANIM_ON_GROUND);
    }

    if (!mFlags.test(ANIM_PLACED_BY_OWNER)) {
        ml::CVec3 pos;
        pos.set(mPos);
        if (mFlags.test(ANIM_HOVER)) {
            updateHover();
            applyFriction();
        } else {
            if (mFlags.test(ANIM_NO_GRAVITY)) {
                mVelocity.y = 0.0f;
            } else {
                f32 speed = mFrameStep;
                f32 gravity = -mGravity;
                mVelocity.y += gravity * (speed * CDeviceVI::getSecPerFrame());
            }
            if (mFlags.test(ANIM_ON_GROUND)) {
                applyFriction();
            }
            if (mVelocity.y > 120.0f) {
                mVelocity.y = 120.0f;
            } else if (mVelocity.y < -120.0f) {
                mVelocity.y = -120.0f;
            }
        }

        f32 speed = mFrameStep;
        f32 dt = speed * CDeviceVI::getSecPerFrame();
        ml::CVec3 delta = mVelocity * dt;
        nw4r::math::VEC3Add(delta, delta, mInputMove);

        u32 inAir = (mData.mMain.mFlags.mFlags >> 5) & 1; // ACT_FLAG_AIR
        if (mFlags.test(ANIM_KNOCKED_AWAY)) {
            mKnockAwayFrames--;
            if ((s8)mKnockAwayFrames <= 0) {
                mFlags.reset(ANIM_KNOCKED_AWAY);
            } else {
                inAir = 1;
            }
        }
        if (inAir && mFlags.test(ANIM_MET_WALL) && (delta.x || delta.z)) {
            // No step towards the wall that was met in the air.
            ml::CVec3 dir(delta.x, 0.0f, delta.z);
            dir.normalizeSub();
            if (ml::CVec3::dot(mWallDir, dir) >= 0.0f) {
                delta.z = 0.0f;
                delta.x = 0.0f;
            }
        }

        if (mFlags.test(ANIM_SLIPPERY)) {
            delta += mDrift * dt;
            mMoveLength = ml::math::sqrt(delta.x * delta.x + delta.z * delta.z);
            // 50 km/h cap.
            if (mMoveLength > 13.888889f * dt) mMoveLength = 13.888889f * dt;
        } else {
            f32 len = ml::math::sqrt(delta.x * delta.x + delta.z * delta.z);
            mMoveLength = len;
            if (!mFlags.test(ANIM_NO_FALL_DAMAGE) && mData.mMain.mFlags.test(ACT_FLAG_AIR) && mLimitAirStep &&
                mMoveLength > mAirStepMax) {
                // No faster than the actor was when it left the ground.
                delta.x *= mAirStepMax / mMoveLength;
                delta.z *= mAirStepMax / mMoveLength;
                mMoveLength = mAirStepMax;
            }
            delta += mDrift * dt;
        }

        if (mModel != nullptr) {
            nw4r::math::VEC3Add(delta, delta,
                                mModel->mDeltaTrans);
        }
        if (mFlags.test(ANIM_WAS_SLIPPERY)) {
            nw4r::math::VEC3Sub(delta, delta, mInputMove);
        }

        if (getScnHandle()->hasTriTree()) {
            if (mFlags.test(ANIM_JUMP_ALONG_SLOPE)) {
                bendMoveToSlope(&delta);
            }
            if (moveOnGround(&pos, &delta) != 0) {
                mVelocity.y = 0.0f;
                mFlags.set(ANIM_ON_GROUND);
            } else {
                if (!mFlags.test(ANIM_NO_GRAVITY)) {
                    mFlags.reset(ANIM_ON_GROUND);
                }
                mFallSpeed = mVelocity.y;
            }
        } else {
            mFlags.set(ANIM_ON_GROUND);
            mVelocity.y = 0.0f;
            pos.x += delta.x;
            pos.z += delta.z;
        }

        if (mModel != nullptr && !mFlags.test(ANIM_PLACED_BY_OWNER)) {
            mPos = pos;
            mModel->getTransform()->mPos = pos;
        }
    }

    if (!mFlags.test(ANIM_NO_TURN)) {
        updateRotation();
    }
    mFlags.reset(ANIM_TELEPORTED);
    if (mFlags.test(ANIM_ON_GROUND)) {
        mLimitAirStep = false;
        mFlags.reset(ANIM_NO_FALL_DAMAGE);
    }
}

int CActParamAnim::moveOnGround(ml::CVec3* pos, ml::CVec3* move) {
    return ScnColi_MoveOnGround(pos, move, this->mCollisionMask, 0, 0, 0,
                  0.7f, 1.4f, -0.1f,
                  0.7071f, 0.0f);
}

// Bends a jump step towards the slope below: by nothing at 10/9 a second up to fully at the speed of the run, less the
// more the step goes across the slope. The length stays that of the rotated step.
void CActParamAnim::bendMoveToSlope(ml::CVec3* v) {
    if (!this->mData.mMain.mFlags.test(ACT_FLAG_AIR)) return;
    if (!v->x && !v->y && !v->z) return;
    this->updateSlopeRot(nullptr);
    f32 len = v->getLengthXZ();
    f32 speed = getStepFrames();
    f32 minLen = 1.1111112f * (speed * CDeviceVI::getSecPerFrame());
    if (len < minLen) return;
    speed = getStepFrames();
    f32 kmh = getMoveKmh();
    f32 maxLen = 1000.0f * kmh / 3600.0f * (speed * CDeviceVI::getSecPerFrame());
    f32 t;
    if (len < minLen) {
        t = 0.0f;
    } else if (len >= minLen && len <= maxLen) {
        t = 1.0f - (maxLen - len) / (maxLen - minLen);
    } else {
        t = 1.0f;
    }
    ml::CVec3 dir;
    dir.set(*v);
    dir.y = 0.0f;
    dir.normalizeSub();
    f32 dot = nw4r::math::VEC3Dot(this->mDownhillDir, dir);
    t *= (f32)__fabs(dot);
    ml::CVec3 rot;
    ml::CVec3 src;
    src.set(*v);
    Mtx m;
    PSMTXQuat(m, this->mSlopeRot);
    PSMTXMultVec(m, src, rot);
    f32 s = 1.0f - t;
    v->x = v->x * s + rot.x * t;
    v->y = v->y * s + rot.y * t;
    v->z = v->z * s + rot.z * t;
    v->normalizeSub();
    nw4r::math::VEC3Scale(*v, *v, PSVECMag(rot));
}

// Sets mSlopeRot so that Y points along a direction: the given one, or else the normal of the
// ground below the position (then the rotation only moves part of the way). Also sets mDownhillDir.
// Returns 0 without turning when the angle is more than 45 degrees, or less than half a degree for a
// given direction.
int CActParamAnim::updateSlopeRot(const ml::CVec3* normal) {
    const ml::CVec3* dir = normal;
    ml::CVec3 hitPos;
    ml::CVec3 hitNormal;
    ml::CVec3 side;
    ml::CQuat target;
    if (normal == nullptr) {
        ml::CVec3 start = mPos + ml::CVec3(0.0f, 0.3f, 0.0f);
        if (!ScnColi_QueryVertical(&start, -2.0f, 0.0f, mCollisionMask, 0, 0)) {
            dir = &ml::CVec3::unitY;
        } else {
            ScnColi_CopyHitPos(&hitPos, 0);
            ScnColi_CopyHitNormal(&hitNormal, 0);
            dir = &hitNormal;
        }
    } else {
        mSlopeRot.setIdentity();
    }

    f32 cosAngle = nw4r::math::VEC3Dot(ml::CVec3::unitY, *dir);
    if (cosAngle < -1.0f) {
        cosAngle = -1.0f;
    } else if (cosAngle > 1.0f) {
        cosAngle = 1.0f;
    }
    f32 angle = nw4r::math::AcosRad(cosAngle);
    angle = ml::math::abs(angle * ml::rad2deg);
    if (angle > 45.0f) return 0;
    if (normal != nullptr && angle < 0.5f) return 0;

    mSlopeAngle = angle;
    PSVECCrossProduct(ml::CVec3::unitY, *dir, side);
    PSVECCrossProduct(side, ml::CVec3::unitY, mDownhillDir);
    mDownhillDir.normalizeSub();

    if (normal != nullptr) {
        mSlopeRot.setFromTo(ml::CVec3::unitY, *dir);
    } else {
        target.setFromTo(ml::CVec3::unitY, *dir);
        mSlopeRot = mSlopeRot.slerpTo(target, 0.3f);
    }
    return 1;
}

f32 getAnimMinSpeed() {
    return 0.1f;
}

u32 CActParamAnim::getStartedActionNo() const {
    if (mStartedActionNo != 0)
        return mStartedActionNo;
    if (mInput != nullptr)
        return mInput->mActionNo;
    return mActionNo;
}

u8 sIsVisionForbidden;
void CActParamAnim::allowVision() { sIsVisionForbidden = 0; }

int CActParamAnim::isVisionForbidden() { return sIsVisionForbidden; }

void CActParamAnim::forbidVision() { sIsVisionForbidden = 1; }

bool CActParamAnim::startNever() { return false; }

bool CActParamAnim::startIfWeaponDrawn(u32 type) { return false; }

bool CActParamAnim::startIfHpLow(u32 type) { return false; }

bool CActParamAnim::startIfFalling(u32 type) { return false; }

bool CActParamAnim::startWallGrab(u32 type) { return false; }

bool CActParamAnim::startClimbOff(u32 type, u32 state) { return false; }

bool CActParamAnim::startClimbMove(u32 type, u32 state) { return false; }

bool CActParamAnim::startClimbOn(u32 type, u32 state) { return false; }

bool CActParamAnim::startIfShallowWater(u32 type) { return false; }

bool CActParamAnim::startIfDeepWater(u32 type) { return false; }
