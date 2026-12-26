#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/scn/IScnRender.hpp"

class CScn;

// Scene fade manager (CScn+0x80); it registers as a render callback.
class CScnFadeMan : private IScnRender {
public:
    CScnFadeMan(CScn* scene);
    virtual ~CScnFadeMan();
    virtual void cbRenderBefore(CScn* scene);
    void update();
    // Fades from the current colour to `color` over `frames` frames
    // (immediately when frames == 0).
    void startFade(u32 frames, const ml::CCol4& color);
    // The fade is over.
    bool isFadeIdle();
    ml::CCol4* getFadeColor();
    // The screen is fully covered or fading to fully covered.
    bool isFadeSettled();

    CScn* mScene;             //0x4
    ml::CCol4 mCurrentColor;  //0x8
    ml::CCol4 mStartColor;    //0x18
    ml::CCol4 mDestColor;     //0x28
    s32 mTimeLeft;        //0x38 in 1/256 frames
    s32 mLength;          //0x3c in 1/256 frames
};
