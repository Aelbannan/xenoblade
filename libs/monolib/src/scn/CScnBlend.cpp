// CScnBlend full-screen color-blend filter effect.
// Inherits CScnFilter (scene filter base) and adds a blend-rect region plus
// GX blend/colour settings. Decompiled for monolib/src/scn/CScnBlend.

#include <types.h>
#include <monolib/scn/CScnFilter.hpp>
#include <monolib/core/CView.hpp>
#include <monolib/device/CDeviceGX.hpp>
#include <monolib/math/CMat34.hpp>
#include "libs/monolib/src/scn/CScnBlend.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"

// Global operator delete -- MWCC mangles this to operator delete(defined in MemManager.cpp).
void operator delete(void* p) throw();

struct RectRegion;


// Retail __ct__CScnBlend: fills the default blend rect/tint region and the
// blend-mode fields; the compiler emits the base ctor call and the vptr store.
CScnBlend::CScnBlend() {
    // First 0-store is consumed by the flags OR (store-to-load forward); the
    // second (redundant) store keeps the physical stw at the end of the block.
    mBlendOp = 0;

    RectRegion tmp;
    tmp.color.r = 1.0f;
    tmp.color.g = 1.0f;
    tmp.color.b = 1.0f;
    tmp.color.a = 0.5f;
    tmp.tint.r = 0.0f;
    tmp.tint.g = 0.0f;
    tmp.tint.b = 0.0f;
    mRect = tmp;

    mBlendFlags = (u8)((u32)mBlendOp | 3);
    mTexFormat = GX_TF_RGB565;
    mBlendType = GX_BM_BLEND;
    mBlendSrc = GX_BL_SRCALPHA;
    mBlendDst = GX_BL_ONE;
    mBlendOp = 0;
}

// MWCC destructors return the object pointer (see trailing mr r3, r30 in retail).
CScnBlend::~CScnBlend() {
}

void CScnBlend::setRenderToTexture(int enable) {
    if (enable != 0) {
        mBlendFlags |= 1;
    } else {
        mBlendFlags &= 0xFE;
    }
}

void CScnBlend::setHalfSize(u32 enable) {
    if (enable != 0) {
        mBlendFlags |= 2;
    } else {
        mBlendFlags &= ~2;
    }
}


// ============================================================================
// Blend_DrawFilter - full-screen blend filter draw (CScnBlend vtable slot).
// Skips when the region height (= tint alpha) matches the pool constant.
// With flag bit0 clear the quad is drawn straight into the frame; with bit0
// set the current view is first rendered into a texture (halved when bit1 is
// set) and drawn back with a TEV stage modulated by the negated tint color.
// ============================================================================
void CScnBlend::drawFilter(CScn* scene) {
    CScnBlend* ths = this;
    ml::CRect16 rect = CView::getCurrentView()->getScreenClientRect();

    if (ths->mRect.color.a) {
        GXLoadPosMtxImm(ml::CMat34::identity.m, 0);
        GXSetCurrentMtx(0);
        CDeviceGX::getCacheInstance()->updateOrthoGX();
        CDeviceGX::getCacheInstance()->setZCompareMD(0, 0);
        CDeviceGX::getCacheInstance()->setZWriteMode(0, 0);
        CDeviceGX::getCacheInstance()->setAlphaBlend(0, 0);

        if (!(ths->mBlendFlags & 1)) {
            // Direct path: no texture, no texture matrix.
            setupLightVtxFormat(GX_VTXFMT0, 0);
            CDeviceGX::getCacheInstance()->updateCmd1Words(ths->mBlendType,
                                       ths->mBlendSrc, ths->mBlendDst,
                                       ths->mBlendOp, 0);
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                          GX_COLOR0A0);
            if (ths->mBlendType != GX_BM_SUBTRACT) {
                setupLightTevColor(GX_TEVSTAGE0, 0, GX_TEVPREV);
                setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
            } else {
                setupLightTevColor(GX_TEVSTAGE0, 3, GX_TEVPREV);
                setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
            }
            drawFlatQuad(&rect, &ths->mRect.color);
        } else {
            // Texture path: render the view into a work texture first.
            CScnTexWorkMan* texWork = scene->mTexWorkMan;
            u16 tw;
            u16 th;
            if (ths->mBlendFlags & 2) {
                // Halve the rect size (signed divide by two).
                s16 w = rect.mSize.x;
                s16 h = rect.mSize.y;
                tw = (u16)(w / 2);
                th = (u16)(h / 2);
            } else {
                tw = (u16)rect.mSize.x;
                th = (u16)rect.mSize.y;
            }
            ExtendedTexObj* tex = texWork->allocBuffer(tw, th, ths->mTexFormat);
            if (tex == NULL) {
                // Allocation failure: retail exits without the cache restore.
                return;
            }
            tex->blitViewRect((ths->mBlendFlags >> 1) & 1, 0);
            setupLightVtxFormat(GX_VTXFMT0, 1);
            CDeviceGX::getCacheInstance()->updateCmd1Words(ths->mBlendType,
                                       ths->mBlendSrc,
                                       ths->mBlendDst,
                                       ths->mBlendOp, 0);
            GXSetNumTexGens(1);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0,
                              GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
            if (ths->mBlendType != GX_BM_SUBTRACT) {
                // Single TEV stage: raster color * texture * (-tint*255)
                // held in TEV register 3.
                GXColorS10 tevColor = {0, 0, 0, 0};
                tevColor.r = (s16)(255.0f * -ths->mRect.tint.r);
                tevColor.g = (s16)(255.0f * -ths->mRect.tint.g);
                tevColor.b = (s16)(255.0f * -ths->mRect.tint.b);
                GXSetTevColorS10(GX_TEVREG2, tevColor);
                GXSetNumTevStages(1);
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0,
                              GX_COLOR0A0);
                GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC,
                                GX_CC_TEXC, GX_CC_C2);
                setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
            } else {
                GXSetNumTevStages(2);
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0,
                              GX_COLOR0A0);
                GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0,
                              GX_COLOR0A0);
                setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVREG0);
                setupLightTevColor(GX_TEVSTAGE1, 4, GX_TEVPREV);
                setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
                setupLightTevAlpha(GX_TEVSTAGE1, 0, GX_TEVPREV);
            }
            GXInitTexObjFilter(&tex->mTexObj, GX_LINEAR, GX_LINEAR);
            GXLoadTexObj(&tex->mTexObj, GX_TEXMAP0);
            ml::CCol4 blendColor(0.0f, 0.0f,
                                 1.0f, 1.0f);
            drawTexturedQuad(&rect, &ths->mRect.color, &blendColor);
            texWork->release(tex);
        }

        CDeviceGX::getCacheInstance()->setZCompareMD(1, 0);
        CDeviceGX::getCacheInstance()->setZWriteMode(1, 0);
        CDeviceGX::getCacheInstance()->setAlphaBlend(1, 0);
    }
}
