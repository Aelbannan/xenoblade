#pragma once
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include <types.h>
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CtrlBase.hpp"
#include <nw4r/math/math_types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CMat33.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

namespace cf {
class CtrlAct;
class CfObjectActor;
class CBattleState;
struct CBattleStateEntry;
struct CBattleStateGem;
class CActorParamSkillTable;
struct CActorMove;
struct CActorStats;
struct CActorStatRates;
} // namespace cf
using cf::CBattleState;
using cf::CBattleStateEntry;
using cf::CBattleStateGem;
using cf::CActorParamSkillTable;
using cf::CActorMove;
using cf::CActorStats;
using cf::CActorStatRates;

// State of the movement action a CtrlAct is running.
struct CtrlActFlags {
    u32 mKind : 4;              // ActionKind
    u32 mPhase : 2;             // Phase
    u32 mMoveDir : 2;           // MoveDir, relative to the way to mCentre
    u32 mParam : 8;             // distance in metres (back off, approach)
    u32 mIsActive : 1;
    u32 mHasHeading : 1;        // moveAroundCentre has set the move angle
    u32 mIsMovingSideways : 1;  // moveAroundCentre moves to the left or right
    u32 mWait : 8;              // name-guess: updates left to wait next to the target (walkToTarget)
    u32 : 5;

    enum MoveDir {
        MOVE_DIR_LEFT = 0,
        MOVE_DIR_RIGHT = 1,
        MOVE_DIR_AHEAD = 2,
        MOVE_DIR_BACK = 3
    };

    enum Phase {
        CTRL_ACT_PHASE_SETUP = 0,
        CTRL_ACT_PHASE_UPDATE = 1
    };

    enum ActionKind {
        CTRL_ACT_KIND_NONE = 0,
        CTRL_ACT_KIND_CIRCLE = 1,  // circle the target
        CTRL_ACT_KIND_BACK_OFF = 2,  // back off by mParam metres
        CTRL_ACT_KIND_APPROACH = 3,  // approach to mParam metres
        CTRL_ACT_KIND_FLEE = 4,  // run away from the target for 2 s (AI_ACTION_PURSUE)
        CTRL_ACT_KIND_GO_BESIDE = 5,  // circle to its side
        CTRL_ACT_KIND_GO_BEHIND = 6,  // circle to its back
        CTRL_ACT_KIND_WARP_BEHIND = 7,  // appear behind it
        CTRL_ACT_KIND_STOP = 8,
        CTRL_ACT_KIND_FOLLOW_LEADER = 9,  // walk to player 0 for 2 s
        CTRL_ACT_KIND_SWAY = 10  // sway for 2 s (BATTLE_STATUS_SWAY)
    };
};

namespace cf { struct CAIActionSlot; }

// cf::CtrlAct: runs the queued AI actions of an actor and the movement they need. Base of
// CtrlEnemy, CtrlPc and CtrlRemote.
namespace cf {
class CtrlAct : public CtrlBase {
public:
    CtrlAct(CfObjectMove* owner);
    virtual ~CtrlAct() {}

    // 0x14 (CActInput::isTurnAllowed): no movement action runs.
    virtual bool isTurnAllowed();
    virtual void runNextAction();                                          // 0x58
    virtual void interactTarget();                                          // 0x5C
    virtual void approachActionTarget();                                          // 0x60
    virtual int computeAimVec(ml::CVec3* out, u8* outStraight, const ml::CVec3* goal,
                              int lerp, int straight);                         // 0x64
    virtual int findPlaceAway(ml::CVec3* out, const ml::CVec3* target);         // 0x68
    virtual int calcSwayDir(ml::CVec3* out);                             // 0x6C
    virtual bool canWalkTo(ml::CVec3* goal, int straight);                // 0x70
    virtual bool canUseRoutes();                         // 0x74
    virtual int runAttack(CAIActionSlot* entry);                  // 0x78
    virtual int runArtsAttack(CAIActionSlot* entry);                  // 0x7C
    virtual int selectElementArts() { return 1; }                                    // 0x80
    virtual void setArtsBranch() {}                                              // 0x84
    virtual int updateMoveAct();                                           // 0x88
    virtual void decideAction() = 0;                                       // 0x8C

    // The movement actions.
    void startMoveAct(u32 kind, int param);
    int moveAroundCentre(CfObjectActor* target);
    void circleTarget();
    void backOff();
    void startAround(cf::CfObjectActor* target, f32 timer, f32 range);
    f32 getHeadingFromCentre();
    bool isNearHeading(f32 offset, f32 half);
    f32 getOwnerRunSpeed();
    f32 getMoveRatio();
    bool isStuck();
    CfObjectActor* getTargetActor();
    void turnTowards(const ml::CVec3& dir);
    // name-guess (the base declares getInputRate for the same member)
    f32 getMoveRate() const { return mMoveRate; }
    bool isStepUnsafe(const ml::CVec3& dir);
    bool isSpotUnsafe(ml::CVec3& pos);
    void approachTarget();
    void fleeFromTarget();
    void goBeside();
    void goBehind();
    void warpBehind();
    void swayAround();
    void pickCircleDir();
    void stopAct();
    void haltAct();
    void setRateByKind(f32 pcRate, f32 otherRate);
    void resetApproach();
    void pickNearerDir();
    void walkToTargetEne(ml::CVec3* pos);
    bool isMoveBlocked();
    int checkGroundAhead(int unused);
    void walkToTarget(ml::CVec3* pos, CfObjectActor* targetActor, int cannotMove);

    // name-guess: bits of mStateFlags, named after their use.
    enum StateFlag {
        STATE_CLEAR_LINE = 0x1, // no wall between it and the target
        STATE_GROUND_AHEAD = 0x2, // checkGroundAhead found ground
        STATE_GROUND_HURTS = 0x4,
        STATE_GROUND_TOO_DEEP = 0x8, // the water there is too deep
        STATE_GROUND_ALL = 0xE,
        STATE_FOLLOW_LEADER = 0x10,
        STATE_NO_ROUTE = 0x20,
        STATE_ON_DETOUR = 0x40, // walks to mDetourPos
        STATE_DETOUR_FIRST = 0x80, // which is the first point
        STATE_DETOUR_SECOND = 0x100, // the second point
        STATE_SEEK_SECOND = 0x200, // looks for the second point
        STATE_DETOUR_ALL = 0x3C0,
        STATE_SHORT_PROBE = 0x400, // the next look ahead is the shorter one, 1.2 units instead of 1.6
        STATE_STUCK = 0x800,
        STATE_WAITING = 0x1000, // next to the target
        STATE_NEVER_MOVES = 0x2000,
        STATE_CLOSES_IN = 0x8000 // began to walk: gets nearer than it has to, while mCloseInTimer runs
    };

    // 0x30-0x5B: the running movement action, cleared as one block when it ends.
    ml::CVec3 mCentre;          // 0x30 point the action moves around, or its goal
    ml::CVec3 mLastPos;         // 0x3C position at the last update
    f32 mCentreRotY;            // 0x48 heading of the target when the action began
    f32 mStartHeading;          // 0x4C heading from mCentre to the actor when the action began
    f32 mTurnRange;             // 0x50 angle to circle, in radians
    f32 mActTimer;              // 0x54 seconds left (or passed: follow the leader)
    CtrlActFlags mAct;          // 0x58

    CfObjectActor* mActor;     // 0x5C actor this controller moves
    ml::CVec3 mDetourPos;       // 0x60 point to walk to first (walkToTarget)
    f32 mBlockedRotY;           // 0x6C heading of the actor when it was blocked
    f32 mSmoothRate;            // 0x70 eased move rate of slow walkers (approachActionTarget)
    u16 mStateFlags;            // 0x74 StateFlag
    // 0x76 updates left of STATE_CLOSES_IN: to 0.7 of the reach, otherwise 0.9 (approachActionTarget)
    s16 mCloseInTimer;
    u8 mWallCheckTimer;         // 0x78 updates until the next wall check (walkToTargetEne)
    u8 mNoGroundFrames;         // 0x79 updates without ground ahead
    u8 mFollowFrames;           // 0x7A updates spent following the leader
    u8 mStuckFrames;            // 0x7B
};
} // namespace cf

