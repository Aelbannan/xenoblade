#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

namespace cf {

class CfGimmickJump;

// Work object returned by createBattleActor (CfGameManager's per-gimmick
// manager object). The only slots used here are +0x9C
// (CfObject_setMoveTargetVec) and +0xC4 (CfObject_setMoveHeadAngle); +0xB0
// links the object back to the gimmick that spawned it.
class __declspec(novtable) CfGimmickWork : public CfObject {
public:
    // CfObject is 0x70; gap to 0xB0 back-pointer
    u8 _gap70[0x40];
    CfGimmickJump* field_B0; // +0xB0 back-pointer to owning gimmick
};

// Jump pad (size 0x170).  When fired it spawns the jump effect actor, raises
// the players standing in its lift collider to the top height and, when the
// bdat row gives a landing point, pulls them towards it.  Base fields used:
// field_04 (area position), field_10 (area rotation), mCollider (trigger
// area), field_64 (bdat row), field_66 (rectype flags), field_6A (resource
// id), field_74 (state flags), field_78 (spawned work object), field_7C
// (proximity object), field_80 (lift sound handle), field_82 (type id 5).
class CfGimmickJump : public CfGimmick {
public:
    CfGimmickJump(int row);
    virtual ~CfGimmickJump();
    virtual void CfGimmick_Update();                // +0x10
    virtual void CfGimmick_UpdateColliderMatrix();  // +0x20

    void moveRiders();

    // Motion states (dispatched through sStateFuncs by mState).
    void tryFire();
    void startLift();
    void waitLift();
    void runLift();

    /* 0x84 */ u16 mEventFlag;     // gimID column: event flag that arms the pad
    /* 0x86 */ u16 mJumpSe;        // jpSE: lift sound id
    /* 0x88 */ u8 mJumpEffect;     // jpEF: work object spawned at launch
    /* 0x89 */ u8 mEffectAttr;     // EFATR: 0x10 = place the work object on the pad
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
