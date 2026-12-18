#pragma once

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Sub-object within CModelDisp, stride 0xFF0. Its implicit ctor/dtor are
// compiler-emitted (weak __ct__/__dt__13CModelDispSubFv, emitted right after
// the CModelDisp ctor that first needs them).
// name-guess: CModelDispSub
struct CModelDispSub {
    void* mpController;                  // 0x00 - pointer to controller (vcalled)
    void* field_04;                      // 0x04
    void* field_08;                      // 0x08
    cf::CActParamAnimGame mObj0C;        // 0x0C - embedded act-param object (ends 0x548)
    s32 mTimer548;                       // 0x548 - signed countdown; reset to 150
    s32 field_54C;                       // 0x54C
    cf::CActParamAnimGame mActParams[2]; // 0x550 - two act-param objects (ends 0xFC8)
    // name-guess: mSlotPointers; retail rebinds slotIdx by 4-byte steps here.
    void* mSlotPointers[2];              // 0xFC8/0xFCC - slot pointer table
    u32 mFlagFD0;                        // 0xFD0
    u32 mFlagFD4;                        // 0xFD4
    u8 _FD8[0x18];                       // 0xFD8 - padding to 0xFF0
};

// Real retail class: the +0x00 vptr is the IActParamEvent primary base, and
// MWCC emits the vtable, its RTTI record and the single-entry base list from
// this declaration (retail data 0x80535390 / 0x805353BC). The vtable slots are
// the dtor, the two overrides below, and the six unchanged IActParamEvent
// no-op handlers, in that order.
class CModelDisp : public IActParamEvent {
public:
    CModelDisp(u8* initParam);
    virtual ~CModelDisp();
    virtual void actParamNop0(CModelDispParent* parent, int kind, int index);
    virtual void driveTransition(void* src, u32 kind, u32 arg2, u32 chainId, u32 extra);

    CScn* mInitParam;            // 0x04 - owning scene
    CModelDispSub mSubs[3];      // 0x08 - three sub-objects
    // name-guess: mFadeState/mDisplayAlpha/mFadeOutTimer/mDoneFlag (see ModelDispTickState/DriveFadeOut/DriveFadeIn/GetDoneFlag).
    u8 mFadeState;               // 0x2FD8 - fade state (0 idle, 1 fade-out, 2 slots active, 3 fade-in)
    u8 _pad2FD9[3];              // 0x2FD9
    f32 mDisplayAlpha;           // 0x2FDC - display alpha (fade-out 1.0 -> 0.0, fade-in back to 1.0)
    f32 mFadeOutTimer;           // 0x2FE0 - fade-out delay accumulator (+1.0 per DriveFadeOut call; alpha drops once it reaches 5.0)
    u8 mDoneFlag;                // 0x2FE4 - transition done flag (ModelDispGetDoneFlag; 1 idle/complete, 0 while fading)

    enum FadeState {
        FADE_STATE_IDLE = 0,
        FADE_STATE_OUT = 1,
        FADE_STATE_ACTIVE = 2,
        FADE_STATE_IN = 3
    };
};

// --- retail data symbols (imports; global scope keeps names unmangled) ---
extern const f32 lbl_eu_806681E8;  // .sdata2 float -> mDisplayAlpha target
extern const f32 lbl_eu_806681EC;       // .sdata2 float -> mFadeOutTimer init / alpha floor
extern const f32 lbl_eu_806681F0; // .sdata2 float (ModelDispInitPoseSlots vec arg)
extern const f32 lbl_eu_806681F4; // .sdata2 float (ModelDispInitPoseSlots vec arg)
extern const f32 lbl_eu_806681F8; // .sdata2 float -> mDisplayAlpha step

// (runtime imports and act-param view types come from
// kyoshin/menu/parts/CModelDispEquip.hpp, pulled in via harness_catalog.hpp)

// Filter-word tables copied to the stack by the retail rebind scan (.rodata).
extern u32 lbl_eu_80507CDC[];
extern u32 lbl_eu_80507CD0[];

// Overlay view of CActParamHolder words the shared view does not expose:
// the owner back-pointers at +0x10/+0x40 and the act-param flag word at
// +0x18 (bit 23 cleared, bits 0x160 set by ModelDispUpdateSlots).
struct CDispHolderWordView {
    u8 _00[0x10];
    void* owner10; // +0x10 back-pointer to the owning CModelDisp
    u8 _14[0x18 - 0x14];
    u32 flags18;   // +0x18 act-param flag word
    u8 _1C[0x40 - 0x1C];
    void* owner40; // +0x40 back-pointer to the owning CModelDisp
};

// (was CDispVt40 here: fake +0x40 dispatch pad on the equipment param
// objects. Retail slot +0x40 is cf::IResInfo::isInUse (idx14); call sites
// now use the owning class directly.)

// C++-linkage helpers owned by kyoshin/CModelDisp.
int ModelDispGetDoneFlag(void* self);
