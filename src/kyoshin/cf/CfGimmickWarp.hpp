#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"

namespace cf {

class CfObjectEff;

// Two-ended warp point (size 0x10C).  Side A uses the base area (mPos,
// mRot, mCollider, mRectype, mMarker); side B has its own copies below.
// Stepping into either end gathers the party, fades out, moves everyone to
// the other end and fades back in.  Base fields used: mRowId (bdat row),
// mMsgId (message id), mStoryMin / mStoryMax (event-count window),
// mStateFlags (state flags), mEffectObj (first warp effect), mSoundHandle (warp sound
// handle), mGimmickType (type id 4).
class CfGimmickWarp : public CfGimmick {
public:
    CfGimmickWarp(int row);
    virtual ~CfGimmickWarp();
    virtual void releaseEffect(CfObjectEff* eff);                // +0x0C
    virtual void update();                             // +0x10
    virtual void updateColliderMatrix();               // +0x20

    // name-guess: values of mState, rows of sStateFuncs.
    enum State {
        STATE_TRY_FIRE = 0,
        STATE_CHECK_TRIGGER = 1,
        STATE_ARM_WARP = 2,
        STATE_CHECK_LAUNCH = 3,
        STATE_GATHER_PARTY = 4,
        STATE_WAIT_EFFECTS = 5,
        STATE_DO_WARP = 6,
        STATE_FINISH_WARP = 7,
        STATE_CHECK_READY = 8,
        STATE_CHECK_READY_BOTH = 9
    };

    // name-guess: bits of mStateFlags, named after their use.
    enum StateFlag {
        FLAG_EFFECTS = 0x1, // the warp effects play
        FLAG_FADING = 0x2,
        FLAG_FADED_IN = 0x4,
        FLAG_ARRIVAL_EFFECTS = 0x8, // the effects at the far end have started
        FLAG_SHOW_MARKERS = 0x10,
        FLAG_MESSAGE = 0x20,
        FLAG_FROM_A = 0x40, // can be entered at side A
        FLAG_FROM_B = 0x80,
        FLAG_FIRST = 0x100 // no update has run yet
    };

    enum { RECT_NO_ENTRY = 8 }; // name-guess: bit of mRectype and mRectypeB, the way out only

    // Motion states (dispatched through sStateFuncs by mState).
    void tryFire();
    void checkTrigger();
    void armWarp();
    void checkLaunch();
    void gatherParty();
    void waitEffects();
    void doWarp();
    void finishWarp();
    void checkReady();
    void checkReadyBoth();

    void releaseEffects();
    void spawnEffects();
    void startWarp();

    /* 0x84 */ ml::CVec3 mPosB;              // side B area position
    /* 0x90 */ ml::CVec3 mRotB;              // side B area rotation
    /* 0x9C */ CfGimmickCollider mColliderB;  // side B area collider
    /* 0xE4 */ u16 mEventFlag;               // gimID column: event flag that arms the warp
    /* 0xE6 */ u8 mRectypeB;                 // side B rectype flags
    /* 0xE7 */ u8 mWarpEffect;               // warpEF: effect spawned on each player
    /* 0xE8 */ u16 mWarpSe;                  // warpSE: warp sound id
    /* 0xEA */ s16 mRotYA;                   // A_roty: facing on arrival at side A (degrees)
    /* 0xEC */ s16 mRotYB;                   // B_roty: facing on arrival at side B (degrees)
    /* 0xEE */ u16 mItemId;                  // item that must be held
    /* 0xF0 */ u16 mItemCount;               // count of mItemId required
    /* 0xF2 */ u8 _padF2[4];
    /* 0xF6 */ u16 mState;
    /* 0xF8 */ u16 mSide;                    // side the party entered from (0 = A, 1 = B)
    /* 0xFC */ f32 mTimer;
    /* 0x100 */ CfObjectEff* mEffect1;       // warp effects on players 1 and 2
    /* 0x104 */ CfObjectEff* mEffect2;
    /* 0x108 */ CfGimmickReg mMarkerB;    // side B proximity object
};

} // namespace cf
