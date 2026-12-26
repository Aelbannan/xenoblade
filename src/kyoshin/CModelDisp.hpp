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
    CScnItemModel* mModel;               // 0x00
    CScnItemAnim* mMotion;               // 0x04 .mca "BBB" of the character
    CScnItemAnim* mBattleMotion;         // 0x08 .mca "FFF" of the character
    cf::CActParamAnimGame mActParam;     // 0x0C
    s32 mIdleTimer;                      // 0x548 frames until the next idle animation
    CScnItemAnim* mWeaponMotion;                 // 0x54C .mca of the held weapon
    cf::CActParamAnimGame mWeaponActParams[2]; // 0x550
    CScnItemModel* mWeaponModels[2];     // 0xFC8 one for each hand
    u32 mResIds[8];                      // 0xFD0 resource ids of the equipment; only written here
};

// Shows the models of the first three party members in the menu.
class CModelDisp : public IActParamEvent {
public:
    CModelDisp(CScn* scene);
    virtual ~CModelDisp();
    virtual void onItemMount(CActParamAnim* parent, int kind, int index);
    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo);

    void releaseSlot(CModelDispSub* sub);
    void teardown();
    bool isFadeDone();
    void startFadeOut();
    void init();
    void stepFadeIn();
    void stepFadeOut();
    void refreshModels();
    void tickAnims();
    void moveWeapon(cf::CfObjectPc* actor, s32 slot, const char* mountName, s32 weapon);
    void startFadeIn();
    void update();

    CScn* mScene;            // 0x04
    CModelDispSub mSubs[3];      // 0x08
    u8 mFadeState;               // 0x2FD8 a FadeState
    f32 mTransparency;           // 0x2FDC 1 invisible, 0 fully shown
    f32 mFadeInDelay;            // 0x2FE0 frames waited before the fade in, up to 5
    bool mFadeDone;              // 0x2FE4 no fade is running

    enum FadeState {
        FADE_STATE_HIDDEN = 0,
        FADE_STATE_FADE_IN = 1,
        FADE_STATE_SHOWN = 2,
        FADE_STATE_FADE_OUT = 3
    };
};

