// Screen-space quad strip (blitTexQuad).
#include <harness_catalog.h>
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <math.h>
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/core/code_804F0258.hpp"
#include "monolib/core/CLytBind.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceGX.hpp"

// Textured-quad blit entry: clamps the screen-space position to the render
// target, then emits the quad through the shared draw pipeline.
void streamGradStrip(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 boundFlag, TexMtxSrc* mtxSrc, f32 alpha, f32 alphaMax);

void blitTexQuad(CScn* desktop, ml::CVec3* pos, ml::CCol4* color, f32 alpha, f32 alphaMax, s32 halfRes,
                 TexMtxSrc* mtxSrc) {
    if (color->a <= 0.0f || alpha <= 0.0f) return;
    if (alphaMax <= 0.0f) alphaMax = alpha;

    ml::CVec3 p = *pos;
    f32 fbH = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    f32 fbW = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    if (p.x < 0.0f) p.x = 0.0f;
    if (p.y < 0.0f) p.y = 0.0f;
    if (fbW < p.x) p.x = fbW;
    if (fbH < p.y) p.y = fbH;

    snapTexCursor(desktop);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, halfRes) != 0) {
        if (mtxSrc == NULL || !mtxSrc->hasTexture()) {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            streamGradStrip(0, &draw, &p, color, -1, NULL,
                          alpha, alphaMax);
        } else {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            mtxSrc->loadTexture(GX_TEXMAP1);
            streamGradStrip(0, &draw, &p, color, 1, mtxSrc,
                          alpha, alphaMax);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Textured quad blit worker (see blitTexQuad). Normalizes the quad
// position against the render-mode dimensions, refreshes the projection via
// pushProjMtx, configures the fixed-function pipeline and streams a
// gradient quad strip straight into the main GX FIFO. The strip's corner
// offsets walk by alphaMax-scaled steps each iteration and the color alpha
// byte halves per emitted quad until it reaches zero.
void streamGradStrip(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 boundFlag, TexMtxSrc* mtxSrc, f32 alpha, f32 alphaMax) {
    const f32 zero = 0.0f;

    // Framebuffer dims: height first, then width, each via its own
    // getRenderModeObj fetch (matches retail fetch order).
    f32 x1 = (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
    f32 ratio = alpha / alphaMax;
    f32 y1 = (f32)(CDeviceVI::getRenderModeObj()->fbWidth);

    f32 px = pos->x;
    f32 py = pos->y;

    // Normalize the quad position against the framebuffer size.
    f32 kx = 0.5f * x1;
    f32 tx = px / kx;
    f32 dx = (x1 - px) / kx;
    f32 ky = 0.5f * y1;
    f32 ty = py / ky;
    f32 dy = (y1 - py) / ky;

    // Gradient color packed to bytes for the indexed color attribute.
    // Kept as a 4-byte array so it lives in a stack slot like retail
    // (MWCC stages the four fctiwz results through spill slots and packs
    // them with a single word copy).
    s8 col[4];
    col[0] = (s8)(color->r * 255.0f);
    col[1] = (s8)(color->g * 255.0f);
    col[2] = (s8)(color->b * 255.0f);
    col[3] = (s8)(color->a * 255.0f);

    f32 u0 = px / x1;
    f32 v0 = py / y1;

    // Running corner offsets: two start at zero, two at the framebuffer
    // extents, and every emitted quad advances them by the scaled steps.
    f32 x0 = zero;
    f32 stepPx = alphaMax * tx;
    f32 stepDx = alphaMax * dx;
    f32 stepPy = alphaMax * ty;
    f32 stepDy = alphaMax * dy;
    f32 y0 = zero;

    // Projection refresh dims (retail reads efbHeight for both slots here).
    f32 mh = (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
    f32 mw = (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
    pushProjMtx(1, mw, mh);

    Mtx mtxId;
    PSMTXIdentity(mtxId);
    GXLoadPosMtxImm(mtxId, 0);
    GXSetCurrentMtx(0);
    GXInitTexObjFilter(&draw->mTexBuf->mTexObj, GX_LINEAR, GX_LINEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, (GXBlendFactor)4, (GXBlendFactor)5, GX_LO_CLEAR);
    GXLoadTexObj(&draw->mTexBuf->mTexObj, (GXTexMapID)texMap);


    if (boundFlag < 0) {
        // Untextured single-texgen gradient path.
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        ml::CMat34* texMtx = getTexMtx(1, NULL);
        GXLoadTexMtxImm(texMtx->m, 0x1e, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, (GXColorSrc)1, (GXColorSrc)0, GX_LIGHT_NULL,
                      GX_DF_NONE, (GXAttnFn)2);
        u32 amb = 0xFFFFFFFFu;
        GXSetChanAmbColor(GX_COLOR0A0, *reinterpret_cast<GXColor*>(&amb));
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGB8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xE, GX_NONE);

        s16 i = 0;
        while ((f64)i < ratio) {
            x0 -= stepPx;
            x1 += stepDx;
            col[3] >>= 1;
            y0 -= stepPy;
            y1 += stepDy;
            if (col[3] == 0) return;
            GXBegin((GXPrimitive)0xA0, GX_VTXFMT0, 6);
            WGPIPE.f = px;
            WGPIPE.f = py;
            WGPIPE.f = zero;
            WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
            WGPIPE.f = u0;
            WGPIPE.f = v0;
            WGPIPE.f = zero;
            WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
            WGPIPE.f = zero; WGPIPE.f = zero;
            WGPIPE.f = x1; WGPIPE.f = y0;
            WGPIPE.f = zero;
            WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
            WGPIPE.f = zero; WGPIPE.f = zero;
            WGPIPE.f = x1; WGPIPE.f = y1;
            WGPIPE.f = zero;
            WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
            WGPIPE.f = 1.0f; WGPIPE.f = zero;
            WGPIPE.f = x1; WGPIPE.f = y1;
            WGPIPE.f = 1.0f; WGPIPE.f = 1.0f;
            WGPIPE.f = 1.0f;
            WGPIPE.f = x0; WGPIPE.f = y1;
            WGPIPE.f = zero;
            WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
            WGPIPE.f = zero; WGPIPE.f = 1.0f;
            WGPIPE.f = x0; WGPIPE.f = y0;
            WGPIPE.f = zero;
            WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
            WGPIPE.f = zero; WGPIPE.f = zero;
            WGPIPE.f = zero;
            i++;
        }
        return;
    }

    // Textured path: second texcoord either uses the shared matrix or a
    // transform rebuilt in place from mtxSrc's source floats.
    u32 amb = 0xFFFFFFFFu;
    GXSetNumTexGens(2);
    GXSetNumTevStages(2);
    ml::CMat34* texMtx = getTexMtx(1, NULL);
    GXLoadTexMtxImm(texMtx->m, 0x1e, GX_MTX_2x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
    if (mtxSrc == NULL) {
        GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x3c, GX_FALSE, 0x7d);
    } else {
        TexMtxSrc* ctx = mtxSrc;
        const f32 zc = 0.0f;
        ctx->mMtx[0][0] = ctx->mScale.x;
        ctx->mMtx[0][1] = zc;
        ctx->mMtx[0][2] = zc;
        ctx->mMtx[1][0] = zc;
        ctx->mMtx[1][1] = ctx->mScale.y;
        ctx->mMtx[1][2] = zc;
        ctx->mMtx[2][0] = zc;
        ctx->mMtx[2][1] = zc;
        ctx->mMtx[2][2] = ctx->mScale.z;
        ctx->mMtx[0][3] = zc + ctx->mTrans.x;
        ctx->mMtx[1][3] = zc + ctx->mTrans.y;
        ctx->mMtx[2][3] = zc + ctx->mTrans.z;
        GXLoadTexMtxImm(ctx->mMtx, 0x21, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x21, GX_FALSE, 0x7d);
    }
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, (GXColorSrc)1, (GXColorSrc)0, GX_LIGHT_NULL,
                  GX_DF_NONE, (GXAttnFn)2);
    GXSetChanAmbColor(GX_COLOR0A0, *reinterpret_cast<GXColor*>(&amb));
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGB8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xE, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc((GXAttr)0xE, GX_DIRECT);

    s16 i = 0;
    while ((f64)i < ratio) {
        x0 -= stepPx;
        x1 += stepDx;
        col[3] >>= 1;
        y0 -= stepPy;
        y1 += stepDy;
        if (col[3] == 0) return;
        GXBegin((GXPrimitive)0xA0, GX_VTXFMT0, 6);
        WGPIPE.f = px;
        WGPIPE.f = py;
        WGPIPE.f = zero;
        WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
        WGPIPE.f = u0;
        WGPIPE.f = v0;
        WGPIPE.f = zero;
        WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
        WGPIPE.f = zero; WGPIPE.f = zero;
        WGPIPE.f = x1; WGPIPE.f = y0;
        WGPIPE.f = zero; WGPIPE.f = zero;
        WGPIPE.f = zero;
        WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
        WGPIPE.f = zero; WGPIPE.f = zero;
        WGPIPE.f = x1; WGPIPE.f = y0;
        WGPIPE.f = x1; WGPIPE.f = y1;
        WGPIPE.f = zero;
        WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
        WGPIPE.f = 1.0f; WGPIPE.f = zero;
        WGPIPE.f = x1; WGPIPE.f = y1;
        WGPIPE.f = 1.0f; WGPIPE.f = 1.0f;
        WGPIPE.f = 1.0f;
        WGPIPE.f = x0; WGPIPE.f = y1;
        WGPIPE.f = zero;
        WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
        WGPIPE.f = zero; WGPIPE.f = 1.0f;
        WGPIPE.f = x0; WGPIPE.f = y0;
        WGPIPE.f = zero; WGPIPE.f = zero;
        WGPIPE.c = col[0]; WGPIPE.c = col[1]; WGPIPE.c = col[2]; WGPIPE.c = col[3];
        WGPIPE.f = zero; WGPIPE.f = zero;
        WGPIPE.f = x0; WGPIPE.f = y0;
        WGPIPE.f = zero; WGPIPE.f = zero;
        i++;
    }
}
