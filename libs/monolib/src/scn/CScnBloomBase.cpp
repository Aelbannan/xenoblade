// CScnBloomBase - bloom parameters and the bright-pass extraction shared by
// CScnBloom (scene filter) and CScnBloomView (scene-root bloom).

#include "monolib/scn/CScnBloomBase.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include <new>

extern "C" {
}

CScnBloomBase::CScnBloomBase() {
    initParams();
}

// ============================================================================
// initParams (0x8049D7FC) - default bloom parameters.
// Fills the color (1.0, 1.0, 1.0, 0.5), blend/filter modes, pass count, blur
// samples and viewport divisors at 0x00-0x47.
// ============================================================================
void CScnBloomBase::initParams() {
    ml::CCol4 color(1.0f, 1.0f, 1.0f, 0.5f);
    mColor = color;
    mBlendMode = 0x10;
    mFilterType = 0xeb;
    mTexFormat = 6;
    mUnk18 = 1;
    mUnk1C = 1;
    mEnabled = 1;
    mRenderMode = 3;
    mThreshold = 1.5f;
    mBlurSamples = 4;
    mUnk2C = 1;
    mUnk30 = 1;
    mUnk34 = 1;
    mUnk38 = 4;
    mUnk3C = 1;
    mUnk40 = 0;
    mUnk44 = 8;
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
    if (work == NULL)
        return 0;

    GXInitTexObjFilter(&tex->mTexObj, (GXTexFilter)1, (GXTexFilter)1);
    tex->blitRect(&rc, 0, 0);

    if (flag == 0) {
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        setupLightTevColor(GX_TEVSTAGE0, 1, GX_TEVPREV);
    } else {
        // Two constant TEV colors built from the blend/filter mode params.
        GXColorS10 blendCol = {0, 0, 0, 0};
        GXColorS10 filterCol = {0, 0, 0, 0};
        blendCol.r = mBlendMode;
        blendCol.g = mBlendMode;
        blendCol.b = mBlendMode;
        filterCol.r = mFilterType;
        filterCol.g = mFilterType;
        filterCol.b = mFilterType;
        GXSetNumTevStages(3);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0xe, (GXTevBias)0,
                        (GXTevScale)0, GX_TRUE, (GXTevRegID)1);
        GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)8, (GXTevColorArg)4,
                        (GXTevColorArg)8, (GXTevColorArg)0xf);
        GXSetTevColorS10((GXTevRegID)2, blendCol);
        GXSetTevColorOp((GXTevStageID)1, (GXTevOp)0xe, (GXTevBias)0,
                        (GXTevScale)0, GX_TRUE, (GXTevRegID)1);
        GXSetTevColorIn((GXTevStageID)1, (GXTevColorArg)6, (GXTevColorArg)2,
                        (GXTevColorArg)2, (GXTevColorArg)0xf);
        GXSetTevColorS10((GXTevRegID)3, filterCol);
        GXSetTevColorOp((GXTevStageID)2, (GXTevOp)0xe, (GXTevBias)0,
                        (GXTevScale)0, GX_TRUE, (GXTevRegID)0);
        GXSetTevColorIn((GXTevStageID)2, (GXTevColorArg)2, (GXTevColorArg)0xf,
                        (GXTevColorArg)0xc, (GXTevColorArg)0xf);
    }

    CDeviceGX::getCacheInstance()->updateCmd1Words(1, 0, 2, 0, 0);
    GXInitTexObjFilter(&tex->mTexObj, (GXTexFilter)1, (GXTexFilter)1);
    GXLoadTexObj(&tex->mTexObj, GX_TEXMAP0);

    drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f),
                     &ml::CCol4(0.0f, 0.0f, 1.0f, 1.0f));

    setupLightVtxFormat(GX_VTXFMT0, 1);
    GXSetNumTevStages(1);
    setupLightTevColor(GX_TEVSTAGE0, 2, GX_TEVPREV);
    setupLightTevAlpha(GX_TEVSTAGE0, 0, GX_TEVPREV);

    f32 scale = mEnabled ? 0.2f : 0.5;
    ExtendedTexObj** pBuf = bufs;
    int count = 0;
    while (count < mRenderMode && count < maxBufs) {
        if (rc.mSize.x < 1 || rc.mSize.y < 1)
            break;
        // Per-axis blur step in texture space.
        f32 sx = mThreshold / rc.mSize.x;
        f32 sy = mThreshold / rc.mSize.y;

        *pBuf = work->allocBuffer(rc.mSize.x, rc.mSize.y, mBlurSamples);
        if (*pBuf == NULL)
            break;

        if (count == 0) {
            (*pBuf)->blitRect(&rc, 0, 0);
            CDeviceGX::getCacheInstance()->updateCmd1Words(0, 4, 5,
                                       0, 0);
            GXInitTexObjFilter(&(*pBuf)->mTexObj, (GXTexFilter)mUnk2C,
                               (GXTexFilter)mUnk30);
            GXLoadTexObj(&(*pBuf)->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(0.0f, 0.0f, 1.0f, 1.0f));
            (*pBuf)->blitRect(&rc, 0, 0);
        } else {
            CDeviceGX::getCacheInstance()->updateCmd1Words(0, 4, 5,
                                       0, 0);
            // Draw the previous capture back over the tile before sampling.
            GXInitTexObjFilter(&pBuf[-1]->mTexObj, (GXTexFilter)mUnk2C,
                               (GXTexFilter)mUnk30);
            GXLoadTexObj(&pBuf[-1]->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(0.0f, 0.0f, 1.0f, 1.0f));
            (*pBuf)->blitRect(&rc, 0, 0);
        }

        if (mEnabled == 0) {
            CDeviceGX::getCacheInstance()->updateCmd1Words(1, 4, 1, 0, 0);
            GXInitTexObjFilter(&(*pBuf)->mTexObj, (GXTexFilter)mUnk2C, (GXTexFilter)mUnk30);
            GXLoadTexObj(&(*pBuf)->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(sx, sy, 1.0f - sx, 1.0f - sy));
            (*pBuf)->blitRect(&rc, 0, 0);
        } else {
            // Four diagonal taps, each added over the previous result.
            CDeviceGX::getCacheInstance()->updateCmd1Words(1, 4, 1, 0, 0);
            GXInitTexObjFilter(&(*pBuf)->mTexObj, (GXTexFilter)mUnk2C, (GXTexFilter)mUnk30);
            GXLoadTexObj(&(*pBuf)->mTexObj, GX_TEXMAP0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(-sx, -sy, 1.0f - sx, 1.0f - sy));
            (*pBuf)->blitRect(&rc, 0, 0);

            CDeviceGX::getCacheInstance()->updateCmd1Words(1, 4, 1, 0, 0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(sx, -sy, 1.0f + sx, 1.0f - sy));
            (*pBuf)->blitRect(&rc, 0, 0);

            CDeviceGX::getCacheInstance()->updateCmd1Words(1, 4, 1, 0, 0);
            drawTexturedQuad(&rc, &ml::CCol4(1.0f, 1.0f, 1.0f, scale),
                             &ml::CCol4(-sx, sy, 1.0f - sx, 1.0f + sy));
            (*pBuf)->blitRect(&rc, 0, 0);

            CDeviceGX::getCacheInstance()->updateCmd1Words(1, 4, 1, 0, 0);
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
