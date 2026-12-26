#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include <types.h>
#include "kyoshin/CTaskGame.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <new>
#include "kyoshin/CUICfManager.hpp"

CMenuFade* spFadeMenu; // name-guess

// Covers the screen. fadeIn and fadeOut are frames (negative: at once), wait the frames between them
// (negative: 25). With state 1 it fades out by itself, else create has to ask for it. dir 0 is black, 1 white.
CMenuFade::CMenuFade(CScn* scn, s32 kind, s32 color, f32 fadeIn, f32 wait, f32 fadeOut)
    : mScn(scn), mAnimFadeOut(nullptr), mCurrFrame(0.0f), mFadeIn(fadeIn), mWait(wait),
      mFadeOut(fadeOut), mMoveState(MOVE_STATE_FADE_IN), mKind(kind), mFadeActive(true), mColor(color) {}

CMenuFade::~CMenuFade() {}

void CMenuFade::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0x4000, "CMenuFade", 0);
    CLayoutRegionScope regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "fadeout.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimFadeOut, accessor, "fadeout.brlan");

    mLayout->SetAnimationEnable(mAnimFadeOut, true);

    // Fade steps: frames for the whole animation become a per-tick step
    // (a negative length means a step of 1.0); a negative hold becomes 25.
    float frameSize = (float)mAnimFadeOut->GetFrameSize();
    mFadeIn = (mFadeIn < 0.0f) ? 1.0f : frameSize / mFadeIn;

    if (mWait < 0.0f) {
        mWait = 25.0f;
    }

    mFadeOut = (mFadeOut < 0.0f) ? 1.0f : frameSize / mFadeOut;

    // The first frame is clear, the last one covers the screen.
    switch (mKind) {
    case KIND_OUT:
        mCurrFrame = 0.0f;
        break;
    case KIND_OUT_IN:
        mCurrFrame = 0.0f;
        break;
    case KIND_IN:
        mCurrFrame = (float)mAnimFadeOut->GetFrameSize() - 1.0f;
        break;
    }

    switch (mColor) {
    case COLOR_BLACK:
        PaneSetVtxColorByName(mLayout, "win_black", 0x000000FF);
        break;
    case COLOR_WHITE:
        PaneSetVtxColorByName(mLayout, "win_black", 0xFFFFFFFF);
        break;
    }

    mAnimFadeOut->SetFrame(mCurrFrame);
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
        if (mCurrFrame >= (f32)mAnimFadeOut->GetFrameSize()) {
            mCurrFrame = (f32)(mAnimFadeOut->GetFrameSize() - 1);
            mMoveState = MOVE_STATE_HOLD;
        }
        mAnimFadeOut->SetFrame(mCurrFrame);
        mLayout->Animate(0);
        break;
    case MOVE_STATE_HOLD:
        if (mKind == KIND_OUT_IN) {
            mCurrFrame += 1.0f;
            if (mCurrFrame >= mWait) {
                mCurrFrame = (f32)(mAnimFadeOut->GetFrameSize() - 1);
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
        mAnimFadeOut->SetFrame(mCurrFrame);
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
CMenuFade* CMenuFade::create(CProcess* parent, CScn* scn, s32 kind, s32 color, f32 fadeIn,
                                     f32 wait, f32 fadeOut) {
    if (spFadeMenu != nullptr) {
        f32 frameSize = (f32)spFadeMenu->mAnimFadeOut->GetFrameSize();
        spFadeMenu->mFadeOut = (fadeOut < 0.0f) ? 1.0f : frameSize / fadeOut;
        spFadeMenu->mMoveState = MOVE_STATE_FADE_OUT;
        spFadeMenu->mFadeActive = true;
        spFadeMenu->mColor = color;
        switch (spFadeMenu->mColor) {
        case COLOR_BLACK:
            PaneSetVtxColorByName(spFadeMenu->mLayout, "win_black", 0x000000FF);
            break;
        case COLOR_WHITE:
            PaneSetVtxColorByName(spFadeMenu->mLayout, "win_black", 0xFFFFFFFF);
            break;
        }
        return nullptr;
    }
    spFadeMenu = new (CWorkThreadSystem::getWorkMem()) CMenuFade(scn, kind, color, fadeIn, wait, fadeOut);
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

