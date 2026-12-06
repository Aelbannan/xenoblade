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
    : mScn(scn), mAnimDefault(NULL), field_0x7c(0.0f), field_0x80(fadeIn), field_0x84(wait),
      field_0x88(fadeOut), mMoveState(0), field_0x90(state), field_0x94(1), field_0x98(dir) {}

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
 * and sets the initial frame based on field_0x90. Configures pane alpha via
 * PaneSetVtxColorByName based on field_0x98. Registers this object as an IScnRender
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
    field_0x80 = (field_0x80 < 0.0f) ? 1.0f : frameSize / field_0x80;

    if (field_0x84 < 0.0f) {
        field_0x84 = 25.0f;
    }

    field_0x88 = (field_0x88 < 0.0f) ? 1.0f : frameSize / field_0x88;

    // Initial frame: states 0/1 start fully clear, state 2 fully covered.
    switch (field_0x90) {
    case 0:
        field_0x7c = 0.0f;
        break;
    case 1:
        field_0x7c = 0.0f;
        break;
    case 2:
        field_0x7c = (float)mAnimDefault->GetFrameSize() - 1.0f;
        break;
    }

    // Configure the win_black pane's vertex colour
    switch (field_0x98) {
    case 0:
        PaneSetVtxColorByName(mLayout, "win_black", 0xff);
        break;
    case 1:
        PaneSetVtxColorByName(mLayout, "win_black", (u32)-1);
        break;
    }

    // Apply the computed frame and tick the animation
    mAnimDefault->SetFrame(field_0x7c);
    mLayout->Animate(0);

    // Register as IScnRender callback at priority 0xd on the owning scene
    mScn->addRenderCB(this, 0xd, 0);
    mLayoutMem.validateHeap();
}

void CMenuFade::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    switch (mMoveState) {
    case 0:
        field_0x7c += field_0x80;
        if (field_0x7c >= (f32)mAnimDefault->GetFrameSize()) {
            field_0x7c = (f32)(mAnimDefault->GetFrameSize() - 1);
            mMoveState = 1;
        }
        mAnimDefault->SetFrame(field_0x7c);
        mLayout->Animate(0);
        break;
    case 1:
        if (field_0x90 == 1) {
            field_0x7c += 1.0f;
            if (field_0x7c >= field_0x84) {
                field_0x7c = (f32)(mAnimDefault->GetFrameSize() - 1);
                mMoveState = 2;
            }
        } else {
            field_0x94 = 0;
        }
        break;
    case 2:
        field_0x7c -= field_0x88;
        if (field_0x7c <= 0.0f) {
            field_0x7c = 0.0f;
            mField54 = 1;
        }
        mAnimDefault->SetFrame(field_0x7c);
        mLayout->Animate(0);
        break;
    }
}

void CMenuFade::Draw() {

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
        spFadeMenu->field_0x88 = (fadeOut < 0.0f) ? 1.0f : frameSize / fadeOut;
        spFadeMenu->mMoveState = 2;
        spFadeMenu->field_0x94 = 1;
        spFadeMenu->field_0x98 = dir;
        switch (spFadeMenu->field_0x98) {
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
extern "C" u8 isFadeActive(u8* pthis) {
    return ((CMenuFade*)pthis)->field_0x94;
}
extern "C" void triggerFadeMenu(CMenuFade* pthis) {
    pthis->mField54 = 1;
}
extern "C" CMenuFade* __dt__9CMenuFadeFv(CMenuFade* self, int deleteFlag);
void fwdFadeDtor58(CMenuFade* p) {
    ((void(*)(CMenuFade*))__dt__9CMenuFadeFv)((CMenuFade*)((char*)p - 0x58));
}
extern "C" void cbRenderBefore__9CMenuFadeFP4CScn(void* self);
void fwdFadeCbRender5C(void* self) { ((void(*)(void*))cbRenderBefore__9CMenuFadeFP4CScn)((char*)self - 0x5c); }
void fwdFadeDtor5C(void* arg0) {
    ((void(*)(CMenuFade*))__dt__9CMenuFadeFv)((struct CMenuFade*)((char*)arg0 - 0x5C));
}

