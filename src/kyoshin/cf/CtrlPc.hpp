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
// vfunc10/vfunc80/vfunc84 keep CActInput's/CtrlAct's placeholder slot names:
// an override has to reuse the base name, and no retail name survives.
class CtrlPc : public CtrlAct {
public:
    CtrlPc(CfObjectMove* owner, int arg);
    virtual ~CtrlPc();

    virtual void updateInput();                                            // 0x0C
    virtual int vfunc10();                                                 // 0x10 always 1
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate);                         // 0x64
    virtual int aimAtTarget(ml::CVec3* out, const CVoicePos* pos);         // 0x68
    virtual int faceTargetVec(ml::CVec3* out);                             // 0x6C
    virtual int probeTargetReset(ml::CVec3* out, int flag);                // 0x70
    virtual int checkBlockedProbe(ml::CVec3* out);                         // 0x74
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

    // Button queries on the active pad. Retail normalises each result to a
    // bool before testing it (and; cntlzw; srwi; cntlzw; srwi.); the exact
    // source form of that double normalisation is still open.
    bool isHeld(u32 mask) { return (getActivePad()->mHeldButtonFlags & mask) != 0; }
    bool isPressed(u32 mask) { return (getActivePad()->mPressedButtonFlags & mask) != 0; }
    bool isShortPressed(u32 mask) { return (getActivePad()->mShortPressButtonFlags & mask) != 0; }
    bool isLongHeld(u32 mask) { return (getActivePad()->mLongHoldButtonFlags & mask) != 0; }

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
// CtrlRemote.cpp, which defines the key function updateInput. The pad-bit
// queries are defined in CtrlPc.cpp.
class CtrlRemote : public CtrlPc {
public:
    CtrlRemote(CfObjectMove* owner, int arg);
    virtual void updateInput();                                            // 0x0C
    virtual ~CtrlRemote() {}
    virtual int vfunc10();                                                 // 0x10 pad flag 0x800
    virtual u32 vfunc14();                                                 // 0x14 0x800 set, 0x1000 clear
    // Pad-flag bit queries over mField2C (bit 23 down to bit 8).
    virtual int vfunc18();                                                 // 0x18 bit 23
    virtual int vfunc1C();                                                 // 0x1C bit 22
    virtual int vfunc20();                                                 // 0x20 bit 21
    virtual int vfunc24();                                                 // 0x24 bit 20
    virtual int vfunc28();                                                 // 0x28 bit 19
    virtual int vfunc2C();                                                 // 0x2C bit 18
    virtual int vfunc30();                                                 // 0x30 bit 17
    virtual int vfunc34();                                                 // 0x34 bit 16
    virtual int vfunc38();                                                 // 0x38 bit 15
    virtual int vfunc40();                                                 // 0x40 bit 13
    virtual int vfunc44();                                                 // 0x44 bit 12
    virtual int vfunc48();                                                 // 0x48 bit 11
    virtual int vfunc4C();                                                 // 0x4C bit 10
    virtual int vfunc50();                                                 // 0x50 bit 9
    virtual int vfunc54();                                                 // 0x54 bit 8
    virtual void aimVoiceOwner();                                          // 0x5C
    virtual void decideAction();                                           // 0x8C
    virtual void pollPadLatchBit();                                        // 0xA4
    virtual void updateAim();                                              // 0xA8
    virtual void menuBattleSweep();                                        // 0xAC
    virtual void pollActionLatchBit8();                                    // 0xB0
    virtual void menuComboSweep();                                         // 0xB4
    virtual void artsWindowDispatch();                                     // 0xB8
    // Bit 14 sits in a new slot instead of overriding CActInput's 0x3C query
    // (which CtrlRemote leaves at its default).
    virtual int vfuncBC();                                                 // 0xBC bit 14

    f32 mFloats1DC[32];        // 0x1DC ring buffer
    u32 mField25C;             // 0x25C ring index
    u32 mField260;             // 0x260
};

// cf::CtrlPad: CtrlRemote with lock-on aiming (CfObjectMove kinds 4-7).
// Same size as CtrlRemote; vtable (US .data 0x80527C80) in CtrlPc.cpp.
class CtrlPad : public CtrlRemote {
public:
    CtrlPad(CfObjectMove* owner, int arg);
    virtual ~CtrlPad();
    virtual void updateAim();                                              // 0xA8 lock-on aim
};

} // namespace cf

// Pad-config mask tables (US .data 0x80527E98 standard, 0x80527F10 classic
// controller) read through getPadConfigEntry; CtrlRemote.cpp indexes them
// directly.
extern u32 sPadMasks[30];
extern u32 sPadMasksClassic[30];
// Active pad mask for slot `index` (classic table when a classic controller
// is attached); setPadConfigEntry writes the standard table.
u32 getPadConfigEntry(int index);
void setPadConfigEntry(int index, u32 value);

// Retail .sdata2 0.0f slot (0x80666720). It sits after an unlabelled word and before
// 10.0f (0x80666724, used only by CtrlPc::findSyncSource), so a
// 0.0f literal lands 4 bytes low until those producers are matched
// (OPUS-T-CTRLPC-REGAIN); it stays a retail-label extern until then.
extern const f32 lbl_eu_80666720;
