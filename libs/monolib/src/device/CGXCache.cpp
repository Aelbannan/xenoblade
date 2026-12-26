#include "monolib/device/CGXCache.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CMat34.hpp"
#include <revolution/VI.h>

CGXCache::CGXCache()
: mCmdQueue(this),
  mScissor(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight),
  mViewport(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight),
  mView(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight),
  mViewArea(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight),
  mDepthRange(0x7fff),
  unk502(0),
  mTexture(nullptr),
  unk508(0),
  mCopyGamma(0),
  mSubRect(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight),
  mAdjustProj(false) {
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_BLEND_TYPE, 1);

    CGXBlendParam blend;
    blend.type = GX_BM_BLEND;
    blend.srcFactor = GX_BL_SRCALPHA;
    blend.dstFactor = GX_BL_INVSRCALPHA;
    blend.op = GX_LO_CLEAR;
    mCmdQueue.mMsg.set(CStateCacheMsg::CMD_BLEND, blend);

    mCmdQueue.mMsg.set(CStateCacheMsg::CMD_CLEAR_COLOR, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_CLEAR_Z, 0x00FFFFFF);
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_Z_COMP_LOC, 1);
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_Z_WRITE, 1);
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_Z_COMPARE, 1);
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_COLOR_UPDATE, 1);
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_ALPHA_UPDATE, 1);
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_TEV_MODE, CStateCacheMsg::TEV_COLOR);
    mCmdQueue.mMsg.set(CStateCacheMsg::CMD_TEV_COLOR, GXColor(ml::CCol4::white));
    mCmdQueue.mMsg.set(CStateCacheMsg::CMD_VIEWPORT, ml::CRect16(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight));
    mCmdQueue.mMsg.set(CStateCacheMsg::CMD_SCISSOR, ml::CRect16(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight));
    mCmdQueue.mMsg.set<u32>(CStateCacheMsg::CMD_CULL, 0);
}

CGXCache::~CGXCache() {}

// Applies one queued command to GX.
void CGXCache::execGXCmd(u32 cmd, void* data) {
    u32* vu = (u32*)data;

    switch (cmd) {
    case CStateCacheMsg::CMD_BLEND_TYPE:
        GXSetBlendMode((GXBlendMode)vu[0], GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        break;
    case CStateCacheMsg::CMD_BLEND:
        GXSetBlendMode((GXBlendMode)vu[0], (GXBlendFactor)vu[1], (GXBlendFactor)vu[2],
                       (GXLogicOp)vu[3]);
        break;
    case CStateCacheMsg::CMD_CLEAR_COLOR: {
        u32 depth = *mCmdQueue.getCmdPayload(CStateCacheMsg::CMD_CLEAR_Z);
        GXSetCopyClear(*(ml::CCol4*)data, depth);
        break;
    }
    case CStateCacheMsg::CMD_CLEAR_Z:
        GXSetCopyClear(*(ml::CCol4*)mCmdQueue.getCmdPayload(CStateCacheMsg::CMD_CLEAR_COLOR), *(u32*)data);
        break;
    case CStateCacheMsg::CMD_Z_COMP_LOC:
        GXSetZCompLoc((GXBool)(vu[0] & 0xff));
        break;
    case CStateCacheMsg::CMD_CULL:
        GXSetCullMode(vu[0] ? GX_CULL_NONE : GX_CULL_BACK);
        break;
    case CStateCacheMsg::CMD_Z_WRITE: {
        u8 test = *(u8*)data;
        GXSetZMode(GX_TRUE, (GXCompare)(*(u8*)mCmdQueue.getCmdPayload(CStateCacheMsg::CMD_Z_COMPARE) ? GX_LEQUAL : GX_ALWAYS),
                       (GXBool)test);
        break;
    }
    case CStateCacheMsg::CMD_Z_COMPARE:
        GXSetZMode(GX_TRUE, (GXCompare)(*(u8*)data ? GX_LEQUAL : GX_ALWAYS),
                   (GXBool)*(u8*)mCmdQueue.getCmdPayload(CStateCacheMsg::CMD_Z_WRITE));
        break;
    case CStateCacheMsg::CMD_COLOR_UPDATE:
        GXSetColorUpdate((GXBool)*(u8*)data);
        break;
    case CStateCacheMsg::CMD_ALPHA_UPDATE:
        GXSetAlphaUpdate((GXBool)*(u8*)data);
        break;
    case CStateCacheMsg::CMD_TEV_MODE: {
        u32 mode = vu[0];
        if (mode == CStateCacheMsg::TEV_COLOR) {
            GXSetNumChans(1);
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        } else if (mode == CStateCacheMsg::TEV_COLOR_TEX) {
            GXSetNumChans(1);
            GXSetNumTexGens(1);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        } else if (mode == CStateCacheMsg::TEV_VTX_COLOR) {
            GXSetNumChans(1);
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL,
                          GX_DF_CLAMP, GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL,
                          GX_DF_NONE, GX_AF_NONE);
        } else if (mode == CStateCacheMsg::TEV_VTX_COLOR_TEX) {
            GXSetNumChans(1);
            GXSetNumTexGens(1);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL,
                          GX_DF_CLAMP, GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL,
                          GX_DF_NONE, GX_AF_NONE);
        }
        break;
    }
    case CStateCacheMsg::CMD_TEV_COLOR:
        GXSetTevColor(GX_TEVREG0, *(GXColor*)data);
        break;
    case CStateCacheMsg::CMD_VIEWPORT: {
        ml::CRect16* rect = (ml::CRect16*)data;
        if (CDeviceVI::getRenderModeObj()->field_rendering) {
            GXSetViewportJitter(rect->mPos.x, rect->mPos.y, rect->mSize.x, rect->mSize.y, 0.0f, 1.0f, VIGetNextField());
        } else {
            GXSetViewport(rect->mPos.x, rect->mPos.y, rect->mSize.x, rect->mSize.y, 0.0f, 1.0f);
        }
        break;
    }
    case CStateCacheMsg::CMD_SCISSOR: {
        // The scissor area must stay inside the frame buffer.
        s16 height = CDeviceVI::getRenderModeObj()->efbHeight;
        mScissor.set(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, height);
        mScissor = mScissor.intersect(*(ml::CRect16*)data);
        if (!mScissor.isEmpty()) {
            GXSetScissor(mScissor.mPos.x, mScissor.mPos.y, mScissor.mSize.x, mScissor.mSize.y);
        }
        break;
    }
    }
}

void CGXCache::setClearColor(const ml::CCol4& color, int force) {
    mCmdQueue.setCmd<ml::CCol4>(CStateCacheMsg::CMD_CLEAR_COLOR, color, force);
}

void CGXCache::setBlendState(int value, int force) {
    mCmdQueue.setCmd<u32>(CStateCacheMsg::CMD_BLEND_TYPE, value, force);
}

void CGXCache::setBlend(u32 type, u32 srcFactor, u32 dstFactor, u32 op, int force) {
    CGXBlendParam blend;
    blend.type = (GXBlendMode)type;
    blend.srcFactor = (GXBlendFactor)srcFactor;
    blend.dstFactor = (GXBlendFactor)dstFactor;
    blend.op = (GXLogicOp)op;
    mCmdQueue.setCmd<CGXBlendParam>(CStateCacheMsg::CMD_BLEND, blend, force);
}

void CGXCache::setZCompareMD(int value, int force) {
    mCmdQueue.setCmd<u8>(CStateCacheMsg::CMD_Z_COMPARE, value, force);
}

void CGXCache::setZWriteMode(int value, int force) {
    mCmdQueue.setCmd<u8>(CStateCacheMsg::CMD_Z_WRITE, value, force);
}

void CGXCache::setAlphaUpdate(int value, int force) {
    mCmdQueue.setCmd<u8>(CStateCacheMsg::CMD_ALPHA_UPDATE, value, force);
}

void CGXCache::setTevColorNo(const ml::CCol4& color, int force) {
    mCmdQueue.setCmd<u32>(CStateCacheMsg::CMD_TEV_MODE, CStateCacheMsg::TEV_COLOR, force);
    GXSetTevColor(GX_TEVREG0, color);
}

void CGXCache::setTevColorTx(const ml::CCol4& color, int force) {
    mCmdQueue.setCmd<u32>(CStateCacheMsg::CMD_TEV_MODE, CStateCacheMsg::TEV_COLOR_TEX, force);
    GXSetTevColor(GX_TEVREG0, color);
}

void CGXCache::setDirectColA(int force) {
    mCmdQueue.setCmd<u32>(CStateCacheMsg::CMD_TEV_MODE, CStateCacheMsg::TEV_VTX_COLOR, force);
}

void CGXCache::setDirectColB(int force) {
    mCmdQueue.setCmd<u32>(CStateCacheMsg::CMD_TEV_MODE, CStateCacheMsg::TEV_VTX_COLOR_TEX, force);
}

void CGXCache::clearStubFunc(u32 cmd) {}

// Stores the drawing area and the view area if given, and queues both areas for GX. Without
// a scissor rect the drawing area is the scissor area.
void CGXCache::cacheScissor(const ml::CRect16* viewport, const ml::CRect16* scissor, const ml::CRect16* view) {
    if (viewport) {
        mViewport = *viewport;
    }
    if (view) {
        mView = *view;
    }
    if (!scissor) {
        scissor = &mViewport;
    }
    mViewArea.mSize.x = mView.mSize.x;
    mViewArea.mSize.y = mView.mSize.y;
    ml::CRect16 area(mViewport.mPos.x - mView.mPos.x, mViewport.mPos.y - mView.mPos.y, mViewArea.mSize.x, mViewArea.mSize.y);
    mCmdQueue.setCmd<ml::CRect16>(CStateCacheMsg::CMD_VIEWPORT, area, 1);
    mCmdQueue.setCmd<ml::CRect16>(CStateCacheMsg::CMD_SCISSOR, *scissor, 1);
}

// Binds a texture whose texture coordinates are given in pixels.
bool CGXCache::bindTextureGX(GXTexObj* texObj, u16 w, u16 h) {
    GXLoadTexObj(texObj, GX_TEXMAP0);
    Mtx mtx;
    mtx[0][0] = 1.0f / w;
    mtx[0][1] = 0.0f;
    mtx[0][2] = 0.0f;
    mtx[0][3] = 0.0f;
    mtx[1][0] = 0.0f;
    mtx[1][1] = 1.0f / h;
    mtx[1][2] = 0.0f;
    mtx[1][3] = 0.0f;
    mtx[2][0] = 0.0f;
    mtx[2][1] = 0.0f;
    mtx[2][2] = 1.0f;
    mtx[2][3] = 0.0f;
    GXLoadTexMtxImm(mtx, GX_TEXMTX0, GX_MTX_2x4);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_DISABLE, GX_PTIDENTITY);
    mTexture = texObj;
    return true;
}

ml::CCol4* CGXCache::getClearColor() { return (ml::CCol4*)mCmdQueue.findRingEntry(CStateCacheMsg::CMD_CLEAR_COLOR); }

// Pixel projection for the current view, with mDepthRange as the depth range.
void CGXCache::updateOrthoGX() {
    f32 far = -mDepthRange;
    f32 right = CDeviceGX::getCacheInstance()->getViewWidth();
    f32 bottom = CDeviceGX::getCacheInstance()->getViewHeight();
    C_MTXOrtho(mProjMtx.m, 0.0f, bottom, 0.0f, right, 0.0f, far);
    GXSetProjection(mProjMtx.m, GX_ORTHOGRAPHIC);
}

// Pixel projection; when mAdjustProj is set only the part in mSubRect is shown.
void CGXCache::setOrthoProj() {
    if (mAdjustProj) {
        f32 far = -mDepthRange;
        f32 right = (f32)mSubRect.mSize.x / CDeviceVI::getRenderModeObj()->fbWidth * CDeviceGX::getCacheInstance()->getViewWidth();
        f32 left = (f32)mSubRect.mPos.x / CDeviceVI::getRenderModeObj()->fbWidth * CDeviceGX::getCacheInstance()->getViewWidth();
        f32 bottom = (f32)mSubRect.mSize.y / CDeviceVI::getRenderModeObj()->efbHeight * CDeviceGX::getCacheInstance()->getViewHeight();
        f32 top = (f32)mSubRect.mPos.y / CDeviceVI::getRenderModeObj()->efbHeight * CDeviceGX::getCacheInstance()->getViewHeight();
        C_MTXOrtho(mProjMtx.m, top, bottom, left, right, 0.0f, far);
    } else {
        f32 far = -mDepthRange;
        f32 right = CDeviceGX::getCacheInstance()->getViewWidth();
        f32 bottom = CDeviceGX::getCacheInstance()->getViewHeight();
        C_MTXOrtho(mProjMtx.m, 0.0f, bottom, 0.0f, right, 0.0f, far);
    }
    GXSetProjection(mProjMtx.m, GX_ORTHOGRAPHIC);
}

// Perspective projection for the current view.
void CGXCache::setPerspProj(f32 fovy, f32 znear, f32 zfar) {
    makePerspProj(mProjMtx.m, fovy, znear, zfar);
    GXSetProjection(mProjMtx.m, GX_PERSPECTIVE);
}

// The aspect ratio comes from the view size and is widened for 16:9. When mAdjustProj is set
// the matrix is refitted to the part of the screen in mSubRect.
void CGXCache::makePerspProj(Mtx44 projOut, f32 fovy, f32 nearZ, f32 farZ) {
    f32 aspect = 0.947f * ((f32)mViewArea.mSize.x / (f32)mViewArea.mSize.y);
    C_MTXPerspective(projOut, fovy, aspect * CDeviceVI::getWidthScale(), nearZ, farZ);
    if (mAdjustProj) {
        f32 r = mSubRect.mSize.x - CDeviceVI::getRenderModeObj()->fbWidth / 2;
        f32 l = mSubRect.mPos.x - CDeviceVI::getRenderModeObj()->fbWidth / 2;
        f32 t = mSubRect.mPos.y - CDeviceVI::getRenderModeObj()->efbHeight / 2;
        f32 b = mSubRect.mSize.y - CDeviceVI::getRenderModeObj()->efbHeight / 2;
        projOut[0][2] = (r + l) / (r - l);
        nearZ = 2.0f * nearZ;
        projOut[1][2] = (t + b) / (t - b);
        f32 width = nearZ / projOut[0][0] * ((f32)(mSubRect.mSize.x - mSubRect.mPos.x) / CDeviceVI::getRenderModeObj()->fbWidth);
        f32 height = nearZ / projOut[1][1] * ((f32)(mSubRect.mSize.y - mSubRect.mPos.y) / CDeviceVI::getRenderModeObj()->efbHeight);
        projOut[0][0] = nearZ / width;
        projOut[1][1] = nearZ / height;
    }
}

// Scales a depth value to the projection's depth range (mDepthRange), given the clear depth.
int CGXCache::scaleDepth(int depth) {
    f32 clearDepth = (f32)*mCmdQueue.findRingEntry(CStateCacheMsg::CMD_CLEAR_Z);
    return (s32)((f32)mDepthRange * (f32)(u32)depth / clearDepth);
}

CGXCacheViewportRect* CGXCache::getViewRectGX() { return (CGXCacheViewportRect*)mCmdQueue.findRingEntry(CStateCacheMsg::CMD_VIEWPORT); }

s16* CGXCache::getSubRectPtr() { return &mSubRect.mPos.x; }

BOOL CGXCache::getAdjustFlag() { return mAdjustProj; }

u32 CGXCache::getMaxDepth(void) { return 0xFFFFFF; }

void CGXCache::resetGXStateA() {
    resetGXFull();
}

void CGXCache::resetTexGen() {
    (void)this;
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX2, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX3, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD4, GX_TG_MTX2x4, GX_TG_TEX4, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD5, GX_TG_MTX2x4, GX_TG_TEX5, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD6, GX_TG_MTX2x4, GX_TG_TEX6, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD7, GX_TG_MTX2x4, GX_TG_TEX7, GX_IDENTITY, GX_DISABLE, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    GXEnableTexOffsets(GX_TEXCOORD0, GX_DISABLE, GX_DISABLE);
    GXEnableTexOffsets(GX_TEXCOORD1, GX_DISABLE, GX_DISABLE);
    GXEnableTexOffsets(GX_TEXCOORD2, GX_DISABLE, GX_DISABLE);
    GXEnableTexOffsets(GX_TEXCOORD3, GX_DISABLE, GX_DISABLE);
    GXEnableTexOffsets(GX_TEXCOORD4, GX_DISABLE, GX_DISABLE);
    GXEnableTexOffsets(GX_TEXCOORD5, GX_DISABLE, GX_DISABLE);
    GXEnableTexOffsets(GX_TEXCOORD6, GX_DISABLE, GX_DISABLE);
    GXEnableTexOffsets(GX_TEXCOORD7, GX_DISABLE, GX_DISABLE);
}

void CGXCache::resetMtxState() {
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    GXClearVtxDesc();
    GXLoadPosMtxImm(*ml::CMat34::identity, GX_PNMTX0);
    GXLoadNrmMtxImm(*ml::CMat34::identity, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXLoadTexMtxImm(*ml::CMat34::identity, GX_IDENTITY, GX_MTX_3x4);
    GXLoadTexMtxImm(*ml::CMat34::identity, GX_PTIDENTITY, GX_MTX_3x4);
}

void CGXCache::resetTevState() {
    (void)this;
    int tevStage;
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD2, GX_TEXMAP2, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD3, GX_TEXMAP3, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE4, GX_TEXCOORD4, GX_TEXMAP4, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE5, GX_TEXCOORD5, GX_TEXMAP5, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE6, GX_TEXCOORD6, GX_TEXMAP6, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE7, GX_TEXCOORD7, GX_TEXMAP7, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE8, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE9, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE10, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE11, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE12, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE13, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE14, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE15, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    tevStage = 0;
    while (tevStage < 0x10) {
        GXSetTevKColorSel((GXTevStageID)tevStage, GX_TEV_KCSEL_2_8);
        GXSetTevKAlphaSel((GXTevStageID)tevStage, GX_TEV_KASEL_1);
        GXSetTevSwapMode((GXTevStageID)tevStage, GX_TEV_SWAP0, GX_TEV_SWAP0);
        tevStage++;
    }
    tevStage = 0;
    while (tevStage < 0x10) {
        GXSetTevDirect((GXTevStageID)tevStage);
        tevStage++;
    }
}

// Not in the retail binary on its own (stripped); inlined into resetGXFull.
void CGXCache::setZCompLoc(int value, int force) {
    mCmdQueue.setCmd<u32>(CStateCacheMsg::CMD_Z_COMP_LOC, value, force);
}

// Not in the retail binary on its own (stripped); inlined into resetGXFull.
void CGXCache::setColorUpdate(int value, int force) {
    mCmdQueue.setCmd<u8>(CStateCacheMsg::CMD_COLOR_UPDATE, value, force);
}

// Fog off, black ambient and white material on both colour channels. The three reset
// sections are separate inline members: retail numbers their temporaries that way.
inline void CGXCache::resetColorState() {
    GXSetFog(GX_FOG_NONE, ml::CCol4::red, 0.1f, 1000.0f, 0.1f, 1000.0f);

    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);

    GXSetChanAmbColor(GX_COLOR0A0, ml::CCol4::black);
    GXSetChanMatColor(GX_COLOR0A0, ml::CCol4::white);
    GXSetChanAmbColor(GX_COLOR1A1, ml::CCol4::black);
    GXSetChanMatColor(GX_COLOR1A1, ml::CCol4::white);
}

// Copy filter, copy source and clear values for the current render mode.
inline void CGXCache::resetCopyState() {
    GXBool halfAspect;
    u16 xfbLines = GXSetDispCopyYScale(GXGetYScaleFactor((u16)CDeviceVI::getRenderModeObj()->efbHeight, (u16)CDeviceVI::getRenderModeObj()->xfbHeight));
    halfAspect = CDeviceVI::getRenderModeObj()->xfbHeight * 2 == CDeviceVI::getRenderModeObj()->viHeight;
    GXSetFieldMode(CDeviceVI::getRenderModeObj()->field_rendering, halfAspect);
    GXSetDispCopySrc(0, 0, (u16)CDeviceVI::getRenderModeObj()->fbWidth, (u16)CDeviceVI::getRenderModeObj()->efbHeight);
    GXSetDispCopyDst(CDeviceVI::getRenderModeObj()->fbWidth, xfbLines);
    GXSetDispCopyGamma(mCopyGamma);

    u32 depth = *mCmdQueue.getCmdPayload(CStateCacheMsg::CMD_CLEAR_Z);
    GXSetCopyClear(*(ml::CCol4*)mCmdQueue.getCmdPayload(CStateCacheMsg::CMD_CLEAR_COLOR), depth);
}

// Viewport and scissor area cover the whole frame buffer.
inline void CGXCache::resetScissor() {
    ml::CRect16 efb(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight);
    cacheScissor(&efb, &efb, &efb);
}

void CGXCache::resetGXFull() {
    GXSetCoPlanar(GX_DISABLE);
    GXSetCullMode(GX_CULL_BACK);
    GXSetClipMode(GX_CLIP_ENABLE);
    resetTexGen();
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    GXClearVtxDesc();

    GXLoadPosMtxImm(ml::CMat34::identity.mtx, GX_PNMTX0);
    GXLoadNrmMtxImm(ml::CMat34::identity.mtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXLoadTexMtxImm(ml::CMat34::identity.mtx, GX_IDENTITY, GX_MTX_3x4);
    GXLoadTexMtxImm(ml::CMat34::identity.mtx, GX_PTIDENTITY, GX_MTX_3x4);

    resetColorState();

    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z8, 0);

    resetTevState();

    GXSetNumIndStages(0);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE2, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE3, GX_ITS_1, GX_ITS_1);

    resetCopyState();

    resetScissor();
    setZCompLoc(1, 1);
    setZWriteMode(1, 1);
    setZCompareMD(1, 1);
    setColorUpdate(1, 1);
    setAlphaUpdate(1, 1);
    setBlendState(1, 1);
    setTevColorNo(ml::CCol4::white, 1);
}
