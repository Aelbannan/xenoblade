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

class CtrlMovePC : public CtrlMoveBase {
public:
    CtrlMovePC(void* owner, void* obj);

    void releaseTaskReset();
    void condFullReset(int flag);
    void resetAndSetPos(const ml::CVec3* pos);
    void topTickDispatch();

    // state functions (dispatched through mStateFunc)
    int tickCounterWrap();
    int flagTransitionReset();
    int facingSinCosUpdate();
    int counterFacingUpdate();
    void func_8019A9C4();
    int updateWalk();
    int enterApproach();
    int updateApproach();
    int updateTop();
    int steerToGoal();
    int updateFollow();
    int updateReposition();
    void tickState();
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
    char mPad104[0x4];         // 0x104..0x107
    int (CtrlMovePC::*mStateFunc)();  // 0x108 state dispatch ptmf (12 bytes)
    CfObjectActor* mPlayer;    // 0x114 party leader actor
    CfObjectActor* mObject;    // 0x118 controlled actor
    UnkClass_8047E064* mTask;  // 0x11C active move task (pool node)
    s16 mShort120;             // 0x120
    s16 mShort122;             // 0x122
    s16 mArr124[18];           // 0x124..0x146
};

// Object referenced by CtrlMovePC::mpSomePtr (u16 at +0x22).
struct CfBase30Obj {
    u8 pad_00[0x22];
    u16 mLimit;               // 0x22 walk step limit (name-guess: shared walker layout in code_8047D2AC.cpp; initScnDefaults sets 4)
};

// Embedded move-object slots (CfObjectActor's CfObjectMove base at +0x3E9C) are
// called as real virtuals; retail slot map (verified against the CfObjectPc
// vtable group at lbl_eu_80529DA0):
//   +0x8C CfObject::UVF15 (float)      +0xAC CfObject::UVF23 (CVec3*)
//   +0xA8 CfObject::UVF22 (const vec*) +0xC8 CfObject::UVF30 (float)
//   +0x110 CfObject::UVF48 (void*)     +0x168 CfObject::UVF70 (float)
//   +0x0C CObjectState::UVF2 (int)     +0x4C CObjectParam::UVF5 (BOOL)
// Full-actor slots: +0x5B4 CfObjectActor::UVF6, +0x128 CActorParam::UVF37.

} // namespace cf

// C-linkage imports used by this TU (retail names, defined in CtrlMoveBase).
extern "C" {
void PSVECNormalize(const Vec* a, Vec* b);
int  moveBaseUpdate(void* self, ml::CVec3* out, ml::CVec3* pos, int a, int b);
void moveBaseChase(cf::CtrlMovePC* self, ml::CVec3* a, const ml::CVec3* b);
void moveBaseLerp(cf::CtrlMovePC* self, ml::CVec3* v);

// Additional engine helpers (retail C names).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
void Warning__Q24nw4r2dbFPCciPCce(const char* file, int line, const char* fmt, ...);
}

namespace cf { struct CfPartyInfo; }




// lbl_eu_80663E28 is declared by kyoshin/cf/object/CfObjectMove.hpp (canonical
// non-const form); do not redeclare here.

// Wall-steer helper shared with CtrlMoveEne (retail name).

// ptmf constants for state transitions (12-byte ptr-to-member triples).
extern int (cf::CtrlMovePC::*const lbl_eu_80532CA4)();
extern int (cf::CtrlMovePC::*const lbl_eu_80532CB0)();
extern int (cf::CtrlMovePC::*const lbl_eu_80532CBC)();

// nw4r assert strings.

// C++-linkage global (mangles to isGlobalCamFlagSet__Fi).



// The 20 retail functions (placeholder symbols). Implemented in CtrlMovePC.cpp.
extern "C" {












}
