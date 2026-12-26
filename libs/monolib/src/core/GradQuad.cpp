// Full-screen tint quad (drawScreenTint).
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

void drawScreenTintQuad(s32 texMap, CDrawCtx* draw, const ml::CCol4* color, s32 mode, TexMtxSrc* ctx); // name-guess

// Whether the tint leaves the view's colour as it is.
static inline bool isOpaqueWhite(const ml::CCol4& color) {
    if (color.r < 1.0f) return false;
    if (color.g < 1.0f) return false;
    if (color.b < 1.0f) return false;
    return true;
}

// Copies the view into draw's texture with the colour channels swapped by mode.
// A tint below white needs the unswapped view behind it.
static inline void captureView(CDrawCtx* draw, const ml::CCol4* color, s32 mode) {
    static ml::CCol4 white(1.0f, 1.0f, 1.0f, 1.0f);

    if (isOpaqueWhite(*color)) {
        blitEffectViewRect(draw, GX_TEXMAP0, nullptr);
        DbgSetTevSwapMode(mode);
    } else if (!(color->a < 1.0f)) {
        DbgSetTevSwapMode(mode);
        blitEffectViewRect(draw, GX_TEXMAP0, nullptr);
        drawScreenTintQuad(0, draw, &white, -1, nullptr);
        blitEffectViewRect(draw, GX_TEXMAP0, nullptr);
        DbgSetTevSwapMode(COLOR_CHANNEL_ALL);
    } else {
        CDrawCtx sub;
        initEffectDrawCtx(&sub);
        if (setupEffectDrawCtx(&sub, draw->mScene, 0) != 0) {
            blitEffectViewRect(&sub, GX_TEXMAP0, nullptr);
            DbgSetTevSwapMode(mode);
            drawScreenTintQuad(0, &sub, &white, -1, nullptr);
            blitEffectViewRect(draw, GX_TEXMAP0, nullptr);
            DbgSetTevSwapMode(COLOR_CHANNEL_ALL);
            drawScreenTintQuad(0, &sub, &white, -1, nullptr);
            releaseEffectDrawTex(&sub);
        }
    }
}

// Draws the view over the whole screen, tinted by color.
void drawScreenTint(CScn* desktop, const ml::CCol4* color, s32 mode, s32 halfRes, TexMtxSrc* mtxSrc) {
    if (color->a <= 0.0f) return;
    snapTexCursor(desktop);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, halfRes) != 0) {
        if (mtxSrc == nullptr || mtxSrc->mTex == nullptr || mtxSrc->mIndex < 0) {
            captureView(&draw, color, mode);
            drawScreenTintQuad(0, &draw, color, -1, nullptr);
            DbgSetTevSwapMode(COLOR_CHANNEL_ALL);
        } else {
            captureView(&draw, color, mode);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawScreenTintQuad(0, &draw, color, 1, mtxSrc);
            DbgSetTevSwapMode(COLOR_CHANNEL_ALL);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Draws draw's texture over the whole screen, tinted by color. With mode >= 0
// every vertex carries a second texture coordinate, transformed by ctx.
void drawScreenTintQuad(s32 texMap, CDrawCtx* draw, const ml::CCol4* color, s32 mode, TexMtxSrc* ctx) {
    f32 left = 0.0f;
    f32 right = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 top = 0.0f;
    f32 bottom = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    pushProjMtx(1, (f32)CDeviceVI::getRenderModeObj()->fbWidth,
                (f32)CDeviceVI::getRenderModeObj()->efbHeight);

    loadIdentityMtx();
    loadViewTexture(draw, texMap);

    if (!isTexMapSet(mode)) {
        GXColor col = *color;

        setTexGen1(1, nullptr);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        setVertexFormat1(GX_NONE);

        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 5);
        GXPosition3f32(left, top, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(right, top, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(right, bottom, 0.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(left, bottom, 0.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXPosition3f32(left, top, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
    } else {
        GXColor col = *color;

        setTexGen2(1, nullptr, ctx);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        setVertexFormat2(GX_NONE);

        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 5);
        GXPosition3f32(left, top, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(right, top, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(right, bottom, 0.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(left, bottom, 0.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXPosition3f32(left, top, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
    }
}
