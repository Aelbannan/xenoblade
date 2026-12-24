// CScnBloom - bloom scene filter (CScnBloomBase params + CScnFilter interface).
// Created by the environment-light control and drawn by the filter manager.

#include "monolib/scn/CScnBloom.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/math/CMat34.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include <string.h>

extern "C" {
}


CScnBloom::CScnBloom() {}

CScnBloom::~CScnBloom() {}

// ============================================================================
// drawFilter (0x8049D370) - bloom render through the CScnFilter vtable.
// Skips while the base color alpha is zero, otherwise renders the view into
// tiles, extracts up to 10 bright-pass textures and blurs them back over the
// scene.
// ============================================================================
void CScnBloom::drawFilter(CScn* scene) {
    CView* view = CView::getCurrentView();
    ml::CRect16 rect = view->getScreenClientRect();

    if (mColor.a) {
        CScnTexWorkMan* texWork = scene->mTexWorkMan;
        texWork->snapCursor();
        ExtendedTexObj* tex = texWork->allocBuffer((u16)rect.mSize.x, (u16)rect.mSize.y,
                                      mTexFormat);
        if (tex != NULL) {
            ml::CCol4 col3(0.0f, 0.0f, 1.0f, 1.0f);
            ml::CCol4 col2(1.0f, 1.0f, 1.0f, 1.0f);
            GXLoadPosMtxImm(ml::CMat34::identity.m, 0);
            GXSetCurrentMtx(0);
            CDeviceGX::getCacheInstance()->updateOrthoGX();
            CDeviceGX::getCacheInstance()->setZCompareMD(0, 0);
            CDeviceGX::getCacheInstance()->setZWriteMode(0, 0);
            CDeviceGX::getCacheInstance()->setAlphaBlend(0, 0);
            setupLightVtxFormat(GX_VTXFMT0, 1);
            GXSetNumTexGens(1);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY,
                              GX_FALSE, GX_PTIDENTITY);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVPREV);
            setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
            tex->blitViewRect(0, 1);

            // Tile sizes: the view divided by mTileDivisor, rounded up to an even
            // count (odd quotient gets incremented).
            s32 div = mTileDivisor;
            u16 tileW = rect.mSize.x / div;
            u16 tileH = rect.mSize.y / div;
            if (tileW & 1)
                tileW += 1;
            if (tileH & 1)
                tileH += 1;

            GXInitTexObjFilter(&tex->mTexObj, (GXTexFilter)mMinFilter, (GXTexFilter)mMagFilter);
            GXLoadTexObj(&tex->mTexObj, GX_TEXMAP0);

            ml::CRect16 rect2;
            rect2.set(rect.mPos.x, rect.mPos.y, tileW, tileH);
            drawTexturedQuad(&rect2, &col2, &col3);

            ExtendedTexObj* bufs[10];
            memset(bufs, 0, sizeof(bufs));
            ml::CRect16 rc;
            rc.set(rect.mPos.x, rect.mPos.y, tileW, tileH);
            int count = extractBright(texWork, bufs, 10, &rc, 1);

            CDeviceGX::getCacheInstance()->updateCmd1Words(0, 4, 5, 0, 0);
            GXLoadTexObj(&tex->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rect, &col2, &col3);
            CDeviceGX::getCacheInstance()->updateCmd1Words(mBlendType, mBlendSrc,
                                       mBlendDst, mBlendOp, 0);

            // Blur step size: color alpha divided by the extracted-texture
            // count.
            ml::CCol4 col(mColor.r, mColor.g, mColor.b, mColor.a / count);

            if (mFlags.test(4)) {
                GXSetNumTexGens(2);
                GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY,
                                  GX_FALSE, GX_PTIDENTITY);
                GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY,
                                  GX_FALSE, GX_PTIDENTITY);
                GXSetNumTevStages(2);
                GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
                GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
                setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVPREV);
                setupLightTevColor(GX_TEVSTAGE1, 5, GX_TEVPREV);
                setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
                setupLightTevAlpha(GX_TEVSTAGE1, 4, GX_TEVPREV);
                GXLoadTexObj(&mTexObj, GX_TEXMAP1);
            }
            for (int i = 0; i < count; i++) {
                GXInitTexObjFilter(&bufs[i]->mTexObj, (GXTexFilter)mBlurMinFilter,
                                   (GXTexFilter)mBlurMagFilter);
                GXLoadTexObj(&bufs[i]->mTexObj, GX_TEXMAP0);
                drawTexturedQuad(&rect, &col, &col3);
            }
            for (int i = 0; i < count; i++) {
                texWork->release(bufs[i]);
            }
            texWork->release(tex);
            texWork->restoreCursor();
            CDeviceGX::getCacheInstance()->setZCompareMD(1, 0);
            CDeviceGX::getCacheInstance()->setZWriteMode(1, 0);
            CDeviceGX::getCacheInstance()->setAlphaBlend(1, 0);
        }
    }
}
