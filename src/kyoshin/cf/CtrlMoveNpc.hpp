#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/cf/CtrlMoveBase.hpp"

namespace cf {
class CtrlNpc;

// CtrlMoveNpc - NPC movement controller. Derived from CtrlMoveBase (base
// occupies 0x00..0x4B, vptr at 0x48; initMove is inherited). Own fields begin at 0x4C; mStateFunc (0x4C) is a ptmf, null by
// default and set to a real state function by beginNpcMove.
//
// The ctor passes the owner pointer straight through to the base ctor
// (retail leaves r4 untouched before the base call).
class CtrlMoveNpc : public CtrlMoveBase {
public:
    CtrlMoveNpc(CtrlNpc* owner);

    int (CtrlMoveNpc::*mStateFunc)();  // 0x4C state dispatch ptmf (12 bytes)
    ml::CVec3 mTargetPos;   // 0x58 movement target (raw-copied from vec) // name-guess: mTargetPos
    u32 mField64;           // 0x64
    f32 mMoveScale;         // 0x68 scale param of beginNpcMove // name-guess: mMoveScale
    f32 mHeadAngleDeg;      // 0x6C paramB of beginNpcMove; tickNpcMove passes it * ml::deg2rad to CommitHeadAngle // name-guess: mHeadAngleDeg
    f32 mApproachSpeed;     // 0x70 rate computed in beginNpcMove, clamped to [0.1,1.0]; tickNpcMove's local `speed` // name-guess: mApproachSpeed
    f32 mMoveRateScale;     // 0x74 from CfObject_getMoveRateScale() in beginNpcMove // name-guess: mMoveRateScale
    u32 mStartFrame;        // 0x78 gCfTEventFrameCounter copied in beginNpcMove // name-guess: mStartFrame
};

// Start a move toward vec (scale / head angle in degrees) and run the per-tick
// state dispatch.
void beginNpcMove(CtrlMoveNpc* ths, const ml::CVec3* vec, f32 scale, f32 paramB);
int NpcMove_DispatchState(CtrlMoveNpc* ths);

} // namespace cf
