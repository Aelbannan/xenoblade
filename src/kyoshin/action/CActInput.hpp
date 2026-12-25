#pragma once
#include <types.h>
#include "monolib/util/flagword.hpp"

// Action-input interface: the controller queried by the action system
// (cf::CtrlBase and its CtrlAct/CtrlEnemy/CtrlNpc/CtrlPc subclasses).
// RTTI typestr "CActInput" (no namespace). Size 0x28.
//
// The ctor only clears the input state; its vptr store is dead (the derived
// ctor overwrites it before any call) and MWCC drops it.
//
// No retail member names survive for the query slots: the names are guesses by
// use, vfuncXX names the vtable offset. The return-0 bodies are inline (their weak copies land in
// the first TU that emits a vtable using them: CtrlEnemy for 0x18..0x54).
// isMoveAngleAbsolute/isTurnAllowed are first defined by cf::CtrlBase. With no out-of-line
// virtual of its own, CActInput's vtable is never emitted (nothing stores it).
class CActInput {
public:
    CActInput()
        : mInputFlags(0), mStickAngle(0.0f), mMoveAngle(0.0f), mFaceAngle(0.0f), mMoveRate(0.0f),
          mActionNo(0), mDamageVariant(2), mActBranch(-1) {}

    virtual ~CActInput() {}            // 0x08
    virtual void updateInput() = 0;    // 0x0C
    virtual int isMoveAngleAbsolute() = 0; // 0x10 0: mMoveAngle is relative to the camera
    virtual u32 isTurnAllowed() = 0;   // 0x14
    virtual int isTargetRequested() { return 0; } // 0x18
    virtual int isRetargetRequested() { return 0; } // 0x1C
    virtual int isTargetCancelled() { return 0; } // 0x20
    virtual int vfunc24() { return 0; } // 0x24
    virtual int vfunc28() { return 0; } // 0x28
    virtual int vfunc2C() { return 0; } // 0x2C
    virtual int vfunc30() { return 0; } // 0x30
    virtual int vfunc34() { return 0; } // 0x34
    virtual int vfunc38() { return 0; } // 0x38
    virtual int vfunc3C() { return 0; } // 0x3C
    virtual int vfunc40() { return 0; } // 0x40
    virtual int isNextTargetRequested() { return 0; } // 0x44
    virtual int isPrevTargetRequested() { return 0; } // 0x48
    virtual int isTalkRequested() { return 0; } // 0x4C
    virtual int isBattleRequested() { return 0; } // 0x50
    virtual int isTboxRequested() { return 0; } // 0x54

    void setMoveRate(f32 rate) { mMoveRate = rate; } // name-guess
    f32 getFaceAngle() { return mFaceAngle; }
    f32 getInputRate() { return mMoveRate; }
    f32 getMoveAngle() const { return mMoveAngle; } // name-guess

    // name-guess: the members are named by use.
    // 1 jump, 2 start mActionNo, 4 battle starts, 8 battle ends, 0x200 stick is moved,
    // moving 0x400 to the right of the facing, 0x800 to the left, 0x1000 back, 0x2000 forward
    ml::CFlags<u32> mInputFlags; // 0x04 cleared by every updateInput
    f32 mStickAngle;  // 0x08 direction of the stick, relative to the camera
    f32 mMoveAngle;   // 0x0C direction to move in
    f32 mFaceAngle;   // 0x10 direction to face
    f32 mMoveRate;    // 0x14 speed, 0 to 1
    u32 mActionNo;    // 0x18 action to start
    u32 mDamageVariant; // 0x1C picks the damage action (startIfDamageVariant)
    u32 mField20;     // 0x20
    u32 mActBranch;   // 0x24 branch asked for (startIfActBranch), -1 none
};
