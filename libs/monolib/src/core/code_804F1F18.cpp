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

void blitTexQuad(CScn* desktop, const ml::CVec3* pos, const ml::CCol4* color, f32 alpha, f32 alphaMax, s32 halfRes,
                 TexMtxSrc* mtxSrc) {
    if (color->a <= 0.0f) return;
    if (alpha <= 0.0f) return;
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
        if (mtxSrc == NULL || mtxSrc->mTex == NULL || mtxSrc->mIndex < 0) {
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

// Distance from pos to the near and the far edge of the screen, in halves of its size.
static inline f32 nearSide(f32 pos, f32 size) {
    f32 out;
    f32 half = 0.5f * size;
    out = pos / half;
    return out;
}

static inline f32 farSide(f32 pos, f32 size) {
    return (size - pos) / (0.5f * size);
}

// Draws draw's texture as a stack of fans around pos, tinted by color. Every layer
// is alphaMax wider than the last and half as opaque, alpha / alphaMax layers in all.
// With boundFlag >= 0 every vertex carries a second texture coordinate, transformed
// by mtxSrc.
void streamGradStrip(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 boundFlag, TexMtxSrc* mtxSrc, f32 alpha, f32 alphaMax) {
    f32 left, right, top, bottom;
    f32 leftStep, rightStep, topStep, bottomStep;
    f32 u, v, layers;
    right = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    bottom = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    layers = alpha / alphaMax;

    // The centre, as texture coordinates.
    u = pos->x / right;
    v = pos->y / bottom;

    // Each edge moves in proportion to its distance from the centre.
    f32 leftDist = nearSide(pos->x, right);
    f32 rightDist = farSide(pos->x, right);
    f32 topDist = nearSide(pos->y, bottom);
    f32 bottomDist = farSide(pos->y, bottom);
    GXColor col = *color;

    left = 0.0f;
    top = 0.0f;
    leftStep = alphaMax * leftDist;
    rightStep = alphaMax * rightDist;
    topStep = alphaMax * topDist;
    bottomStep = alphaMax * bottomDist;

    pushProjMtx(1, (f32)CDeviceVI::getRenderModeObj()->fbWidth,
                (f32)CDeviceVI::getRenderModeObj()->efbHeight);

    Mtx mtxId;
    PSMTXIdentity(mtxId);
    GXLoadPosMtxImm(mtxId, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXInitTexObjFilter(&draw->mTexBuf->mTexObj, GX_LINEAR, GX_LINEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXLoadTexObj(&draw->mTexBuf->mTexObj, (GXTexMapID)texMap);

    if (!isTexMapSet(boundFlag)) {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        GXLoadTexMtxImm(getTexMtx(1, NULL)->mtx, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_NONE);

        for (s16 i = 0; (f32)i < layers; i++) {
            left -= leftStep;
            right += rightStep;
            top -= topStep;
            bottom += bottomStep;
            col.a >>= 1;
            if (col.a == 0) break;

            GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 6);
            GXPosition3f32(pos->x, pos->y, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(u, v);
            GXPosition3f32(left, top, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(right, top, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(right, bottom, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(left, bottom, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(0.0f, 1.0f);
            GXPosition3f32(left, top, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(0.0f, 0.0f);
        }
    } else {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        setTexGen2(1, NULL, mtxSrc);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);

        for (s16 i = 0; (f32)i < layers; i++) {
            left -= leftStep;
            right += rightStep;
            top -= topStep;
            bottom += bottomStep;
            col.a >>= 1;
            if (col.a == 0) break;

            GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 6);
            GXPosition3f32(pos->x, pos->y, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(u, v);
            GXTexCoord2f32(u, v);
            GXPosition3f32(left, top, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(0.0f, 0.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(right, top, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(1.0f, 0.0f);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(right, bottom, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(1.0f, 1.0f);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(left, bottom, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(0.0f, 1.0f);
            GXTexCoord2f32(0.0f, 1.0f);
            GXPosition3f32(left, top, 0.0f);
            GXColor4u8(col.r, col.g, col.b, col.a);
            GXTexCoord2f32(0.0f, 0.0f);
            GXTexCoord2f32(0.0f, 0.0f);
        }
    }
}
