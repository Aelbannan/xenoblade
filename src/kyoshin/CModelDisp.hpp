#pragma once

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

namespace cf {
class CfObjectPc;
}

// Sub-object within CModelDisp, stride 0xFF0. Its implicit ctor/dtor are
// compiler-emitted (weak __ct__/__dt__13CModelDispSubFv, emitted right after
// the CModelDisp ctor that first needs them). Same leading layout (and member
// names) as CModelDispEquip's CActParamHolder (menu/parts/CModelDispEquipClass.hpp),
// which appends the current-model word and two effect schedules at +0xFF0.
// name-guess: CModelDispSub
struct CModelDispSub {
    CScnItemModel* mModel;               // 0x00 - display model (vcalled)
    CScnItemAnim* mMcaAnim;              // 0x04 - base MCA anim (pushAnimNode source)
    CScnItemAnim* mStateAnim;            // 0x08 - state MCA anim (attachAnimObj target)
    cf::CActParamAnimGame actParam;      // 0x0C - embedded act-param object (ends 0x548)
    s32 timer;                           // 0x548 - signed countdown; reset to 150
    CScnItemAnim* unk_55C;               // 0x54C - anim item
    cf::CActParamAnimGame actParams[2];  // 0x550 - two act-param objects (ends 0xFC8)
    // Retail rebinds slotIdx by 4-byte steps here.
    CScnItemModel* animModelPtrs[2];     // 0xFC8/0xFCC - attached weapon models
    u32 equipPtrs[8];                    // 0xFD0 - per-slot equip words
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
    virtual void actParamNop0(CActParamAnim* parent, int kind, int index);
    virtual void driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extra);

    void teardownSlot(CModelDispSub* sub);
    void teardownAll();
    int getDoneFlag();
    void startFadeIn();
    void initPoseSlots();
    void driveFadeOut();
    void driveFadeIn();
    void updateSlots();
    void flushSlotAnims();
    void rebindSlot(cf::CfObjectPc* actor, s32 idx, const char* name, s32 slotIdx);
    void startFadeOut();
    void tickState();

    CScn* mInitParam;            // 0x04 - owning scene
    CModelDispSub mSubs[3];      // 0x08 - three sub-objects
    // name-guess: mFadeState/mDisplayAlpha/mFadeOutTimer/mDoneFlag (see tickState/driveFadeOut/driveFadeIn/getDoneFlag).
    u8 mFadeState;               // 0x2FD8 - fade state (0 idle, 1 fade-out, 2 slots active, 3 fade-in)
    u8 _pad2FD9[3];              // 0x2FD9
    f32 mDisplayAlpha;           // 0x2FDC - display alpha (fade-out 1.0 -> 0.0, fade-in back to 1.0)
    f32 mFadeOutTimer;           // 0x2FE0 - fade-out delay accumulator (+1.0 per driveFadeOut call; alpha drops once it reaches 5.0)
    u8 mDoneFlag;                // 0x2FE4 - transition done flag (getDoneFlag; 1 idle/complete, 0 while fading)

    enum FadeState {
        FADE_STATE_IDLE = 0,
        FADE_STATE_OUT = 1,
        FADE_STATE_ACTIVE = 2,
        FADE_STATE_IN = 3
    };
};

// --- retail data symbols (imports; global scope keeps names unmangled) ---

// (runtime imports and act-param view types come from
// kyoshin/menu/parts/CModelDispEquip.hpp, pulled in via harness_catalog.hpp)

// Filter-word tables copied to the stack by the retail rebind scan (.rodata).


// (was CDispVt40 here: fake +0x40 dispatch pad on the equipment param
// objects. Retail slot +0x40 is cf::IResInfo::isInUse (idx14); call sites
// now use the owning class directly.)

