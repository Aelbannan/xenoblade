#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <types.h>
#include "kyoshin/CTaskGame.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <new>
#include "kyoshin/CUICfManager.hpp"

CMenuFade* spFadeMenu; // name-guess

// Covers the screen. fadeIn and fadeOut are frames (negative: at once), wait the frames between them
// (negative: 25). With state 1 it fades out by itself, else create has to ask for it. dir 0 is black, 1 white.
CMenuFade::CMenuFade(CScn* scn, s32 state, s32 dir, f32 fadeIn, f32 wait, f32 fadeOut)
    : mScn(scn), mAnimDefault(nullptr), mCurrFrame(0.0f), mFadeIn(fadeIn), mWait(wait),
      mFadeOut(fadeOut), mMoveState(MOVE_STATE_FADE_IN), mState(state), mFadeActive(true), mDir(dir) {}

CMenuFade::~CMenuFade() {}

void CMenuFade::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0x4000, "CMenuFade", 0);
    CLayoutRegionScope regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "fadeout.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimDefault, accessor, "fadeout.brlan");

    mLayout->SetAnimationEnable(mAnimDefault, true);

    // Fade steps: frames for the whole animation become a per-tick step
    // (a negative length means a step of 1.0); a negative hold becomes 25.
    float frameSize = (float)mAnimDefault->GetFrameSize();
    mFadeIn = (mFadeIn < 0.0f) ? 1.0f : frameSize / mFadeIn;

    if (mWait < 0.0f) {
        mWait = 25.0f;
    }

    mFadeOut = (mFadeOut < 0.0f) ? 1.0f : frameSize / mFadeOut;

    // Initial frame: states 0/1 start fully clear, state 2 fully covered.
    switch (mState) {
    case 0:
        mCurrFrame = 0.0f;
        break;
    case 1:
        mCurrFrame = 0.0f;
        break;
    case 2:
        mCurrFrame = (float)mAnimDefault->GetFrameSize() - 1.0f;
        break;
    }

    switch (mDir) {
    case 0:
        PaneSetVtxColorByName(mLayout, "win_black", 0xff);
        break;
    case 1:
        PaneSetVtxColorByName(mLayout, "win_black", (u32)-1);
        break;
    }

    mAnimDefault->SetFrame(mCurrFrame);
    mLayout->Animate(0);

    mScn->addRenderCB(this, 0xd, 0);
    mLayoutMem.validateHeap();
}

void CMenuFade::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);
    if (mLayout) {
        delete mLayout;
        mLayout = nullptr;
    }
    mLayoutMem.deleteRegion();
    spFadeMenu = nullptr;
}

void CMenuFade::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    switch (mMoveState) {
    case MOVE_STATE_FADE_IN:
        mCurrFrame += mFadeIn;
        if (mCurrFrame >= (f32)mAnimDefault->GetFrameSize()) {
            mCurrFrame = (f32)(mAnimDefault->GetFrameSize() - 1);
            mMoveState = MOVE_STATE_HOLD;
        }
        mAnimDefault->SetFrame(mCurrFrame);
        mLayout->Animate(0);
        break;
    case MOVE_STATE_HOLD:
        if (mState == 1) {
            mCurrFrame += 1.0f;
            if (mCurrFrame >= mWait) {
                mCurrFrame = (f32)(mAnimDefault->GetFrameSize() - 1);
                mMoveState = MOVE_STATE_FADE_OUT;
            }
        } else {
            mFadeActive = false;
        }
        break;
    case MOVE_STATE_FADE_OUT:
        mCurrFrame -= mFadeOut;
        if (mCurrFrame <= 0.0f) {
            mCurrFrame = 0.0f;
            mRemoveRequest = true;
        }
        mAnimDefault->SetFrame(mCurrFrame);
        mLayout->Animate(0);
        break;
    }
}

void CMenuFade::Draw() {

}

void CMenuFade::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Opens the fade, or lets the running one fade out.
CMenuFade* CMenuFade::create(CProcess* parent, CScn* scn, s32 state, s32 dir, f32 fadeIn,
                                     f32 wait, f32 fadeOut) {
    if (spFadeMenu != nullptr) {
        f32 frameSize = (f32)spFadeMenu->mAnimDefault->GetFrameSize();
        spFadeMenu->mFadeOut = (fadeOut < 0.0f) ? 1.0f : frameSize / fadeOut;
        spFadeMenu->mMoveState = MOVE_STATE_FADE_OUT;
        spFadeMenu->mFadeActive = true;
        spFadeMenu->mDir = dir;
        switch (spFadeMenu->mDir) {
        case 0:
            PaneSetVtxColorByName(spFadeMenu->mLayout, "win_black", 0xff);
            break;
        case 1:
            PaneSetVtxColorByName(spFadeMenu->mLayout, "win_black", (u32)-1);
            break;
        }
        return nullptr;
    }
    spFadeMenu = new (CWorkThreadSystem::getWorkMem()) CMenuFade(scn, state, dir, fadeIn, wait, fadeOut);
    spFadeMenu->Regist(parent, false);
    return spFadeMenu;
}

CMenuFade* CMenuFade::getInstance() {
    return spFadeMenu;
}
bool CMenuFade::isActive() {
    return mFadeActive;
}
void CMenuFade::requestClose() {
    mRemoveRequest = true;
}

