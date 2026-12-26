#pragma once
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"

namespace cf {

// Moves a playable character. The members start at 0x4C, behind CtrlMoveBase; mStateFunc (0x108) is the current state
// function.
class CfObjectActor;
class CfObjectMove;
class CtrlPc;

class CtrlMovePC : public CtrlMoveBase {
public:
    CtrlMovePC(CtrlPc* owner, CfObjectMove* obj);

    void releaseWalkers();
    void resetState();
    void startOver();
    void requestWarp(int startsOver);
    void startAt(const ml::CVec3* pos);
    void update();

    // state functions (dispatched through mStateFunc)
    int waitToJump();
    int waitForLeader();
    int jumpAhead();
    int climbOn();
    bool checkShortStall();
    bool checkLongStall();
    void requestReposition();
    void updateBattle(); // name-guess
    int updateWalk();
    int enterApproach();
    inline bool ensureLeaderWalker();
    inline void probeGroundAhead(const ml::CVec3& dir);
    inline void releaseLeaderWalker();
    inline void stopWalk();
    int updateApproach();
    int updateLeader();
    int steerToGoal();
    int updateFollow();
    int updateReposition();
    int stayNearLeader();
    f32 findWallAngle();
    void updateSafeSpot();

    // name-guess: bits of mMoveFlags, named after their use.
    enum MoveFlag {
        MOVE_ARRIVED          = 0x1, // inside the radius of the goal, waits until it moves away
        MOVE_NEAR_FAST        = 0x2, // near the goal: 0.4 of the speed, without it 0.2
        MOVE_WAS_FAR          = 0x4, // was four units outside the radius
        MOVE_REPOSITION       = 0x8, // updateReposition looks for a spot
        MOVE_WALK_UPDATED     = 0x10, // updateWalk already ran in this tick
        MOVE_IN_LOCK_AREA     = 0x20, // stands where the gimmick lock allows it
        MOVE_NO_ROOM          = 0x40, // cannot step away from the leader
        MOVE_BATTLE_WARP      = 0x80, // updateBattle: warp to the leader
        MOVE_WARP_REQUEST     = 0x100, // warp to the leader
        MOVE_BLOWN_ALONG      = 0x200, // set with MOVE_DRIFTING under flag 0x200000 of the animation, wider limits
        MOVE_DRIFTING         = 0x400, // the animation carries us along
        MOVE_TO_SAFE_SPOT     = 0x800, // the fixed goal is mSafeSpot
        MOVE_FIXED_GOAL       = 0x1000, // walk to mFixedGoal
        MOVE_AT_FIXED_GOAL    = 0x2000, // reached it (never tested)
        MOVE_KEEP_FIXED_GOAL  = 0x8000, // mFixedGoal is chosen already
        MOVE_GOAL_IS_LEADER   = 0x10000, // no free spot, the goal is the leader himself
        MOVE_REPOSITION_RETRY = 0x20000, // the first spot was tried
        MOVE_JUMPS            = 0x40000, // ACTOR_STATE_JUMP
        MOVE_LEADER_FAST      = 0x80000, // his speed is 0.6 or more
        MOVE_LEADER_SLOW      = 0x100000, // his speed is below 0.1
        MOVE_LEADER_STILL     = 0x200000, // the leader has not moved a unit
        MOVE_INITIALIZED      = 0x800000, // updateLeader has set us up
        MOVE_STOPPED          = 0x1000000, // stood still, the next walk starts anew
        MOVE_DETOUR           = 0x2000000, // updateWalk walks to mDetourPos
        MOVE_DETOUR_BACK      = 0x4000000, // detour: backs off from the blocked way
        MOVE_DETOUR_SEARCH    = 0x8000000, // detour: looks for a spot to the side
        MOVE_DETOUR_SIDE      = 0x10000000, // detour: walks to that spot
        MOVE_DETOUR_ALL       = 0x1E000000,
        MOVE_STEP_ASIDE       = 0x20000000, // too close to the leader, steps away
        MOVE_FIRST_TICK       = 0x80000000, // mPrevLeaderPos is not set yet
    };

    // name-guess: bits of mWayFlags, named after their use.
    enum WayFlag {
        WAY_LEADER_CLIMBS    = 0x1,
        WAY_CLIMBING         = 0x2, // we climb
        WAY_ADJUST           = 0x4, // steerToGoal corrects the distance
        WAY_CLIMB_POS_SET    = 0x8, // mClimbPos is chosen
        WAY_STEER_LEVEL      = 0x10, // the last steer direction was level
        WAY_ADJUST_CLOSER    = 0x20, // with WAY_ADJUST: comes closer, without it backs off
        WAY_CLIMB_HEIGHT_SET = 0x40, // mClimbPos.y is chosen
        WAY_HOLD_STEER_DIR   = 0x80, // steer along mHeldSteerDir
        WAY_ONE_CLIMBS       = 0x100, // the leader or we climb
        WAY_SAFE_SPOT_FOUND  = 0x200, // mSafeSpot is valid
        WAY_PROBED           = 0x400, // probeGroundAhead ran in this tick
        WAY_NO_GROUND        = 0x800, // it found no ground
        WAY_DAMAGE_FLOOR     = 0x1000, // it found ground that hurts
        WAY_SAFE_TOO_FAR     = 0x2000, // until the leader is within 5 units
        WAY_SAFE_SPOT_ACTIVE = 0x4000, // updateSafeSpot uses mSafeSpot
        WAY_SAFE_WAITS       = 0x8000, // the same as WAY_SAFE_TOO_FAR, for this tick
        WAY_AT_SAFE_SPOT     = 0x10000, // reached it
        WAY_SLOW_DOWN        = 0x20000, // turns away from a ledge
        WAY_NO_ROUTE         = 0x40000, // updateWalk found no way
        WAY_BEHIND_OTHER     = 0x80000, // another member walks in front of us, start later
    };

    // --- CtrlMovePC own fields ---
    u32 mMoveFlags;              // 0x4C MoveFlag
    u32 mWayFlags;              // 0x50 WayFlag
    ml::CVec3 mGoal;           // 0x54 where to walk
    ml::CVec3 mLeaderPos;            // 0x60 position of the leader
    ml::CVec3 mPrevLeaderPos;  // 0x6C the same, one tick ago
    ml::CVec3 mLeaderDir;      // 0x78 unit vector towards the leader
    ml::CVec3 mLeaderDelta;    // 0x84 way to the leader
    ml::CVec3 mFacing;         // 0x90 direction of the walk
    ml::CVec3 mClimbPos;       // 0x9C where the leader started to climb or swim
    ml::CVec3 mStillPos;       // 0xA8 our position when we last moved
    ml::CVec3 mLeaderStillPos; // 0xB4 position of the leader when he last moved
    ml::CVec3 mDetourPos;      // 0xC0 side spot of a detour (updateWalk)
    ml::CVec3 mFixedGoal;      // 0xCC goal while MOVE_FIXED_GOAL is set
    ml::CVec3 mFarPos;         // 0xD8 start of the last 15 units we walked while far from the leader
    ml::CVec3 mHeldSteerDir;   // 0xE4 direction that steerToGoal keeps for 60 ticks
    ml::CVec3 mSafeSpot;       // 0xF0 spot off the damage floor (updateSafeSpot)
    f32 mLeaderDist;           // 0xFC distance to the leader
    f32 mLeaderRotY;           // 0x100 heading of the leader
    f32 mDetourRotY;           // 0x104 heading of the blocked walk (updateWalk detour)
    int (CtrlMovePC::*mStateFunc)(); // 0x108
    CfObjectActor* mLeader;    // 0x114
    CfObjectActor* mObject;    // 0x118 controlled actor
    CWalkerNode* mLeaderWalker; // 0x11C walk node that starts from the leader
    s16 mLeaderSide;           // 0x120 side of the leader to walk on, 1 or 2
    s16 mPartySlot;            // 0x122 our place in the party, 1 or 2
    void clearCounters() { // name-guess
        mStillTicks = mShortStallTicks = mLongStallTicks = mDetourTicks = mStartDelay =
            mNearFastTicks = mUnusedTicks = mApproachTicks = mBattleStillTicks = mFarTicks =
            mFarStillTicks = mLeaderJumpTicks = mNoGroundTicks = mNoRoomTicks = mHoldSteerTicks =
            mClimbTicks = mSafeSpotProbe = mWarpPause = 0;
    }

    // name-guess: counters of updates.
    s16 mStillTicks;           // 0x124 within a unit of mStillPos
    s16 mShortStallTicks;      // 0x126 stands still although it should walk, up to the jump (checkShortStall)
    s16 mLongStallTicks;       // 0x128 the same, up to waitForLeader (checkLongStall)
    s16 mDetourTicks;          // 0x12A something is in the way, or of the detour
    s16 mStartDelay;           // 0x12C the second member starts later
    s16 mNearFastTicks;        // 0x12E MOVE_NEAR_FAST
    s16 mUnusedTicks;          // 0x130 only cleared
    s16 mApproachTicks;        // 0x132 since the goal was picked
    s16 mBattleStillTicks;     // 0x134 stuck far from the leader in battle
    s16 mFarTicks;             // 0x136 far from the leader; updateReposition: spots tried
    s16 mFarStillTicks;        // 0x138 far from him and within 15 units of mFarPos
    s16 mLeaderJumpTicks;      // 0x13A he jumps
    s16 mNoGroundTicks;        // 0x13C no ground ahead and no way
    s16 mNoRoomTicks;          // 0x13E cannot step aside
    s16 mHoldSteerTicks;       // 0x140 left to keep mHeldSteerDir
    s16 mClimbTicks;           // 0x142 stuck while climbing, or on the way to the wall (climbOn)
    s16 mSafeSpotProbe;        // 0x144 next probe of updateSafeSpot
    s16 mWarpPause;            // 0x146 left until the next reposition
};

} // namespace cf

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

namespace cf { struct CfSpawnPose; }







