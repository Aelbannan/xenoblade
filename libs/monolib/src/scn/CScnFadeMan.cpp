// Decompiled CScnFadeMan catalog TU for monolib/src/scn/CScnFadeMan
#include "libs/monolib/src/scn/CScnFadeMan.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CViewRoot.hpp"


// --- Scene sink: owned CScn (IScnRender callback) -------------------------



extern "C" void* getFadeColorPtr(u8* self) { return (void*)((u8*)self + 0x8); }

// True while the fade timer has not started moving (mCurrentFrame == 0).
extern "C" u32 isFadeIdle(u8* self) { return (s32)(*(u32*)((u8*)self + 0x38)) <= 0; }

// --- Constructor ----------------------------------------------------------

CScnFadeMan::CScnFadeMan(CScn* scene) {
    mScene = scene;
    mCurrentColor.r = 0.0f;
    mCurrentColor.g = 0.0f;
    mCurrentColor.b = 0.0f;
    mCurrentColor.a = 0.0f;
    mStartColor.r = 0.0f;
    mStartColor.g = 0.0f;
    mStartColor.b = 0.0f;
    mStartColor.a = 0.0f;
    mDestColor.r = 0.0f;
    mDestColor.g = 0.0f;
    mDestColor.b = 0.0f;
    mDestColor.a = 0.0f;
    mCurrentFrame = 0;
    mFrameCount = 0;
    // The render callback uses the same vtable shape as IScnRender.
    mScene->addRenderCB((IScnRender*)this, 0xc, 0x1);
}

// --- Destructor -----------------------------------------------------------

CScnFadeMan::~CScnFadeMan() {
    mScene->removeRenderCB((IScnRender*)this);
}

// --- Update ----------------------------------------------------------------

void CScnFadeMan::update() {
    if (mCurrentFrame == 0) {
        return;
    }
    mCurrentFrame -= 0x100;
    if (mCurrentFrame <= 0) {
        mCurrentColor = mDestColor;
        mCurrentFrame = 0;
        return;
    }
    // The timers are 8.8 fixed-point (1 frame = 0x100), so convert each to a
    // real-valued float (integer part + fraction byte) before dividing.
    f32 prog =
        ((f32)(mCurrentFrame % 256) / 256.0f + (f32)(mCurrentFrame / 256)) /
        ((f32)(mFrameCount % 256) / 256.0f + (f32)(mFrameCount / 256));
    // Interpolate from mStartColor toward mDestColor, writing mCurrentColor.
    mCurrentColor.r = mStartColor.r * prog + mDestColor.r * (1.0f - prog);
    mCurrentColor.g = mStartColor.g * prog + mDestColor.g * (1.0f - prog);
    mCurrentColor.b = mStartColor.b * prog + mDestColor.b * (1.0f - prog);
    mCurrentColor.a = mStartColor.a * prog + mDestColor.a * (1.0f - prog);
}

// --- cbRenderBefore ---------------------------------------------------------

// The const self view preserves the retail load schedule (MWCC_CASES
// "const-self lever").
void CScnFadeMan::cbRenderBefore(CScn*) {
    const CScnFadeMan* self = this;
    if (0.0f == self->mCurrentColor.a) {
        return;
    }
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::getInstance();
    CViewRoot::updateViewRoot();
    {
        CDrawGX draw;
        draw.setZCompare(0);
        draw.setZWriteEnable(0);
        draw.setCol(self->mCurrentColor);
        draw.begin(0x9, 0x1);
        ml::CRect rect;
        CView::fitRectToView(rect, CView::getCurrentView());
        draw.add(*(ml::CRect16*)&rect);
        draw.end();
    }
}

// --- startFade -----------------------------------------------------------

extern "C" void startFade(CScnFadeMan* fadeMan, u32 count, const ml::CCol4* src) {
    if (CDeviceVI::isTvFormatPal() && count > 1) {
        count = (u32)((f32)count / 1.2f);
    }
    fadeMan->mStartColor = fadeMan->mCurrentColor;
    fadeMan->mDestColor = *src;
    u32 shift = count << 8;
    fadeMan->mCurrentFrame = shift;
    fadeMan->mFrameCount = shift;
    if (count == 0) {
        fadeMan->mCurrentColor = *src;
    }
}

// --- isFadeSettled ------------------------------------------------------------

u32 isFadeSettled(CScnFadeMan* fadeMan) {
    return (1.0f == fadeMan->mCurrentColor.a && fadeMan->mCurrentFrame == 0) ||
           (1.0f == fadeMan->mDestColor.a && fadeMan->mCurrentFrame != 0);
}
