#pragma once
#include <types.h>
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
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
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* goal,
                              int lerp, int straight);                         // 0x64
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

    bool canTakeOrders();
    void queueArts(char index, char target);
    void queuePaletteEntry(s8 entry);
    u32 findNearEnemyId();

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
    virtual void updateJumpButton();                                        // 0xA4
    virtual void updateAim();                                              // 0xA8
    virtual void updateTargetButtons();                                        // 0xAC
    virtual void updateBattleButton();                                    // 0xB0
    virtual void updateOrderButtons();                                         // 0xB4
    virtual void updatePromptButton();                                     // 0xB8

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
    virtual bool isExchangeRequested() { return (mCtrlFlags >> 22) & 1; }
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

// name-guess, after their use: what a button is for, index into the tables below.
enum PadButton {
    BUTTON_CANCEL_TARGET = 1,
    BUTTON_JUMP = 2,
    BUTTON_TALK = 4, // or open a treasure box
    BUTTON_CANCEL = 5, // with the target button
    BUTTON_TARGET = 7,
    BUTTON_PREV_TARGET = 8,
    BUTTON_NEXT_TARGET = 9,
    BUTTON_CAMERA = 16,
    BUTTON_AIM = 18,
    BUTTON_CAMERA_BEHIND = 19,
    BUTTON_FACE_TARGET = 20,
    BUTTON_MENU = 21,
    BUTTON_PROMPT = 22, // the prompt of the party gauge, a vision or the zeal menu
    BUTTON_BATTLE = 23, // draws the weapon
    BUTTON_ORDER = 24, // held for the three below
    BUTTON_ORDER_ATTACK = 25,
    BUTTON_ORDER_CANCEL = 26,
    BUTTON_ORDER_RETURN = 27,
    BUTTON_TURN = 28, // the d-pad, turns the camera
    BUTTON_TURN_CLASSIC = 29, // the same on the classic controller
};

// The buttons of the remote and of the classic controller.
extern u32 sPadMasks[30];
extern u32 sPadMasksClassic[30];
// Mask of the PadButton for the controller in use; setPadConfigEntry changes the table of the remote.
u32 getPadConfigEntry(int index);
void setPadConfigEntry(int index, u32 value);
