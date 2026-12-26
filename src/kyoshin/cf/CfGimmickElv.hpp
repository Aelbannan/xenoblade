#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"

namespace cf {

class CfObjectEff;

// Lift with two call points and up to two shutters (size 0x1D8).  The four
// bdat areas are: A (base mPos / mRot / mCollider / mRectype /
// mMarker) and B, the lift's two call points; C and D, the shutters in
// front of them.  mLod[0] is the lift model, mLod[1] / mLod[2] the shutters
// at C / D, mLod[3] the switch model.  Base fields used: mRowId (bdat row),
// mRectype (rectype A), mMapObjId (map object), mMsgId (message id),
// mStateFlags (state flags), mEffectObj (switch effect), mSoundHandle (lift sound
// handle), mGimmickType (type id 3).
class CfGimmickElv : public CfGimmick {
public:
    CfGimmickElv(int row);
    virtual ~CfGimmickElv();
    virtual void update();                // +0x10
    virtual void updateColliderMatrix();  // +0x20

    void setLiftAtB(int atB); // name-guess: script setElvGim
    void updateMarkers();

    // name-guess: values of mState, rows of sStateFuncs.
    enum State {
        STATE_WAIT_ARMED = 0,
        STATE_WAIT_CALL = 1,
        STATE_SET_DEST_A = 2,
        STATE_SET_DEST_B = 3,
        STATE_OPEN_SHUTTER = 4,
        STATE_CLOSE_SHUTTERS = 5,
        STATE_MOVE_LIFT = 6,
        STATE_WAIT_LEAVE = 7
    };

    enum { LOD_GROUP_SWITCH_LIT = 5 }; // name-guess

    // name-guess: bits of mStateFlags, named after their use.
    enum StateFlag {
        FLAG_SHUTTER_C_OPEN = 0x2,
        FLAG_SHUTTER_D_OPEN = 0x4,
        FLAG_SHUTTER_C_MOVES = 0x8,
        FLAG_SHUTTER_D_MOVES = 0x10,
        FLAG_LIFT_AT_A = 0x20,
        FLAG_LIFT_AT_B = 0x40,
        FLAG_LIFT_MOVES = 0x80,
        FLAG_SHOW_MARKERS = 0x100,
        FLAG_MESSAGE = 0x200,
        FLAG_SWITCH_BLINKS = 0x400,
        FLAG_SWITCH_BLINK_ON = 0x800,
        FLAG_CALLED = 0x1000, // from a call point outside the lift
        FLAG_NO_MESSAGE = 0x2000,
        FLAG_FAST = 0x4000,
        FLAG_LOOP_SE_WAITING = 0x100000,
        FLAG_MARKER_A = 0x200000,
        FLAG_MARKER_B = 0x400000,
        FLAG_MARKER_C = 0x800000,
        FLAG_MARKER_D = 0x1000000,
        FLAG_MARKERS_ALL = 0x1E00100,
        FLAG_EMPTY = 0x2000000 // moves to where it was called, nobody rides
    };

    // name-guess: further bits of the rectype columns: A is the lift, C and D its shutters.
    enum LiftRectypeFlag {
        RECT_LIFT_STARTS_AT_B = 0x8,
        RECT_SHUTTER_FADES = 0x10, // columns C and D, in place of playing its animation
        RECT_LIFT_FAST = 0x40,
        RECT_LIFT_NO_MESSAGE = 0x80
    };

    // Motion states (dispatched through sStateFuncs by mState).
    void waitArmed();
    void waitCall();
    void setDestA();
    void setDestB();
    void openShutter();
    void closeShutters();
    void moveLift();
    void waitLeave();

    // Spawn the switch effect at a call point, facing the given angle.
    void spawnSwitchEffect(const ml::CVec3* pos, f32 angle);
    CfObjectEff*& switchEffect() { return mEffectObj; }

    /* 0x084 */ ml::CVec3 mPosB;
    /* 0x090 */ ml::CVec3 mPosC;
    /* 0x09C */ ml::CVec3 mPosD;
    /* 0x0A8 */ ml::CVec3 mRotB;
    /* 0x0B4 */ ml::CVec3 mRotC;
    /* 0x0C0 */ ml::CVec3 mRotD;
    /* 0x0CC */ CfGimmickCollider mColliderB;
    /* 0x114 */ CfGimmickCollider mColliderC;
    /* 0x15C */ CfGimmickCollider mColliderD;
    /* 0x1A4 */ CfGimmickMarker mMarkerB;
    /* 0x1A8 */ CfGimmickMarker mMarkerC;
    /* 0x1AC */ CfGimmickMarker mMarkerD;
    /* 0x1B0 */ u8 mRectypeB;
    /* 0x1B1 */ u8 mRectypeC;
    /* 0x1B2 */ u8 mRectypeD;
    /* 0x1B3 */ u8 mSwitchEffect;  // switchEF
    /* 0x1B4 */ u16 mGimId;    // gimID: gimmick that must be finished before the lift works
    /* 0x1B6 */ u16 mSwitchSe;     // switchSE
    /* 0x1B8 */ u16 mShutterSe;    // shtSE
    /* 0x1BA */ u16 mLiftStartSe;  // LSSE
    /* 0x1BC */ u16 mLiftLoopSe;   // LLSE
    /* 0x1BE */ u16 mLiftEndSe;    // LESE
    /* 0x1C0 */ f32 mLodEndFrame;     // last frame of the model that moves: the lift (call point B) or a shutter (open)
    /* 0x1C4 */ u8 _pad1C4[4];
    /* 0x1C8 */ f32 mTimer;
    /* 0x1CC */ f32 mSwitchTimer;
    /* 0x1D0 */ u16 mState;
    /* 0x1D2 */ u16 mDest;         // call point the lift travels to (0 = A, 1 = B)
    /* 0x1D4 */ u16 mSoundSource;  // lift model's sound source (0xFFFF: none)
    /* 0x1D6 */ u16 mSwitchLod;    // LOD group of the switch model, kept while the switch is lit
};

} // namespace cf
