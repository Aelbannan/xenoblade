#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/scn/IScnRender.hpp"

class CScn;

// Scene fade manager (CScn+0x80). Retail vtable (0x8056EB50): [RTTI, 0, dtor,
// cbRenderBefore] - an IScnRender (empty inline dtor elided in code, but the
// ctor/dtor extab actions destroy the base); it registers as a render callback.
class CScnFadeMan : private IScnRender {
public:
    CScnFadeMan(CScn* scene);
    virtual ~CScnFadeMan();
    virtual void cbRenderBefore(CScn* scene);
    void update();
    // Fades from the current colour to `color` over `frames` frames
    // (immediately when frames == 0).
    void startFade(u32 frames, const ml::CCol4& color);
    // Non-zero once the fade timer has run out.
    u32 isFadeIdle();
    ml::CCol4* getFadeColor();
    // Non-zero when the screen is fully covered or fading to fully covered.
    u32 isFadeSettled();

    CScn* mScene;             //0x4
    ml::CCol4 mCurrentColor;  //0x8
    ml::CCol4 mStartColor;    //0x18
    ml::CCol4 mDestColor;     //0x28
    s32 mCurrentFrame;        //0x38
    s32 mFrameCount;          //0x3c
};
