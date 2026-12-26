#pragma once

#include "kyoshin/IUICf.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

#include "monolib/scn/IScnRender.hpp"

class CMenuFade : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuFade(CScn* scn, s32 state, s32 dir, f32 fadeIn, f32 wait, f32 fadeOut);
    virtual ~CMenuFade();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuFade* create(CProcess* parent, CScn* scn, s32 state, s32 dir, f32 fadeIn, f32 wait, f32 fadeOut);

    static CMenuFade* getInstance();
    bool isActive();
    void requestClose();

    CScn* mScn;                                 // 0x60
    CLayoutRegion mLayoutMem;               // 0x64
    nw4r::lyt::Layout* mLayout;
    nw4r::lyt::AnimTransform* mAnimDefault;     // 0x78
    float mCurrFrame;                           // 0x7c - current animation frame (passed to SetFrame; Init sets it from mState, Move advances it)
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
    s32 mState;                                 // 0x90 0 and 1 start at the first frame, 2 at the last one; only 1 fades out by itself
    bool mFadeActive;
    u8 pad95[3];                                // 0x95-0x97
    s32 mDir;                                   // 0x98 picks the colour of win_black
};

#include "kyoshin/cf/CfGameManagerData.hpp"
