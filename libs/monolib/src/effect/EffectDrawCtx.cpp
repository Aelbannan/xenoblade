// Effect draw context (CDrawCtx): renders into a texture-work buffer sized to the
// view rect (used by CLytBind.cpp and GradBands.cpp).

#include <harness_catalog.h>
#include <revolution/gx.h>
#include <monolib/math.hpp>
#include <monolib/core/CViewFrame.hpp>
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/effect/EffectDrawCtx.hpp"

// Remember and restore the write position of the scene's work textures.
void snapTexCursor(CScn* desktop) { desktop->mTexWorkMan->snapCursor(); }
void restoreTexCursor(CScn* desktop) { desktop->mTexWorkMan->restoreCursor(); }


// initEffectDrawCtx: init a draw context.
void initEffectDrawCtx(CDrawCtx* draw) {
    draw->mScene = nullptr;
    draw->mTexBuf = nullptr;
    draw->mHalfRes = 0;
}

// setupEffectDrawCtx: establish the draw context for a desktop, computing
//       the target texture size from the owning view's rect.
int setupEffectDrawCtx(CDrawCtx* draw, CScn* desktop, s32 halfRes) {
    CView* view = desktop->getView(desktop->findCamera(-1)->mIndex);
    ml::CRect16 rect = view->getScreenClientRect();
    draw->mScene = desktop;
    draw->mHalfRes = (u8)halfRes;
    if (halfRes == 0) {
        draw->mTexBuf = desktop->mTexWorkMan->allocBuffer((u16)rect.mSize.x,
                                               (u16)rect.mSize.y, 6);
    } else {
        draw->mTexBuf = desktop->mTexWorkMan->allocBuffer((u16)((u32)(s32)rect.mSize.x >> 1),
                                               (u16)((u32)(s32)rect.mSize.y >> 1), 6);
    }
    if (draw->mTexBuf == nullptr) {
        return 0;
    }
    return 1;
}

// releaseEffectDrawTex: release the draw-context texture object and clear the owner.
void releaseEffectDrawTex(CDrawCtx* draw) {
    if (draw->mTexBuf != nullptr) {
        draw->mScene->mTexWorkMan->release(draw->mTexBuf);
        draw->mTexBuf = nullptr;
    }
    draw->mScene = nullptr;
}

// blitEffectViewRect: load the draw-context texture and blit the view rect into it.
void blitEffectViewRect(CDrawCtx* draw, GXTexMapID texMap, const ml::CVec2* scale) {
    CView* view = draw->mScene->getView(draw->mScene->findCamera(-1)->mIndex);
    ml::CRect16 rect = view->getScreenClientRect();
    s32 w = rect.mSize.x;
    s32 h = rect.mSize.y;
    if (scale != nullptr) {
        w = (s32)(scale->x * (f32)rect.mSize.x);
        if (w & 1) w = (s16)(w + 1);
        h = (s32)(scale->y * (f32)rect.mSize.y);
        if (h & 1) h = (s16)(h + 1);
    }
    GXLoadTexObj(&draw->mTexBuf->mTexObj, texMap);
    ml::CRect16 local;
    local.mPos.x = rect.mPos.x;
    local.mPos.y = rect.mPos.y;
    local.mSize.x = (s16)w;
    local.mSize.y = (s16)h;
    draw->mTexBuf->blitRect(&local, (u8)draw->mHalfRes, 0);
}
