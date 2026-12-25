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
// No retail member names survive for the query slots; vfuncXX names the
// vtable offset. The return-0 bodies are inline (their weak copies land in
// the first TU that emits a vtable using them: CtrlEnemy for 0x18..0x54).
// vfunc10/vfunc14 are first defined by cf::CtrlBase. With no out-of-line
// virtual of its own, CActInput's vtable is never emitted (nothing stores it).
class CActInput {
public:
    CActInput()
        : mInputFlags(0), mStickAngle(0.0f), mMoveAngle(0.0f), mFaceAngle(0.0f), mMoveRate(0.0f),
          mActionNo(0), mField1C(2), mField24(-1) {}

    virtual ~CActInput() {}            // 0x08
    virtual void updateInput() = 0;    // 0x0C
    virtual int vfunc10() = 0;         // 0x10
    virtual u32 vfunc14() = 0;         // 0x14
    virtual int vfunc18() { return 0; } // 0x18
    virtual int vfunc1C() { return 0; } // 0x1C
    virtual int vfunc20() { return 0; } // 0x20
    virtual int vfunc24() { return 0; } // 0x24
    virtual int vfunc28() { return 0; } // 0x28
    virtual int vfunc2C() { return 0; } // 0x2C
    virtual int vfunc30() { return 0; } // 0x30
    virtual int vfunc34() { return 0; } // 0x34
    virtual int vfunc38() { return 0; } // 0x38
    virtual int vfunc3C() { return 0; } // 0x3C
    virtual int vfunc40() { return 0; } // 0x40
    virtual int vfunc44() { return 0; } // 0x44
    virtual int vfunc48() { return 0; } // 0x48
    virtual int vfunc4C() { return 0; } // 0x4C
    virtual int vfunc50() { return 0; } // 0x50
    virtual int vfunc54() { return 0; } // 0x54

    void setMoveRate(f32 rate) { mMoveRate = rate; } // name-guess
    f32 getFaceAngle() { return mFaceAngle; }
    f32 getInputRate() { return mMoveRate; }
    f32 getMoveAngle() const { return mMoveAngle; } // name-guess

    ml::CFlags<u32> mInputFlags;  // 0x04 input flag word (reset every updateInput)
    // name-guess: these five are named by use.
    f32 mStickAngle;  // 0x08 direction of the stick, relative to the camera
    f32 mMoveAngle;   // 0x0C direction to move in
    f32 mFaceAngle;   // 0x10 direction to face
    f32 mMoveRate;    // 0x14 speed, 0 to 1
    u32 mActionNo;    // 0x18 action to start
    u32 mField1C; // 0x1C
    u32 mField20; // 0x20
    u32 mField24; // 0x24
};
