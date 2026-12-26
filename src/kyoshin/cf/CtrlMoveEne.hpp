#pragma once
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include <nw4r/math/math_triangular.h>
#include <monolib/math/CVec3.hpp>
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf {


// One point of the route of an enemy.
struct CfMoveSubEntry {
    // name-guess: bits of mFlags, named after their use.
    enum PointFlag {
        POINT_TURN_BACK = 0x4, // go backwards from here
        POINT_ACTION = 0x8, // plays ACTION_ON_ROUTE
        POINT_IDLE = 0x10, // play an idle animation
        POINT_WANDER = 0x20, // wander around it for mPatTime
        POINT_STAY = 0x80, // stay here
        POINT_CALL = 0x200, // call point, not part of the route
        POINT_NO_DETOUR = 0x400,
        POINT_WEAVE = 0x8000 // bdat "line_type": weave on the way
    };

    ml::CVec3 mPos;             // 0x00 bdat "posX"/"posY"/"posZ" columns
    u16 mFlags;                 // 0x0C PointFlag, bdat "p_type"
    u8 mWaitTime;               // 0x0E bdat "wait_time" column (x30 frames into mStepTimer)
    u8 mPatTime;                // 0x0F bdat "pat_time" column (x30 frames into mListTimer)
    f32 mPatR;                  // 0x10 bdat "patR" column
};


class CtrlEnemy;

class CtrlMoveEne : public CtrlMoveBase {
public:
    CtrlMoveEne(CtrlEnemy* owner);
    virtual void initMove();
    bool hasNoParty(CfObjectEne* enemy);  // name-guess

    // Start the owner's turn action unless its model is out of sight (SCN_MODEL_CULLED).
    void startMoveAnim(CfObjectMove* obj);  // name-guess
    // Turn the owner to `angle` (radians) with its turn action.
    void faceAngle(f32 angle);              // name-guess

    // name-guess: bits of mStateFlags, named after their use.
    enum StateFlag {
        STATE_HOLD = 0x1, // stands still until the turn it started is over (checkTurnHold)
        STATE_HAS_CALL_POINT = 0x2, // mGoalPos is a call point
        STATE_IN_GROUP = 0x4, // follows a group leader
        STATE_PLAYS_ACTION = 0x8, // plays ACTION_ON_ROUTE
        STATE_CALLED = 0x10, // came because another enemy called
        STATE_HAS_GOAL = 0x20, // mPosition is the goal of the walk
        STATE_FIXED = 0x40, // keeps its place and heading (ACTOR_FLAG_FIXED)
        STATE_IDLE_WANTED = 0x80, // an idle animation is to be played
        STATE_IDLE_DELAYED = 0x100, // and mAnimDelayTimer runs
        STATE_PUT_IN_FORMATION = 0x200, // is put on its place in the formation
        STATE_AT_EDGE = 0x400, // stands still for mEdgeHoldTimer
        STATE_STAYS_NEAR = 0x800, // leaves the battle early
        STATE_RETURNING = 0x1000, // on the way home
        STATE_RESET_AT_HOME = 0x2000, // in battle again with RETURNING: end the return
        STATE_CALL_WAITING = 0x4000, // mCallTargetId is the target of a call, not taken yet
        STATE_CALLING = 0x8000, // runs to the call point
        STATE_PERCHED = 0x10000, // rests at its pop point (mPerchMode)
        STATE_SEEKS_DETOUR = 0x20000, // looks for a way around
        STATE_ON_DETOUR = 0x40000, // walks to mDetourPos
        STATE_DETOUR_ALL = 0x60000,
        STATE_CHECKS_STUCK = 0x80000, // the next look ahead checks for being stuck
        STATE_TURNS_FIRST = 0x100000, // turns on the spot before it walks
        STATE_FLYER_GROUNDED = 0x800000, // a flyer on the ground
        STATE_SIZE_READ = 0x1000000, // mRadiusGoal is set from the size of the enemy
        STATE_STUCK = 0x2000000, // in battle and does not get on: its collision radius shrinks to 0.7f for 90 frames
        STATE_LEAVE_BATTLE = 0x4000000,
        STATE_IN_BATTLE = 0x8000000,
        STATE_MOVING = 0x10000000, // walks its route or calls
        STATE_AT_HOME = 0x20000000, // back at home, waits
        STATE_FELL = 0x40000000, // fell deep, mFallFrames runs
        STATE_FIRST_PLACE = 0x80000000, // has no first place in the formation yet
        // cleared by every update in battle
        STATE_ENDED_BY_BATTLE = STATE_IDLE_WANTED | STATE_IDLE_DELAYED | STATE_CALL_WAITING | STATE_CALLING |
            STATE_DETOUR_ALL | STATE_CHECKS_STUCK | STATE_TURNS_FIRST | STATE_FLYER_GROUNDED | STATE_FIRST_PLACE
    };

    // name-guess: bits of mMoveFlags, set once from the enemy tables.
    enum MoveFlag {
        MOVE_NO_SNAP = 0x1, // bdat "snap" is 0
        MOVE_NEVER_RETURNS = 0x2, // never returns home by itself (bdat "avoid" 0xFF)
        MOVE_ANY_DISTANCE = 0x4, // fights at any distance from home ("avoid" 0xFE)
        MOVE_FLIES = 0x8,
        MOVE_LEANS = 0x10, // sets ANIM_LEAN
        MOVE_LEANS_ALONG_HEADING = 0x20, // sets ANIM_LEAN_ALONG_HEADING
        MOVE_SWIMS = 0x40,
        MOVE_LEAVES_EARLY = 0x80, // "avoid" 0xFD
        MOVE_AVOID_FC = 0x100, // "avoid" 0xFC: larger range of the party, no steep ground
        MOVE_AVOIDS_STEPS = 0x200, // a step down counts as an edge (bdat "posATR" 5)
        MOVE_AVOID_FB = 0x400, // "avoid" 0xFB: range of the party is mAvoidDistSq
        MOVE_AT_PLACE = 0x800 // stands at its place
    };

    // name-guess: values of mMoveMode.
    enum MoveMode {
        MODE_STAND = 0,
        MODE_ROUTE = 1,
        MODE_WANDER = 2,
        MODE_FORMATION = 3
    };

    // name-guess: bits of mRateFlags.
    enum WanderFlag {
        WANDER_ON_CIRCLE = 0x1,
        WANDER_LEFT = 0x2, // circles to the left
        WANDER_CIRCLE_ALL = 0x3,
        WANDER_STARTED = 0x4, // just started
        WANDER_AHEAD = 0x8 // the first point is straight ahead
    };

    // name-guess: bits of mListFlags.
    enum ListFlag {
        LIST_BACKWARDS = 0x1, // walks the route backwards
        LIST_WEAVES = 0x2, // turned to a side
        LIST_AT_ENTRY = 0x4, // wanders around an entry
        LIST_HAS_CALL_POINT = 0x8,
        LIST_CALL_ACTION = 0x10, // ACTION_ON_ROUTE at the call point
        LIST_CALL_IDLE = 0x20, // idle animation at the call point
        LIST_NO_DETOUR = 0x40, // goes straight to the entry
        LIST_SLOW_TURN = 0x80, // while mSlowTurnTimer runs
        LIST_NO_WAIT = 0x100 // does not wait at the entry
    };

    // name-guess: bits of mFormationFlags.
    enum FormationFlag {
        FORMATION_KEEPS_GOAL = 0x1, // for mGoalHoldFrames updates
        FORMATION_SPOT_FREE = 0x2, // no other member is at the place of mSpotSeed
        FORMATION_PUT_ON_PLACE = 0x4, // is put on its place at once
        FORMATION_ARRIVED = 0x8,
        FORMATION_REST_NOT_SET = 0x10, // mRestTimer is not set yet
        FORMATION_HALTED = 0x20,
        FORMATION_STUCK = 0x40, // halted because it was stuck
        FORMATION_SLOW_TURN = 0x80, // while mTurnTimer runs
        FORMATION_LEADER_RATE = 0x100, // keeps mLeaderRate for mLeaderRateTimer
        FORMATION_HAS_PLACE = 0x200,
        FORMATION_CATCHES_UP = 0x400
    };

    // 0x4C-0x77: data of the current movement state.
    union {
        f32 mHeading;                  // 0x4C UpdateMoveHeading: heading to keep

        // UpdateWander and UpdateCircleWander
        struct {
            u32 mRateFlags;            // 0x4C WanderFlag
            u32 mRateSel;              // 0x50 "move_type": index into sRateSelectors
            s32 mRateTimer;            // 0x54 frames left at the current rate
            f32 mRate;                 // 0x58
            f32 mProbeRadius;          // 0x5C "rndwalkR": distance from home
            f32 mCircleRadius;         // 0x60
        };

        // StepMoveList, StepMoveEntry and RunToCallPoint
        struct {
            ml::CVec3 mGoalPos;        // 0x4C call point
            s16 mMoveEntryCount;       // 0x58 used entries of mMoveEntries
            s16 mCurrMoveEntryIndex;   // 0x5A
            u32 mListSel;              // 0x5C "move_type": index into sRateSelectors
            s32 mStepTimer;            // 0x60 frames to wait
            f32 mWeaveTarget;          // 0x64 angle off the straight way to turn to
            f32 mWeaveAngle;           // 0x68 current angle off the straight way
            f32 mListRate;             // 0x6C
            u16 mListFlags;            // 0x70 ListFlag
            u16 mListTimer;            // 0x72 frames left at an entry or to the next weave
            s16 mSlowTurnTimer;        // 0x74
        };

        // UpdateFormation
        struct {
            ml::CVec3 mStallPos;       // 0x4C where mStallTimer started to count
            u16 mFormationFlags;       // 0x58 FormationFlag
            u16 mGoalHoldFrames;       // 0x5A updates the goal has been kept
            u32 mSpotSeed;             // 0x5C random place around the leader (free formation)
            f32 mOwnRate;              // 0x60 walk speed of this enemy
            f32 mFollowRate;           // 0x64 current rate, eased
            f32 mLeaderRate;           // 0x68 last rate of the leader
            s16 mSpotTimer;            // 0x6C updates to keep the place of mSpotSeed
            s16 mRestTimer;            // 0x6E updates to stay before following again
            s16 mStallTimer;           // 0x70 updates near mStallPos, or left to halt
            s16 mTurnTimer;            // 0x72
            s16 mLeaderRateTimer;      // 0x74 updates to keep mLeaderRate
            s16 mGoalTries;            // 0x76 tries to find a first place
        };
    };
    CfMoveSubEntry mMoveEntries[8];    // 0x78 route
    u8 pad_118[0x12C - 0x118];         // 0x118 (never touched)
    void (CtrlMoveEne::*mMoveHook)();  // 0x12C current movement state
    ml::CVec3 mLastPos;                // 0x138 where mStuckFrames or mStationaryFrames started to count
    ml::CVec3 mReturnPos;              // 0x144 home
    ml::CVec3 mDetourPos;              // 0x150
    int mCallTargetId;                 // 0x15C object to call the others against
    f32 mTargetHeight;                 // 0x160 height to fly at
    f32 mApproachHeight;               // 0x164 height to fly at in battle
    f32 mGiveUpTimer;                  // 0x168 frames on the way home, then at home
    f32 mAvoidDistSq;                  // 0x16C bdat "avoid", squared: distance from home at which it leaves the battle (default 50)
    f32 mRadiusGoal;                   // 0x170 name-guess: collision radius by the size of the enemy
    f32 mRadius;                       // 0x174 name-guess: collision radius now, eases to its goal
    f32 mFallFrames;                   // 0x178
    u32 mStateFlags;                   // 0x17C StateFlag
    u32 mMoveFlags;                    // 0x180 MoveFlag
    u16 mStuckFrames;                  // 0x184 updates spent near mLastPos (up to 60); on the way home: updates since it left
    u16 mWalkFrames;                   // 0x186 updates on the way to a goal (up to 600)
    s16 mAnimDelayTimer;               // 0x188 updates until the delayed idle animation
    u16 mDetourTimer;                  // 0x18A updates until the next look ahead, tries of a detour
    u16 mMoveMode;                     // 0x18C MoveMode
    s16 mPerchMode;                    // 0x18E name-guess: a flyer rests at its pop point until a battle: 1 POP_APPEAR,
                                       // 2 POP_ACT_1, 3 POP_ACT_1_LOOP, 0 it does not
    u16 mPlayersAwayFrames;            // 0x190 updates without a player in range
    s16 mApproachHeightTimer;          // 0x192 updates to keep mApproachHeight
    s16 mEdgeHoldTimer;                // 0x194 updates to stand still at an edge
    s16 mLeaderLeftFrames;             // 0x196 updates since the leader left the battle
    s16 mBattleFrames;                 // 0x198 updates in battle (up to 300)
    u8 pad_19A[2];                     // 0x19A (never touched)
    f32 mStationaryFrames;             // 0x19C frames spent near mLastPos in battle, then those of STATE_STUCK

    // Rate selectors (sRateSelectors).
    void rateStop(s32* waitFrames, f32* rate);    // rate 0.0f
    void rateWalk(s32* waitFrames, f32* rate);
    void rateWalkWait300(s32* waitFrames, f32* rate);
    void rateWalkWait600(s32* waitFrames, f32* rate);
    void rateWalkWait900(s32* waitFrames, f32* rate);
    void rateRun(s32* waitFrames, f32* rate);    // rate 1.0f
    void rateRunWait300(s32* waitFrames, f32* rate);
    void rateRunWait600(s32* waitFrames, f32* rate);
    void rateRunWait900(s32* waitFrames, f32* rate);
    void rateRun20(s32* waitFrames, f32* rate);
    void rateRun30Wait300(s32* waitFrames, f32* rate);
    void rateRun40Wait600(s32* waitFrames, f32* rate);
    void rateRun50Wait900(s32* waitFrames, f32* rate);
    void rateWalkPlayAnim20(s32* waitFrames, f32* rate);
    void rateRun30PlayAnim10(s32* waitFrames, f32* rate);

    // Walk speed as a share of the run speed.
    inline f32 getMoveRate();

    // Movement states.
    void callToTarget(int flag, int actorId);
    void startMoveHeading();
    void startWander();
    void startMoveList();
    void startCircleWander();
    void startFormation();
    int checkCall();
    int checkTurnHold();
    bool isStuckAtPos();
    void finishReturn(CfObjectEne* obj);
    bool isDisabled();                                                  // name-guess
    int checkStationary(f32 frameStep);                                // name-guess
    int checkFallDeath(CfObjectEne* obj, CActParamAnimGame* anim);     // name-guess
    int checkHoldBattle(CfObjectEne* obj, CActParamAnimGame* anim);    // name-guess
    void calcGoalDirection(ml::CVec3* dir);  // name-guess

    void InitMoveHook();
    void InitMoveList();
    // Updates of the movement states (mMoveHook).
    void UpdateMoveHeading();
    void UpdateWander();
    void UpdateCircleWander();
    void StepMoveList();
    void StepMoveEntry();
    void RunToCallPoint();
    void UpdateFormation();
    int pickPointAround(ml::CVec3* out, const ml::CVec3* center, f32 distRange, f32 distMin, int isAhead);
    void updateAnimFlags(CfObjectEne* obj, int active, u32 keep);
    void dispatchMoveHook();
    void UpdateBattleAI();
    void releaseMoveNode();
    void updateBattleMove();
    int tryStartCall(int targetId);
    void requestLeaveBattle();
    int takeCalledTarget();
    void TickMoveControl();
    int walkWithDetour(ml::CVec3* out, f32 dist);
    void walkToGoalWithDetour(ml::CVec3* out, const ml::CVec3* src, f32 dist);
    void startReturn(CfObjectEne* obj, int flag);
    int updateReturn();
};

} // namespace cf

inline f32 cf::CtrlMoveEne::getMoveRate() {
    return *mCtrl->getMove()->getRunSpeed()
               ? mCtrl->getMove()->getWalkSpeedRatio()
               : 0.0f;
}

#include "monolib/coli/ColiShape.hpp"
cf::CfPartyInfo* findPartyInfo(u32 id);
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

extern const f32 sMoveAlignCosThreshold;
