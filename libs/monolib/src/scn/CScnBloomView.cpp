// CScnBloomView - bloom post-process of the scene root, bound to one view.
// CScnRootNw4r creates it next to the nw4r scene root and picks one of the
// render paths per frame.

#include "monolib/scn/CScnBloomView.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CMat34.hpp"
#include <new>
#include <string.h>

extern "C" {
void updateCmd2Color__8CGXCacheFv(CGXCache* cache, ml::CCol4* color, int flag);
void updateCmd1Words__8CGXCacheFv(CGXCache* cache, u32 a, u32 b, u32 c, u32 d, u32 e);
void updateOrthoGX__8CGXCacheFv(CGXCache* cache);
void setAlphaBlend__8CGXCacheFv(CGXCache* cache, u32 a, u32 b);
}

// The view as seen here: only the texture-work manager at +0x6C is read.
struct CScnBloomHost {
    u8 field_0x00[0x6C];
    CTexWorkObj* mTexWork;  // 0x6C
};

// ============================================================================
// Constructor (0x8049E0B4): base params, owning view, default blur color,
// scale and viewport, then the color is overridden with CCol4::white.
// ============================================================================
CScnBloomView::CScnBloomView(CView* view) {
    mView = view;
    mTexture = 0;
    mUnk50 = 1;
    mFlags = (u8)((u32)mTexture | 1);
    ml::CCol4 blurColor(1.0f, 1.0f, 1.0f, 0.5f);
    ml::CVec3 blurScale(0.0f, 0.0f, 0.0f);
    mBlurColor = blurColor;
    mBlurScale = blurScale;
    mViewportX = 1;
    mViewportY = 4;
    mViewportW = 1;
    mViewportH = 0;
    mColor = ml::CCol4::white;
}

CScnBloomView::~CScnBloomView() {}

// ============================================================================
// renderFullRes (0x8049E20C) - bloom render at full screen-res texture.
// Clamps the current view rect, creates the screen texture (format from
// mTexFormat), copies the cache clear color and pushes the texture.
// ============================================================================
void CScnBloomView::renderFullRes() {
    ml::CRect rect;
    CView::insetRectToView(rect, CView::getCurrentView());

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

    CTexWorkObj* texWork = ((CScnBloomHost*)mView)->mTexWork;
    TexMan_SnapCursor_0314(texWork);
    mTexture = TexMan_AllocBuffer_0208(texWork, (u16)rect.mSize.x, (u16)rect.mSize.y, mTexFormat);
    if (mTexture != 0) {
        ml::CCol4* cacheColor = CDeviceGX::getCacheInstance()->getClearColor();
        mClearColor = *cacheColor;
        updateCmd2Color__8CGXCacheFv(CDeviceGX::getCacheInstance(), &ml::CCol4::black, 0);
        TexObj_BlitRect(mTexture, &rect, 0, 1);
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

    ml::CRect rect;
    CView::insetRectToView(rect, view);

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

    CTexWorkObj* texWork = ((CScnBloomHost*)mView)->mTexWork;
    ml::CCol4 col2(1.0f, 1.0f, 1.0f, 1.0f);
    ml::CCol4 col3(0.0f, 0.0f, 1.0f, 1.0f);

    // Tile counts: viewport / mUnk44 rounded up to even, as in CScnBloom::drawFilter.
    s32 div = mUnk44;
    u16 tileW = rect.mSize.x / div;
    if (tileW & 1)
        tileW += 1;
    u16 tileH = rect.mSize.y / div;
    if (tileH & 1)
        tileH += 1;

    // Half-resolution screen texture (format 4).
    u32 w = (u32)rect.mSize.x;
    u32 h = (u32)rect.mSize.y;
    GXTexObj* tex = TexMan_AllocBuffer_0208(texWork, (u16)((w + (w >> 31)) >> 1),
                                  (u16)((h + (h >> 31)) >> 1), 4);
    if (tex == NULL)
        return;

    CGXCache* cache = CDeviceGX::getCacheInstance();
    GXInitTexObjFilter(tex, (GXTexFilter)1, (GXTexFilter)1);
    TexObj_BlitRect(tex, &rect, 1, 0);
    setupLightVtxFormat(0, 1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                      GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    setupLightTevColor(0, 2, 0);
    setupLightTevAlpha(0, 0, 0);
    updateOrthoGX__8CGXCacheFv(cache);
    cache->setZCompareMD(0, 0);
    cache->setZWriteMode(0, 0);
    setAlphaBlend__8CGXCacheFv(cache, 0, 0);
    updateCmd1Words__8CGXCacheFv(cache, 0, 4, 5, 0, 0);
    GXLoadPosMtxImm(ml::CMat34::identity.m, 0);
    GXSetCurrentMtx(0);
    GXLoadTexObj(tex, GX_TEXMAP0);

    ml::CRect rect2;
    rect2.mPos = rect.mPos;
    rect2.mSize.x = tileW;
    rect2.mSize.y = tileH;
    drawTexturedQuad(&rect2, &col2, &col3);
    GXPixModeSync();
    TexMan_ReleaseArg_02D8(texWork, tex);

    GXTexObj* bufs[10];
    memset(bufs, 0, sizeof(bufs));
    ml::CRect rc;
    rc.mPos = rect.mPos;
    rc.mSize.x = tileW;
    rc.mSize.y = tileH;
    int count = extractBright(texWork, bufs, 10, &rc, 0);

    setupLightVtxFormat(0, 1);
    GXSetNumTevStages(1);
    setupLightTevColor(0, 2, 0);
    setupLightTevAlpha(0, 0, 0);
    updateCmd1Words__8CGXCacheFv(cache, 0, 4, 5, 0, 0);
    GXInitTexObjFilter(mTexture, (GXTexFilter)1, (GXTexFilter)1);
    GXLoadTexObj(mTexture, GX_TEXMAP0);
    drawTexturedQuad(&rect, &col2, &col3);
    updateCmd1Words__8CGXCacheFv(cache, mUnk34, mUnk38, mUnk3C,
                               mUnk40, 0);

    ml::CCol4 col;
    col.r = mColor.r;
    col.g = mColor.g;
    col.b = mColor.b;
    col.a = mColor.a / count;

    for (int i = 0; i < count; i++) {
        GXInitTexObjFilter(bufs[i], (GXTexFilter)mUnk2C, (GXTexFilter)mUnk30);
        GXLoadTexObj(bufs[i], GX_TEXMAP0);
        drawTexturedQuad(&rect, &col, &col3);
    }
    if (mFlags & 4) {
        drawBlurPass(mTexture, &rect);
    }
    for (int i = 0; i < count; i++) {
        TexMan_ReleaseArg_02D8(texWork, bufs[i]);
    }
    TexMan_ReleaseArg_02D8(texWork, mTexture);
    TexMan_SnapCursor_0314(texWork);
    mTexture = NULL;
    updateCmd2Color__8CGXCacheFv(cache, &mClearColor, 0);
}

// ============================================================================
// drawBlurPass (0x8049E934) - configure TEV stages and draw the bloom quad.
// The mUnk34==3 path uses two TEV stages (gaussian), otherwise a single
// constant-color stage. The blur scale (mBlurScale, negated * 255) feeds the
// TEV color; the blur tint color is passed to drawTexturedQuad.
// ============================================================================
void CScnBloomView::drawBlurPass(GXTexObj* tex, ml::CRect* rect) {
    CGXCache* cache = CDeviceGX::getCacheInstance();
    updateCmd1Words__8CGXCacheFv(cache, mViewportX, mViewportY, mViewportW, mViewportH, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    if (mUnk34 != 3) {
        GXColorS10 tevColor = {0, 0, 0, 0};
        tevColor.r = (s16)(255.0f * -mBlurScale.x);
        tevColor.g = (s16)(255.0f * -mBlurScale.y);
        tevColor.b = (s16)(255.0f * -mBlurScale.z);
        GXSetTevColorS10((GXTevRegID)3, tevColor);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C2);
        setupLightTevAlpha(0, 0, 0);
    } else {
        GXSetNumTevStages(2);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        setupLightTevColor(0, 2, 1);
        setupLightTevColor(1, 4, 0);
        setupLightTevAlpha(0, 0, 0);
        setupLightTevAlpha(1, 0, 0);
    }
    GXInitTexObjFilter(tex, GX_LINEAR, GX_LINEAR);
    GXLoadTexObj(tex, GX_TEXMAP0);
    ml::CCol4 blendColor(0.0f, 0.0f, 1.0f, 1.0f);
    drawTexturedQuad(rect, &mBlurColor, &blendColor);
}

// ============================================================================
// renderHalfRes (0x8049EB58) - bloom render at half screen-res texture.
// Same rect clamp as renderFullRes but halves the texture size, resets the GX
// cache state, loads the identity matrix and draws via drawBlurPass.
// ============================================================================
void CScnBloomView::renderHalfRes() {
    ml::CRect rect;
    CView::insetRectToView(rect, CView::getCurrentView());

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

    CTexWorkObj* texWork = ((CScnBloomHost*)mView)->mTexWork;
    u32 w = (u32)rect.mSize.x;
    u32 h = (u32)rect.mSize.y;
    u32 fmt = mTexFormat;
    GXTexObj* tex = TexMan_AllocBuffer_0208(texWork, (u16)((w + (w >> 31)) >> 1), (u16)((h + (h >> 31)) >> 1), fmt);
    if (tex != 0) {
        TexObj_BlitRect(tex, &rect, 1, 0);
        CDeviceGX::getCacheInstance()->resetGXStateA();
        updateOrthoGX__8CGXCacheFv(CDeviceGX::getCacheInstance());
        CDeviceGX::getCacheInstance()->setZCompareMD(0, 0);
        CDeviceGX::getCacheInstance()->setZWriteMode(0, 0);
        setAlphaBlend__8CGXCacheFv(CDeviceGX::getCacheInstance(), 0, 0);
        GXLoadPosMtxImm(ml::CMat34::identity.m, 0);
        GXSetCurrentMtx(0);
        setupLightVtxFormat(0, 1);
        drawBlurPass(tex, &rect);
        TexMan_ReleaseArg_02D8(texWork, tex);
    }
}
