#pragma once
#include <types.h>
#include "monolib/util/flagword.hpp"

// What a character is told to do: the controllers (cf::CtrlBase and those derived from it) fill it in and the action
// system asks it. The names of the functions are guesses by use, vfuncXX gives the vtable offset.
class CActInput {
public:
    // name-guess: bits of mInputFlags.
    enum InputFlag {
        INPUT_JUMP = 0x1,
        INPUT_ACTION = 0x2, // start mActionNo
        INPUT_BATTLE_START = 0x4,
        INPUT_BATTLE_END = 0x8,
        INPUT_STICK = 0x200, // the stick is moved
        INPUT_RIGHT = 0x400, // moves to the right of the facing
        INPUT_LEFT = 0x800,
        INPUT_BACK = 0x1000,
        INPUT_FORWARD = 0x2000
    };

    CActInput()
        : mInputFlags(0), mStickAngle(0.0f), mMoveAngle(0.0f), mFaceAngle(0.0f), mMoveRate(0.0f),
          mActionNo(0), mDodgeVariant(2), mActBranch(-1) {}

    virtual ~CActInput() {}            // 0x08
    virtual void updateInput() = 0;    // 0x0C
    virtual bool isMoveAngleAbsolute() = 0; // 0x10 0: mMoveAngle is relative to the camera
    virtual bool isTurnAllowed() = 0;   // 0x14
    virtual bool isTargetRequested() { return false; } // 0x18
    virtual bool isRetargetRequested() { return false; } // 0x1C
    virtual bool isTargetCancelled() { return false; } // 0x20
    virtual int vfunc24() { return 0; } // 0x24
    virtual int vfunc28() { return 0; } // 0x28
    virtual int vfunc2C() { return 0; } // 0x2C
    virtual int vfunc30() { return 0; } // 0x30
    virtual int vfunc34() { return 0; } // 0x34
    virtual int vfunc38() { return 0; } // 0x38
    virtual int vfunc3C() { return 0; } // 0x3C
    virtual int vfunc40() { return 0; } // 0x40
    virtual bool isNextTargetRequested() { return false; } // 0x44
    virtual bool isPrevTargetRequested() { return false; } // 0x48
    virtual bool isTalkRequested() { return false; } // 0x4C
    virtual bool isExchangeRequested() { return false; } // 0x50
    virtual bool isTboxRequested() { return false; } // 0x54

    void setMoveRate(f32 rate) { mMoveRate = rate; } // name-guess
    f32 getFaceAngle() { return mFaceAngle; }
    f32 getInputRate() { return mMoveRate; }
    f32 getMoveAngle() const { return mMoveAngle; } // name-guess

    // name-guess: the members are named by use.
    ml::CFlags<u32> mInputFlags; // 0x04 InputFlag, cleared by every updateInput
    f32 mStickAngle;  // 0x08 direction of the stick, relative to the camera
    f32 mMoveAngle;   // 0x0C direction to move in
    f32 mFaceAngle;   // 0x10 direction to face
    f32 mMoveRate;    // 0x14 speed, 0 to 1
    u32 mActionNo;    // 0x18 action to start
    u32 mDodgeVariant; // 0x1C picks the action of a dodge (startIfDodgeVariant): blow of the dodged attack, 0 to 2
    u32 pad_20;       // 0x20
    u32 mActBranch;   // 0x24 branch asked for (startIfActBranch), -1 none
};
