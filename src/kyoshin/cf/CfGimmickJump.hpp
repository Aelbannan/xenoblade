#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

namespace cf {

class CfGimmickJump;

// Jump pad (size 0x170).  When fired it spawns the jump effect actor, raises
// the players standing in its lift collider to the top height and, when the
// bdat row gives a landing point, pulls them towards it.  Base fields used:
// mPos (area position), mRot (area rotation), mCollider (trigger
// area), mRowId (bdat row), mRectype (rectype flags), mMsgId (message
// id), mStateFlags (state flags), mEffectObj (spawned work object), mMarker
// (proximity object), mSoundHandle (lift sound handle), mGimmickType (type id 5).
class CfGimmickJump : public CfGimmick {
public:
    CfGimmickJump(int row);
    virtual ~CfGimmickJump();
    virtual void update();                // +0x10
    virtual void updateColliderMatrix();  // +0x20

    void moveRiders();

    // name-guess: values of mState, rows of sStateFuncs.
    enum State {
        STATE_TRY_FIRE = 0,
        STATE_START_LIFT = 1,
        STATE_WAIT_LIFT = 2,
        STATE_RUN_LIFT = 3
    };

    // name-guess: bits of mStateFlags, named after their use.
    enum StateFlag {
        FLAG_LAUNCHING = 0x1,
        FLAG_RIDER1_ON = 0x2,
        FLAG_RIDER2_ON = 0x4,
        FLAG_RIDER3_ON = 0x8,
        FLAG_RIDER1_AT_TOP = 0x10,
        FLAG_RIDER2_AT_TOP = 0x20,
        FLAG_RIDER3_AT_TOP = 0x40,
        FLAG_RIDER1_LANDS = 0x80, // is pulled to the landing point
        FLAG_RIDER2_LANDS = 0x100,
        FLAG_RIDER3_LANDS = 0x200,
        FLAG_LANDS_ALL = 0x380,
        FLAG_SHOW_MARKER = 0x400,
        FLAG_MESSAGE = 0x800,
        FLAG_HAS_LANDING = 0x1000,
        FLAG_STOOD_LONG_ENOUGH = 0x2000 // mRiseWait has passed
    };

    enum { RECT_NO_TRIGGER = 8 }; // name-guess: bit of mRectype, launches without the trigger test

    // Motion states (dispatched through sStateFuncs by mState).
    void tryFire();
    void startLift();
    void waitLift();
    void runLift();

    void calcLiftSoundPos(ml::CVec3* pos);
    void updateLiftSound();

    /* 0x84 */ u16 mEventFlag;     // gimID column: event flag that arms the pad
    /* 0x86 */ u16 mJumpSe;        // jpSE: lift sound id
    /* 0x88 */ u8 mJumpEffect;     // jpEF: work object spawned at launch
    /* 0x89 */ u8 mEffectAttr;     // EFATR: EffectAttr
    /* 0x8A */ u16 mJumpS;         // jumpS: extra frames waited before the rise
    /* 0x8C */ u16 mWait;          // wait: seconds of charge before launch
    /* 0x90 */ f32 mRiseWait;      // rkWait seconds, in frames
    /* 0x94 */ f32 mTop;           // top: rise height
    /* 0x98 */ f32 mRiseSpeed;     // height per frame (mTop / mRiseFrames)
    /* 0x9C */ f32 mRiseFrames;    // time (seconds, in frames), padded by exTime
    /* 0xA0 */ CfGimmickCollider mLiftCollider;  // trigger area raised to mTop
    /* 0xE8 */ CfGimmickCollider mClCollider;    // standing area (Cl columns)
    /* 0x130 */ ml::CVec3 mLandPos;  // landing point (lnPos)
    /* 0x13C */ f32 mLandYaw;        // landing facing (lnRotY)
    /* 0x140 */ f32 mTimer;
    /* 0x144 */ f32 mRiderY[3];      // per-player lifted height
    /* 0x150 */ f32 mPullX[3];       // per-player pull direction to mLandPos
    /* 0x15C */ f32 mPullZ[3];
    /* 0x168 */ f32 mLiftOffset;     // current rise of the lift collider
    /* 0x16C */ u16 mState;
};

} // namespace cf
