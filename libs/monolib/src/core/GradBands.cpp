// Gradient bands (drawGradBands and its quad emitter).
#include <harness_catalog.h>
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

void emitGradQuad(int texMap, CDrawCtx* drawCtx, const ml::CVec3* pos, const ml::CVec3* size,
                  const ml::CVec3* repeat, const ml::CCol4* color, int boundFlag, int flag,
                  TexMtxSrc* mtxCtx, u8 mode);

// Copies the view into draw's texture, shrunk by repeat when the bands show the
// view more than once. The shrink goes through a second texture and keeps the
// margin factor where it still fits.
static inline void captureView(CDrawCtx* draw, const ml::CVec3& repeat, f32 margin) {
    if (1.0f == repeat.x && 1.0f == repeat.y) {
        blitEffectViewRect(draw, GX_TEXMAP0, nullptr);
        return;
    }
    CDrawCtx sub;
    initEffectDrawCtx(&sub);
    if (setupEffectDrawCtx(&sub, draw->mScene, 0) != 0) {
        ml::CVec3 size;
        ml::CVec3 uv;
        if (repeat.x * margin < 1.0f) {
            size.x = repeat.x * margin;
            uv.x = margin;
        } else {
            size.x = repeat.x;
            uv.x = 1.0f;
        }
        if (repeat.y * margin < 1.0f) {
            size.y = repeat.y * margin;
            uv.y = margin;
        } else {
            size.y = repeat.y;
            uv.y = 1.0f;
        }
        size.z = repeat.z;
        uv.z = 1.0f;

        blitEffectViewRect(&sub, GX_TEXMAP0, nullptr);
        emitGradQuad(0, &sub, &ml::CVec3::zero, &size, &uv, &ml::CCol4::white, -1, 0, nullptr, 0);
        blitEffectViewRect(draw, GX_TEXMAP0, reinterpret_cast<const ml::CVec2*>(&size));
        emitGradQuad(0, &sub, &ml::CVec3::zero, &ml::CVec3::unit, &ml::CVec3::unit, &ml::CCol4::white, -1, 0, nullptr, 0);
        releaseEffectDrawTex(&sub);
    }
}

// Draws the view tinted by color over the quad at pos, repeated dir times.
void drawGradBands(CScn* desktop, const ml::CVec3* pos, const ml::CVec3* dir, const ml::CCol4* color, s32 halfRes,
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
        if (mtxSrc == nullptr || mtxSrc->mTex == nullptr || mtxSrc->mIndex < 0) {
            captureView(&draw, repeat, 1.01f);
            emitGradQuad(0, &draw, pos, &ml::CVec3::unit, &repeat, color, -1, 1, nullptr, 1);
        } else {
            captureView(&draw, repeat, 1.01f);
            mtxSrc->loadTexture(GX_TEXMAP1);
            emitGradQuad(0, &draw, pos, &ml::CVec3::unit, &repeat, color, 1, 1, mtxSrc, 1);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Draws drawCtx's texture, tinted by color, over a quad. With flag set and a depth in
// pos->z the quad faces the camera at that depth; otherwise it covers size of the
// screen from pos. With boundFlag >= 0 every vertex carries a second texture
// coordinate, transformed by mtxCtx.
void emitGradQuad(int texMap, CDrawCtx* drawCtx, const ml::CVec3* pos, const ml::CVec3* size,
                  const ml::CVec3* repeat, const ml::CCol4* color, int boundFlag, int flag,
                  TexMtxSrc* mtxCtx, u8 mode) {
    GXColor col;
    col = *color;
    f32 left, top, right, bottom, z;

    if (flag != 0 && 0.0f != pos->z) {
        f32 fovY = 0.5f * drawCtx->mScene->findCamera(-1)->mFovY;
        f32 depth;
        if (0.0f <= pos->z) {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
            depth = pos->z;
        } else {
            GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
            depth = -pos->z;
        }
        DbgSetPerspectiveProj(drawCtx->mScene);

        // Half the view's height at that depth.
        f32 extent = depth * (f32)tan(3.14f * fovY / 180.0f);
        CGXCache* gx = CDeviceGX::getCacheInstance();
        f32 aspect = 0.947f * ((f32)gx->mViewArea.mSize.x / (f32)gx->mViewArea.mSize.y);
        aspect *= CDeviceVI::getWidthScale();
        f32 x = 2.0f * extent * pos->x / (f32)CDeviceVI::getRenderModeObj()->fbWidth;
        f32 y = 2.0f * -extent * pos->y / (f32)CDeviceVI::getRenderModeObj()->efbHeight;
        left = aspect * (x - extent);
        right = aspect * (x + extent);
        top = y + extent;
        bottom = y - extent;
        z = -depth;
    } else {
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        pushProjMtx(mode, 1.0f, 1.0f);
        left = pos->x;
        top = pos->y;
        if (left) left /= (f32)CDeviceVI::getRenderModeObj()->fbWidth;
        if (top) top /= (f32)CDeviceVI::getRenderModeObj()->efbHeight;
        right = left + size->x;
        bottom = top + size->y;
        z = 0.0f;
    }

    ml::CVec3 uvMin;
    uvMin.x = 0.0f;
    uvMin.y = 0.0f;
    ml::CVec3 uvMax;
    uvMax.x = repeat->x;
    uvMax.y = repeat->y;

    Mtx mtxId;
    PSMTXIdentity(mtxId);
    GXLoadPosMtxImm(mtxId, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXInitTexObjFilter(&drawCtx->mTexBuf->mTexObj, GX_LINEAR, GX_LINEAR);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXLoadTexObj(&drawCtx->mTexBuf->mTexObj, (GXTexMapID)texMap);

    if (!isTexMapSet(boundFlag)) {
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        GXLoadTexMtxImm(getTexMtx(mode, repeat)->mtx, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_NONE);

        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 4);
        GXPosition3f32(left, top, z);
        GXTexCoord2f32(uvMin.x, uvMin.y);
        GXPosition3f32(right, top, z);
        GXTexCoord2f32(uvMax.x, uvMin.y);
        GXPosition3f32(right, bottom, z);
        GXTexCoord2f32(uvMax.x, uvMax.y);
        GXPosition3f32(left, bottom, z);
        GXTexCoord2f32(uvMin.x, uvMax.y);
    } else {
        setTexGen2(mode, repeat, mtxCtx);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        setTevStage2(boundFlag);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);

        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 4);
        GXPosition3f32(left, top, z);
        GXTexCoord2f32(uvMin.x, uvMin.y);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(right, top, z);
        GXTexCoord2f32(uvMax.x, uvMin.y);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(right, bottom, z);
        GXTexCoord2f32(uvMax.x, uvMax.y);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(left, bottom, z);
        GXTexCoord2f32(uvMin.x, uvMax.y);
        GXTexCoord2f32(0.0f, 1.0f);
    }
}
