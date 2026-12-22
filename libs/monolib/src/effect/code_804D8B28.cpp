// Effect draw context (CDrawCtx): renders into a texture-work buffer sized to the
// view rect (used by code_804EE558.cpp and code_804F0258.cpp). Retail's second copy
// of the int-to-float constant after code_804D854C's shows that it is a separate TU.

#include <harness_catalog.h>
#include <revolution/gx.h>
#include <monolib/math.hpp>
#include <monolib/core/CViewFrame.hpp>
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/effect/code_804D854C.hpp"

// Retail: lwz r3,0x6C(r3); b CScnTexWorkMan::snapCursor / restoreCursor -- load the
// desktop's tex-work manager at +0x6C and tail-call (the callee ignores this).
void snapTexCursor(CScn* desktop) { desktop->mTexWorkMan->snapCursor(); }
void restoreTexCursor(CScn* desktop) { desktop->mTexWorkMan->restoreCursor(); }


// initEffectDrawCtx: init a draw context.
void initEffectDrawCtx(CDrawCtx* draw) {
    draw->mScene = 0;
    draw->mTexBuf = 0;
    draw->mHalfRes = 0;
}

// setupEffectDrawCtx: establish the draw context for a desktop, computing
//       the target texture size from the owning view's rect.
int setupEffectDrawCtx(CDrawCtx* draw, CScn* desktop, s32 halfRes) {
    CView* view = desktop->getView(desktop->findCamera(-1)->mIndex);
    ml::CRect rect;
    CView::insetRectToView(rect, view);
    draw->mScene = desktop;
    draw->mHalfRes = (u8)halfRes;
    if (halfRes == 0) {
        draw->mTexBuf = desktop->mTexWorkMan->allocBuffer((u16)rect.mSize.x,
                                               (u16)rect.mSize.y, 6);
    } else {
        draw->mTexBuf = desktop->mTexWorkMan->allocBuffer((u16)((u32)(s32)rect.mSize.x >> 1),
                                               (u16)((u32)(s32)rect.mSize.y >> 1), 6);
    }
    if (draw->mTexBuf == 0) {
        return 0;
    }
    return 1;
}

// releaseEffectDrawTex: release the draw-context texture object and clear the owner.
void releaseEffectDrawTex(CDrawCtx* draw) {
    if (draw->mTexBuf != 0) {
        // handle passed through as a dead 2nd arg; its load is CSE'd with the
        // guard compare, which is what puts the tested value in r4 like retail.
        draw->mScene->mTexWorkMan->release(draw->mTexBuf);
        draw->mTexBuf = 0;
    }
    draw->mScene = 0;
}

// blitEffectViewRect: load the draw-context texture and blit the view rect into it.
void blitEffectViewRect(CDrawCtx* draw, GXTexMapID p2, const ml::CVec2* p3) {
    CView* view = draw->mScene->getView(draw->mScene->findCamera(-1)->mIndex);
    ml::CRect rect;
    CView::insetRectToView(rect, view);
    s32 w = rect.mSize.x;
    s32 h = rect.mSize.y;
    if (p3 != 0) {
        w = (s32)(p3->x * (f32)rect.mSize.x);
        if (w & 1) w = (s16)(w + 1);
        h = (s32)(p3->y * (f32)rect.mSize.y);
        if (h & 1) h = (s16)(h + 1);
    }
    GXLoadTexObj(&draw->mTexBuf->mTexObj, p2);
    ml::CRect local;
    local.mPos.x = rect.mPos.x;
    local.mPos.y = rect.mPos.y;
    local.mSize.x = (s16)w;
    local.mSize.y = (s16)h;
    draw->mTexBuf->blitRect(&local, (u8)draw->mHalfRes, 0);
}
