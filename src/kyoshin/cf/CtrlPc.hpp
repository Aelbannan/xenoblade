#pragma once
#include <types.h>
#include "kyoshin/cf/CtrlPlayerObj.hpp"
#include "kyoshin/cf/CtrlAct.hpp"
#include "kyoshin/cf/CtrlMovePC.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "monolib/core/CPadManager.hpp"

namespace cf {

// cf::CtrlPc: the pad controller of a party member the player is not
// steering (CfObjectMove kind 10). Size 0x1DC. The vtable (US .data
// 0x80527DB0) is emitted in CtrlPc.cpp, which defines the key function
// ~CtrlPc.
//
// isMoveAngleAbsolute/vfunc80/vfunc84 keep CActInput's/CtrlAct's placeholder slot names:
// an override has to reuse the base name, and no retail name survives.
class CtrlPc : public CtrlAct {
public:
    CtrlPc(CfObjectMove* owner, int arg);
    virtual ~CtrlPc();

    virtual void updateInput();                                            // 0x0C
    virtual int isMoveAngleAbsolute();                                                 // 0x10 always 1
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate);                         // 0x64
    virtual int aimAtTarget(ml::CVec3* out, const ml::CVec3* pos);         // 0x68
    virtual int faceTargetVec(ml::CVec3* out);                             // 0x6C
    virtual int probeTargetReset(ml::CVec3* out, int flag);                // 0x70
    virtual int checkBlockedProbe();                         // 0x74
    virtual int vfunc80();                                                 // 0x80 arts selection match
    virtual void vfunc84();                                                // 0x84 pad tri-state
    virtual void decideAction();                                           // 0x8C
    virtual void handleMenuSelect();                                       // 0x90
    virtual void updateBattleState();                                      // 0x94
    virtual void emptyHook();                                              // 0x98
    virtual CPad* getActivePad() const;                                    // 0x9C
    virtual CPad* getPad();                                                // 0xA0

    int isPadIdle();
    // Queue the arts action picked in the arts menu (row arg1, target arg2).
    void installArtsAction(char arg1, char arg2);
    // Pad-driven action dispatch for the player's AI action ring.
    void dispatchPadAction(s8 arg);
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

    // The player actor at +0x5C (CtrlAct::mPlayer): a cf::CfObjectPc, called
    // through its cf::CfObjectActor interface.
    CfObjectActor* player() const { return mPlayer; }

    ml::CVec3 mPos7C;          // 0x7C owner position at construction
    u32 mField88;              // 0x88
    CtrlMovePC mMovePc;       // 0x8C
    CPad* mPad;                // 0x1D4 pad cached by the ctor
    int mField1D8;             // 0x1D8 ctor argument
};

// cf::CtrlRemote: the pad controller of the party leader (CfObjectMove kinds
// 0-3). Size 0x264. Its vtable (US .data 0x80527F88) is emitted in
// CtrlRemote.cpp, which defines the key function updateInput. The linker kept
// CtrlPad.cpp's copies of the inline members, in reverse order as always.
class CtrlRemote : public CtrlPc {
public:
    CtrlRemote(CfObjectMove* owner, int arg);
    virtual ~CtrlRemote() {}
    virtual void updateInput();                                            // 0x0C
    virtual int isMoveAngleAbsolute();                                                 // 0x10 pad flag 0x800
    virtual u32 isTurnAllowed();                                                 // 0x14 0x800 set, 0x1000 clear
    virtual void aimVoiceOwner();                                          // 0x5C
    virtual void decideAction();                                           // 0x8C
    virtual void pollPadLatchBit();                                        // 0xA4
    virtual void updateAim();                                              // 0xA8
    virtual void menuBattleSweep();                                        // 0xAC
    virtual void pollActionLatchBit8();                                    // 0xB0
    virtual void menuComboSweep();                                         // 0xB4
    virtual void artsWindowDispatch();                                     // 0xB8

    // Pad-flag bit queries over mCtrlFlags.
    virtual int isTargetRequested() { return (mCtrlFlags >> 8) & 1; }
    virtual int vfunc1C() { return (mCtrlFlags >> 9) & 1; }
    virtual int isTargetCancelled() { return (mCtrlFlags >> 10) & 1; }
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
    virtual int vfunc44() { return (mCtrlFlags >> 19) & 1; }
    virtual int vfunc48() { return (mCtrlFlags >> 20) & 1; }
    virtual int isTalkRequested() { return (mCtrlFlags >> 21) & 1; }
    virtual int vfunc50() { return (mCtrlFlags >> 22) & 1; }
    virtual int isTboxRequested() { return (mCtrlFlags >> 23) & 1; }

    // name-guess: no copy survives in retail. Their constants come before
    // updateInput's in .sdata2, so they were defined ahead of it.
    f32 getStickX();
    f32 getStickY();

    f32 mFloats1DC[32];        // 0x1DC ring buffer
    u32 mField25C;             // 0x25C ring index
    u32 mField260;             // 0x260
};

// cf::CtrlPad: CtrlRemote with lock-on aiming (CfObjectMove kinds 4-7).
// Same size as CtrlRemote; vtable (US .data 0x80527C80) in CtrlPad.cpp.
class CtrlPad : public CtrlRemote {
public:
    CtrlPad(CfObjectMove* owner, int arg);
    virtual ~CtrlPad() {}
    virtual void updateAim();                                              // 0xA8 lock-on aim
};

} // namespace cf

// Pad-config mask tables (US .data 0x80527E98 standard, 0x80527F10 classic
// controller), CtrlRemote.cpp.
extern u32 sPadMasks[30];
extern u32 sPadMasksClassic[30];
// Active pad mask for slot `index` (classic table when a classic controller
// is attached); setPadConfigEntry writes the standard table.
u32 getPadConfigEntry(int index);
void setPadConfigEntry(int index, u32 value);
