#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"

namespace cf {

class CfObjectEff;

// Two-ended warp point (size 0x10C).  Side A uses the base area (field_04,
// field_10, mCollider, field_66, field_7C); side B has its own copies below.
// Stepping into either end gathers the party, fades out, moves everyone to
// the other end and fades back in.  Base fields used: field_64 (bdat row),
// field_6A (resource id), field_6C / field_6E (event-count window),
// field_74 (state flags), field_78 (first warp effect), field_80 (warp sound
// handle), field_82 (type id 4).
class CfGimmickWarp : public CfGimmick {
public:
    CfGimmickWarp(int row);
    virtual ~CfGimmickWarp();
    virtual void releaseEffect(CfObjectEff* eff);                // +0x0C
    virtual void CfGimmick_Update();                             // +0x10
    virtual void CfGimmick_UpdateColliderMatrix();               // +0x20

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
    /* 0x108 */ CfGimmickReg mProximityB;    // side B proximity object
};

} // namespace cf
