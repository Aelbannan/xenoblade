// Decompiled for monolib/src/effect/code_804D854C
//
// Fog setup + draw-context helpers shared with the CScnTexWorkMan / marker
// draw pipeline (also referenced from monolib/src/core/code_804EE558.cpp).

#include <harness_catalog.h>
#include <revolution/gx.h>
#include <monolib/math.hpp>
#include <monolib/core/CViewFrame.hpp>
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/scn/CScnMem.hpp"
#include "monolib/effect/code_804CC2B8.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"

// The retail GXSetFog takes the color by pointer (repo header passes by value).
typedef void (*GXSetFogPtr)(GXFogType, const GXColor*, f32, f32, f32, f32);

struct EffectSdata2F64 { f64 v; };
extern const EffectSdata2F64 sFogMagicSigned;
extern const EffectSdata2F64 sFogMagicUnsigned;

static inline f32 sFogU32ToF32(u32 value) {
    union {
        f64 d;
        u32 w[2];
    } u;
    u.w[1] = value;
    u.w[0] = 0x43300000u;
    return (f32)(u.d - sFogMagicUnsigned.v);
}



// Scn object returned by CScn::findCamera (field_0x0c selects a view).
struct ScnObj {
    u8 pad_0x00[0x0c];
    void* field_0x0c;
};




// resolveEffectFog: resolve the active fog into sTrailFogCur. While a fade is
// running (sFogFadeFrames > 0) the saved fog (sTrailFogBackup) is blended
// toward the scene fog by the remaining-frame ratio.
void resolveEffectFog() {
    if (sFogFadeFrames <= 0) {
        s32 idx = sTrailFogIndex;
        copyFogParams(sTrailFogCur, getScnG3dRoot(sActiveSceneRoot)->GetFog(idx));
        return;
    }

    // Only the leading parameters are filled; tmp's adjustment table stays
    // uninitialized (matching retail).
    s32 idx = sTrailFogIndex;
    nw4r::g3d::FogData tmp;
    copyFogParams(tmp, getScnG3dRoot(sActiveSceneRoot)->GetFog(idx));

    // Fade weight derived from the frames-remaining counter.
    union {
        f64 d;
        u32 w[2];
    } fadeConv;
    fadeConv.w[1] = (u32)sFogFadeFrames ^ 0x80000000u;
    fadeConv.w[0] = 0x43300000u;
    f32 blend = 1.0f - (f32)(fadeConv.d - sFogMagicSigned.v) / 30.0f;

    nw4r::g3d::FogData work[2];
    work[0] = sTrailFogBackup;
    work[1] = tmp;

    if (tmp.type == GX_FOG_NONE) {
        work[1] = sTrailFogBackup;
        work[1].color.r = sFogOverrideColor.r;
        work[1].color.g = sFogOverrideColor.g;
        work[1].color.b = sFogOverrideColor.b;
        work[1].color.a = sFogOverrideColor.a;
    }
    if (work[0].type == GX_FOG_NONE) {
        work[0] = tmp;
        work[0].color.r = sFogOverrideColor.r;
        work[0].color.g = sFogOverrideColor.g;
        work[0].color.b = sFogOverrideColor.b;
        work[0].color.a = sFogOverrideColor.a;
    }

    // Colors are normalized, blended, then rescaled for the output record.
    f32 base[4];
    base[0] = sFogU32ToF32(work[0].color.r) / 255.0f;
    base[1] = sFogU32ToF32(work[0].color.g) / 255.0f;
    base[2] = sFogU32ToF32(work[0].color.b) / 255.0f;
    base[3] = sFogU32ToF32(work[0].color.a) / 255.0f;

    f32 tgt[4];
    tgt[0] = sFogU32ToF32(work[1].color.r) / 255.0f;
    tgt[1] = sFogU32ToF32(work[1].color.g) / 255.0f;
    tgt[2] = sFogU32ToF32(work[1].color.b) / 255.0f;
    tgt[3] = sFogU32ToF32(work[1].color.a) / 255.0f;

    // Past halfway the blend snaps to the scene fog record entirely.
    GXFogType selType;
    if (blend < 0.5f) {
        selType = work[0].type;
    } else {
        selType = work[1].type;
    }

    f32 w = 1.0f - blend;

    f32 out[4];
    out[0] = tgt[0] * blend + base[0] * w;
    out[1] = tgt[1] * blend + base[1] * w;
    out[2] = tgt[2] * blend + base[2] * w;
    out[3] = tgt[3] * blend + base[3] * w;

    nw4r::g3d::FogData* dst = &sTrailFogCur;
    dst->type = selType;

    GXColor color;
    *(u32*)&color = 0;
    color.r = (u8)(out[0] * 255.0f);
    color.g = (u8)(out[1] * 255.0f);
    color.b = (u8)(out[2] * 255.0f);
    color.a = (u8)(1.0f * 255.0f);

    dst->startz = blend * (work[1].startz - work[0].startz) + work[0].startz;
    dst->endz = blend * (work[1].endz - work[0].endz) + work[0].endz;
    dst->nearz = blend * (work[1].nearz - work[0].nearz) + work[0].nearz;
    dst->farz = blend * (work[1].farz - work[0].farz) + work[0].farz;
    dst->color = color;
}

__attribute__((section(".sdata2"), used))
extern const EffectSdata2F64 sFogMagicSigned = { 4503601774854144.0 };
__attribute__((section(".sdata2"), used))
extern const EffectSdata2F64 sFogMagicUnsigned = { 4503599627370496.0 };

// Retail: lwz r3,0x6C(r3); b CScnTexWorkMan::snapCursor / restoreCursor -- load the
// desktop's tex-work manager at +0x6C and tail-call (the callee ignores this).
void snapTexCursor(CScn* desktop) { desktop->mTexWorkMan->snapCursor(); }
void restoreTexCursor(CScn* desktop) { desktop->mTexWorkMan->restoreCursor(); }


// pushEffectFog: push fog state (or a cleared/default fog).
void pushEffectFog(int p1, int UNUSED_p2) {
    if (sSceneIsActiveRoot != 0 && p1 != 0) {
        GXColor color = sTrailFogCur.color;
        ((GXSetFogPtr)GXSetFog)(sTrailFogCur.type, &color,  // DEBT(callcast): SDK header passes GXColor by value; retail view passes &color (pointer) in r4
                                sTrailFogCur.startz, sTrailFogCur.endz,
                                sTrailFogCur.nearz, sTrailFogCur.farz);
    } else {
        GXColor color;
        *(u32*)&color = 0;
        f32 c = 0.0f;
        ((GXSetFogPtr)GXSetFog)((GXFogType)0, &color, c, c, c, c);  // DEBT(callcast): SDK header passes GXColor by value; retail view passes &color (pointer) in r4
    }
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

// initEffectDrawCtx: init a draw context.
void initEffectDrawCtx(CDrawCtx* draw) {
    draw->mScene = 0;
    draw->mTexBuf = 0;
    draw->mHalfRes = 0;
}

// setupEffectDrawCtx: establish the draw context for a desktop/material, computing
//       the target texture size from the owning view's rect.
int setupEffectDrawCtx(CDrawCtx* draw, CScn* desktop, void* material) {
    ScnObj* obj = (ScnObj*)desktop->findCamera(-1);
    CView* view = desktop->getView((s32)obj->field_0x0c);
    ml::CRect rect;
    CView::insetRectToView(rect, view);
    draw->mScene = desktop;
    draw->mHalfRes = (u8)(u32)material;
    if (material == 0) {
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

// blitEffectViewRect: load the draw-context texture and blit the view rect into it.
void blitEffectViewRect(CDrawCtx* draw, GXTexMapID p2, const ml::CVec2* p3) {
    ScnObj* obj = (ScnObj*)draw->mScene->findCamera(-1);
    CView* view = draw->mScene->getView((s32)obj->field_0x0c);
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
