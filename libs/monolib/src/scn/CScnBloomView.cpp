// CScnBloomView - bloom post-process of the scene root, bound to one view.
// CScnRootNw4r creates it next to the nw4r scene root and picks one of the
// render paths per frame.

#include "monolib/scn/CScnBloomView.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CMat34.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include <new>
#include <string.h>

extern "C" {
}


// ============================================================================
// Constructor (0x8049E0B4): base params, owning view, default blur color,
// scale and viewport, then the color is overridden with CCol4::white.
// ============================================================================
CScnBloomView::CScnBloomView(CScn* scene) {
    mScene = scene;
    mTexture = 0;
    mUnk50 = 1;
    mFlags = (u8)((u32)mTexture | 1);
    ml::CCol4 blurColor(1.0f, 1.0f, 1.0f, 0.5f);
    ml::CVec3 blurScale(0.0f, 0.0f, 0.0f);
    mBlurColor = blurColor;
    mBlurTint = blurScale;
    mBlurBlendType = GX_BM_BLEND;
    mBlurBlendSrc = GX_BL_SRCALPHA;
    mBlurBlendDst = GX_BL_ONE;
    mBlurBlendOp = GX_LO_CLEAR;
    mColor = ml::CCol4::white;
}

CScnBloomView::~CScnBloomView() {}

// ============================================================================
// renderFullRes (0x8049E20C) - bloom render at full screen-res texture.
// Clamps the current view rect, creates the screen texture (format from
// mTexFormat), copies the cache clear color and pushes the texture.
// ============================================================================
void CScnBloomView::renderFullRes() {
    ml::CRect16 rect = CView::getCurrentView()->getScreenClientRect();

    GXRenderModeObj* rm = CDeviceVI::getRenderModeObj();
    s16 x = rect.mPos.x;
    s16 maxX = (s16)(rm->fbWidth - 1);
    if (x < 0) {
        rect.mPos.x = 0;
    } else if (x > maxX) {
        rect.mPos.x = maxX;
    }
    rm = CDeviceVI::getRenderModeObj();
    s16 y = rect.mPos.y;
    s16 maxY = (s16)(rm->efbHeight - 1);
    if (y < 0) {
        rect.mPos.y = 0;
    } else if (y > maxY) {
        rect.mPos.y = maxY;
    }
    if (rect.mPos.x + rect.mSize.x > CDeviceVI::getRenderModeObj()->fbWidth) {
        rect.mSize.x = CDeviceVI::getRenderModeObj()->fbWidth - rect.mPos.x;
    }
    if (rect.mPos.y + rect.mSize.y > CDeviceVI::getRenderModeObj()->efbHeight) {
        rect.mSize.y = CDeviceVI::getRenderModeObj()->efbHeight - rect.mPos.y;
    }
    if (rect.mPos.x & 1) {
        rect.mPos.x += 1;
        rect.mSize.x -= 1;
    }
    if (rect.mPos.y & 1) {
        rect.mPos.y += 1;
        rect.mSize.y -= 1;
    }
    if (rect.mSize.x & 1) {
        rect.mSize.x -= 1;
    }
    if (rect.mSize.y & 1) {
        rect.mSize.y -= 1;
    }

    CScnTexWorkMan* texWork = mScene->mTexWorkMan;
    texWork->snapCursor();
    mTexture = texWork->allocBuffer((u16)rect.mSize.x, (u16)rect.mSize.y, mTexFormat);
    if (mTexture != 0) {
        ml::CCol4* cacheColor = CDeviceGX::getCacheInstance()->getClearColor();
        mClearColor = *cacheColor;
        CDeviceGX::getCacheInstance()->updateCmd2Color(ml::CCol4::black, 0);
        mTexture->blitRect(&rect, 0, 1);
    }
}

// ============================================================================
// renderCached (0x8049E3FC) - bloom render using the cached screen texture
// (mTexture). Clamps/halves the view rect, re-renders it into tiles, extracts
// bright-pass textures, blurs them back, then clears the cached texture and
// restores the cache background color.
// ============================================================================
void CScnBloomView::renderCached() {
    CView* view = CView::getCurrentView();
    if (mTexture == NULL)
        return;
    CDeviceGX::getCacheInstance()->resetGXStateA();

    ml::CRect16 rect = view->getScreenClientRect();

    GXRenderModeObj* rm = CDeviceVI::getRenderModeObj();
    s16 x = rect.mPos.x;
    s16 maxX = (s16)(rm->fbWidth - 1);
    if (x < 0) {
        rect.mPos.x = 0;
    } else if (x > maxX) {
        rect.mPos.x = maxX;
    }
    rm = CDeviceVI::getRenderModeObj();
    s16 y = rect.mPos.y;
    s16 maxY = (s16)(rm->efbHeight - 1);
    if (y < 0) {
        rect.mPos.y = 0;
    } else if (y > maxY) {
        rect.mPos.y = maxY;
    }
    if (rect.mPos.x + rect.mSize.x > CDeviceVI::getRenderModeObj()->fbWidth) {
        rect.mSize.x = CDeviceVI::getRenderModeObj()->fbWidth - rect.mPos.x;
    }
    if (rect.mPos.y + rect.mSize.y > CDeviceVI::getRenderModeObj()->efbHeight) {
        rect.mSize.y = CDeviceVI::getRenderModeObj()->efbHeight - rect.mPos.y;
    }
    if (rect.mPos.x & 1) {
        rect.mPos.x += 1;
        rect.mSize.x -= 1;
    }
    if (rect.mPos.y & 1) {
        rect.mPos.y += 1;
        rect.mSize.y -= 1;
    }
    if (rect.mSize.x & 1) {
        rect.mSize.x -= 1;
    }
    if (rect.mSize.y & 1) {
        rect.mSize.y -= 1;
    }

    CScnTexWorkMan* texWork = mScene->mTexWorkMan;
    ml::CCol4 col3(0.0f, 0.0f, 1.0f, 1.0f);
    ml::CCol4 col2(1.0f, 1.0f, 1.0f, 1.0f);

    // Tile sizes: the view divided by mTileDivisor, rounded up to even, as in CScnBloom::drawFilter.
    s32 div = mTileDivisor;
    u16 tileW = rect.mSize.x / div;
    u16 tileH = rect.mSize.y / div;
    if (tileW & 1)
        tileW += 1;
    if (tileH & 1)
        tileH += 1;

    // Half-resolution screen texture (format 4).
    ExtendedTexObj* tex = texWork->allocBuffer((u16)(rect.mSize.x / 2), (u16)(rect.mSize.y / 2), 4);
    if (tex == NULL)
        return;

    GXInitTexObjFilter(&tex->mTexObj, GX_LINEAR, GX_LINEAR);
    tex->blitRect(&rect, 1, 0);
    setupLightVtxFormat(GX_VTXFMT0, 1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                      GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVPREV);
    setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
    CDeviceGX::getCacheInstance()->updateOrthoGX();
    CDeviceGX::getCacheInstance()->setZCompareMD(0, 0);
    CDeviceGX::getCacheInstance()->setZWriteMode(0, 0);
    CDeviceGX::getCacheInstance()->setAlphaBlend(0, 0);
    CDeviceGX::getCacheInstance()->updateCmd1Words(0, 4, 5, 0, 0);
    GXLoadPosMtxImm(ml::CMat34::identity.m, 0);
    GXSetCurrentMtx(0);
    GXLoadTexObj(&tex->mTexObj, GX_TEXMAP0);

    ml::CRect16 rect2;
    rect2.set(rect.mPos.x, rect.mPos.y, tileW, tileH);
    drawTexturedQuad(&rect2, &col2, &col3);
    GXPixModeSync();
    texWork->release(tex);

    ExtendedTexObj* bufs[10];
    memset(bufs, 0, sizeof(bufs));
    ml::CRect16 rc;
    rc.set(rect.mPos.x, rect.mPos.y, tileW, tileH);
    int count = extractBright(texWork, bufs, 10, &rc, 0);

    setupLightVtxFormat(GX_VTXFMT0, 1);
    GXSetNumTevStages(1);
    setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVPREV);
    setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
    CDeviceGX::getCacheInstance()->updateCmd1Words(0, 4, 5, 0, 0);
    GXInitTexObjFilter(&mTexture->mTexObj, GX_LINEAR, GX_LINEAR);
    GXLoadTexObj(&mTexture->mTexObj, GX_TEXMAP0);
    drawTexturedQuad(&rect, &col2, &col3);
    CDeviceGX::getCacheInstance()->updateCmd1Words(mBlendType, mBlendSrc, mBlendDst,
                               mBlendOp, 0);

    ml::CCol4 col(mColor.r, mColor.g, mColor.b, mColor.a / count);

    for (int i = 0; i < count; i++) {
        GXInitTexObjFilter(&bufs[i]->mTexObj, (GXTexFilter)mBlurMinFilter, (GXTexFilter)mBlurMagFilter);
        GXLoadTexObj(&bufs[i]->mTexObj, GX_TEXMAP0);
        drawTexturedQuad(&rect, &col, &col3);
    }
    if (mFlags & 4) {
        drawBlurPass(mTexture, &rect);
    }
    for (int i = 0; i < count; i++) {
        texWork->release(bufs[i]);
    }
    texWork->release(mTexture);
    texWork->restoreCursor();
    mTexture = NULL;
    CDeviceGX::getCacheInstance()->updateCmd2Color(mClearColor, 0);
}

// ============================================================================
// drawBlurPass (0x8049E934) - configure TEV stages and draw the bloom quad.
// Subtractive blending uses two TEV stages, the others a single stage with a
// constant colour. The negated tint feeds the
// TEV color; the blur tint color is passed to drawTexturedQuad.
// ============================================================================
void CScnBloomView::drawBlurPass(ExtendedTexObj* tex, ml::CRect16* rect) {
    CGXCache* cache = CDeviceGX::getCacheInstance();
    cache->updateCmd1Words(mBlurBlendType, mBlurBlendSrc, mBlurBlendDst, mBlurBlendOp, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    if (mBlendType != GX_BM_SUBTRACT) {
        GXColorS10 tevColor = {0, 0, 0, 0};
        tevColor.r = (s16)(255.0f * -mBlurTint.x);
        tevColor.g = (s16)(255.0f * -mBlurTint.y);
        tevColor.b = (s16)(255.0f * -mBlurTint.z);
        GXSetTevColorS10(GX_TEVREG2, tevColor);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C2);
        setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
    } else {
        GXSetNumTevStages(2);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVREG0);
        setupLightTevColor(GX_TEVSTAGE1, 4, GX_TEVPREV);
        setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
        setupLightTevAlpha(GX_TEVSTAGE1, 0, GX_TEVPREV);
    }
    GXInitTexObjFilter(&tex->mTexObj, GX_LINEAR, GX_LINEAR);
    GXLoadTexObj(&tex->mTexObj, GX_TEXMAP0);
    ml::CCol4 blendColor(0.0f, 0.0f, 1.0f, 1.0f);
    drawTexturedQuad(rect, &mBlurColor, &blendColor);
}

// ============================================================================
// renderHalfRes (0x8049EB58) - bloom render at half screen-res texture.
// Same rect clamp as renderFullRes but halves the texture size, resets the GX
// cache state, loads the identity matrix and draws via drawBlurPass.
// ============================================================================
void CScnBloomView::renderHalfRes() {
    ml::CRect16 rect = CView::getCurrentView()->getScreenClientRect();

    GXRenderModeObj* rm = CDeviceVI::getRenderModeObj();
    s16 x = rect.mPos.x;
    s16 maxX = (s16)(rm->fbWidth - 1);
    if (x < 0) {
        rect.mPos.x = 0;
    } else if (x > maxX) {
        rect.mPos.x = maxX;
    }
    rm = CDeviceVI::getRenderModeObj();
    s16 y = rect.mPos.y;
    s16 maxY = (s16)(rm->efbHeight - 1);
    if (y < 0) {
        rect.mPos.y = 0;
    } else if (y > maxY) {
        rect.mPos.y = maxY;
    }
    if (rect.mPos.x + rect.mSize.x > CDeviceVI::getRenderModeObj()->fbWidth) {
        rect.mSize.x = CDeviceVI::getRenderModeObj()->fbWidth - rect.mPos.x;
    }
    if (rect.mPos.y + rect.mSize.y > CDeviceVI::getRenderModeObj()->efbHeight) {
        rect.mSize.y = CDeviceVI::getRenderModeObj()->efbHeight - rect.mPos.y;
    }
    if (rect.mPos.x & 1) {
        rect.mPos.x += 1;
        rect.mSize.x -= 1;
    }
    if (rect.mPos.y & 1) {
        rect.mPos.y += 1;
        rect.mSize.y -= 1;
    }
    if (rect.mSize.x & 1) {
        rect.mSize.x -= 1;
    }
    if (rect.mSize.y & 1) {
        rect.mSize.y -= 1;
    }

    CScnTexWorkMan* texWork = mScene->mTexWorkMan;
    ExtendedTexObj* tex = texWork->allocBuffer((u16)(rect.mSize.x / 2), (u16)(rect.mSize.y / 2), mTexFormat);
    if (tex != 0) {
        tex->blitRect(&rect, 1, 0);
        CDeviceGX::getCacheInstance()->resetGXStateA();
        CDeviceGX::getCacheInstance()->updateOrthoGX();
        CDeviceGX::getCacheInstance()->setZCompareMD(0, 0);
        CDeviceGX::getCacheInstance()->setZWriteMode(0, 0);
        CDeviceGX::getCacheInstance()->setAlphaBlend(0, 0);
        GXLoadPosMtxImm(ml::CMat34::identity.m, 0);
        GXSetCurrentMtx(0);
        setupLightVtxFormat(GX_VTXFMT0, 1);
        drawBlurPass(tex, &rect);
        texWork->release(tex);
    }
}
