#include "kyoshin/makecrystal/CMCCylinderGauge.hpp"

#include "kyoshin/code_80135FDC.hpp"
#include "monolib/math/MTRand.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <types.h>
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

extern void playUISound(u32);
extern void countPlayAward(u32);


CMCCylinderGauge::CMCCylinderGauge(nw4r::lyt::ArcResourceAccessor* arg) {
    mArcResourceAccessor = arg;
    mLayout = nullptr;
    mAnimIn = nullptr;
    mAnimUp = nullptr;
    mAnimFull = nullptr;
    mAnimOut = nullptr;
    mLoaded = false;
    mState = CYLINDER_GAUGE_STATE_IDLE;
    mIdle = true;
    mLevel = 1;
    mFill = 0.0f;
}

CMCCylinderGauge::~CMCCylinderGauge() {}

void CMCCylinderGauge::init() {
    buildLayout(&mLayout, mArcResourceAccessor, "mf10_cry01_gage.brlyt");

    bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResourceAccessor, "mf10_cry01_gage_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimUp, mArcResourceAccessor, "mf10_cry01_gage_up.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimFull, mArcResourceAccessor, "mf10_cry01_gage_full.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimOut, mArcResourceAccessor, "mf10_cry01_gage_out.brlan");

    setLayoutTextBoxFont(mLayout, "txt_sylinder", CUICfManager::getBattleFont01());
    setLayoutTextBoxNumber(mLayout, "txt_sylinder", mLevel);

    mFill = 0.0f;
    bindInAnim();
    mLayout->Animate(0);
    mLoaded = true;
}

void CMCCylinderGauge::update() {
    if(mLoaded == 0) {
        return;
    }
    switch((s32)mState) {
        case CYLINDER_GAUGE_STATE_IN:
            updateIn();
            break;
        case CYLINDER_GAUGE_STATE_FILL:
            updateFill();
            break;
        case CYLINDER_GAUGE_STATE_OUT:
            updateOut();
            break;
        case CYLINDER_GAUGE_STATE_FULL:
            updateFull();
            break;
    }
    mLayout->Animate(0);
}

void CMCCylinderGauge::draw(nw4r::lyt::DrawInfo* pDrawInfo) {
    if (this->mLoaded != 0) {
        drawLayout(this->mLayout, pDrawInfo, 0, 1);
    }
}

void CMCCylinderGauge::destroy() {
    mLoaded = false;
    if(mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
}

bool CMCCylinderGauge::isIdle() {
    return mIdle;
}

void CMCCylinderGauge::start() {
    if(mState == CYLINDER_GAUGE_STATE_IDLE) {
        mState = CYLINDER_GAUGE_STATE_IN;
        mIdle = false;
    }
}

void CMCCylinderGauge::startOut() {
    mState = CYLINDER_GAUGE_STATE_OUT;
    mIdle = false;
    if(mFill > 0.0f) {
        mLevel = (u8)((float)mLevel + mFill);
        if(mLevel > 9) {
            mLevel = 9;
        }
        mFill = 0.0f;
    }
    bindOutAnim();
}

void CMCCylinderGauge::addFillValue(float arg) {
    f32 value = (s32)ml::MTRand::getInstance()->rand31() % 41;
    value += 30.0f;
    value += arg;
    value *= 0.01f;
    mFill += value;
}

void CMCCylinderGauge::decrementLevel() {
    mLevel -= 1;
    setLayoutTextBoxNumber(mLayout, "txt_sylinder", mLevel);
}

u8 CMCCylinderGauge::getLevel() {
    u8 result = (u8)(mLevel + mFill);
    if(result > 9) {
        result = 9;
    }
    return result;
}

void CMCCylinderGauge::setLevel(u8 arg) {
    mLevel = arg;
    setLayoutTextBoxNumber(mLayout, "txt_sylinder", mLevel);
}

void CMCCylinderGauge::updateIn() {
    if(advanceAnimTransform(mAnimIn, 1.0f) == 0) {
        return;
    }
    mIdle = true;
    mState = CYLINDER_GAUGE_STATE_FILL;
    bindUpAnim();
}

void CMCCylinderGauge::updateFill() {
    // State 2: advance the gauge-fill animation. The "in" arrow moves toward
    // a target frame proportional to the accumulated fill (mFill, capped at
    // one 1.0 level). When it reaches the end and a full level is pending,
    // bump the level counter, switch to the "full" burst animation (state 4)
    // and play a sound; at max level just hold and play the "full" cue.
    float fVar1 = mFill;
    if(fVar1 > 1.0f) {
        fVar1 = 1.0f;
    }
    float fVar2 = 1.0f + mAnimUp->GetFrame();
    u16 frameSize = mAnimUp->GetFrameSize();
    float fVar3 = fVar1 * ((float)frameSize - 1.0f);
    if(fVar2 > fVar3) {
        fVar2 = fVar3;
        if(mFill >= 1.0f) {
            if(mLevel < 9) {
                mLevel++;
                setLayoutTextBoxNumber(mLayout, "txt_sylinder", mLevel);
                mFill--;
                if(mFill < 0.0f) {
                    mFill = 0.0f;
                }
                mState = CYLINDER_GAUGE_STATE_FULL;
                bindFullAnim();
                mAnimFull->SetFrame(0.0f);
                playUISound(0xb1);
            } else {
                mFill = 1.0f;
                countPlayAward(0x80);
            }
        }
    }
    mAnimUp->SetFrame(fVar2);
    mLayout->Animate(0);
}

void CMCCylinderGauge::updateOut() {
    if(advanceAnimTransform(mAnimOut, 1.0f) == 0) {
        return;
    }
    mIdle = true;
}

void CMCCylinderGauge::updateFull() {
    if(advanceAnimTransform(mAnimFull, 1.0f) == 0) {
        return;
    }
    mState = CYLINDER_GAUGE_STATE_FILL;
    bindUpAnim();
    mAnimUp->SetFrame(0.0f);
    mLayout->Animate(0);
}

void CMCCylinderGauge::bindInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

void CMCCylinderGauge::bindUpAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimUp);
    mLayout->SetAnimationEnable(mAnimUp, true);
    mLayout->Animate(0);
}

void CMCCylinderGauge::bindFullAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimFull);
    mLayout->SetAnimationEnable(mAnimFull, true);
    mLayout->Animate(0);
}

void CMCCylinderGauge::bindOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimOut);
    mLayout->SetAnimationEnable(mAnimOut, true);
    mLayout->Animate(0);
}
