// CScnBloomBase - bloom parameters and the bright-pass extraction shared by
// CScnBloom (scene filter) and CScnBloomView (scene-root bloom).

#include "monolib/scn/CScnBloomBase.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include <new>

CScnBloomBase::CScnBloomBase() {
    initParams();
}

// ============================================================================
// initParams (0x8049D7FC) - default bloom parameters.
// ============================================================================
void CScnBloomBase::initParams() {
    ml::CCol4 color(1.0f, 1.0f, 1.0f, 0.5f);
    mColor = color;
    mMinLevel = 0x10;
    mMaxLevel = 0xeb;
    mTexFormat = GX_TF_RGBA8;
    mMinFilter = GX_LINEAR;
    mMagFilter = GX_LINEAR;
    mFourTap = 1;
    mPassNum = 3;
    mBlurStep = 1.5f;
    mBlurTexFormat = GX_TF_RGB565;
    mBlurMinFilter = GX_LINEAR;
    mBlurMagFilter = GX_LINEAR;
    mBlendType = GX_BM_BLEND;
    mBlendSrc = GX_BL_SRCALPHA;
    mBlendDst = GX_BL_ONE;
    mBlendOp = GX_LO_CLEAR;
    mTileDivisor = 8;
}

CScnBloomBase::~CScnBloomBase() {}

// ============================================================================
// extractBright (0x8049D8F4) - bright-pass extraction over halving tiles.
// Renders the screen texture into successively halved tiles, capturing up to
// 'maxBufs' bright-pass textures. Each tile is sampled with per-axis step
// sizes mThreshold / (size - 0.5); when mEnabled is set, four diagonal taps
// are drawn per tile instead of a single offset tap. Returns the count.
// ============================================================================
int CScnBloomBase::extractBright(CScnTexWorkMan* work, ExtendedTexObj** bufs, int maxBufs,
                                 const ml::CRect16* rect, u32 flag) {
    ml::CRect16 rc;
    rc.set(rect->mPos, rect->mSize);

    ExtendedTexObj* tex = work->allocBuffer(rc.mSize.x, rc.mSize.y, 1);
    if (work == nullptr)
        return 0;

    GXInitTexObjFilter(&tex->mTexObj, GX_LINEAR, GX_LINEAR);
    tex->blitRect(&rc, 0, 0);

    if (flag == 0) {
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        setupLightTevColor(GX_TEVSTAGE0, LIGHT_TEV_COLOR_TEX, GX_TEVPREV);
    } else {
        // Two constant TEV colors built from the blend/filter mode params.
        GXColorS10 blendCol = {0, 0, 0, 0};
        GXColorS10 filterCol = {0, 0, 0, 0};
        blendCol.r = mMinLevel;
        blendCol.g = mMinLevel;
        blendCol.b = mMinLevel;
        filterCol.r = mMaxLevel;
        filterCol.g = mMaxLevel;
        filterCol.b = mMaxLevel;
        GXSetNumTevStages(3);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_COMP_RGB8_GT, GX_TB_ZERO,
                        GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_C1,
                        GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevColorS10(GX_TEVREG1, blendCol);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_COMP_RGB8_GT, GX_TB_ZERO,
                        GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_C2, GX_CC_C0,
                        GX_CC_C0, GX_CC_ZERO);
        GXSetTevColorS10(GX_TEVREG2, filterCol);
        GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_COMP_RGB8_GT, GX_TB_ZERO,
                        GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_C0, GX_CC_ZERO,
                        GX_CC_ONE, GX_CC_ZERO);
    }

    CDeviceGX::getCacheInstance()->setBlend(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR, 0);
    GXInitTexObjFilter(&tex->mTexObj, GX_LINEAR, GX_LINEAR);
    GXLoadTexObj(&tex->mTexObj, GX_TEXMAP0);

    drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f),
                     &ml::CCol4(0.0f, 0.0f, 1.0f, 1.0f));

    setupLightVtxFormat(GX_VTXFMT0, 1);
    GXSetNumTevStages(1);
    setupLightTevColor(GX_TEVSTAGE0, LIGHT_TEV_COLOR_RAS_TEX, GX_TEVPREV);
    setupLightTevAlpha(GX_TEVSTAGE0, LIGHT_TEV_ALPHA_RAS, GX_TEVPREV);

    f32 scale = mFourTap ? 0.2f : 0.5;
    ExtendedTexObj** pBuf = bufs;
    int count = 0;
    while (count < mPassNum && count < maxBufs) {
        if (rc.mSize.x < 1 || rc.mSize.y < 1)
            break;
        // Per-axis blur step in texture space.
        f32 sx = mBlurStep / rc.mSize.x;
        f32 sy = mBlurStep / rc.mSize.y;

        *pBuf = work->allocBuffer(rc.mSize.x, rc.mSize.y, mBlurTexFormat);
        if (*pBuf == nullptr)
            break;

        if (count == 0) {
            (*pBuf)->blitRect(&rc, 0, 0);
            CDeviceGX::getCacheInstance()->setBlend(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR, 0);
            GXInitTexObjFilter(&(*pBuf)->mTexObj, (GXTexFilter)mBlurMinFilter,
                               (GXTexFilter)mBlurMagFilter);
            GXLoadTexObj(&(*pBuf)->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(0.0f, 0.0f, 1.0f, 1.0f));
            (*pBuf)->blitRect(&rc, 0, 0);
        } else {
            CDeviceGX::getCacheInstance()->setBlend(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR, 0);
            // Draw the previous capture back over the tile before sampling.
            GXInitTexObjFilter(&pBuf[-1]->mTexObj, (GXTexFilter)mBlurMinFilter,
                               (GXTexFilter)mBlurMagFilter);
            GXLoadTexObj(&pBuf[-1]->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(0.0f, 0.0f, 1.0f, 1.0f));
            (*pBuf)->blitRect(&rc, 0, 0);
        }

        if (mFourTap == 0) {
            CDeviceGX::getCacheInstance()->setBlend(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR, 0);
            GXInitTexObjFilter(&(*pBuf)->mTexObj, (GXTexFilter)mBlurMinFilter, (GXTexFilter)mBlurMagFilter);
            GXLoadTexObj(&(*pBuf)->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(sx, sy, 1.0f - sx, 1.0f - sy));
            (*pBuf)->blitRect(&rc, 0, 0);
        } else {
            // Four diagonal taps, each added over the previous result.
            CDeviceGX::getCacheInstance()->setBlend(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR, 0);
            GXInitTexObjFilter(&(*pBuf)->mTexObj, (GXTexFilter)mBlurMinFilter, (GXTexFilter)mBlurMagFilter);
            GXLoadTexObj(&(*pBuf)->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(-sx, -sy, 1.0f - sx, 1.0f - sy));
            (*pBuf)->blitRect(&rc, 0, 0);

            CDeviceGX::getCacheInstance()->setBlend(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR, 0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(sx, -sy, 1.0f + sx, 1.0f - sy));
            (*pBuf)->blitRect(&rc, 0, 0);

            CDeviceGX::getCacheInstance()->setBlend(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR, 0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(-sx, sy, 1.0f - sx, 1.0f + sy));
            (*pBuf)->blitRect(&rc, 0, 0);

            CDeviceGX::getCacheInstance()->setBlend(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR, 0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(sx, sy, 1.0f + sx, 1.0f + sy));
            (*pBuf)->blitRect(&rc, 0, 0);
        }

        // Halve the tile size each pass, rounding up to keep sizes even.
        rc.mSize.x /= 2;
        rc.mSize.y /= 2;
        if (rc.mSize.x & 1)
            rc.mSize.x += 1;
        if (rc.mSize.y & 1)
            rc.mSize.y += 1;
        ++pBuf;
        count++;
    }

    work->release(tex);
    return count;
}
