// drawViewBlur: the view, copied in a lower resolution and drawn back in its full size.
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

void drawViewBlurQuad(int texMap, CDrawCtx* drawCtx, const ml::CVec3* pos, const ml::CVec3* size,
                  const ml::CVec3* res, const ml::CCol4* color, int texMap2, int useDepth,
                  TexMtxSrc* mtxSrc, u8 inSubRect); // name-guess

// Copies the view into the first `res` part of draw's texture. For that it is drawn small over the screen, `margin`
// too large where that fits, so that the edge has something beyond it, and then drawn back.
static inline void captureView(CDrawCtx* draw, const ml::CVec3& res, f32 margin) {
    if (1.0f == res.x && 1.0f == res.y) {
        blitEffectViewRect(draw, GX_TEXMAP0, nullptr);
        return;
    }
    CDrawCtx sub;
    initEffectDrawCtx(&sub);
    if (setupEffectDrawCtx(&sub, draw->mScene, 0) != 0) {
        ml::CVec3 size;
        ml::CVec3 uv;
        if (res.x * margin < 1.0f) {
            size.x = res.x * margin;
            uv.x = margin;
        } else {
            size.x = res.x;
            uv.x = 1.0f;
        }
        if (res.y * margin < 1.0f) {
            size.y = res.y * margin;
            uv.y = margin;
        } else {
            size.y = res.y;
            uv.y = 1.0f;
        }
        size.z = res.z;
        uv.z = 1.0f;

        blitEffectViewRect(&sub, GX_TEXMAP0, nullptr);
        drawViewBlurQuad(0, &sub, &ml::CVec3::zero, &size, &uv, &ml::CCol4::white, -1, 0, nullptr, 0);
        blitEffectViewRect(draw, GX_TEXMAP0, reinterpret_cast<const ml::CVec2*>(&size));
        drawViewBlurQuad(0, &sub, &ml::CVec3::zero, &ml::CVec3::unit, &ml::CVec3::unit, &ml::CCol4::white, -1, 0, nullptr, 0);
        releaseEffectDrawTex(&sub);
    }
}

void drawViewBlur(CScn* scene, const ml::CVec3* pos, const ml::CVec3* res, const ml::CCol4* color, s32 halfRes,
                   TexMtxSrc* mtxSrc) {
    if (color->a <= 0.0f) return;
    snapTexCursor(scene);

    ml::CVec3 ratio = *res;
    if (ml::CVec3::unit.x < ratio.x) ratio.x = ml::CVec3::unit.x;
    if (ml::CVec3::unit.y < ratio.y) ratio.y = ml::CVec3::unit.y;
    if (ml::CVec3::unit.z < ratio.z) ratio.z = ml::CVec3::unit.z;
    if (ratio.x < 0.01f) ratio.x = 0.01f;
    if (ratio.y < 0.01f) ratio.y = 0.01f;
    if (ratio.z < 0.01f) ratio.z = 0.01f;

    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, scene, halfRes) != 0) {
        if (mtxSrc == nullptr || mtxSrc->mTex == nullptr || mtxSrc->mIndex < 0) {
            captureView(&draw, ratio, 1.01f);
            drawViewBlurQuad(0, &draw, pos, &ml::CVec3::unit, &ratio, color, -1, 1, nullptr, 1);
        } else {
            captureView(&draw, ratio, 1.01f);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawViewBlurQuad(0, &draw, pos, &ml::CVec3::unit, &ratio, color, 1, 1, mtxSrc, 1);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(scene);
}

// Draws drawCtx's texture, tinted by color, over a quad. With useDepth set and a depth in
// pos->z the quad faces the camera at that depth; otherwise it covers size of the
// screen from pos. `res` is the part of the texture that is used. With texMap2 >= 0 every vertex
// carries a second texture coordinate, transformed by mtxSrc.
void drawViewBlurQuad(int texMap, CDrawCtx* drawCtx, const ml::CVec3* pos, const ml::CVec3* size,
                  const ml::CVec3* res, const ml::CCol4* color, int texMap2, int useDepth,
                  TexMtxSrc* mtxSrc, u8 inSubRect) {
    GXColor col;
    col = *color;
    f32 left, top, right, bottom, z;

    if (useDepth != 0 && 0.0f != pos->z) {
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
        pushProjMtx(inSubRect, 1.0f, 1.0f);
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
    uvMax.x = res->x;
    uvMax.y = res->y;

    loadIdentityMtx();
    GXInitTexObjFilter(&drawCtx->mTexBuf->mTexObj, GX_LINEAR, GX_LINEAR);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXLoadTexObj(&drawCtx->mTexBuf->mTexObj, (GXTexMapID)texMap);

    if (!isTexMapSet(texMap2)) {
        setTexGen1(inSubRect, res);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        setVertexFormat1(GX_NONE);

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
        setTexGen2(inSubRect, res, mtxSrc);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        setTevStage2(texMap2);

        setVertexFormat2(GX_NONE);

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
