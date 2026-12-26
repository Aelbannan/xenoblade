#pragma once

#include <types.h>
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

namespace cf {
class CfObjectPc;
}

// The shown model of a party member, with the same start as CActParamHolder in menu/parts/CModelDispEquipClass.hpp.
// name-guess: CModelDispSub
struct CModelDispSub {
    CScnItemModel* mModel;               // 0x00 - display model (vcalled)
    CScnItemAnim* mMcaAnim;              // 0x04 - base MCA anim (pushAnimNode source)
    CScnItemAnim* mStateAnim;            // 0x08 - state MCA anim (attachAnimObj target)
    cf::CActParamAnimGame actParam;      // 0x0C-0x547
    s32 timer;                           // 0x548 - signed countdown; reset to 150
    CScnItemAnim* mWeaponAnim; // 0x54C motion of the weapon model (the .mca of the held weapon)
    cf::CActParamAnimGame actParams[2];  // 0x550 - two act-param objects (ends 0xFC8)
    CScnItemModel* animModelPtrs[2];     // 0xFC8/0xFCC - attached weapon models
    u32 equipPtrs[8];                    // 0xFD0 - per-slot equip words
};

// Shows the models of the first three party members in the menu.
class CModelDisp : public IActParamEvent {
public:
    CModelDisp(CScn* scene);
    virtual ~CModelDisp();
    virtual void onItemMount(CActParamAnim* parent, int kind, int index);
    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo);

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

    CScn* mScene;            // 0x04 - owning scene
    CModelDispSub mSubs[3];      // 0x08
    // name-guess: mFadeState/mDisplayAlpha/mFadeOutTimer/mDoneFlag (see tickState/driveFadeOut/driveFadeIn/getDoneFlag).
    u8 mFadeState;               // 0x2FD8 - fade state (0 idle, 1 fade-out, 2 slots active, 3 fade-in)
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

