// CScnBloom - bloom scene filter (CScnBloomBase params + CScnFilter interface).
// Created by the environment-light control and drawn by the filter manager.

#include "monolib/scn/CScnBloom.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/math/CMat34.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include <string.h>

extern "C" {
}

// The scene that hosts the filter, as seen here: only the texture-work
// manager at +0x6C is read.
struct CScnBloomHost {
    u8 field_0x00[0x6C];
    CTexWorkObj* mTexWork;  // 0x6C
};

CScnBloom::CScnBloom() {}

CScnBloom::~CScnBloom() {}

// ============================================================================
// drawFilter (0x8049D370) - bloom render through the CScnFilter vtable.
// Skips while the base color alpha is zero, otherwise renders the view into
// tiles, extracts up to 10 bright-pass textures and blurs them back over the
// scene.
// ============================================================================
void CScnBloom::drawFilter(CScnFilterHost* host) {
    CView* view = CView::getCurrentView();
    ml::CRect rect;
    CView::insetRectToView(rect, view);

    if (mColor.a != 0.0f) {
        // The host is the owning scene; its +0x6C holds the texture work manager.
        CTexWorkObj* texWork = ((CScnBloomHost*)host)->mTexWork;
        GXTexObj* tex = TexMan_AllocBuffer_0208(texWork, (u16)rect.mSize.x, (u16)rect.mSize.y,
                                      mTexFormat);
        if (tex != NULL) {
            CGXCache* cache = CDeviceGX::getCacheInstance();
            ml::CCol4 col2(1.0f, 1.0f, 1.0f,
                           1.0f);
            ml::CCol4 col3(0.0f, 0.0f, 1.0f,
                           1.0f);
            GXLoadPosMtxImm(ml::CMat34::identity.m, 0);
            GXSetCurrentMtx(0);
            cache->updateOrthoGX();
            cache->setZCompareMD(0, 0);
            cache->setZWriteMode(0, 0);
            cache->setAlphaBlend(0, 0);
            setupLightVtxFormat(GX_VTXFMT0, 1);
            GXSetNumTexGens(1);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY,
                              GX_FALSE, GX_PTIDENTITY);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVPREV);
            setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);
            TexObj_BlitViewRect(tex, 0, 1);

            // Tile sizes: viewport divided by mUnk44, rounded up to an even
            // count (odd quotient gets incremented).
            s32 div = mUnk44;
            u16 tileW = rect.mSize.x / div;
            if (tileW & 1)
                tileW += 1;
            u16 tileH = rect.mSize.y / div;
            if (tileH & 1)
                tileH += 1;

            GXInitTexObjFilter(tex, (GXTexFilter)mUnk18, (GXTexFilter)mUnk1C);
            GXLoadTexObj(tex, GX_TEXMAP0);

            ml::CRect rect2;
            rect2.mPos = rect.mPos;
            rect2.mSize.x = tileW;
            rect2.mSize.y = tileH;
            drawTexturedQuad(&rect2, &col2, &col3);

            GXTexObj* bufs[10];
            memset(bufs, 0, sizeof(bufs));
            ml::CRect rc;
            rc.mPos = rect.mPos;
            rc.mSize.x = tileW;
            rc.mSize.y = tileH;
            int count = extractBright(texWork, bufs, 10, &rc, 1);

            cache->updateCmd1Words(0, 4, 5, 0, 0);
            GXLoadTexObj(tex, GX_TEXMAP0);
            drawTexturedQuad(&rect, &col2, &col3);
            cache->updateCmd1Words(mUnk34, mUnk38,
                                       mUnk3C, mUnk40, 0);

            // Blur step size: color alpha divided by the extracted-texture
            // count.
            ml::CCol4 col;
            col.r = mColor.r;
            col.g = mColor.g;
            col.b = mColor.b;
            col.a = mColor.a / count;

            if (mFlags & 4) {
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
                GXInitTexObjFilter(bufs[i], (GXTexFilter)mUnk2C,
                                   (GXTexFilter)mUnk30);
                GXLoadTexObj(bufs[i], GX_TEXMAP0);
                drawTexturedQuad(&rect, &col, &col3);
            }
            for (int i = 0; i < count; i++) {
                TexMan_ReleaseArg_02D8(texWork, bufs[i]);
            }
            TexMan_ReleaseArg_02D8(texWork, tex);
            TexMan_SnapCursor_0314(texWork);
            cache->setZCompareMD(1, 0);
            cache->setZWriteMode(1, 0);
            cache->setAlphaBlend(0, 0);
        }
    }
}
