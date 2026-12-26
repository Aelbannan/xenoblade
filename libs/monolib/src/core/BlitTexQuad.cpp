// Screen-space quad strip (drawViewFan).
#include <types.h>
#include "monolib/core/CEffectPool.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <math.h>
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectDrawCtx.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/core/TexMtxSrc.hpp"
#include "monolib/core/CLytBind.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceGX.hpp"

// Textured-quad blit entry: clamps the screen-space position to the render
// target, then emits the quad through the shared draw pipeline.
void drawViewFanLayers(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 boundFlag, TexMtxSrc* mtxSrc, f32 alpha, f32 alphaMax); // name-guess

void drawViewFan(CScn* desktop, const ml::CVec3* pos, const ml::CCol4* color, f32 alpha, f32 alphaMax, s32 halfRes,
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
        if (mtxSrc == nullptr || mtxSrc->mTex == nullptr || mtxSrc->mIndex < 0) {
            blitEffectViewRect(&draw, GX_TEXMAP0, nullptr);
            drawViewFanLayers(0, &draw, &p, color, -1, nullptr,
                          alpha, alphaMax);
        } else {
            blitEffectViewRect(&draw, GX_TEXMAP0, nullptr);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawViewFanLayers(0, &draw, &p, color, 1, mtxSrc,
                          alpha, alphaMax);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Draws draw's texture as a stack of fans around pos, tinted by color. Every layer
// is alphaMax wider than the last and half as opaque, alpha / alphaMax layers in all.
// With boundFlag >= 0 every vertex carries a second texture coordinate, transformed
// by mtxSrc.
void drawViewFanLayers(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 boundFlag, TexMtxSrc* mtxSrc, f32 alpha, f32 alphaMax) {
    f32 left, right, top, bottom;
    f32 leftStep, rightStep, topStep, bottomStep;
    f32 u, v, layers;
    f32 halfH, halfW, topDist, leftDist, x;
    right = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    bottom = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    layers = alpha / alphaMax;

    // The centre, as texture coordinates.
    x = pos->x;
    u = x / right;
    v = pos->y / bottom;

    // Each edge moves in proportion to its distance from the centre.
    halfW = 0.5f * right;
    halfH = 0.5f * bottom;
    leftDist = x / halfW;
    f32 rightDist = (right - x) / halfW;
    topDist = pos->y / halfH;
    f32 bottomDist = (bottom - pos->y) / halfH;
    GXColor col = *color;

    left = 0.0f;
    top = 0.0f;
    leftStep = alphaMax * leftDist;
    rightStep = alphaMax * rightDist;
    topStep = alphaMax * topDist;
    bottomStep = alphaMax * bottomDist;

    pushProjMtx(1, (f32)CDeviceVI::getRenderModeObj()->fbWidth,
                (f32)CDeviceVI::getRenderModeObj()->efbHeight);

    loadIdentityMtx();
    loadViewTexture(draw, texMap);

    if (!isTexMapSet(boundFlag)) {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        setTexGen1(1, nullptr);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        setVertexFormat1(GX_DIRECT);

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
        setTexGen2(1, nullptr, mtxSrc);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        setVertexFormat2(GX_DIRECT);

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
