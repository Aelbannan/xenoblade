#define IWORK_EVENT_INLINE_DTOR // inline-empty base dtor (CMenuKeyAssign idiom)
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <new>

CMenuFade* spFadeMenu; // name-guess: only this TU owns the fade-menu pointer at 0x80663FA0


// Fade parameters: fadeIn / fadeOut are frames for the full animation (turned
// into per-tick steps in Init; negative means one step of 1.0), wait is the
// hold time in ticks (negative means 25). state 1 holds and then fades out;
// any other state stays at full cover until createFadeMenu asks for the
// fade-out. dir picks the pane colour (0 = 0xff, 1 = all bits).
CMenuFade::CMenuFade(CScn* scn, s32 state, s32 dir, f32 fadeIn, f32 wait, f32 fadeOut)
    : mScn(scn), mAnimDefault(NULL), mCurrFrame(0.0f), mFadeIn(fadeIn), mWait(wait),
      mFadeOut(fadeOut), mMoveState(0), mState(state), mFadeActive(1), mDir(dir) {}

// Members and bases are destroyed by the compiler; the empty IWorkEvent /
// IScnRender / CTTask<IUICf> dtors are elided, leaving the retail double-beq
// and the direct CProcess base destruction.
CMenuFade::~CMenuFade() {}

/**
 * Initialises the fade layout and animation.
 *
 * Allocates a 0x4000-byte MEM2 region via mLayoutMem, then builds the
 * primary layout (mLayout) and default animation (mAnimDefault) from the
 * shared ARC resource (fadeout.brlyt / fadeout.brlan). Enables
 * mAnimDefault, computes per-frame durations from the animation frame size,
 * and sets the initial frame based on mState. Configures pane alpha via
 * PaneSetVtxColorByName based on mDir. Registers this object as an IScnRender
 * render callback at priority 0xd on the owning scene.
 */
void CMenuFade::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0x4000, "CMenuFade", 0);
    // Scoped region guard - destructor releases the region when Init finishes
    Class_8045F858 regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager_getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "fadeout.brlyt");

    accessor = CUICfManager_getArcResourceAccessor();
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

    // Configure the win_black pane's vertex colour
    switch (mDir) {
    case 0:
        PaneSetVtxColorByName(mLayout, "win_black", 0xff);
        break;
    case 1:
        PaneSetVtxColorByName(mLayout, "win_black", (u32)-1);
        break;
    }

    // Apply the computed frame and tick the animation
    mAnimDefault->SetFrame(mCurrFrame);
    mLayout->Animate(0);

    // Register as IScnRender callback at priority 0xd on the owning scene
    mScn->addRenderCB(this, 0xd, 0);
    mLayoutMem.validateHeap();
}

void CMenuFade::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);
    if (mLayout) {
        delete mLayout;
        mLayout = 0;
    }
    mLayoutMem.deleteRegion();
    spFadeMenu = 0;
}

void CMenuFade::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    switch (mMoveState) {
    case 0:
        mCurrFrame += mFadeIn;
        if (mCurrFrame >= (f32)mAnimDefault->GetFrameSize()) {
            mCurrFrame = (f32)(mAnimDefault->GetFrameSize() - 1);
            mMoveState = 1;
        }
        mAnimDefault->SetFrame(mCurrFrame);
        mLayout->Animate(0);
        break;
    case 1:
        if (mState == 1) {
            mCurrFrame += 1.0f;
            if (mCurrFrame >= mWait) {
                mCurrFrame = (f32)(mAnimDefault->GetFrameSize() - 1);
                mMoveState = 2;
            }
        } else {
            mFadeActive = 0;
        }
        break;
    case 2:
        mCurrFrame -= mFadeOut;
        if (mCurrFrame <= 0.0f) {
            mCurrFrame = 0.0f;
            mField54 = 1;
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
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

// Factory: build and register the single fade menu under `parent`. When one is
// already running, retarget it to fade out (recomputing the fade-out step) and
// return NULL.
extern "C" CMenuFade* createFadeMenu(CProcess* parent, CScn* scn, s32 state, s32 dir, f32 fadeIn,
                                     f32 wait, f32 fadeOut) {
    if (spFadeMenu != NULL) {
        f32 frameSize = (f32)spFadeMenu->mAnimDefault->GetFrameSize();
        spFadeMenu->mFadeOut = (fadeOut < 0.0f) ? 1.0f : frameSize / fadeOut;
        spFadeMenu->mMoveState = 2;
        spFadeMenu->mFadeActive = 1;
        spFadeMenu->mDir = dir;
        switch (spFadeMenu->mDir) {
        case 0:
            PaneSetVtxColorByName(spFadeMenu->mLayout, "win_black", 0xff);
            break;
        case 1:
            PaneSetVtxColorByName(spFadeMenu->mLayout, "win_black", (u32)-1);
            break;
        }
        return NULL;
    }
    spFadeMenu = new (CWorkThreadSystem::getWorkMem()) CMenuFade(scn, state, dir, fadeIn, wait, fadeOut);
    spFadeMenu->Regist(parent, false);
    return spFadeMenu;
}

CMenuFade* getFadeMenu() {
    return spFadeMenu;
}
extern "C" u8 isFadeActive(CMenuFade* fade) {
    return fade->mFadeActive;
}
extern "C" void triggerFadeMenu(CMenuFade* fade) {
    fade->mField54 = 1;
}

