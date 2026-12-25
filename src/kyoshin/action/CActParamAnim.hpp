#pragma once

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/scn/code_804BC9EC.hpp"
#include <types.h>
#include "monolib/util/CFlag.hpp"

#include "libs/monolib/src/scn/CScn_80496B0C.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/action/CActParamData.hpp"

#include "monolib/math/CVec3.hpp"  // ml::CVec3 for updateSlopeRot (same-TU helper)
#include "monolib/math/CAttrTransform.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

class CActParamAnim; // real retail class; owning declaration for global-scope users
class CActInput; // input/controller object driving the anim (mInput)
struct ActParamStackNode;  // mca stream node (CActParamData.hpp)
class CScnItemAnim;
class CScnItemModel;





// C-linkage callees in sibling units (retail names, keep verbatim).
// evalParamBySlot / evalParamChain / getParamByteSel / saveParamShadow / clearParamTags /
// resetParamShorts / hasParamSubObjB / checkParamBlks / clearParamShadow
// are now real CActParamData members in kyoshin/action/CActParamData.hpp.
bool setTurnScale(CActParamAnim* anim, f32 value);

// name-guess: play time covered by a number of frames. Retail loads the frame
// count before the CDeviceVI call at every such product, as an inline does.
inline f32 framesToSeconds(f32 frames) { return frames * CDeviceVI::getSecPerFrame(); }

// pushParamNode: C++ helper (kyoshin/action/CActParamData.hpp).
#include "kyoshin/cf/CtrlMoveBase.hpp" // canonical ScnColi_QueryVertical decl

// Interface base named by retail RTTI (__RTTI__14IActParamShift, the only
// entry of CActParamAnim's class hierarchy; JP typestr IActParamShift).
// name-guess: members unknown; only the virtual destructor is assumed.
class __declspec(novtable) IActParamShift {
public:
    virtual ~IActParamShift() {}
};

extern float sAnimGateThreshold; // (sbss anim gate, dynamic-init + startFallAnim)

class CActParamAnim : public IActParamShift {
public:
    CActParamAnim();
    virtual ~CActParamAnim();
    static void clrAnimGate();
    ml::CVec3* getFloorNormal() { return &mFloorNormal; }
    int hasFallenOff() { return (mFlags.mFlags >> 19) & 1; }
    int checkAnimDist(int param) const;
    u32 getAnimTick() const;
    static int getAnimGate();
    static void setAnimGate();
    virtual float getAttachedAnimTime();
    virtual float getAttachedAnimScale();
    virtual float getAttachedAnimRate();
    // name-guess: the slots up to setJumpVelocity are named by what the bodies test and
    // start. startIfXxx starts action `param` when Xxx holds and returns whether it did.
    // cf::CActParamAnimGame overrides the slots that are stubs here.
    virtual void aimAtActorPos();
    virtual int dispatchAnimSlot(u32 param, u32 arg2);
    virtual int startIfMoveForward(u32 param);
    virtual int startIfMoveLeft(u32 param);
    virtual int startIfMoveRight(u32 param);
    virtual int startIfMoveBack(u32 param);
    virtual int startIfNotRunning(u32 param);
    virtual int fireBlendGate(u32 param);
    virtual int startIfMoving(u32 param);
    virtual int startIfStopped(u32 param);
    virtual int startIfRunning(u32 param);
    virtual int startIfJump(u32 param);
    // name-guess: pure in the base (retail slot 0x48 is 0); the name and
    // signature are those of the only override, cf::CActParamAnimGame.
    virtual bool startIfBattleStart(u32 type) = 0;
    virtual int startIfBattleEnd(u32 param);
    virtual int startIfAction(u32 param);
    virtual int restartMoveAnim(f32 from, f32 to);
    virtual int startFallAnim(u32 param);
    virtual int startIfMoveState(u32 param, s32 val);
    virtual int startIfSubIndex(u32 param, s32 val);
    virtual int startKnockBack(u32 param);
    virtual int startBlowAway(u32 param);
    virtual int startIfLanded(u32 param);
    virtual int startJump(u32 param);
    virtual int startIfOnGround(u32 param);
    // name-guess: pure in the base (retail slot 0x78 is 0); named after the
    // cf::CActParamAnimGame override.
    // The sActParamTbl19 thunks forward the anim id in r4, which the
    // override passes on to startAnimDual.
    virtual bool startIfHardLanded(u32 type) = 0;
    virtual int startIfActionNo(u32 param, s32 val);
    virtual int calcAnimBlendWeight(u32 param);
    virtual int startByChance(u32 param, int rngArg);
    virtual int startIfTurnRight(u32 param);
    virtual int startIfTurnFarRight(u32 param);
    virtual int startIfTurnLeft(u32 param);
    virtual int startIfTurnFarLeft(u32 param);
    virtual int startAlways(u32 param);
    virtual int startIfActBranch(u32 param, s32 val);
    virtual int startIfDamageVariant(u32 animId, u32 id);
    virtual bool startIfDeepWater(u32 type);
    virtual bool startIfShallowWater(u32 type);
    virtual bool startClimbOn(u32 type, u32 state);
    virtual bool startClimbMove(u32 type, u32 state);
    virtual bool startClimbOff(u32 type, u32 state);
    virtual bool startWallGrab(u32 type);
    // Second parameter: retail callers (findParamEntry / findParamWide, the
    // sActParamTbl19 entries for these slots) pass a 16-bit-truncated table
    // index in r5; the base bodies ignore it. name-guess: its role and type.
    virtual int fireOpenGate3(u32 param, u16 index);
    virtual int fireOpenGate2(u32 param, u16 index);
    virtual int checkDelayedAnim();
    virtual int startIfTurning(u32 param);
    virtual int startIfNotTurning(u32 param);
    virtual bool startIfFalling(u32 type);
    virtual bool startIfHpLow(u32 type);
    virtual bool startIfWeaponDrawn(u32 type);
    virtual bool isAnimBlendActive();
    virtual void initAnimState();
    virtual void stepAnimFrame();
    virtual int moveOnGround(ml::CVec3* pos, ml::CVec3* move);
    virtual void setJumpVelocity();
    // name-guess: pure in the base (retail slot 0xF0 is 0); named after the
    // cf::CActParamAnimGame override.
    virtual void syncYawToLink() = 0;

    // name-guess: full speed in km/h.
    void setMoveRate(f32 rate) {
        mMaxSpeed = rate;
        mMoveKmh = mSpeedRate * rate;
    }
    // name-guess: bit 0x40 of mFlags.
    void setFlag40(int on) {
        if (on) {
            mFlags.set(0x40);
        } else {
            mFlags.reset(0x40);
        }
    }
    // name-guess: the owner's CfObjectImpl, told about the action's events. mEventReceiver holds
    // the same address as an integer word (see ModelDispEquip_SetActParamParent).
    void setEventReceiver(IActParamEvent* receiver) {
        mEventReceiver = reinterpret_cast<u32>(receiver);
        mData.mEvent = receiver;
    }
    void attachAnimObj(CScnItemModel* model, CScnItemAnim* anim, u8* mca);
    void releaseAnimObj(CScnItemAnim* anim);
    void pushAnimNode(CScnItemAnim* anim, u8* mca);
    void tickAnimFrame();
    void setAnimOwner(CActInput* val);
    // name-guess: adds one frame of movement along `dir` to mVelocity.
    void addMove(const ml::CVec3& dir);
    u32 getAnimModelId();
    void setPcCollision();
    void setPcCollisionRaised();
    void setNpcCollision();
    void setEneCollision();
    int checkRenderFlag();
    // Attached-model fade query (sel picks the second fade distance).
    int callAttachFn(u32 sel);
    u32 getActionNo();
    bool setTurnAngle(f32 value);
    void setVelocityY(f32 val);
    void setSnapFlags(u32 param1, u32 param2, f32 value);
    void startAnimDual(u32 param);
    void setMoveState(u32 value);
    // The action that waits for its start (mLatchedActionNo).
    void clrAnimEff();
    u32 getAnimEff();
public:
    // name-guess: all of these are named by use, except mData, mModel and mAnim.

    u32 mEventReceiver;           // +0x04: the CfObjectImpl told about the action's events, as an integer word
    CActInput* mInput;            // +0x08: controller that drives the actor, 0 for a model on its own
    // name-guess, like the members below:
    // 1 play speed held            2 on the ground             4 on the ground in the last frame
    // 8 jumps by mJumpHeight       0x10 teleported             0x20 no turning
    // 0x40 no gravity              0x80 no fall damage         0x100 placed by its owner
    // 0x200 no blend               0x400 keep the heading once 0x800 paused
    // 0x1000 met a wall in the air 0x2000 leans with the ground
    // 0x4000 leans along the heading                           0x10000 hovers at mHoverY
    // 0x20000 gentle hover         0x40000 never starts action 0x12
    // 0x80000 has fallen off       0x100000 on slippery ground 0x200000 was on slippery ground
    // 0x400000 jumps along the slope                           0x1000000 turns to its heading
    // 0x2000000 shows the items of the action                  0x4000000 knocked away
    CFlag32 mFlags;               // +0x0C
    CActParamData mData;          // +0x10: the actions and the running one
    s32 mAnimIndex;               // +0x370: anim of the running action
    s32 mMoveState;               // +0x374: 0 normal, 2 climbing, 5, 0xB to 0xE battle; actions can set and ask for it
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
    f32 field44C;                 // +0x44C: frames without data flag 8
    f32 field450;                 // +0x450: frames with data flag 8
    f32 field454;                 // +0x454: frames with data flag 8, kept for 5 frames without it
    f32 mIdleFrames;              // +0x458: frames standing still
    f32 mFramesBeforeJump;        // +0x45C: field44C when the jump started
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
    f32 mHeldPlaySpeed;           // +0x49C: play speed put back when flag 1 goes
    f32 mTurnStep;                // +0x4A0: turn per frame
    f32 mDefaultTurnStep;         // +0x4A4
    u32 mCollisionMask;           // +0x4A8
    s32 mFloorAttr;               // +0x4AC: ground kind; from 5 on without the small shadow
    u32 mDamageFloorAttr;         // +0x4B0: value of the ground that hurts (move flag 0x100), 0 none
    u32 mActionNo;                // +0x4B4: action asked for when there is no controller
    u32 mDamageVariant;           // +0x4B8: used when there is no controller
    u8 field4BC;                  // +0x4BC
    u8 field4BD;                  // +0x4BD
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
    u32 field4E0;                 // +0x4E0
    u32 mSavedItemVisibility;     // +0x4E4: while the action shows its own
    // Speeds of a blow-away, forward and up; startBlowAway turns them by mBlowRotY.
    void setLaunchSpeed(f32 forward, f32 up) {
        mBlowSpeed = forward;
        mBlowSpeedUp = up;
    }

    void clearVelocityY();
    int isSpeedInRange();
    int isSpeedAbove();
    int isSpeedBelow();
    void beginMove();
    void steerAnimHead();
    void applyFriction();
    void scaleVelocityY(f32 param);
    void endMove();
    void setOnGround(u32 param);
    f32 getAnimWalkKmh();
    void addVelocityY(f32 amount);
    void switchSubAnim(u32 param, u32 sel, CScnItemAnim* anim, u32 useDefaultScale);
    void updateHover();
    void bendMoveToSlope(ml::CVec3* v);
    void updateInputMove();
    void updatePlaySpeed();
    f32 getTurnStep() { return mTurnStep; }
    int updateSlopeRot(const ml::CVec3* dirParam);
    void setKnockedAway(s32 param);
    void setAttachRate(f32 value);
    CActParamData* getAnimChild();
    CActInput* getAnimOwner() { return mInput; }
    f32 getTurnTarget() { return mRotY; }
    f32 getAnimPlayRate();
    bool setAnimSubPos(const ml::CVec3& value);
    bool setAnimLastPos(const ml::CVec3& value);
    // name-guess inline accessors: trackGroundAt's three ground steps need the
    // read, the write and the position call as separate inlined functions.
    f32 getGroundHeight() const { return mFallStartY; }
    void setGroundHeight(f32 height) { mFallStartY = height; }
    void moveTo(const ml::CVec3& pos) { setAnimSubPos(pos); }
    // Same for moveOnGround: retail loads these before the constants
    // and globals of the expression they are in. Names from their use there:
    // the height the current jump or fall left the ground, and the collision
    // sphere's radius, start height and lift for ScnColi_MoveOnGround.
    // getMoveSpeedScale: factor of the stick speed on a wall (updateClimb).
    f32 getStartHeight() const { return mJumpStartY; }
    // name-guess: startFallAnim's movement gate. Retail reads the height twice there, once through
    // a const member, and stores the result of the fall test before it looks at the gap.
    const ml::CVec3& getAnimPos() const { return mPos; }
    bool isFalling() const { return mFloorNormal.y < sAnimGateThreshold && mVelocity.y <= -3.0f; }
    // name-guess: play-speed factors of the leaf anim (updatePlaySpeed, switchSubAnim).
    f32 getPlaySpeed() const { return mPlaySpeed; }
    f32 getPlaySpeedScale() const { return mPlaySpeedScale; }
    // name-guess: scale of the attached model, 1 when bit 0x10000 of mFlags says to ignore it.
    f32 getModelScale() const { return mFlags.test(0x10000) ? 1.0f : mModel->mScale.x; }
    // name-guess: attribute word of the ground contact.
    s32 getGroundAttr() const { return mFloorAttr; }
    // name-guess: factor of the sideways swing in beginMove-style moves (mAirMoveScale).
    f32 getAirMoveScale() const { return mAirMoveScale; }
    f32 getMoveKmh() const { return mMoveKmh; }
    f32 getMoveSpeedScale() const { return mMoveScale; }
    f32 getCollisionRadius() const { return mCollisionRadius; }
    f32 getCollisionHeight() const { return mCollisionHeight; }
    f32 getCollisionOffset() const { return mCollisionOffset; }
};


// getSubObjPlus14 is now CActParamData::getSubObjPlus14.
// resetParamSubB is a CActParamData member (CActParamData.hpp).
// flushParamPair is now CActParamData::flushParamPair.
void startAnimSlot(CActParamAnim* obj, u32 anim, u32 noBlend, s32 tag, int seed);
extern u8 sAnimGateFlag;

// Same-TU helpers called from stepAnimFrame.

// (dead premangled decls removed)

// Child-data gate helpers called with the embedded CActParamData (+0x10).
// getParamRefS16A / getParamRefS16B are now CActParamData members.

// Helpers used by steerAnimHead / stepAnimFrame.
f32 getAnimMinSpeed();
u32 testAnimMoveBit(const CActParamAnim* anim);
// Copies the vector's words into the anim's +0x3C0 triplet.
void setAnimVelocity(CActParamAnim* anim, const ml::CVec3* pos);

// Extra sdata2/sdata float constants.

// nw4r debug strings used by the FSqrt-style assert (file/msg pair).
// nw4r acos-domain assert strings (updateSlopeRot, line 0xef).

