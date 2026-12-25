#pragma once
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/code_801F3BE0.hpp"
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
    ml::CVec3 mVec54;          // 0x54 goal position
    ml::CVec3 mPos;            // 0x60 current position
    ml::CVec3 mVec6C;          // 0x6C previous position
    ml::CVec3 mVec78;          // 0x78 approach direction
    ml::CVec3 mVec84;          // 0x84 scratch delta
    ml::CVec3 mVec90;          // 0x90 sin/cos facing
    ml::CVec3 mVec9C;          // 0x9C
    ml::CVec3 mVecA8;          // 0xA8
    ml::CVec3 mVecB4;          // 0xB4
    ml::CVec3 mVecC0;          // 0xC0
    ml::CVec3 mVecCC;          // 0xCC
    ml::CVec3 mVecD8;          // 0xD8
    ml::CVec3 mVecE4;          // 0xE4 (recovered from steerToGoal)
    ml::CVec3 mVecF0;          // 0xF0 follow-mode candidate spot
    f32 mDistFC;               // 0xFC
    f32 mFloat100;             // 0x100
    f32 mFloat104;             // 0x104 heading of the blocked walk (updateWalk detour)
    int (CtrlMovePC::*mStateFunc)();  // 0x108 state dispatch ptmf (12 bytes)
    CfObjectActor* mPlayer;    // 0x114 party leader actor
    CfObjectActor* mObject;    // 0x118 controlled actor
    CWalkerNode* mTask;  // 0x11C active move task (pool node)
    s16 mShort120;             // 0x120
    s16 mShort122;             // 0x122
    // name-guess. Written as one chain of assignments, a loop changes the code.
    void clearCounters() {
        mArr124[0] = mArr124[1] = mArr124[2] = mArr124[3] = mArr124[4] = mArr124[5] =
            mArr124[6] = mArr124[7] = mArr124[8] = mArr124[9] = mArr124[10] = mArr124[11] =
            mArr124[12] = mArr124[13] = mArr124[14] = mArr124[15] = mArr124[16] = mArr124[17] = 0;
    }

    s16 mArr124[18];           // 0x124..0x146
};

} // namespace cf

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

namespace cf { struct CfSpawnPose; }





// nw4r assert strings.

// C++-linkage global (mangles to isGlobalCamFlagSet__Fi).


