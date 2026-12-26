#include "monolib/scn/CScnFadeMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CViewRoot.hpp"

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
    mTimeLeft = 0;
    mLength = 0;
    mScene->addRenderCB(this, 0xc, 0x1);
}

CScnFadeMan::~CScnFadeMan() {
    mScene->removeRenderCB(this);
}

void CScnFadeMan::update() {
    if (mTimeLeft == 0) {
        return;
    }
    mTimeLeft -= 256;
    if (mTimeLeft <= 0) {
        mCurrentColor = mDestColor;
        mTimeLeft = 0;
        return;
    }
    // Share of the time that is left; both times are in 1/256 frames.
    f32 left =
        ((f32)(mTimeLeft % 256) / 256.0f + (f32)(mTimeLeft / 256)) /
        ((f32)(mLength % 256) / 256.0f + (f32)(mLength / 256));
    mCurrentColor.r = mStartColor.r * left + mDestColor.r * (1.0f - left);
    mCurrentColor.g = mStartColor.g * left + mDestColor.g * (1.0f - left);
    mCurrentColor.b = mStartColor.b * left + mDestColor.b * (1.0f - left);
    mCurrentColor.a = mStartColor.a * left + mDestColor.a * (1.0f - left);
}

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
        ml::CRect16 rect = CView::getCurrentView()->getClientRect();
        draw.add(rect);
        draw.end();
    }
}

void CScnFadeMan::startFade(u32 frames, const ml::CCol4& color) {
    if (CDeviceVI::isTvFormatPal() && frames > 1) {
        frames = (u32)((f32)frames / 1.2f);
    }
    mStartColor = mCurrentColor;
    mDestColor = color;
    u32 length = frames << 8;
    mTimeLeft = length;
    mLength = length;
    if (frames == 0) {
        mCurrentColor = color;
    }
}

bool CScnFadeMan::isFadeIdle() { return mTimeLeft <= 0; }

ml::CCol4* CScnFadeMan::getFadeColor() { return &mCurrentColor; }

bool CScnFadeMan::isFadeSettled() {
    return (1.0f == mCurrentColor.a && mTimeLeft == 0) ||
           (1.0f == mDestColor.a && mTimeLeft != 0);
}
