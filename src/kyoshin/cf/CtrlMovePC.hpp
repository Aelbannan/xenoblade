#pragma once
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"

// MWCC pointer-to-member-function (12 bytes). Layout matches Runtime/ptmf.c:
//   this_delta @+0, v_offset @+4, f_data @+8.
// Retail stores the triple at +0x108/+0x10C/+0x110 and dispatches via
// __ptmf_scall (r12=&ptmf, r3=this) / tests via __ptmf_test.
struct PTMF {
    int this_delta;
    int v_offset;
    int f_data;
};

namespace cf {

// CtrlMovePC - player-character movement controller (state machine).
//
// Derived from CtrlMoveBase (base occupies 0x00..0x4B; secondary vtable at
// 0x48 is overwritten by the derived ctor). Own fields begin at 0x4C.
// mStateFunc (0x108) is a ptmf updated on transitions and dispatched per tick.
// Layout recovered from the retail ctor and the state update functions.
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
    void func_8019A9C4();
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
    // name-guess. Retail stores the counters from the last to the first, as one chain of
    // assignments does; a loop gives other code.
    void clearCounters() {
        mArr124[0] = mArr124[1] = mArr124[2] = mArr124[3] = mArr124[4] = mArr124[5] =
            mArr124[6] = mArr124[7] = mArr124[8] = mArr124[9] = mArr124[10] = mArr124[11] =
            mArr124[12] = mArr124[13] = mArr124[14] = mArr124[15] = mArr124[16] = mArr124[17] = 0;
    }

    s16 mArr124[18];           // 0x124..0x146
};

// Embedded move-object slots (CfObjectActor's CfObjectMove base at +0x3E9C) are
// called as real virtuals; retail slot map (verified against the CfObjectPc
// vtable group):
//   +0x8C CfObject::UVF15 (float)      +0xAC CfObject::UVF23 (CVec3*)
//   +0xA8 CfObject::UVF22 (const vec*) +0xC8 CfObject::UVF30 (float)
//   +0x110 CfObject::UVF48 (void*)     +0x168 CfObject::UVF70 (float)
//   +0x0C CObjectState::UVF2 (int)     +0x4C CObjectParam::UVF5 (BOOL)
// Full-actor slots: +0x5B4 CfObjectActor::UVF6, +0x128 CActorParam::UVF37.

} // namespace cf

// C-linkage imports used by this TU (retail names, defined in CtrlMoveBase).
extern "C" {
void PSVECNormalize(const Vec* a, Vec* b);

// Additional engine helpers (retail C names).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
}

namespace cf { struct CfSpawnPose; }





// nw4r assert strings.

// C++-linkage global (mangles to isGlobalCamFlagSet__Fi).



// The 20 retail functions (placeholder symbols). Implemented in CtrlMovePC.cpp.
extern "C" {












}
