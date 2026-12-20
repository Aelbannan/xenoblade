#pragma once

#include "kyoshin/IUICf.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

#include "monolib/scn/IScnRender.hpp"

// The retail vtable/RTTI show the real three bases: IUICf at 0x00,
// IWorkEvent at 0x58 and IScnRender at 0x5c. All three are public
// (retail's hierarchy lists them with their non-zero offsets), so MWCC
// emits __vt__9CMenuFade and the CMenuFade hierarchy itself.
class CMenuFade : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuFade(CScn* scn, s32 state, s32 dir, f32 fadeIn, f32 wait, f32 fadeOut);
    virtual ~CMenuFade();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScn;                                 // 0x60
    UnkClass_8045F564 mLayoutMem;               // 0x64
    nw4r::lyt::Layout* mLayout;
    nw4r::lyt::AnimTransform* mAnimDefault;     // 0x78
    float mCurrFrame;                           // 0x7c - current animation frame (passed to SetFrame; Init sets it from mState, Move advances it)
    float mFadeIn;                              // 0x80 - ctor fadeIn; Init converts it in place to a per-tick step (frameSize / mFadeIn if >= 0, else 1.0)
    float mWait;                                // 0x84 - ctor wait; Init maps negative to 25.0, hold phase counts mCurrFrame up to it
    float mFadeOut;                             // 0x88 - ctor fadeOut; Init converts it in place to a per-tick step (frameSize / mFadeOut if >= 0, else 1.0); createFadeMenu retarget recomputes it
    s32 mMoveState;                             // 0x8c - Move phase: 0 fade in, 1 hold, 2 fade out
    s32 mState;                                 // 0x90 - ctor state (0/1 = start at frame 0; 2 = start at frame_size-1; hold phase auto-fades-out only for 1)
    u8 mFadeActive;                             // 0x94 - returned by isFadeActive (1 on create/retarget, cleared in hold when mState != 1)
    u8 pad95[3];                                // 0x95-0x97
    s32 mDir;                                   // 0x98 - ctor dir; selects win_black pane colour (0 = 0xff, 1 = all bits)
};

extern u32 gmPauseFlags; // .sbss pause bitfield (bit 21 holds menus)


// Fade menu factory (us-80114760), queued by CUICfManager_queueFadeMenu.
CMenuFade* createFadeMenu(CProcess* parent, CScn* scn, s32 state, s32 dir, f32 fadeIn, f32 wait,
                                     f32 fadeOut);
CMenuFade* getFadeMenu();
BOOL isFadeActive(CMenuFade* fade);
void triggerFadeMenu(CMenuFade* fade);
