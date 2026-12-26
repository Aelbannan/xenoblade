#pragma once
#include <types.h>
#include "kyoshin/cf/CtrlPlayerObj.hpp"
#include "kyoshin/cf/CtrlAct.hpp"
#include "kyoshin/cf/CtrlMovePC.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "monolib/core/CPadManager.hpp"

namespace cf {

// The controller of a party member whom the player does not control.
class CtrlPc : public CtrlAct {
public:
    CtrlPc(CfObjectMove* owner, int controllerKind);
    virtual ~CtrlPc();

    virtual void updateInput();                                            // 0x0C
    virtual bool isMoveAngleAbsolute();                                                 // 0x10 always 1
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate);                         // 0x64
    virtual int findRoute(ml::CVec3* out, const ml::CVec3* pos);         // 0x68
    virtual int calcSwayDir(ml::CVec3* out);                             // 0x6C
    virtual bool canWalkTo(ml::CVec3* out, int flag);                // 0x70
    virtual bool canUseRoutes();                         // 0x74
    virtual int selectElementArts();                                                 // 0x80 arts that needs a talent art of the same element
    virtual void setArtsBranch();                                                // 0x84
    virtual void decideAction();                                           // 0x8C
    virtual void handleMenuSelect();                                       // 0x90
    virtual void updateBattleState();                                      // 0x94
    virtual void emptyHook();                                              // 0x98
    virtual CPad* getActivePad() const;                                    // 0x9C
    virtual CPad* getPad();                                                // 0xA0

    bool isPadIdle();
    // Queue the arts action picked in the arts menu (row arg1, target arg2).
    void installArtsAction(char index, char target);
    // Pad-driven action dispatch for the player's AI action ring.
    void dispatchPadAction(s8 entry);
    // First nearby battle object that is not battle-locked (0 if none).
    u32 findSyncSource();

    // Button queries on the active pad.
    bool isHeld(u32 mask) const {
        const CPad* pad = getActivePad();
        return pad->mHeldButtonFlags & mask;
    }
    bool isPressed(u32 mask) const {
        const CPad* pad = getActivePad();
        return pad->mPressedButtonFlags & mask;
    }
    bool isShortPressed(u32 mask) const {
        const CPad* pad = getActivePad();
        return pad->mShortPressButtonFlags & mask;
    }
    bool isLongHeld(u32 mask) const {
        const CPad* pad = getActivePad();
        return pad->mLongHoldButtonFlags & mask;
    }

    CfObjectActor* player() const { return mPlayer; }

    ml::CVec3 mStartPos;          // 0x7C owner position at construction
    u32 pad_88;                // 0x88
    CtrlMovePC mMovePc;       // 0x8C
    CPad* mPad;                // 0x1D4 pad cached by the ctor
    int mControllerKind; // 0x1D8 kind from CfObjectMove::createController, 0 for CtrlPc itself; never read
};

// The controller of the player (kinds 0 to 3).
class CtrlRemote : public CtrlPc {
public:
    // name-guess: bits of mCtrlFlags, what the buttons of this frame ask for.
    enum CtrlFlag {
        CTRL_TARGET = 0x100,
        CTRL_RETARGET = 0x200,
        CTRL_TARGET_CANCEL = 0x400,
        CTRL_NEXT_TARGET = 0x80000,
        CTRL_PREV_TARGET = 0x100000,
        CTRL_TALK = 0x200000,
        CTRL_BATTLE = 0x400000,
        CTRL_TBOX = 0x800000
    };

    CtrlRemote(CfObjectMove* owner, int padIndex);
    virtual ~CtrlRemote() {}
    virtual void updateInput();                                            // 0x0C
    virtual bool isMoveAngleAbsolute();                                                 // 0x10 pad flag 0x800
    virtual bool isTurnAllowed();                                                 // 0x14 0x800 set, 0x1000 clear
    virtual void interactTarget();                                          // 0x5C
    virtual void decideAction();                                           // 0x8C
    virtual void pollPadLatchBit();                                        // 0xA4
    virtual void updateAim();                                              // 0xA8
    virtual void menuBattleSweep();                                        // 0xAC
    virtual void pollActionLatchBit8();                                    // 0xB0
    virtual void menuComboSweep();                                         // 0xB4
    virtual void artsWindowDispatch();                                     // 0xB8

    // Pad-flag bit queries over mCtrlFlags.
    virtual bool isTargetRequested() { return (mCtrlFlags >> 8) & 1; }
    virtual bool isRetargetRequested() { return (mCtrlFlags >> 9) & 1; }
    virtual bool isTargetCancelled() { return (mCtrlFlags >> 10) & 1; }
    virtual int vfunc24() { return (mCtrlFlags >> 11) & 1; }
    virtual int vfunc28() { return (mCtrlFlags >> 12) & 1; }
    virtual int vfunc2C() { return (mCtrlFlags >> 13) & 1; }
    virtual int vfunc30() { return (mCtrlFlags >> 14) & 1; }
    virtual int vfunc34() { return (mCtrlFlags >> 15) & 1; }
    virtual int vfunc38() { return (mCtrlFlags >> 16) & 1; }
    // Takes a new slot (0xBC) instead of overriding CActInput's 0x3C query, which
    // CtrlRemote leaves at its default.
    virtual int vfuncBC() { return (mCtrlFlags >> 17) & 1; }
    virtual int vfunc40() { return (mCtrlFlags >> 18) & 1; }
    virtual bool isNextTargetRequested() { return (mCtrlFlags >> 19) & 1; }
    virtual bool isPrevTargetRequested() { return (mCtrlFlags >> 20) & 1; }
    virtual bool isTalkRequested() { return (mCtrlFlags >> 21) & 1; }
    virtual bool isBattleRequested() { return (mCtrlFlags >> 22) & 1; }
    virtual bool isTboxRequested() { return (mCtrlFlags >> 23) & 1; }

    // name-guess. Evidence: their constants stand in the pool in front of those of updateInput.
    f32 getStickX();
    f32 getStickY();

    // Move angles of the last 32 updates, 100.0 for those with the stick at rest.
    f32 mMoveAngleLog[32];     // 0x1DC
    u32 mMoveAngleLogPos;      // 0x25C next entry to write
    u32 mField260;             // 0x260
};

// The controller of the player with a gamepad (kinds 4 to 7).
class CtrlPad : public CtrlRemote {
public:
    CtrlPad(CfObjectMove* owner, int padIndex);
    virtual ~CtrlPad() {}
    virtual void updateAim();                                              // 0xA8 lock-on aim
};

} // namespace cf

// The buttons of the remote and of the classic controller.
extern u32 sPadMasks[30];
extern u32 sPadMasksClassic[30];
// Active pad mask for slot `index` (classic table when a classic controller
// is attached); setPadConfigEntry writes the standard table.
u32 getPadConfigEntry(int index);
void setPadConfigEntry(int index, u32 value);
