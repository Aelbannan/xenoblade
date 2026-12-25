#pragma once
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"

// Parts of a member function pointer.
struct PTMF {
    int this_delta;
    int v_offset;
    int f_data;
};

namespace cf {

// Moves a playable character. The members start at 0x4C, behind CtrlMoveBase; mStateFunc (0x108) is the current state
// function.
class CfObjectActor;
class CfObjectMove;
class CtrlPc;

class CtrlMovePC : public CtrlMoveBase {
public:
    CtrlMovePC(CtrlPc* owner, CfObjectMove* obj);

    void releaseTaskReset();
    void resetState();
    void condFullReset(int flag);
    void resetAndSetPos(const ml::CVec3* pos);
    void topTickDispatch();

    // state functions (dispatched through mStateFunc)
    int tickCounterWrap();
    int flagTransitionReset();
    int facingSinCosUpdate();
    int counterFacingUpdate();
    bool checkSlowStall();
    bool checkLongStall();
    void requestReposition();
    void tickBattle(); // name-guess
    int updateWalk();
    int enterApproach();
    inline bool ensureTask();
    inline void probeGroundAhead(const ml::CVec3& dir);
    inline void releaseTask();
    int updateApproach();
    int updateTop();
    int steerToGoal();
    int updateFollow();
    int updateReposition();
    int tickState();
    f32 probeGoalAngle();
    void updatePairFollow();

    // --- CtrlMovePC own fields ---
    u32 mFlags4C;              // 0x4C state/condition flags
    u32 mFlags50;              // 0x50 secondary flags
    ml::CVec3 mGoal;           // 0x54 where to walk
    ml::CVec3 mPos;            // 0x60 position of the leader
    ml::CVec3 mPrevLeaderPos;  // 0x6C the same, one tick ago
    ml::CVec3 mLeaderDir;      // 0x78 unit vector towards the leader
    ml::CVec3 mLeaderDelta;    // 0x84 way to the leader
    ml::CVec3 mFacing;         // 0x90 direction of the walk
    ml::CVec3 mClimbPos;       // 0x9C where the leader started to climb or swim
    ml::CVec3 mStillPos;       // 0xA8 our position when we last moved
    ml::CVec3 mLeaderStillPos; // 0xB4 position of the leader when he last moved
    ml::CVec3 mDetourPos;      // 0xC0 side spot of a detour (updateWalk)
    ml::CVec3 mFixedGoal;      // 0xCC goal while flag 0x1000 is set
    ml::CVec3 mFarPos;         // 0xD8 start of the last 15 units we walked while far from the leader
    ml::CVec3 mHeldSteerDir;   // 0xE4 direction that steerToGoal keeps for 60 ticks
    ml::CVec3 mPairSpot;       // 0xF0 spot found by updatePairFollow
    f32 mLeaderDist;           // 0xFC distance to the leader
    f32 mLeaderRotY;           // 0x100 heading of the leader
    f32 mDetourRotY;           // 0x104 heading of the blocked walk (updateWalk detour)
    int (CtrlMovePC::*mStateFunc)();  // 0x108 state dispatch ptmf (12 bytes)
    CfObjectActor* mPlayer;    // 0x114 party leader actor
    CfObjectActor* mObject;    // 0x118 controlled actor
    CWalkerNode* mTask;  // 0x11C active move task (pool node)
    s16 mLeaderSide;           // 0x120 side of the leader to walk on, 1 or 2
    s16 mPartySlot;            // 0x122 our place in the party, 1 or 2
    // name-guess. Written as one chain of assignments, a loop changes the code.
    void clearCounters() {
        mCounters[0] = mCounters[1] = mCounters[2] = mCounters[3] = mCounters[4] = mCounters[5] =
            mCounters[6] = mCounters[7] = mCounters[8] = mCounters[9] = mCounters[10] = mCounters[11] =
            mCounters[12] = mCounters[13] = mCounters[14] = mCounters[15] = mCounters[16] = mCounters[17] = 0;
    }

    s16 mCounters[18];         // 0x124..0x146 tick counters: 0 standing still, 3 blocked way, 9 far from the leader, 17 pause between two repositions
};

} // namespace cf

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

namespace cf { struct CfSpawnPose; }





// nw4r assert strings.


