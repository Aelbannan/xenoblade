#pragma once

#include "kyoshin/IUICf.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

#include "monolib/scn/IScnRender.hpp"

// The screen fades to a colour and back. "Fade in" below is that of the coloured layer, for which the screen goes.
class CMenuFade : public IUICf, public IWorkEvent, public IScnRender {
public:
    // What the screen does. name-guess
    enum Kind {
        KIND_OUT = 0,    // it goes and stays away until the next create
        KIND_OUT_IN = 1, // it goes and comes back
        KIND_IN = 2      // it is covered at once; the next create lets it come
    };

    // name-guess
    enum Color {
        COLOR_BLACK = 0,
        COLOR_WHITE = 1
    };

    CMenuFade(CScn* scn, s32 kind, s32 color, f32 fadeIn, f32 wait, f32 fadeOut);
    virtual ~CMenuFade();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuFade* create(CProcess* parent, CScn* scn, s32 kind, s32 color, f32 fadeIn, f32 wait, f32 fadeOut);

    static CMenuFade* getInstance();
    bool isActive();
    void requestClose();

    CScn* mScn;                                 // 0x60
    CLayoutRegion mLayoutMem;               // 0x64
    nw4r::lyt::Layout* mLayout;
    nw4r::lyt::AnimTransform* mAnimFadeOut;     // 0x78
    float mCurrFrame;                           // 0x7c - current animation frame (Init sets it from the kind, Move advances it)
    float mFadeIn;                              // 0x80 length of the fade in; Init turns it into the step per frame
    float mWait;                                // 0x84 frames between the fades; Init turns a negative number into 25
    float mFadeOut;                             // 0x88 length of the fade out; Init turns it into the step per frame
    // mMoveState (name-guess)
    enum MoveState {
        MOVE_STATE_FADE_IN = 0,
        MOVE_STATE_HOLD = 1,
        MOVE_STATE_FADE_OUT = 2
    };

    s32 mMoveState;                             // 0x8c a MoveState
    s32 mKind;                                  // 0x90 a Kind
    bool mFadeActive;
    u8 pad95[3];                                // 0x95-0x97
    s32 mColor;                                 // 0x98 a Color
};

#include "kyoshin/cf/CfGameManagerData.hpp"
