// Full-screen tint quad (drawGradQuad).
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

void drawTexQuad(s32 texMap, CDrawCtx* draw, const ml::CCol4* color, s16 mode, TexMtxSrc* ctx);

// Copies the view into draw's texture with the colour channels swapped by mode.
// A tint below white needs the unswapped view behind it.
static inline void captureView(CDrawCtx* draw, const ml::CCol4* color, s32 mode) {
    static ml::CCol4 white(1.0f, 1.0f, 1.0f, 1.0f);

    if (color->r >= 1.0f && color->g >= 1.0f && color->b >= 1.0f) {
        blitEffectViewRect(draw, GX_TEXMAP0, NULL);
        DbgSetTevSwapMode(mode);
    } else if (color->a >= 1.0f) {
        DbgSetTevSwapMode(mode);
        blitEffectViewRect(draw, GX_TEXMAP0, NULL);
        drawTexQuad(0, draw, &white, -1, NULL);
        blitEffectViewRect(draw, GX_TEXMAP0, NULL);
        DbgSetTevSwapMode(0);
    } else {
        CDrawCtx sub;
        initEffectDrawCtx(&sub);
        if (setupEffectDrawCtx(&sub, draw->mScene, 0) != 0) {
            blitEffectViewRect(&sub, GX_TEXMAP0, NULL);
            DbgSetTevSwapMode(mode);
            drawTexQuad(0, &sub, &white, -1, NULL);
            blitEffectViewRect(draw, GX_TEXMAP0, NULL);
            DbgSetTevSwapMode(0);
            drawTexQuad(0, &sub, &white, -1, NULL);
            releaseEffectDrawTex(&sub);
        }
    }
}

// Draws the view over the whole screen, tinted by color.
void drawGradQuad(CScn* desktop, ml::CCol4* color, s32 mode, s32 halfRes, TexMtxSrc* mtxSrc) {
    if (color->a <= 0.0f) return;
    snapTexCursor(desktop);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, halfRes) != 0) {
        if (mtxSrc == NULL || !mtxSrc->hasTexture()) {
            captureView(&draw, color, mode);
            drawTexQuad(0, &draw, color, -1, NULL);
            DbgSetTevSwapMode(0);
        } else {
            captureView(&draw, color, mode);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawTexQuad(0, &draw, color, 1, mtxSrc);
            DbgSetTevSwapMode(0);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Gradient-shaded screen-space quad emitter (called from drawGradQuad).
// Refreshes the projection via pushProjMtx, configures the fixed-function
// pipeline and streams one full-screen quad strip straight into the main GX
// FIFO. mode < 0 draws an untextured gradient quad; mode >= 0 draws a
// textured quad whose second texcoord either uses the shared matrix (ctx ==
// NULL) or a transform rebuilt in place from ctx's source floats.
void drawTexQuad(s32 texMap, CDrawCtx* draw, const ml::CCol4* color, s16 mode, TexMtxSrc* ctx) {
    // Two distinct zero locals: MWCC keeps both live in f31/f29 across the
    // whole body and uses them for the register-sourced FIFO stores.
    const f32 zA = 0.0f;
    f32 fbW = (f32)(CDeviceVI::getRenderModeObj()->fbWidth);
    const f32 zB = 0.0f;
    f32 fbH = (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
    f32 fbH2 = (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
    f32 fbW2 = (f32)(CDeviceVI::getRenderModeObj()->fbWidth);
    pushProjMtx(1, fbH2, fbW2);

    Mtx mtxId;
    PSMTXIdentity(mtxId);
    GXLoadPosMtxImm(mtxId, 0);
    GXSetCurrentMtx(0);

    GXTexObj* tex = &draw->mTexBuf->mTexObj;
    GXInitTexObjFilter(tex, GX_LINEAR, GX_LINEAR);
    GXSetZMode(GX_FALSE, (GXCompare)7, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, (GXBlendFactor)4, (GXBlendFactor)5, GX_LO_CLEAR);
    GXLoadTexObj(tex, (GXTexMapID)texMap);

    if (mode < 0) {
        // Untextured gradient path: tint comes from the quad position scaled
        // by the ramp constant, packed to bytes.
        GXColor col;
        col.r = (u8)(s32)(color->r * 255.0f);
        col.g = (u8)(s32)(color->g * 255.0f);
        col.b = (u8)(s32)(color->b * 255.0f);
        col.a = (u8)(s32)(color->a * 255.0f);

        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        ml::CMat34* texMtx = getTexMtx(1, NULL);
        GXLoadTexMtxImm(texMtx->m, 0x1e, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, (GXColorSrc)1, (GXColorSrc)0, GX_LIGHT_NULL,
                      GX_DF_NONE, (GXAttnFn)2);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, (GXTevMode)0);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGB8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_NONE);

        GXBegin((GXPrimitive)0xA0, GX_VTXFMT0, 5);
        // Full-screen strip: (0,0)-(W,0)-(W,H)-(0,H)-(0,0).
        WGPIPE.f = zA; WGPIPE.f = zB;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = fbW; WGPIPE.f = zB;
        WGPIPE.f = 0.0f; WGPIPE.f = 1.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = fbW; WGPIPE.f = fbH;
        WGPIPE.f = 0.0f; WGPIPE.f = 1.0f; WGPIPE.f = 1.0f;
        WGPIPE.f = zA; WGPIPE.f = fbH;
        WGPIPE.f = 1.0f; WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = zA; WGPIPE.f = zB;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
    } else {
        // Textured path: tint color packed from the quad position.
        GXColor col;
        col.r = (u8)(s32)(color->r * 255.0f);
        col.g = (u8)(s32)(color->g * 255.0f);
        col.b = (u8)(s32)(color->b * 255.0f);
        col.a = (u8)(s32)(color->a * 255.0f);

        GXSetNumTexGens(2);
        GXSetNumTevStages(2);
        ml::CMat34* texMtx = getTexMtx(1, NULL);
        GXLoadTexMtxImm(texMtx->m, 0x1e, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
        if (ctx == NULL) {
            // Second texcoord uses the shared identity-ish matrix.
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x3c, GX_FALSE, 0x7d);
        } else {
            // Rebuild the second texture matrix in place from ctx's source
            // floats: diagonal from 0x18/0x1c/0x20, translation from
            // 0x0c/0x10/0x14 added to zero.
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
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, (GXTevMode)0);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGB8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);

        GXBegin((GXPrimitive)0xA0, GX_VTXFMT0, 5);
        WGPIPE.f = zA; WGPIPE.f = zB;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = fbW; WGPIPE.f = zB;
        WGPIPE.f = 0.0f; WGPIPE.f = 1.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = fbW; WGPIPE.f = fbH;
        WGPIPE.f = 0.0f; WGPIPE.f = 1.0f; WGPIPE.f = 1.0f;
        WGPIPE.f = 1.0f; WGPIPE.f = 1.0f;
        WGPIPE.f = zA; WGPIPE.f = fbH;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f; WGPIPE.f = 1.0f;
        WGPIPE.f = zA; WGPIPE.f = zB;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        if (ctx != NULL) {
            // The custom-matrix variant emits a wider texcoord tail.
            WGPIPE.f = 1.0f; WGPIPE.f = 1.0f; WGPIPE.f = 1.0f;
            WGPIPE.f = 0.0f; WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
            WGPIPE.f = 0.0f;
        }
    }
}
