#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/cf/CtrlMoveBase.hpp"

namespace cf {
class CtrlNpc;

// NPC movement controller: walks its owner to a position (member names are
// guesses). beginMove sets the state function, which clears itself on arrival.
class CtrlMoveNpc : public CtrlMoveBase {
public:
    CtrlMoveNpc(CtrlNpc* owner);

    void tick();
    // Starts a move toward vec; paramB is the head angle in degrees.
    void beginMove(const ml::CVec3* vec, f32 scale, f32 paramB);
    int dispatchState();

    void (CtrlMoveNpc::*mStateFunc)(); // 0x4C null while idle
    ml::CVec3 mTargetPos;   // 0x58
    u32 mField64;           // 0x64
    f32 mMoveScale;         // 0x68
    f32 mHeadAngleDeg;      // 0x6C facing on arrival; 360 or more keeps the walking direction
    f32 mApproachSpeed;     // 0x70 0.1 to 1.0
    f32 mMoveRateScale;     // 0x74
    u32 mStartFrame;        // 0x78 gCfTEventFrameCounter at the start
};

} // namespace cf

void clearNpcRowBitmap();
void refreshNpcRowFlags();

// One bit per row of the map LOD list: set while the row is unusable.
extern u32 sNpcRowUsableBitmap[4];
