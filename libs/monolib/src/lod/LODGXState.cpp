// GX state of the map LOD draw code: textures, TEV stages, channels and fog from
// the state records of a file.

#include "nw4r_g3d.mch"
#include "monolib/scn/CScnNw4r.hpp"
#include <types.h>
#include <revolution/GX.h>
#include <revolution/gx/GXTev.h>
#include <revolution/gx/GXAttr.h>
#include <revolution/gx/GXGeometry.h>
#include <revolution/gx/GXTransform.h>
#include <revolution/os/OSFastCast.h>
#include <revolution/MTX.h>
#include <nw4r/db/db_assert.h>
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include <nw4r/g3d/g3d_camera.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/res/g3d_restex.h>
#include "monolib/lod/LODGXState.hpp"
#include "monolib/lod/LODManager.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/LODObjectDraw.hpp"
#include "monolib/lod/LODManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"

using namespace LOD;

// Light and matrices of the scene, and what is set in GX now, so that it is set only
// when it changes.
ml::CCol4 sLodMapAmbient;
ml::CCol4 sLodIndoorAmbient;
int sLodAttnFnTable[3];
int sLodDiffuseFnTable[3];
ml::CMat34 sLodEnvMapMtx(0.5f, 0.0f, 0.0f, 0.5f,
                       0.0f, -0.5f, 0.0f, 0.5f,
                       0.0f, 0.0f, 0.0f, 1.0f);
ml::CMat34 sLodProjTexMtx;

s32 sLastVtxLayout;
s32 sLastStateRec;
s32 sLastBlendRec;
s32 sLastColorChanMode;
s32 sLastAlphaChanMode;
f32 sLodAmbientScale;
u32 sLodDrawFlags;
u32 sLodMapAmbientLightMask;
u32 sLodMapLightMask;
u32 sLodIndoorLightMask;
u32 sLodTevStageMask;
s32 sLastFogIndex;
f32 sLastLodFrame;
u32 sLodAmbColorBase;
f32 sLodElementAlpha;
const nw4r::g3d::ResTexPlttInfo* sLodTexPlttInfo;
LOD::LODG3dMgr* sLodG3dMgr;
s32 sLodFadeAlpha;
s32 sCachedCurrentMtx;
LodStateRec* LodStateRecords;
LodTexSel* LodTexSelRecords;
LodIndTexMtxEntry* LodIndTexMtxRecords;

typedef void (*LodVtxLayoutFn)(GXAttrType, s32);
typedef void (*LodCallFn)();
typedef u32 (*LodTevStageFn)(GXTevStageID, GXTevRegID, GXTevScale, GXTevKColorSel);
typedef void (*LodTexGenFn)(GXTexCoordID, const LodTexSel*);
typedef void (*LodAmbColorFn)(GXColor*);

// Vertex descriptors, by vertex layout (selectLodVtxLayout).
static LodVtxLayoutFn sLodVtxLayoutTable[13] = {
    &LODGXState::setupVtxDescPosTex,
    &LODGXState::setupVtxDescPosClrTex,
    &LODGXState::setupVtxDescPosNrmTex,
    &LODGXState::setupVtxDescPosNrmClrTex,
    &LODGXState::setupVtxDescPosNrmTex2,
    &LODGXState::setupVtxDescPosNrmClrTex2,
    &LODGXState::setupVtxDescPosClrIndexed,
    &LODGXState::setupVtxDescPnPosTex,
    &LODGXState::setupVtxDescPnPosClrTex,
    &LODGXState::setupVtxDescPnPosNrmTex,
    &LODGXState::setupVtxDescPnPosNrmClrTex,
    &LODGXState::setupVtxDescPnPosNrmTex3,
    &LODGXState::setupVtxDescPnPosNrmClrTex3
};

// By LodTexSel::mTevSetup.
static LodTevStageFn sLodTevStageSetupTable[15] = {
    &LODGXState::tevStageTexRasc,
    &LODGXState::tevStageTexC0AlphaA0,
    &LODGXState::tevStageTexKonstC0,
    &LODGXState::tevStageTexKonstSubC0,
    &LODGXState::tevStageTexMulC0,
    &LODGXState::tevStageTexAlpha,
    &LODGXState::tevStageTexKonstOnly,
    &LODGXState::tevStageTexRascReg0,
    &LODGXState::tevStageTexRascReg1,
    &LODGXState::tevStageC0C1Tex,
    &LODGXState::tevStageC0C1TexAlpha,
    &LODGXState::tevStageC0TexAlphaBlend,
    &LODGXState::tevStageKonstTexReg1,
    &LODGXState::tevStageRascTexC0,
    &LODGXState::tevStageRascTexSubC0
};

// By LodStateRec::mAlphaCompare.
static LodCallFn sLodAlphaCompareTable[4] = {
    &LODGXState::setAlphaCompareAlways,
    &LODGXState::setAlphaCompareGe80,
    &LODGXState::setAlphaCompareGe1,
    nullptr
};

// By LodTexSel::mTexGen.
static LodTexGenFn sLodTexGenTable[6] = {
    &LODGXState::setTexGenTexCoord,
    &LODGXState::setTexGenEnvMap,
    &LODGXState::setTexGenEnvMap,
    &LODGXState::setTexGenEnvMap,
    &LODGXState::setTexGenProjected,
    &LODGXState::setTexGenAnimated
};

// By LodStateRec::mBlendMode.
static LodCallFn sLodBlendModeTable[6] = {
    &LODGXState::setBlendModeNone,
    &LODGXState::setBlendModeBlend,
    &LODGXState::setBlendModeAdd,
    &LODGXState::setBlendModeMultiply,
    &LODGXState::setBlendModeSubtract,
    nullptr
};

// By LodStateRec::mAmbientMode; the last six for an element with an alpha of its own
// (sLodAmbColorBase).
static LodAmbColorFn sLodAmbColorTable[12] = {
    &LODGXState::setAmbColorMap,
    &LODGXState::setAmbColorPlain,
    &LODGXState::setAmbColorIndoor,
    &LODGXState::setAmbColorMapDark,
    &LODGXState::setAmbColorPlainDark,
    &LODGXState::setAmbColorIndoorDark,
    &LODGXState::setAmbColorMapAlpha,
    &LODGXState::setAmbColorPlainAlpha,
    &LODGXState::setAmbColorIndoorAlpha,
    &LODGXState::setAmbColorMapAlphaDark,
    &LODGXState::setAmbColorPlainAlphaDark,
    &LODGXState::setAmbColorIndoorAlphaDark
};

// By LodStateRec::mLightMode, like the next two.
static LodCallFn sLodColorChanTable[9] = {
    &LODGXState::setColorChanMap,
    &LODGXState::setColorChanMapAmbient,
    &LODGXState::setColorChanMap,
    &LODGXState::setColorChanMapVtx,
    &LODGXState::setColorChanMapAmbientVtx,
    &LODGXState::setColorChanMapVtx,
    &LODGXState::setColorChanIndoor,
    &LODGXState::setColorChanIndoorVtx,
    &LODGXState::setColorChanUnlit
};

static LodCallFn sLodAlphaChanTable[9] = {
    &LODGXState::setAlphaChanReg,
    &LODGXState::setAlphaChanReg,
    &LODGXState::setAlphaChanReg,
    &LODGXState::setAlphaChanVtx,
    &LODGXState::setAlphaChanVtx,
    &LODGXState::setAlphaChanVtx,
    &LODGXState::setAlphaChanReg,
    &LODGXState::setAlphaChanVtx,
    &LODGXState::setAlphaChanVtx
};

// Light group (LODG3dMgr::loadLights): 0 ambient of the map, 1 map, 2 indoor, -1 none.
static s32 sLodLightGroupTable[9] = { 1, 0, 1, 1, 0, 1, 2, 2, -1 };

// Start of a draw pass.
void LOD::LODBillboard::beginDraw(CScn* item, LODG3dMgr* lights) {
    const CLightEnv& env = item->mLightMan->mLight->mEnv;
    sLodMapAmbient = env.mSlotColors[1];
    sLodIndoorAmbient = env.mSlotColors[3];

    sLastVtxLayout = -1;
    sLastStateRec = -1;
    sLastBlendRec = -1;
    sLastColorChanMode = -1;
    sLastAlphaChanMode = 0;
    sLodTevStageMask = -1;
    sCachedCurrentMtx = 0;
    sLastLodFrame = (-1.0f);
    sLodAmbColorBase = 0;
    sLodTexPlttInfo = nullptr;
    sLodDrawFlags = 0;
    sLodFadeAlpha = 0xFF;

    Vec v;
    v.x = 10000.0f;
    v.y = 10000.0f;
    v.z = 0.0f;
    PSMTXMultVec(sLodViewMtx.m, &v, &v);

    sLodMapAmbientLightMask = lights->mLightGroups[0].mLightMask;
    sLodMapLightMask = lights->mLightGroups[1].mLightMask;
    sLodIndoorLightMask = lights->mLightGroups[2].mLightMask;
    GXLoadTexMtxImm(sLodEnvMapMtx.m, GX_PTTEXMTX0, GX_MTX_3x4);

    nw4r::g3d::Camera cam = getScnG3dRoot(item)->GetCurrentCamera();
    cam.GetProjectionTexMtx(sLodProjTexMtx);

    item->mLgtCtrl->useOutdoorFog();
    sLastFogIndex = 1;
    nw4r::g3d::G3DState::LoadFog(0);
    sLodG3dMgr = lights;
}

// Reset all four TEV swap-mode tables to the identity RGBA mapping.
void LOD::LODBillboard::resetTevSwap() {
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

void selectLodVtxLayout(s32 layout) {
    if (sLastVtxLayout == layout) {
        return;
    }

    s32 wideIndex = layout & 1;
    LodVtxLayoutFn handler = sLodVtxLayoutTable[((u32)layout >> 1) & 0x1F];
    s32 texCount = layout >> 8;
    sLastVtxLayout = layout;
    handler((GXAttrType)(GX_INDEX8 + wideIndex), texCount);
}

// Sets up a state record.
void LOD::LODBillboard::applyState(s32 value) {
    LodStateRec* rec = &LodStateRecords[value];

    if ((rec->mFlags & LodStateRec::FLAG_ALPHA_CURVE) != 0) {
        f32 cur = LOD::LODElemDraw::getCurveValue(rec->mAlphaCurve);
        f32 delta = 1.0f - cur;
        if (1.0f != delta) {
            s32 fade = sLodFadeAlpha;
            sLodFadeAlpha = (s32)((f32)fade * delta);
            sLodDrawFlags |= LOD_DRAW_FADED;
        }
    }

    sLodAmbColorTable[sLodAmbColorBase + rec->mAmbientMode](&rec->mAmbColor);
    int lightIdx = sLodLightGroupTable[rec->mLightMode];
    sLodG3dMgr->loadLights(lightIdx);

    // A record that is already loaded is set up again only when it follows the
    // animation frame and that has changed.
    if ((sLodDrawFlags & (LOD_DRAW_FADED | LOD_DRAW_ELEMENT_ALPHA)) != 0) {
        if (sLastBlendRec == value + 3000) {
            if ((rec->mFlags & LodStateRec::FLAG_ANIMATED) != 0) {
                f32 frame = sLodFrame;
                if (sLastLodFrame == frame) return;
            } else {
                return;
            }
        } else {
            sLodAlphaChanTable[rec->mLightMode]();
            GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 255);
            if (rec->mBlendMode != 0) {
                sLodBlendModeTable[rec->mBlendMode]();
            } else {
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            }
            sLastBlendRec = value + 3000;
            if (sLastStateRec == value) {
                if ((rec->mFlags & LodStateRec::FLAG_ANIMATED) != 0) {
                    f32 frame = sLodFrame;
                    if (sLastLodFrame == frame) return;
                } else {
                    return;
                }
            }
        }
    } else {
        if (sLastBlendRec == value) {
            if ((rec->mFlags & LodStateRec::FLAG_ANIMATED) != 0) {
                f32 frame = sLodFrame;
                if (sLastLodFrame == frame) return;
            } else {
                return;
            }
        } else {
            if (sLastAlphaChanMode != 3) {
                sLastAlphaChanMode = 3;
                GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
            }
            sLodAlphaCompareTable[rec->mAlphaCompare]();
            sLodBlendModeTable[rec->mBlendMode]();
            sLastBlendRec = value;
            if (sLastStateRec == value) {
                if ((rec->mFlags & LodStateRec::FLAG_ANIMATED) != 0) {
                    f32 frame = sLodFrame;
                    if (sLastLodFrame == frame) return;
                } else {
                    return;
                }
            }
        }
    }

    GXSetChanMatColor(GX_COLOR0A0, rec->mMatColor);
    GXSetCullMode((GXCullMode)rec->mCullMode);
    s32 fogId = rec->mFogId;
    if (fogId != 0) {
        if (sLastFogIndex != fogId) {
            sLastFogIndex = fogId;
            nw4r::g3d::G3DState::LoadFog(fogId - 1);
        }
    } else if (sLastFogIndex != 0) {
        sLastFogIndex = 0;
        nw4r::g3d::G3DState::LoadFog(0x40);
    }
    sLodColorChanTable[rec->mLightMode]();
    LODBillboard::setupTev(rec);

    u16 zFlags = rec->mFlags;
    GXSetZMode((GXBool)((zFlags >> 1) & 1), GX_LEQUAL, (GXBool)(zFlags & 1));

    sLodDrawFlags &= ~LOD_DRAW_ARRAYS;
    sLastStateRec = (u32)value;
    sLastLodFrame = sLodFrame;
}

void LOD::LODBillboard::bindArrays() {
    if ((sLodDrawFlags & LOD_DRAW_ARRAYS) == 0) {
        if (sCachedCurrentMtx != 0) {
            sCachedCurrentMtx = 0;
            GXSetCurrentMtx(GX_PNMTX0);
        }
        GXSetCullMode(GX_CULL_NONE);
        GXSetArray(GX_VA_TEX0, LodTexCoordArray, 8);
        GXSetArray(GX_VA_CLR0, LodColorArray, 4);
        sLodDrawFlags |= LOD_DRAW_ARRAYS;
    }
}

// Set the pending fade alpha and mark the ambient colour dirty.
void setLodFadeAlpha(s32 value) {
    sLodFadeAlpha = value;
    sLodDrawFlags |= LOD_DRAW_FADED;
}

// Fully visible again.
void LOD::LODBillboard::clearFade() {
    sLodFadeAlpha = 0xFF;
    sLodDrawFlags &= ~LOD_DRAW_FADED;
}

// Fades the pending alpha further.
void scaleLodFadeAlpha(f32 scale) {
    s32 value = sLodFadeAlpha;
    f32 fv = (f32)value;
    sLodDrawFlags |= LOD_DRAW_FADED;
    sLodFadeAlpha = (s32)(fv * scale);
}

// Alpha of the element (255: opaque).
void setLodElementAlpha(s32 value) {
    if (value == 0xFF) {
        sLodDrawFlags &= ~LOD_DRAW_ELEMENT_ALPHA;
        sLodAmbColorBase = 0;
        return;
    }

    sLodDrawFlags |= LOD_DRAW_ELEMENT_ALPHA;
    sLodAmbColorBase = 6;
    sLodElementAlpha = 0.003921569f * (f32)value;
}

void LOD::LODBillboard::setAmbientScale(s16 value) {
    s16 local = value;
    OSs16tof32(&local, &sLodAmbientScale);
}

// Loads the texture of a selector.
void LOD::LODBillboard::loadTexture(LodTexSel* sel, GXTexMapID map,
                                            f32 lodBias) {
    int texIndex;
    int plttIndex;
    nw4r::g3d::ResTex tex;

    if ((sel->mFlags & LodTexSel::FLAG_ANIMATED) != 0) {
        // Animated texture.
        LODCurve::getTexKey(&texIndex, &plttIndex, sel->mTexAnim);
        if ((sel->mFlags & LodTexSel::FLAG_NAMED) != 0) {
            if (sLodTexPlttInfo != nullptr) {
                tex = sLodTexPlttInfo[texIndex].GetResTex();
            } else {
                tex = LodCurrentResFile->GetResTex(0);
            }
        } else {
            tex = LodCurrentResFile->GetResTex(texIndex);
        }
    } else {
        texIndex = sel->mTexIndex;
        plttIndex = sel->mPlttIndex;
        if ((sel->mFlags & LodTexSel::FLAG_NAMED) != 0) {
            if (sLodTexPlttInfo != nullptr) {
                tex = sLodTexPlttInfo[texIndex].GetResTex();
            } else {
                tex = LodCurrentResFile->GetResTex(0);
            }
        } else {
            tex = LodCurrentResFile->GetResTex(texIndex);
        }
    }

    GXTexObj texObj;
    f32 minLod;
    f32 maxLod;
    GXBool mipMap;
    if (tex.IsCIFmt()) {
        // Texture with a palette.
        nw4r::g3d::ResPltt pltt;
        if ((sel->mFlags & LodTexSel::FLAG_NAMED) != 0) {
            if (sLodTexPlttInfo != nullptr) {
                tex = sLodTexPlttInfo[texIndex].GetResTex();
            } else {
                pltt = tex.GetParent().GetResPltt(0);
            }
        } else {
            pltt = tex.GetParent().GetResPltt(plttIndex);
        }

        void* image;
        u16 width;
        u16 height;
        GXCITexFmt ciFmt;
        tex.GetTexObjCIParam(&image, &width, &height, &ciFmt, &minLod, &maxLod, &mipMap);
        u32 tlutName = GX_TLUT0;
        if (ciFmt == GX_TF_C14X2) {
            tlutName = GX_BIGTLUT0;
        }

        GXTlutObj tlutObj;
        GXInitTlutObj(&tlutObj, pltt.GetPlttData(), pltt.GetFmt(), pltt.GetNumEntries());
        GXLoadTlut(&tlutObj, tlutName);

        GXInitTexObjCI(&texObj, image, width, height, (GXTexFmt)ciFmt,
                       (GXTexWrapMode)((sel->mFlags >> 0) & 3),
                       (GXTexWrapMode)((sel->mFlags >> 2) & 3), mipMap,
                       tlutName);
    } else {
        void* image;
        u16 width;
        u16 height;
        GXTexFmt fmt;
        tex.GetTexObjParam(&image, &width, &height, &fmt, &minLod, &maxLod, &mipMap);
        GXInitTexObj(&texObj, image, width, height, fmt,
                     (GXTexWrapMode)((sel->mFlags >> 0) & 3),
                     (GXTexWrapMode)((sel->mFlags >> 2) & 3), mipMap);
    }

    if (mipMap != 0) {
        GXInitTexObjLOD(&texObj, GX_LIN_MIP_LIN, GX_LINEAR, minLod, maxLod,
                        lodBias, GX_FALSE, GX_FALSE, GX_ANISO_1);
    } else {
        GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    }
    GXLoadTexObj(&texObj, map);
}

// Stage that multiplies the result in register 0 by the light colour.
static inline void setupRascReg0Stage(GXTevStageID stage, GXTevScale scale) {
    GXSetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

void LOD::LODBillboard::setupTev(LodStateRec* rec) {
    u32 numTexGens = 0;
    u32 numTevStages = 0;
    u32 numIndStages = 0;
    u16 count = rec->mTexCount;

    if (count != 0) {
        numTexGens = count;
        LodTexSel* tex = &LodTexSelRecords[rec->mTexSelIndex];
        LodIndTexMtxEntry* ind = &LodIndTexMtxRecords[rec->mIndTexMtx];
        s32 i = 0;
        if (count > 1) {
            s32 last = count - 2;
            for (i = 0; i <= last; i++) {
                if ((tex[i].mFlags & LodTexSel::FLAG_INDIRECT) != 0) {
                    GXSetIndTexOrder((GXIndTexStageID)numIndStages, (GXTexCoordID)i, (GXTexMapID)i);
                    sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
                    loadTexture(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
                    sLodTevStageMask |= 1u << (numTevStages - 1);
                    GXSetTevIndWarp((GXTevStageID)(numTevStages - 1),
                                    (GXIndTexStageID)numIndStages, GX_TRUE,
                                    GX_FALSE,
                                    (GXIndTexMtxID)(numIndStages + 1));
                    f32 offset[2][3];
                    offset[0][0] = ind->mScaleS;
                    offset[0][1] = 0.0f;
                    offset[0][2] = 0.0f;
                    offset[1][0] = 0.0f;
                    offset[1][1] = ind->mScaleT;
                    offset[1][2] = 0.0f;
                    GXSetIndTexMtx((GXIndTexMtxID)(numIndStages + 1), offset, 1);
                    numIndStages++;
                    ind++;
                } else {
                    sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
                    GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i, (GXTexMapID)i, GX_COLOR0A0);
                    loadTexture(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
                    if ((tex[i + 1].mFlags & LodTexSel::FLAG_INDIRECT) != 0) {
                        if (i == last && (rec->mFlags & LodStateRec::FLAG_LIGHT_LAST) == 0) {
                            LodTevStageFn fn = sLodTevStageSetupTable[tex[i].mTevSetup];
                            numTevStages +=
                                fn((GXTevStageID)numTevStages, GX_TEVPREV,
                                   (GXTevScale)rec->mTevScale,
                                   (GXTevKColorSel)tex[i].mKonstColor);
                        } else {
                            LodTevStageFn fn = sLodTevStageSetupTable[tex[i].mTevSetup];
                            numTevStages +=
                                fn((GXTevStageID)numTevStages, GX_TEVREG0,
                                   GX_CS_SCALE_1,
                                   (GXTevKColorSel)tex[i].mKonstColor);
                        }
                    } else {
                        if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                            sLodTevStageMask &= ~(1u << numTevStages);
                            GXSetTevDirect((GXTevStageID)numTevStages);
                        }
                        LodTevStageFn fn = sLodTevStageSetupTable[tex[i].mTevSetup];
                        numTevStages +=
                            fn((GXTevStageID)numTevStages, GX_TEVREG0,
                               GX_CS_SCALE_1,
                               (GXTevKColorSel)tex[i].mKonstColor);
                    }
                }
            }
        }

        if ((tex[i].mFlags & LodTexSel::FLAG_INDIRECT) != 0) {
            GXSetIndTexOrder((GXIndTexStageID)numIndStages, (GXTexCoordID)i, (GXTexMapID)i);
            sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
            GXSetIndTexCoordScale((GXIndTexStageID)numIndStages, GX_ITS_1, GX_ITS_1);
            loadTexture(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
            sLodTevStageMask |= 1u << (numTevStages - 1);
            GXSetTevIndWarp((GXTevStageID)(numTevStages - 1),
                            (GXIndTexStageID)numIndStages, GX_TRUE, GX_FALSE,
                            (GXIndTexMtxID)(numIndStages + 1));
            f32 offset[2][3];
            offset[0][0] = ind->mScaleS;
            offset[0][1] = 0.0f;
            offset[0][2] = 0.0f;
            offset[1][0] = 0.0f;
            offset[1][1] = ind->mScaleT;
            offset[1][2] = 0.0f;
            GXSetIndTexMtx((GXIndTexMtxID)(numIndStages + 1), offset, 1);
            numIndStages++;
            if ((rec->mFlags & LodStateRec::FLAG_LIGHT_LAST) != 0) {
                if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                    sLodTevStageMask &= ~(1u << numTevStages);
                    GXSetTevDirect((GXTevStageID)numTevStages);
                }
                setupRascReg0Stage((GXTevStageID)numTevStages, (GXTevScale)rec->mTevScale);
                numTevStages++;
            }
        } else if ((rec->mFlags & LodStateRec::FLAG_LIGHT_FIRST) != 0) {
            if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                sLodTevStageMask &= ~(1u << numTevStages);
                GXSetTevDirect((GXTevStageID)numTevStages);
            }
            GXSetTevOrder((GXTevStageID)numTevStages, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
            GXSetTevColorIn((GXTevStageID)numTevStages, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_ZERO);
            GXSetTevColorOp((GXTevStageID)numTevStages, GX_TEV_ADD, GX_TB_ZERO,
                            GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
            GXSetTevAlphaIn((GXTevStageID)numTevStages, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
            GXSetTevAlphaOp((GXTevStageID)numTevStages, GX_TEV_ADD, GX_TB_ZERO,
                            GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
            numTevStages++;
            sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
            GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i, (GXTexMapID)i, GX_COLOR0A0);
            loadTexture(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
            if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                sLodTevStageMask &= ~(1u << numTevStages);
                GXSetTevDirect((GXTevStageID)numTevStages);
            }
            LodTevStageFn fn = sLodTevStageSetupTable[tex[i].mTevSetup];
            numTevStages +=
                fn((GXTevStageID)numTevStages, GX_TEVPREV,
                   (GXTevScale)rec->mTevScale,
                   (GXTevKColorSel)tex[i].mKonstColor);
        } else {
            sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
            GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i, (GXTexMapID)i, GX_COLOR0A0);
            loadTexture(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
            if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                sLodTevStageMask &= ~(1u << numTevStages);
                GXSetTevDirect((GXTevStageID)numTevStages);
            }
            if ((rec->mFlags & LodStateRec::FLAG_LIGHT_LAST) != 0) {
                LodTevStageFn fn = sLodTevStageSetupTable[tex[i].mTevSetup];
                numTevStages +=
                    fn((GXTevStageID)numTevStages, GX_TEVREG0, GX_CS_SCALE_1,
                       (GXTevKColorSel)tex[i].mKonstColor);
                if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                    sLodTevStageMask &= ~(1u << numTevStages);
                    GXSetTevDirect((GXTevStageID)numTevStages);
                }
                setupRascReg0Stage((GXTevStageID)numTevStages, (GXTevScale)rec->mTevScale);
                numTevStages++;
            } else {
                LodTevStageFn fn = sLodTevStageSetupTable[tex[i].mTevSetup];
                numTevStages +=
                    fn((GXTevStageID)numTevStages, GX_TEVPREV,
                       (GXTevScale)rec->mTevScale,
                       (GXTevKColorSel)tex[i].mKonstColor);
            }
        }
    } else {
        numTevStages = 1;
        if ((sLodTevStageMask & 1) != 0) {
            sLodTevStageMask &= ~1u;
            GXSetTevDirect(GX_TEVSTAGE0);
        }
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_ONE, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, (GXTevScale)rec->mTevScale, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_KONST, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }

    GXSetNumTevStages((u8)numTevStages);
    GXSetNumTexGens((u8)numTexGens);
    GXSetNumIndStages((u8)numIndStages);
}

void LOD::LODGXState::setColorChanMap() {
    if (sLastColorChanMode != 1) {
        sLastColorChanMode = 1;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodMapLightMask, (GXDiffuseFn)sLodDiffuseFnTable[1],
                      (GXAttnFn)sLodAttnFnTable[1]);
    }
}

void LOD::LODGXState::setColorChanMapAmbient() {
    if (sLastColorChanMode != 2) {
        sLastColorChanMode = 2;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodMapAmbientLightMask, (GXDiffuseFn)sLodDiffuseFnTable[0],
                      (GXAttnFn)sLodAttnFnTable[0]);
    }
}

void LOD::LODGXState::setColorChanMapVtx() {
    if (sLastColorChanMode != 3) {
        sLastColorChanMode = 3;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodMapLightMask, (GXDiffuseFn)sLodDiffuseFnTable[1],
                      (GXAttnFn)sLodAttnFnTable[1]);
    }
}

void LOD::LODGXState::setColorChanMapAmbientVtx() {
    if (sLastColorChanMode != 4) {
        sLastColorChanMode = 4;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodMapAmbientLightMask, (GXDiffuseFn)sLodDiffuseFnTable[0],
                      (GXAttnFn)sLodAttnFnTable[0]);
    }
}

void LOD::LODGXState::setColorChanIndoor() {
    if (sLastColorChanMode != 5) {
        sLastColorChanMode = 5;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodIndoorLightMask, (GXDiffuseFn)sLodDiffuseFnTable[2],
                      (GXAttnFn)sLodAttnFnTable[2]);
    }
}

void LOD::LODGXState::setColorChanIndoorVtx() {
    if (sLastColorChanMode != 6) {
        sLastColorChanMode = 6;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodIndoorLightMask, (GXDiffuseFn)sLodDiffuseFnTable[2],
                      (GXAttnFn)sLodAttnFnTable[2]);
    }
}

void LOD::LODGXState::setColorChanUnlit() {
    if (sLastColorChanMode != 7) {
        sLastColorChanMode = 7;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

void LOD::LODGXState::setAlphaChanVtx() {
    if (sLastAlphaChanMode != 1) {
        sLastAlphaChanMode = 1;
        GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

void LOD::LODGXState::setAlphaChanReg() {
    if (sLastAlphaChanMode != 2) {
        sLastAlphaChanMode = 2;
        GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

// TEV setup of one texture; each returns the number of stages it takes.
u32 LOD::LODGXState::tevStageTexRasc(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageTexC0AlphaA0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageTexKonstC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageTexKonstSubC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_SUB, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageTexMulC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageTexAlpha(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXA, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageTexKonstOnly(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageTexRascReg0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG0);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

u32 LOD::LODGXState::tevStageTexRascReg1(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

u32 LOD::LODGXState::tevStageC0C1Tex(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_C1, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageC0C1TexAlpha(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_C1, GX_CC_TEXA, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageC0TexAlphaBlend(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageKonstTexReg1(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

u32 LOD::LODGXState::tevStageRascTexC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::LODGXState::tevStageRascTexSubC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_SUB, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

// Vertex descriptors: Pos, Nrm, Clr and Tex name the attributes, Pn that every vertex
// chooses its matrix. All use `attrType`, but the vertices of the billboards bring their
// position (setupVtxDescPosClrIndexed).
void LOD::LODGXState::setupVtxDescPosTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPosClrTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPosNrmTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPosNrmClrTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPosNrmTex2(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPosNrmClrTex2(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPosClrIndexed(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), GX_INDEX8);
    }
}

void LOD::LODGXState::setupVtxDescPnPosTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPnPosClrTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPnPosNrmTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPnPosNrmClrTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPnPosNrmTex3(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setupVtxDescPnPosNrmClrTex3(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::LODGXState::setAlphaCompareAlways() {
    // Alpha test: always pass.
    GXSetAlphaCompare(GX_ALWAYS, 0xff, GX_AOP_AND, GX_ALWAYS, 0xff);
}

void LOD::LODGXState::setAlphaCompareGe80() {
    // Alpha test: src alpha >= 0x80 AND <= 0xff.
    GXSetAlphaCompare(GX_GEQUAL, 0x80, GX_AOP_AND, GX_LEQUAL, 0xff);
}

void LOD::LODGXState::setAlphaCompareGe1() {
    // Alpha test: src alpha >= 1 AND <= 0xff.
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 0xff);
}

void LOD::LODGXState::setBlendModeNone() {
    // Blend: disabled (opaque).
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
}

void LOD::LODGXState::setBlendModeBlend() {
    // Blend: standard alpha blend (src alpha over dst).
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

void LOD::LODGXState::setBlendModeAdd() {
    // Blend: additive (src * srcAlpha + dst).
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
}

void LOD::LODGXState::setBlendModeMultiply() {
    // Blend: multiply (src * dst).
    GXSetBlendMode(GX_BM_BLEND, GX_BL_DSTCLR, GX_BL_ZERO, GX_LO_NOOP);
}

void LOD::LODGXState::setBlendModeSubtract() {
    // Blend: subtract (dst - src; the factors are not used).
    GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

void LOD::LODGXState::setTexGenTexCoord(GXTexCoordID coord, const LodTexSel* sel) {
    // The texture coordinate of the same number.
    GXSetTexCoordGen2(coord, GX_TG_MTX2x4, (GXTexGenSrc)(coord + GX_TG_TEX0), GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
}

void LOD::LODGXState::setTexGenEnvMap(GXTexCoordID coord, const LodTexSel* sel) {
    // The normal, normalized, then through the first post-transform matrix.
    GXSetTexCoordGen2(coord, GX_TG_MTX3x4, GX_TG_NRM, GX_TEXMTX0, GX_TRUE, GX_PTTEXMTX0);
}

void LOD::LODGXState::setTexGenProjected(GXTexCoordID coord, const LodTexSel* sel) {
    // Projection of the position.
    GXSetTexCoordGen2(coord, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
}

// The texture coordinate through an animated matrix.
void LOD::LODGXState::setTexGenAnimated(GXTexCoordID coord, const LodTexSel* sel) {
    Mtx mtx;
    LODElemDraw::buildTexMtx(mtx, sel->mTexMtx);
    GXLoadTexMtxImm(mtx, GX_TEXMTX1, GX_MTX_2x4);
    GXSetTexCoordGen2(coord, GX_TG_MTX2x4, (GXTexGenSrc)(coord + GX_TG_TEX0), GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
}

void LOD::LODGXState::loadEnvMapTexMtx(const Mtx mtx) { GXLoadTexMtxImm(mtx, GX_TEXMTX0, GX_MTX_3x4); }

void LOD::LODGXState::loadProjectedTexMtx(const Mtx mtx) {
    Mtx texMtx;
    PSMTXConcat(sLodProjTexMtx.m, mtx, texMtx);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX_3x4);
}

// Ambient colour of a state record. Map, Indoor: times that light of the scene; Plain: as
// it is. Alpha: with the alpha of the element. Dark: the fade also darkens the colour.
void LOD::LODGXState::setAmbColorMap(GXColor* color) {
    s32 r = (s32)(sLodAmbientScale * ((f32)color->r * sLodMapAmbient.r));
    s32 g = (s32)(sLodAmbientScale * ((f32)color->g * sLodMapAmbient.g));
    s32 b = (s32)(sLodAmbientScale * ((f32)color->b * sLodMapAmbient.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sLodFadeAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorPlain(GXColor* color) {
    GXColor out = { color->r, color->g, color->b, (u8)sLodFadeAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorIndoor(GXColor* color) {
    s32 r = (s32)(sLodAmbientScale * ((f32)color->r * sLodIndoorAmbient.r));
    s32 g = (s32)(sLodAmbientScale * ((f32)color->g * sLodIndoorAmbient.g));
    s32 b = (s32)(sLodAmbientScale * ((f32)color->b * sLodIndoorAmbient.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sLodFadeAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorMapDark(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sLodFadeAlpha;
    scale = scale * sLodAmbientScale;
    s32 r = (s32)(scale * ((f32)color->r * sLodMapAmbient.r));
    s32 g = (s32)(scale * ((f32)color->g * sLodMapAmbient.g));
    s32 b = (s32)(scale * ((f32)color->b * sLodMapAmbient.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sLodFadeAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorPlainDark(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sLodFadeAlpha;
    GXColor out = {
        (u8)(s32)((f32)color->r * scale),
        (u8)(s32)((f32)color->g * scale),
        (u8)(s32)((f32)color->b * scale),
        (u8)sLodFadeAlpha,
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorIndoorDark(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sLodFadeAlpha;
    scale = scale * sLodAmbientScale;
    s32 r = (s32)(scale * ((f32)color->r * sLodIndoorAmbient.r));
    s32 g = (s32)(scale * ((f32)color->g * sLodIndoorAmbient.g));
    s32 b = (s32)(scale * ((f32)color->b * sLodIndoorAmbient.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sLodFadeAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorMapAlpha(GXColor* color) {
    s32 r = (s32)((f32)color->r * sLodMapAmbient.r * sLodAmbientScale);
    s32 g = (s32)((f32)color->g * sLodMapAmbient.g * sLodAmbientScale);
    s32 b = (s32)((f32)color->b * sLodMapAmbient.b * sLodAmbientScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = {
        (u8)r,
        (u8)g,
        (u8)b,
        (u8)(s32)((f32)sLodFadeAlpha * sLodElementAlpha),
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorPlainAlpha(GXColor* color) {
    f32 conv = (f32)sLodFadeAlpha;
    f32 scaled = conv * sLodElementAlpha;
    GXColor out = {
        color->r,
        color->g,
        color->b,
        (u8)(s32)scaled,
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorIndoorAlpha(GXColor* color) {
    s32 r = (s32)((f32)color->r * sLodIndoorAmbient.r * sLodAmbientScale);
    s32 g = (s32)((f32)color->g * sLodIndoorAmbient.g * sLodAmbientScale);
    s32 b = (s32)((f32)color->b * sLodIndoorAmbient.b * sLodAmbientScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = {
        (u8)r,
        (u8)g,
        (u8)b,
        (u8)(s32)((f32)sLodFadeAlpha * sLodElementAlpha),
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorMapAlphaDark(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sLodFadeAlpha;
    scale = scale * sLodAmbientScale;
    scale = sLodElementAlpha * scale;
    s32 r = (s32)(scale * ((f32)color->r * sLodMapAmbient.r));
    s32 g = (s32)(scale * ((f32)color->g * sLodMapAmbient.g));
    s32 b = (s32)(scale * ((f32)color->b * sLodMapAmbient.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sLodFadeAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorPlainAlphaDark(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sLodFadeAlpha;
    scale = scale * sLodElementAlpha;
    GXColor out = {
        (u8)(s32)((f32)color->r * scale),
        (u8)(s32)((f32)color->g * scale),
        (u8)(s32)((f32)color->b * scale),
        (u8)sLodFadeAlpha,
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setAmbColorIndoorAlphaDark(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sLodFadeAlpha;
    scale = scale * sLodAmbientScale;
    scale = sLodElementAlpha * scale;
    s32 r = (s32)(scale * ((f32)color->r * sLodIndoorAmbient.r));
    s32 g = (s32)(scale * ((f32)color->g * sLodIndoorAmbient.g));
    s32 b = (s32)(scale * ((f32)color->b * sLodIndoorAmbient.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sLodFadeAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::LODGXState::setTevSwapRedAlpha() {
    // Red in every channel but alpha.
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
}

void LOD::LODGXState::setTevSwapIdentity() {
    // Identity swap tables: red->red, green->green, blue->blue, alpha->alpha.
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

void LOD::LODGXState::setCurrentMtxCached(s32 mtx) {
    // Cache the current-matrix value; only re-issue GXSetCurrentMtx when it changes.
    if (sCachedCurrentMtx != mtx) {
        sCachedCurrentMtx = mtx;
        GXSetCurrentMtx(mtx);
    }
}
