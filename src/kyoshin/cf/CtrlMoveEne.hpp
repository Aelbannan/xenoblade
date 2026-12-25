#pragma once
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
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
    ml::CVec3 mPos;             // 0x00 bdat "posX"/"posY"/"posZ" columns
    u16 mFlags;                 // 0x0C bdat "p_type": 0x4 go backwards next, 0x8 play action 0x66, 0x10 idle animation,
                                //      0x20 wander around it, 0x80 stay here, 0x200 call point, 0x400 no detours; 0x8000 "line_type"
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

    // Start the owner's move animation unless the model blocks it (flag 0x10000).
    void startMoveAnim(CfObjectMove* obj);  // name-guess
    // Turn the owner to `angle` (radians) and start its move animation.
    void faceAngle(f32 angle);              // name-guess

    // 0x4C-0x77: data of the current movement state.
    union {
        f32 mHeading;                  // 0x4C UpdateMoveHeading: heading to keep

        // UpdateWander and UpdateCircleWander
        struct {
            u32 mRateFlags;            // 0x4C circling: 1 on the circle, 2 to the left; wandering: 4 just started, 8 first point is straight ahead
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
            // 0x1 goes backwards, 0x2 weaves to a side, 0x4 stays at an entry, 0x8 has a call
            // point, 0x10 plays action 0x66 or 0x20 an idle animation there, 0x40 no detours,
            // 0x80 turns slowly, 0x100 does not wait
            u16 mListFlags;            // 0x70
            u16 mListTimer;            // 0x72 frames left at an entry or to the next weave
            s16 mSlowTurnTimer;        // 0x74
        };

        // UpdateFormation
        struct {
            ml::CVec3 mStallPos;       // 0x4C where mStallTimer started to count
            // 0x1 keeps the goal, 0x2 the place of mSpotSeed is free, 0x4 is put on its place
            // at once, 0x8 arrived, 0x10 mRestTimer not set yet, 0x20 halted, 0x40 because
            // stuck, 0x80 turns slowly, 0x100 keeps mLeaderRate, 0x200 has a place, 0x400
            // catches up
            u16 mFormationFlags;       // 0x58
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
    u8 unk_118[0x12C - 0x118];         // 0x118 (never touched)
    void (CtrlMoveEne::*mMoveHook)();  // 0x12C current movement state
    ml::CVec3 mLastPos;                // 0x138 where mStuckFrames started to count
    ml::CVec3 mReturnPos;              // 0x144 home
    ml::CVec3 mDetourPos;              // 0x150
    int mCallTargetId;                 // 0x15C object to call the others against
    f32 mTargetHeight;                 // 0x160 height to fly at
    f32 mApproachHeight;               // 0x164 height to fly at in battle
    f32 mGiveUpTimer;                  // 0x168 frames on the way home, then at home
    f32 mAvoidDistSq;                  // 0x16C bdat "avoid", squared: distance from home at which it leaves the battle (default 50)
    f32 mSpeedScaleTarget;             // 0x170 by the size of the enemy
    f32 mSpeedScaleSmoothed;           // 0x174
    f32 mFallFrames;                   // 0x178
    // 0x1 held by a talk, 0x2 has a call point, 0x4 follows a group leader, 0x8 plays action
    // 0x66, 0x10 was called, 0x20 has a goal, 0x40 placed by a script, 0x80 idle animation
    // wanted and 0x100 delayed, 0x200 place in the formation, 0x400 stands at an edge,
    // 0x800 leaves the battle early, 0x1000 returning home, 0x2000 reset at home, 0x4000 target
    // of a call waiting, 0x8000 calling, 0x10000 on a part, 0x20000 looking for a detour,
    // 0x40000 on it, 0x80000 checks for being stuck, 0x100000 turning first, 0x800000 flyer
    // on the ground, 0x1000000 size is read, 0x2000000 stuck: full speed, 0x4000000 is to
    // leave the battle, 0x8000000 in battle, 0x10000000 moving, 0x20000000 back at home,
    // 0x40000000 fell, 0x80000000 first place in the formation. (name-guess in part)
    u32 mStateFlags;                   // 0x17C
    // 0x1 bdat "snap" is 0, 0x2 never returns home by itself, 0x4 fights at any distance from
    // home, 0x8 flies, 0x10/0x20 animation flags 0x2000/0x4000, 0x40 swims, 0x80 leaves the
    // battle early (bdat "avoid" 0xFD), 0x100 "avoid" 0xFC, 0x200 a step down is an edge
    // (bdat "posATR" 5), 0x400 "avoid" 0xFB, 0x800 stands at its place
    u32 mMoveFlags;                    // 0x180
    u16 mStuckFrames;                  // 0x184 updates spent near mLastPos (up to 60)
    u16 mWalkFrames;                   // 0x186 updates on the way to a goal (up to 600)
    s16 mAnimDelayTimer;               // 0x188 updates until the delayed idle animation
    u16 mDetourTimer;                  // 0x18A updates until the next look ahead, tries of a detour
    u16 mMoveMode;                     // 0x18C 0 stands, 1 route, 2 wanders, 3 formation
    s16 mPartsMode;                    // 0x18E part it is placed on: 1, 2, 3, or 0 for none
    u16 mPlayersAwayFrames;            // 0x190 updates without a player in range
    s16 mApproachHeightTimer;          // 0x192 updates to keep mApproachHeight
    s16 mEdgeHoldTimer;                // 0x194 updates to stand still at an edge
    s16 mLeaderLeftFrames;             // 0x196 updates since the leader left the battle
    s16 mBattleFrames;                 // 0x198 updates in battle (up to 300)
    u8 unk_19A[2];                     // 0x19A (never touched)
    f32 mStationaryFrames;             // 0x19C

    // Rate selectors (sRateSelectors).
    void rateStop(s32* out1, f32* out2);    // rate 0.0f
    void rateWalk(s32* out1, f32* out2);
    void rateWalkWait300(s32* out1, f32* out2);
    void rateWalkWait600(s32* out1, f32* out2);
    void rateWalkWait900(s32* out1, f32* out2);
    void rateRun(s32* out1, f32* out2);    // rate 1.0f
    void rateRunWait300(s32* out1, f32* out2);
    void rateRunWait600(s32* out1, f32* out2);
    void rateRunWait900(s32* out1, f32* out2);
    void rateRun20(s32* out1, f32* out2);
    void rateRun30Wait300(s32* out1, f32* out2);
    void rateRun40Wait600(s32* out1, f32* out2);
    void rateRun50Wait900(s32* out1, f32* out2);
    void rateWalkPlayAnim20(s32* out1, f32* out2);
    void rateRun30PlayAnim10(s32* out1, f32* out2);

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
    int checkTalkHold();
    int isStuckAtPos();
    void finishReturn(CfObjectEne* obj);
    int isDisabled();                                                  // name-guess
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
               ? mCtrl->getMove()->getRateRatio()
               : 0.0f;
}

#include "monolib/coli/ColiShape.hpp"
cf::CfPartyInfo* findPartyInfo(u32 id);
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

extern const f32 sMoveAlignCosThreshold;
