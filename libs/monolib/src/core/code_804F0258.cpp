// Gradient bands (drawGradBands and its quad emitter).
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

void emitGradQuad(int texMap, CDrawCtx* drawCtx, const ml::CVec3* pos, const ml::CVec3* size,
                  const ml::CVec3* repeat, const ml::CCol4* color, int boundFlag, int flag,
                  TexMtxSrc* mtxCtx, u8 mode);

// Copies the view into draw's texture, shrunk by repeat when the bands show the
// view more than once. The shrink goes through a second texture.
static inline void captureView(CDrawCtx* draw, const ml::CVec3& repeat) {
    if (1.0f == repeat.x && 1.0f == repeat.y) {
        blitEffectViewRect(draw, GX_TEXMAP0, NULL);
        return;
    }
    CDrawCtx sub;
    initEffectDrawCtx(&sub);
    if (setupEffectDrawCtx(&sub, draw->mScene, 0) != 0) {
        // One percent of margin where it still fits.
        ml::CVec3 size;
        ml::CVec3 uv;
        if (repeat.x * 1.01f < 1.0f) {
            size.x = repeat.x * 1.01f;
            uv.x = 1.01f;
        } else {
            size.x = repeat.x;
            uv.x = 1.0f;
        }
        if (repeat.y * 1.01f < 1.0f) {
            size.y = repeat.y * 1.01f;
            uv.y = 1.01f;
        } else {
            size.y = repeat.y;
            uv.y = 1.0f;
        }
        size.z = repeat.z;
        uv.z = 1.0f;

        blitEffectViewRect(&sub, GX_TEXMAP0, NULL);
        emitGradQuad(0, &sub, &ml::CVec3::zero, &size, &uv, &ml::CCol4::white, -1, 0, NULL, 0);
        blitEffectViewRect(draw, GX_TEXMAP0, reinterpret_cast<const ml::CVec2*>(&size));
        emitGradQuad(0, &sub, &ml::CVec3::zero, &ml::CVec3::unit, &ml::CVec3::unit, &ml::CCol4::white, -1, 0, NULL, 0);
        releaseEffectDrawTex(&sub);
    }
}

// Draws the view tinted by color over the quad at pos, repeated dir times.
void drawGradBands(CScn* desktop, ml::CVec3* pos, ml::CVec3* dir, ml::CCol4* color, s32 halfRes,
                   TexMtxSrc* mtxSrc) {
    if (color->a <= 0.0f) return;
    snapTexCursor(desktop);

    // Keep the repeat in 0.01 .. 1.
    ml::CVec3 repeat = *dir;
    if (ml::CVec3::unit.x < repeat.x) repeat.x = ml::CVec3::unit.x;
    if (ml::CVec3::unit.y < repeat.y) repeat.y = ml::CVec3::unit.y;
    if (ml::CVec3::unit.z < repeat.z) repeat.z = ml::CVec3::unit.z;
    if (repeat.x < 0.01f) repeat.x = 0.01f;
    if (repeat.y < 0.01f) repeat.y = 0.01f;
    if (repeat.z < 0.01f) repeat.z = 0.01f;

    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, halfRes) != 0) {
        if (mtxSrc == NULL || !mtxSrc->hasTexture()) {
            captureView(&draw, repeat);
            emitGradQuad(0, &draw, pos, &ml::CVec3::unit, &repeat, color, -1, 1, NULL, 1);
        } else {
            captureView(&draw, repeat);
            mtxSrc->loadTexture(GX_TEXMAP1);
            emitGradQuad(0, &draw, pos, &ml::CVec3::unit, &repeat, color, 1, 1, mtxSrc, 1);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Gradient-shaded textured quad emitter worker (called from drawGradBands).
// Packs the RGBA color floats into bytes, picks a z-compare mode from the
// draw flags, computes a perspective split via tan() on the depth-sorted
// path, then streams a 4-vertex gradient quad into the main FIFO.
//
// flag==0 or degenerate z -> unsorted path: position normalized against the
// render target and offset by size; otherwise a perspective split point
// derived from the projection info and GX cache aspect ratio positions the
// quad. boundFlag<0 emits one texture layer; otherwise two (with an optional
// custom second matrix rebuilt in place inside mtxCtx).
void emitGradQuad(int texMap, CDrawCtx* drawCtx, const ml::CVec3* pos, const ml::CVec3* size,
                  const ml::CVec3* repeat, const ml::CCol4* color, int boundFlag, int flag,
                  TexMtxSrc* mtxCtx, u8 mode) {
    // Pack the four RGBA floats into bytes, staged through integer storage
    // (byte assemble -> word copy -> byte extract) as in retail.
    struct ByteColor {
        u8 b[4];
    };
    ByteColor in;
    in.b[0] = (u8)(s32)(color->r * 255.0f);
    in.b[1] = (u8)(s32)(color->g * 255.0f);
    in.b[2] = (u8)(s32)(color->b * 255.0f);
    in.b[3] = (u8)(s32)(color->a * 255.0f);
    union {
        ByteColor bytes;
        u32 raw;
    } stage;
    stage.bytes = in;
    u32 raw = stage.raw;
    union {
        u32 raw;
        GXColor c;
    } out;
    out.raw = raw;
    GXColor col = out.c;

    // Quad corners: A = top-left, B = bottom-right; z = depth plane value.
    f32 ax, ay, bx, by, z;

    if (flag != 0 && pos->z != 0.0f) {
        // Depth-sorted path.
        CScnItemCamera* cam = drawCtx->mScene->findCamera(-1);
        f32 persp = 0.5f * cam->mFovY;
        if (pos->z == 0.0f || 0.0f < pos->z) {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
            z = pos->z;
        } else {
            GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
            z = -pos->z;
        }
        DbgSetPerspectiveProj(drawCtx->mScene);
        f32 depthTan = z * (f32)tan(3.14f * persp / 180.0f);

        // Aspect ratio of the GX cache viewport, scaled by device width scale.
        CGXCache* gx = CDeviceGX::getCacheInstance();
        f32 aspect = 0.947f *
                     ((f32)(gx->rect4B8.mSize.x) /
                      (f32)(gx->rect4B8.mSize.y));
        aspect *= CDeviceVI::getWidthScale();

        // Split position: x measured against height, y against width.
        f32 splitX = 2.0f * depthTan * pos->x /
                     (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
        f32 negDT = -depthTan;
        ax = aspect * (splitX - depthTan);
        bx = aspect * (splitX + depthTan);
        f32 splitY = 2.0f * negDT * pos->y /
                     (f32)(CDeviceVI::getRenderModeObj()->fbWidth);
        z = -depthTan;
        ay = splitY + depthTan;
        by = splitY - depthTan;
    } else {
        // Unsorted path.
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        pushProjMtx(mode, 1.0f, 1.0f);
        z = 0.0f;
        ax = pos->x;
        ay = pos->y;
        if (ax != 0.0f) {
            ax /= (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
        }
        if (ay != 0.0f) {
            ay /= (f32)(CDeviceVI::getRenderModeObj()->fbWidth);
        }
        bx = ax + size->x;
        by = ay + size->y;
    }

    // Gradient direction extents; held in a stack array across the GX setup
    // calls below.
    f32 uv[2];
    uv[0] = repeat->x;
    uv[1] = repeat->y;

    Mtx mtxId;
    PSMTXIdentity(mtxId);
    GXLoadPosMtxImm(mtxId, 0);
    GXSetCurrentMtx(0);

    GXTexObj* tex = &drawCtx->mTexBuf->mTexObj;
    GXInitTexObjFilter(tex, GX_LINEAR, GX_LINEAR);
    GXSetBlendMode(GX_BM_BLEND, (GXBlendFactor)4, (GXBlendFactor)5, GX_LO_CLEAR);
    GXLoadTexObj(tex, (GXTexMapID)texMap);

    if (boundFlag < 0) {
        // Single-texture path.
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        ml::CMat34* tm = getTexMtx(mode, repeat);
        GXLoadTexMtxImm(tm->m, 0x1e, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, (GXColorSrc)1, (GXColorSrc)0,
                      GX_LIGHT_NULL, GX_DF_NONE, (GXAttnFn)2);
        GXColor matCol = col;
        GXSetChanMatColor(GX_COLOR0A0, matCol);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, (GXTevMode)0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)9, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xB, GX_CLR_RGBA, GX_RGB8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xD, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xB, GX_NONE);
        GXSetVtxDesc((GXAttr)0xD, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xE, GX_NONE);

        GXBegin((GXPrimitive)0xA0, GX_VTXFMT0, 4);
        WGPIPE.f = ax; WGPIPE.f = ay; WGPIPE.f = z;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = bx; WGPIPE.f = ay; WGPIPE.f = z; WGPIPE.f = uv[0]; WGPIPE.f = 0.0f;
        WGPIPE.f = bx; WGPIPE.f = by; WGPIPE.f = z; WGPIPE.f = uv[0]; WGPIPE.f = uv[1];
        WGPIPE.f = ax; WGPIPE.f = by; WGPIPE.f = z; WGPIPE.f = 0.0f; WGPIPE.f = uv[1];
    } else {
        // Two-texture path with an optional custom second matrix.
        GXSetNumTexGens(2);
        GXSetNumTevStages(2);
        ml::CMat34* tm = getTexMtx(mode, repeat);
        GXLoadTexMtxImm(tm->m, 0x1e, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
        if (mtxCtx == NULL) {
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x3c, GX_FALSE, 0x7d);
        } else {
            // Rebuild the second texture matrix in place from the source
            // floats (diagonal at 0x18/0x1c/0x20, translation at 0x0c/0x10/0x14).
            mtxCtx->mMtx[0][0] = mtxCtx->mScale.x;
            mtxCtx->mMtx[0][1] = 0.0f;
            mtxCtx->mMtx[0][2] = 0.0f;
            mtxCtx->mMtx[0][3] = 0.0f + mtxCtx->mTrans.x;
            mtxCtx->mMtx[1][0] = 0.0f;
            mtxCtx->mMtx[1][1] = mtxCtx->mScale.y;
            mtxCtx->mMtx[1][2] = 0.0f;
            mtxCtx->mMtx[1][3] = 0.0f + mtxCtx->mTrans.y;
            mtxCtx->mMtx[2][0] = 0.0f;
            mtxCtx->mMtx[2][1] = 0.0f;
            mtxCtx->mMtx[2][2] = mtxCtx->mScale.z;
            mtxCtx->mMtx[2][3] = 0.0f + mtxCtx->mTrans.z;
            GXLoadTexMtxImm(mtxCtx->mMtx, 0x21, GX_MTX_2x4);
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x21, GX_FALSE, 0x7d);
        }
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, (GXColorSrc)1, (GXColorSrc)0,
                      GX_LIGHT_NULL, GX_DF_NONE, (GXAttnFn)2);
        GXColor matCol = col;
        GXSetChanMatColor(GX_COLOR0A0, matCol);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, (GXTevMode)0);
        GXSetTevOrder((GXTevStageID)1, (GXTexCoordID)1, (GXTexMapID)boundFlag,
                      (GXChannelID)0xff);
        GXSetTevColorIn((GXTevStageID)1, (GXTevColorArg)0xf, (GXTevColorArg)0xf,
                        (GXTevColorArg)0xf, (GXTevColorArg)0x0);
        GXSetTevColorOp((GXTevStageID)1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn((GXTevStageID)1, (GXTevAlphaArg)7, (GXTevAlphaArg)0,
                        (GXTevAlphaArg)4, (GXTevAlphaArg)7);
        GXSetTevAlphaOp((GXTevStageID)1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)9, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xB, GX_CLR_RGBA, GX_RGB8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xD, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xE, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xB, GX_NONE);
        GXSetVtxDesc((GXAttr)0xD, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xE, GX_DIRECT);

        GXBegin((GXPrimitive)0xA0, GX_VTXFMT0, 4);
        WGPIPE.f = ax; WGPIPE.f = ay; WGPIPE.f = z;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = bx; WGPIPE.f = ay; WGPIPE.f = z; WGPIPE.f = uv[0]; WGPIPE.f = 0.0f;
        WGPIPE.f = 0.0f; WGPIPE.f = 0.0f;
        WGPIPE.f = bx; WGPIPE.f = by; WGPIPE.f = z; WGPIPE.f = uv[0]; WGPIPE.f = uv[1];
        WGPIPE.f = 1.0f; WGPIPE.f = 1.0f;
        WGPIPE.f = ax; WGPIPE.f = by; WGPIPE.f = z; WGPIPE.f = 0.0f; WGPIPE.f = uv[1];
        WGPIPE.f = 0.0f; WGPIPE.f = 1.0f;
    }
}
