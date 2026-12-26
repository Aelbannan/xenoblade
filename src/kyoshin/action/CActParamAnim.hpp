#pragma once

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "monolib/scn/CScnColiHandle.hpp"
#include <types.h>
#include "monolib/util/CFlag.hpp"

#include "libs/monolib/src/scn/CScnChrAnm.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/action/CActParamData.hpp"

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/CtrlMoveBase.hpp"

class CActParamAnim;
class CActInput; // input/controller object driving the anim (mInput)
struct ActParamStream;  // mca stream node (CActParamData.hpp)
class CScnItemAnim;
class CScnItemModel;






// name-guess: play time covered by a number of frames.
inline f32 framesToSeconds(f32 frames) { return frames * CDeviceVI::getSecPerFrame(); }

// addStream: C++ helper (kyoshin/action/CActParamData.hpp).

// The interface that receives a shift of the position. The name is retail's (RTTI); its members are not known, only the
// destructor is assumed.
class __declspec(novtable) IActParamShift {
public:
    virtual ~IActParamShift() {}
};

extern float sSteepGroundCos; // name-guess

class CActParamAnim : public IActParamShift {
public:
    // name-guess: bits of mFlags, named after their use.
    enum AnimFlag {
        ANIM_SPEED_HELD = 0x1,
        ANIM_ON_GROUND = 0x2,
        ANIM_WAS_ON_GROUND = 0x4, // on the ground in the last frame
        ANIM_JUMP_BY_HEIGHT = 0x8, // jumps by mJumpHeight, not by the length of the anim
        ANIM_TELEPORTED = 0x10,
        ANIM_NO_TURN = 0x20,
        ANIM_NO_GRAVITY = 0x40,
        ANIM_NO_FALL_DAMAGE = 0x80,
        ANIM_PLACED_BY_OWNER = 0x100, // the owner sets the position
        ANIM_NO_BLEND = 0x200,
        ANIM_KEEP_HEADING = 0x400, // once
        ANIM_PAUSED = 0x800,
        ANIM_MET_WALL = 0x1000, // in the air
        ANIM_LEAN = 0x2000, // with the ground
        ANIM_LEAN_ALONG_HEADING = 0x4000,
        ANIM_HOVER = 0x10000, // at mHoverY
        ANIM_HOVER_GENTLY = 0x20000,
        ANIM_NO_BATTLE_START = 0x40000, // never starts ACTION_BATTLE_START
        ANIM_FALLEN_OFF = 0x80000,
        ANIM_SLIPPERY = 0x100000,
        ANIM_WAS_SLIPPERY = 0x200000, // and was in the last frame
        ANIM_JUMP_ALONG_SLOPE = 0x400000,
        ANIM_FINE_STEPS = 0x800000, // the collision goes in fine steps
        ANIM_TURN_TO_HEADING = 0x1000000,
        ANIM_SETS_EYES = 0x2000000, // the action has a record ACT_REC_EYE_STATE
        ANIM_KNOCKED_AWAY = 0x4000000
    };

    // name-guess: the values of mMoveState, which choose what ACTION_IDLE looks like. BATTLE to 0xF are the ones of a
    // battle. Not named: 1 (ActorState 0x11) and 0xF (counts as casting for the enemies 0x9C5 to 0x9C7).
    enum MoveState {
        MOVE_STATE_NORMAL = 0,
        MOVE_STATE_CLIMB = 2,
        MOVE_STATE_DOWN = 4, // lies on the ground
        MOVE_STATE_FAINT = 5,
        MOVE_STATE_CAST = 0xA,
        MOVE_STATE_BATTLE = 0xB,
        MOVE_STATE_STANCE = 0xC, // Reyn's guard stance, Sharla's recast stance
        MOVE_STATE_REGENERATION = 0xD, // Sharla's regeneration stances
        MOVE_STATE_REGENERATION_NO_ARTS = 0xE
    };

    CActParamAnim();
    virtual ~CActParamAnim();
    static void allowVision(); // name-guess, like isVisionForbidden and forbidVision
    ml::CVec3* getFloorNormal() { return &mFloorNormal; }
    // name-guess: inline twin of getActData. Evidence: carryOutBlow takes the address for two calls at once.
    CActParamData* getActParam() { return &mData; }
    bool hasFallenOff() { return mFlags.test(ANIM_FALLEN_OFF); }
    int isAttachedAnimAtStart(int isOverlay) const;
    u32 getStartedActionNo() const;
    static int isVisionForbidden();
    static void forbidVision();
    virtual float getAttachedAnimTime();
    virtual float getAttachedAnimSpeed();
    virtual float getAttachedAnimLength();
    // name-guess: the slots up to setJumpVelocity are named by what the bodies test and
    // start. startIfXxx starts action `param` when Xxx holds and returns whether it did.
    // cf::CActParamAnimGame overrides the slots that are stubs here.
    virtual void turnToTarget();
    virtual int startNextAction(u32 action, u32 isOverlay);
    virtual int startIfMoveForward(u32 action);
    virtual int startIfMoveLeft(u32 action);
    virtual int startIfMoveRight(u32 action);
    virtual int startIfMoveBack(u32 action);
    virtual int startIfNotRunning(u32 action);
    virtual int startIfRunResumed(u32 action);
    virtual int startIfMoving(u32 action);
    virtual int startIfStopped(u32 action);
    virtual int startIfRunning(u32 action);
    virtual int startIfJump(u32 action);
    // name-guess: named after the only override, cf::CActParamAnimGame.
    virtual bool startIfBattleStart(u32 type) = 0;
    virtual int startIfBattleEnd(u32 action);
    virtual int startIfAction(u32 action);
    virtual int restartMoveAnim(f32 from, f32 to);
    virtual int startFallAnim(u32 action);
    virtual int startIfMoveState(u32 action, s32 val);
    virtual int startIfSubIndex(u32 action, s32 val);
    virtual int startKnockBack(u32 action);
    virtual int startBlowAway(u32 action);
    virtual int startIfLanded(u32 action);
    virtual int startJump(u32 action);
    virtual int startIfOnGround(u32 action);
    // name-guess: named after the cf::CActParamAnimGame override.
    virtual bool startIfHardLanded(u32 type) = 0;
    virtual int startIfActionNo(u32 action, s32 val);
    virtual bool hasReachedEnd(u32 isOverlay);
    virtual int startByChance(u32 action, int rngArg);
    virtual int startIfTurnRight(u32 action);
    virtual int startIfTurnFarRight(u32 action);
    virtual int startIfTurnLeft(u32 action);
    virtual int startIfTurnFarLeft(u32 action);
    virtual int startAlways(u32 action);
    virtual int startIfActBranch(u32 action, s32 val);
    virtual int startIfDodgeVariant(u32 action, u32 variant);
    virtual bool startIfDeepWater(u32 type);
    virtual bool startIfShallowWater(u32 type);
    virtual bool startClimbOn(u32 type, u32 state);
    virtual bool startClimbMove(u32 type, u32 state);
    virtual bool startClimbOff(u32 type, u32 state);
    virtual bool startWallGrab(u32 type);
    // `updates`: the action must have run for that many updates, or that many past its end.
    virtual int startAfterUpdates(u32 action, u16 updates);
    virtual int startAfterEndUpdates(u32 action, u16 updates);
    virtual int startLatchedAction();
    virtual int startIfTurning(u32 action);
    virtual int startIfNotTurning(u32 action);
    virtual bool startIfFalling(u32 type);
    virtual bool startIfHpLow(u32 type);
    virtual bool startIfWeaponDrawn(u32 type);
    virtual bool startNever(); // name-guess: condition 100, false in both classes
    virtual void initAnimState();
    virtual void stepAnimFrame();
    virtual int moveOnGround(ml::CVec3* pos, ml::CVec3* move);
    virtual void setJumpVelocity();
    // name-guess: named after the cf::CActParamAnimGame override.
    virtual void passRotYToObject() = 0;

    // name-guess: full speed in km/h.
    void setMoveRate(f32 rate) {
        mMaxSpeed = rate;
        mMoveKmh = mSpeedRate * rate;
    }
    // name-guess
    void setNoGravity(int on) {
        if (on) {
            mFlags.set(ANIM_NO_GRAVITY);
        } else {
            mFlags.reset(ANIM_NO_GRAVITY);
        }
    }
    // name-guess: sets who is told about the events of the actions: the CfObjectImpl of the owner or a model display.
    // mEventReceiver holds the same address as an integer word.
    void setEventReceiver(IActParamEvent* receiver) {
        mEventReceiver = reinterpret_cast<u32>(receiver);
        mData.mEvent = receiver;
    }
    void attachAnimObj(CScnItemModel* model, CScnItemAnim* anim, ActParamStream* mca);
    void releaseAnimObj(CScnItemAnim* anim);
    void pushAnimNode(CScnItemAnim* anim, ActParamStream* mca);
    void tickAnimFrame();
    void setInput(CActInput* val);
    // name-guess: adds one frame of movement along `dir` to mVelocity.
    void addMove(const ml::CVec3& dir);
    ml::CVec3 getVelocity();
    f32 getDownhillDot(const ml::CVec3& dir);
    u32 getCurrentActionId();
    void setPcCollision();
    void setPcCollisionRaised();
    void setNpcCollision();
    void setEneCollision();
    // The animation of the model is at its last frame, with `isOverlay` the one that plays on the overlay track.
    bool isAttachedAnimAtEnd(u32 isOverlay);
    u32 getActionNo();
    void startAnimSlot(u32 action, u32 noBlend, s32 branch, int forceMain);
    bool setTurnAngle(f32 value);
    void setVelocityY(f32 val);
    void setHover(u32 hover, u32 gently, f32 height);
    void startActionOrRecord(u32 action);
    void setMoveState(u32 value);
    // The action that waits for its start (mLatchedActionNo).
    void clearLatchedAction();
    u32 getLatchedActionNo();
public:
    // name-guess: all of these are named by use, except mData, mModel and mAnim.

    u32 mEventReceiver;           // +0x04: the CfObjectImpl told about the action's events, as an integer word
    CActInput* mInput;            // +0x08: controller that drives the actor, 0 for a model on its own
    // name-guess, like the members below.
    CFlag32 mFlags;               // +0x0C: AnimFlag
    CActParamData mData;          // +0x10: the actions and the running one
    s32 mAnimIndex;               // +0x370: anim of the running action
    s32 mMoveState;               // +0x374: a MoveState; actions can set and ask for it
    s32 mSubIndex;                // +0x378: which of the owner's extra anims this is
    s32 mActBranch;               // +0x37C: branch asked for by the owner, -1 none
    f32 mGravity;                 // +0x380: 9.8 at the start
    f32 mFriction;                // +0x384
    f32 mPlaySpeed;               // +0x388
    f32 mPlaySpeedScale;          // +0x38C
    f32 mFrameStep;               // +0x390: frames covered by this update
    f32 mMoveScale;               // +0x394
    f32 mAirMoveScale;            // +0x398: share of the input that counts off the ground
    f32 mFallSpeed;               // +0x39C: vertical speed at the last update off the ground
    CScnItemModel* mModel;        // +0x3A0: attached model
    CScnItemAnim* mAnim;          // +0x3A4: attached anim item (attachAnimObj)
    ml::CVec3 mPos;               // +0x3A8
    ml::CVec3 mPrevPos;           // +0x3B4: position of the last update
    ml::CVec3 mVelocity;          // +0x3C0
    ml::CVec3 mInputMove;         // +0x3CC: step of this update by the input
    ml::CVec3 mFloorNormal;       // +0x3D8
    ml::CVec3 mFloorPos;          // +0x3E4
    ml::CVec3 mDrift;             // +0x3F0: moved along by conveyors, ice and pushing walls
    ml::CVec3 mWallDir;           // +0x3FC: direction of the wall met in the air
    ml::CVec3 mUp;                // +0x408: direction the actor stands in
    ml::CQuat mSlopeRot;          // +0x414: rotation onto the slope below
    ml::CVec3 mDownhillDir;       // +0x424
    f32 mMaxSpeed;                // +0x430: km/h at full input
    f32 mRunSpeed;                // +0x434: km/h; slower than this is walking
    f32 mSpeedRate;               // +0x438
    f32 mMoveKmh;                 // +0x43C: mMaxSpeed times mSpeedRate
    f32 mHeading;                 // +0x440: direction to turn to
    f32 mRotY;                    // +0x444
    f32 mMoveLength;              // +0x448: horizontal length of the step of this update
    f32 mFramesNotMoveA; // +0x44C: frames without ACT_FLAG_MOVE_A
    f32 mFramesMoveA; // +0x450: frames with ACT_FLAG_MOVE_A
    f32 mLastFramesMoveA; // +0x454: the same, kept for 5 frames after the flag goes
    f32 mIdleFrames;              // +0x458: frames standing still
    f32 mFramesBeforeJump;        // +0x45C: mFramesNotMoveA when the jump started
    f32 mJumpHeight;              // +0x460
    f32 mJumpStartY;              // +0x464
    f32 mKnockBackSpeed;          // +0x468
    f32 mKnockBackRotY;           // +0x46C
    f32 mBlowSpeed;               // +0x470
    f32 mBlowSpeedUp;             // +0x474
    f32 mBlowRotY;                // +0x478
    f32 mFloorY;                  // +0x47C
    f32 mHoverY;                  // +0x480
    f32 mCollisionOffset;         // +0x484
    f32 mFallStartY;              // +0x488: height the fall started at
    f32 mAirStepMax;              // +0x48C
    f32 mCollisionHeight;         // +0x490
    f32 mCollisionRadius;         // +0x494
    bool mLimitAirStep;           // +0x498: (+0x499..+0x49B alignment padding)
    f32 mHeldPlaySpeed;           // +0x49C: play speed put back when ANIM_SPEED_HELD goes
    f32 mTurnStep;                // +0x4A0: turn per frame
    f32 mDefaultTurnStep;         // +0x4A4
    u32 mCollisionMask;           // +0x4A8
    s32 mFloorAttr;               // +0x4AC: ground kind; from 5 on without the small shadow
    u32 mDamageFloorAttr;         // +0x4B0: value of the ground that hurts (move flag 0x100), 0 none
    u32 mActionNo;                // +0x4B4: action asked for when there is no controller
    u32 mDodgeVariant;           // +0x4B8: used when there is no controller
    u8 field4BC;                  // +0x4BC
    u8 mForceMain;                  // +0x4BD
    u8 mIsActionLatched;          // +0x4BE: an action was asked for before it may start
    u8 field4BF;                  // +0x4BF
    u32 mLatchedActionNo;         // +0x4C0
    u32 mStartedActionNo;         // +0x4C4
    s32 mStartBranch;             // +0x4C8: branch of the action being started, -1 none
    f32 mSlopeAngle;              // +0x4CC: degrees
    f32 mTurnFrames;              // +0x4D0: frames left of the turn
    s16 mTurnGuard;               // +0x4D4: not 0 while turning, and for 3 frames after
    s16 mActionFrames;            // +0x4D6: frames of the running action
    s16 mStartFrames;             // +0x4D8: first 10 frames of the object
    u8 mKnockAwayFrames;          // +0x4DA: (+0x4DB alignment padding)
    s16 mStraightenFrames;        // +0x4DC: frames left of standing up straight again
    u32 pad_4E0;                  // +0x4E0
    u32 mSavedEyeState;           // +0x4E4: that of the model before ANIM_SETS_EYES
    // Speeds of a blow-away, forward and up; startBlowAway turns them by mBlowRotY.
    void setLaunchSpeed(f32 forward, f32 up) {
        mBlowSpeed = forward;
        mBlowSpeedUp = up;
    }

    void clearVelocityY();
    bool isWalking();
    bool isRunning();
    bool isStandingStill();
    void beginMove();
    void updateRotation();
    void applyFriction();
    void scaleVelocityY(f32 scale);
    void endMove();
    void setOnGround(u32 isOnGround);
    f32 getFullSpeedKmh();
    void addVelocityY(f32 amount);
    u32 isOnGround() const;
    void setAnimVelocity(const ml::CVec3* pos);
    bool snapRotY(f32 value);
    void playActionAnim(u32 animIndex, u32 isOverlay, CScnItemAnim* anim, u32 noBlend);
    void updateHover();
    void bendMoveToSlope(ml::CVec3* v);
    void updateInputMove();
    void updatePlaySpeed();
    f32 getTurnStep() { return mTurnStep; }
    int updateSlopeRot(const ml::CVec3* dirParam);
    void setKnockedAway(s32 enable);
    void setAttachedAnimFrame(f32 value);
    CActParamData* getActData();
    CActInput* getInput() { return mInput; }
    f32 getRotY() { return mRotY; }
    f32 getStepFrames();
    bool setModelPos(const ml::CVec3& value);
    bool teleport(const ml::CVec3& value);
    // name-guess
    f32 getFallStartY() const { return mFallStartY; }
    void setFallStartY(f32 height) { mFallStartY = height; }
    void moveTo(const ml::CVec3& pos) { setModelPos(pos); }
    // name-guess: the height the current jump or fall left the ground at.
    f32 getStartHeight() const { return mJumpStartY; }
    // name-guess
    const ml::CVec3& getAnimPos() const { return mPos; }
    bool isFalling() const { return mFloorNormal.y < sSteepGroundCos && mVelocity.y <= -3.0f; }
    // name-guess
    f32 getPlaySpeed() const { return mPlaySpeed; }
    f32 getPlaySpeedScale() const { return mPlaySpeedScale; }
    // name-guess: scale of the attached model, 1 while hovering, which ignores it.
    f32 getModelScale() const { return mFlags.test(ANIM_HOVER) ? 1.0f : mModel->mScale.x; }
    // name-guess
    s32 getGroundAttr() const { return mFloorAttr; }
    // name-guess
    f32 getAirMoveScale() const { return mAirMoveScale; }
    f32 getMoveKmh() const { return mMoveKmh; }
    f32 getMoveSpeedScale() const { return mMoveScale; }
    f32 getCollisionRadius() const { return mCollisionRadius; }
    f32 getCollisionHeight() const { return mCollisionHeight; }
    f32 getCollisionOffset() const { return mCollisionOffset; }
    void startSlotAnim(u32 action, BOOL forceMain);
    bool isInputStopped() const;
    s32 getRequestedActionNo() const;
    BOOL testInputFlag(u32 mask) const;
};

extern u8 sIsVisionForbidden; // name-guess

f32 getAnimMinSpeed();
// Sets mVelocity.
