// GX state of the map LOD draw code: textures, TEV stages, channels and fog from
// the state records of a file.

#include "nw4r_g3d.mch"
#include <harness_catalog.h>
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
#include "monolib/lod/code_804645CC.hpp"
#include "monolib/lod/UnkClass_8046D144.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"
#include "monolib/lod/UnkClass_8046D144.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"

using namespace LOD;

// What is set in GX now, so that it is set only when it changes.
ml::CCol4 sAmbientScaleLut;
ml::CCol4 sAmbientAltScaleLut;
int sLodAttnFnTable[3];
int sLodDiffuseFnTable[3];
ml::CMat34 sLodFogRamp(0.5f, 0.0f, 0.0f, 0.5f,
                       0.0f, -0.5f, 0.0f, 0.5f,
                       0.0f, 0.0f, 0.0f, 1.0f);
ml::CMat34 sLodFixedTexMtx;

s32 sLastTexCoordSel;
s32 sLastStateRec;
s32 sLastBlendRec;
s32 sLastColorChanMode;
s32 sLastAlphaChanMode;
f32 sAmbientIntensityScale;
u32 sLodDrawFlags;
u32 sLodLightMask0;
u32 sLodLightMask1;
u32 sLodLightMask2;
u32 sLodTevStageMask;
s32 sLastFogIndex;
f32 sLastLodFrame;
u32 sLodTexCoordFnBase;
f32 sAmbientAlphaScale;
const nw4r::g3d::ResTexPlttInfo* sLodTexPlttInfo;
LOD::LODG3dMgr* sLodG3dMgr;
s32 sAmbientAlpha;
s32 sCachedCurrentMtx;
LodStateRec* LodStateRecords;
LodTexSel* LodTexSelRecords;
LodIndTexMtxEntry* LodIndTexMtxRecords;

typedef void (*LodTexCoordSetup)(GXAttrType, s32);
typedef void (*LodCallFn)();
typedef u32 (*LodTevStageFn)(GXTevStageID, GXTevRegID, GXTevScale, GXTevKColorSel);
typedef void (*LodTexGenFn)(GXTexCoordID, const LodTexSel*);
typedef void (*LodAmbColorFn)(GXColor*);

// Vertex-descriptor setup per texcoord layout (selectLodTexCoord).
static LodTexCoordSetup sLodTexCoordSetupTable[13] = {
    &UnkClass_80466348::setupVtxDescPosTex,
    &UnkClass_80466348::setupVtxDescPosClrTex,
    &UnkClass_80466348::setupVtxDescPosNrmTex,
    &UnkClass_80466348::setupVtxDescPosNrmClrTex,
    &UnkClass_80466348::setupVtxDescPosNrmTex2,
    &UnkClass_80466348::setupVtxDescPosNrmClrTex2,
    &UnkClass_80466348::setupVtxDescPosClrIndexed,
    &UnkClass_80466348::setupVtxDescPnPosTex,
    &UnkClass_80466348::setupVtxDescPnPosClrTex,
    &UnkClass_80466348::setupVtxDescPnPosNrmTex,
    &UnkClass_80466348::setupVtxDescPnPosNrmClrTex,
    &UnkClass_80466348::setupVtxDescPnPosNrmTex3,
    &UnkClass_80466348::setupVtxDescPnPosNrmClrTex3
};

// TEV stage setup per texture selector (setupLodTev).
static LodTevStageFn sLodTevStageSetupTable[15] = {
    &UnkClass_80466348::tevStageTexRasc,
    &UnkClass_80466348::tevStageTexC0AlphaA0,
    &UnkClass_80466348::tevStageTexKonstC0,
    &UnkClass_80466348::tevStageTexKonstSubC0,
    &UnkClass_80466348::tevStageTexMulC0,
    &UnkClass_80466348::tevStageTexAlpha,
    &UnkClass_80466348::tevStageTexKonstOnly,
    &UnkClass_80466348::tevStageTexRascReg0,
    &UnkClass_80466348::tevStageTexRascReg1,
    &UnkClass_80466348::tevStageC0C1Tex,
    &UnkClass_80466348::tevStageC0C1TexAlpha,
    &UnkClass_80466348::tevStageC0TexAlphaBlend,
    &UnkClass_80466348::tevStageKonstTexReg1,
    &UnkClass_80466348::tevStageRascTexC0,
    &UnkClass_80466348::tevStageRascTexSubC0
};

// Alpha-compare mode per record (applyLodRecState).
static LodCallFn sLodAlphaCompareTable[4] = {
    &UnkClass_80466348::setAlphaCompareAlways,
    &UnkClass_80466348::setAlphaCompareGe80,
    &UnkClass_80466348::setAlphaCompareGe1,
    NULL
};

// Tex-gen setup per texture selector (setupLodTev).
static LodTexGenFn sLodTexGenTable[6] = {
    &UnkClass_80466348::setTexGenMtx2x4Field,
    &UnkClass_80466348::setTexGenMtx3x4Nrm,
    &UnkClass_80466348::setTexGenMtx3x4Nrm,
    &UnkClass_80466348::setTexGenMtx3x4Nrm,
    &UnkClass_80466348::setTexGenMtx3x4Pos,
    &UnkClass_80466348::loadTexMtxAndSetGen
};

// Blend mode per record (applyLodRecState).
static LodCallFn sLodBlendModeTable[6] = {
    &UnkClass_80466348::setBlendModeNone,
    &UnkClass_80466348::setBlendModeBlend,
    &UnkClass_80466348::setBlendModeAdd,
    &UnkClass_80466348::setBlendModeReplace,
    &UnkClass_80466348::setBlendModeSubtract,
    NULL
};

// Ambient colour setters: six plain, six alpha-faded (sLodTexCoordFnBase).
static LodAmbColorFn sLodAmbColorTable[12] = {
    &UnkClass_80466348::setAmbColorScaled1,
    &UnkClass_80466348::setAmbColorDirect,
    &UnkClass_80466348::setAmbColorScaled2,
    &UnkClass_80466348::setAmbColorScaledAlpha1,
    &UnkClass_80466348::setAmbColorAlphaSimple,
    &UnkClass_80466348::setAmbColorScaledAlpha2,
    &UnkClass_80466348::setAmbColorWithAlpha1,
    &UnkClass_80466348::setAmbColorWithAlpha0,
    &UnkClass_80466348::setAmbColorWithAlpha2,
    &UnkClass_80466348::setAmbColorComposite1,
    &UnkClass_80466348::setAmbColorComposite2,
    &UnkClass_80466348::setAmbColorComposite3
};

// Colour-channel control per record.
static LodCallFn sLodColorChanTable[9] = {
    &UnkClass_80466348::setColorChanRegReg1,
    &UnkClass_80466348::setColorChanRegReg2,
    &UnkClass_80466348::setColorChanRegReg1,
    &UnkClass_80466348::setColorChanRegVtx1,
    &UnkClass_80466348::setColorChanRegVtx2,
    &UnkClass_80466348::setColorChanRegVtx1,
    &UnkClass_80466348::setColorChanRegReg3,
    &UnkClass_80466348::setColorChanRegVtx3,
    &UnkClass_80466348::setColorChanDisable
};

// Alpha-channel control per record.
static LodCallFn sLodAlphaChanTable[9] = {
    &UnkClass_80466348::setAlphaChanReg,
    &UnkClass_80466348::setAlphaChanReg,
    &UnkClass_80466348::setAlphaChanReg,
    &UnkClass_80466348::setAlphaChanVtx,
    &UnkClass_80466348::setAlphaChanVtx,
    &UnkClass_80466348::setAlphaChanVtx,
    &UnkClass_80466348::setAlphaChanReg,
    &UnkClass_80466348::setAlphaChanVtx,
    &UnkClass_80466348::setAlphaChanVtx
};

// GX light count per record.
static s32 sLodLightCountTable[9] = { 1, 0, 1, 1, 0, 1, 2, 2, -1 };

// Start of a draw pass.
void LOD::UnkClass_804645CC::setupLodTexFog(CScn* item, LODG3dMgr* lights) {
    const CLightEnv& env = item->mLightMan->mLight->mEnv;
    sAmbientScaleLut = env.mSlotColors[1];
    sAmbientAltScaleLut = env.mSlotColors[3];

    sLastTexCoordSel = -1;
    sLastStateRec = -1;
    sLastBlendRec = -1;
    sLastColorChanMode = -1;
    sLastAlphaChanMode = 0;
    sLodTevStageMask = -1;
    sCachedCurrentMtx = 0;
    sLastLodFrame = (-1.0f);
    sLodTexCoordFnBase = 0;
    sLodTexPlttInfo = 0;
    sLodDrawFlags = 0;
    sAmbientAlpha = 0xFF;

    Vec v;
    v.x = 10000.0f;
    v.y = 10000.0f;
    v.z = 0.0f;
    PSMTXMultVec(sLodFixedViewMatrix.m, &v, &v);

    sLodLightMask0 = lights->mChildLights[0].mDoneMask;
    sLodLightMask1 = lights->mChildLights[1].mDoneMask;
    sLodLightMask2 = lights->mChildLights[2].mDoneMask;
    GXLoadTexMtxImm(sLodFogRamp.m, 0x40, GX_MTX_3x4);

    nw4r::g3d::Camera cam =
        getScnG3dRoot(item)->GetCurrentCamera();
    cam.GetProjectionTexMtx(sLodFixedTexMtx);

    item->mLgtCtrl->scnLgtEnterMode20();
    sLastFogIndex = 1;
    nw4r::g3d::G3DState::LoadFog(0);
    sLodG3dMgr = lights;
}

// Reset all four TEV swap-mode tables to the identity RGBA mapping.
void LOD::UnkClass_804645CC::updateLodState() {
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

void selectLodTexCoord(s32 value) {
    if (sLastTexCoordSel == value) {
        return;
    }

    s32 lowBit = value & 1;
    LodTexCoordSetup handler = sLodTexCoordSetupTable[((u32)value >> 1) & 0x1F];
    s32 highByte = value >> 8;
    sLastTexCoordSel = value;
    handler((GXAttrType)(lowBit + GX_INDEX8), highByte);
}

// Sets up the state of a record.
void LOD::UnkClass_804645CC::applyLodRecState(s32 value) {
    LodStateRec* rec = &LodStateRecords[value];

    if ((rec->mFlags & 0x40) != 0) {
        f32 cur = LOD::UnkClass_8046368C::getLodCacheObject(rec->mAlphaCurve);
        f32 delta = 1.0f - cur;
        if (1.0f != delta) {
            s32 fade = sAmbientAlpha;
            sAmbientAlpha = (s32)((f32)fade * delta);
            sLodDrawFlags |= 2;
        }
    }

    sLodAmbColorTable[sLodTexCoordFnBase + rec->mAmbientMode](&rec->mAmbColor);
    int lightIdx = sLodLightCountTable[rec->mLightMode];
    sLodG3dMgr->reloadChildGxLights(lightIdx);

    // A record that is already loaded is set up again only when it follows the
    // animation frame and that has changed.
    if ((sLodDrawFlags & 0x6) != 0) {
        if (sLastBlendRec == value + 3000) {
            if ((rec->mFlags & 0x20) != 0) {
                f32 dist = sLodFrame;
                if (sLastLodFrame == dist) return;
            } else {
                return;
            }
        } else {
            sLodAlphaChanTable[rec->mLightMode]();
            GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 255);
            if (rec->mBlendMode != 0) {
                sLodBlendModeTable[rec->mBlendMode]();
            } else {
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
                               GX_LO_CLEAR);
            }
            sLastBlendRec = value + 3000;
            if (sLastStateRec == value) {
                if ((rec->mFlags & 0x20) != 0) {
                    f32 dist = sLodFrame;
                    if (sLastLodFrame == dist) return;
                } else {
                    return;
                }
            }
        }
    } else {
        if (sLastBlendRec == value) {
            if ((rec->mFlags & 0x20) != 0) {
                f32 dist = sLodFrame;
                if (sLastLodFrame == dist) return;
            } else {
                return;
            }
        } else {
            if (sLastAlphaChanMode != 3) {
                sLastAlphaChanMode = 3;
                GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX,
                              GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
            }
            sLodAlphaCompareTable[rec->mAlphaCompare]();
            sLodBlendModeTable[rec->mBlendMode]();
            sLastBlendRec = value;
            if (sLastStateRec == value) {
                if ((rec->mFlags & 0x20) != 0) {
                    f32 dist = sLodFrame;
                    if (sLastLodFrame == dist) return;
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
    UnkClass_804645CC::setupLodTev(rec);

    u16 zFlags = rec->mFlags;
    GXSetZMode((GXBool)((zFlags >> 1) & 1), GX_LEQUAL, (GXBool)(zFlags & 1));

    sLodDrawFlags &= ~1u;
    sLastStateRec = (u32)value;
    sLastLodFrame = sLodFrame;
}

void LOD::UnkClass_804645CC::refreshLodView() {
    if ((sLodDrawFlags & 1) == 0) {
        if (sCachedCurrentMtx != 0) {
            sCachedCurrentMtx = 0;
            GXSetCurrentMtx(0);
        }
        GXSetCullMode(GX_CULL_NONE);
        GXSetArray(GX_VA_TEX0, (const void*)LodTexCoordArray, 8);
        GXSetArray(GX_VA_CLR0, (const void*)LodColorArray, 4);
        sLodDrawFlags |= 1;
    }
}

// Set the pending fade alpha and mark the ambient colour dirty.
void setLodFadeAlpha(s32 value) {
    sAmbientAlpha = value;
    sLodDrawFlags |= 2;
}

// Fully visible again.
void LOD::UnkClass_804645CC::resetLodFlags() {
    sAmbientAlpha = 0xFF;
    sLodDrawFlags &= ~2u;
}

// Fades the pending alpha further.
void scaleLodFadeAlpha(f32 scale) {
    s32 value = sAmbientAlpha;
    f32 fv = (f32)value;
    sLodDrawFlags |= 2;
    sAmbientAlpha = (s32)(fv * scale);
}

// Alpha of the element (255: opaque).
void setLodColorFactor(s32 value) {
    if (value == 0xFF) {
        sLodDrawFlags &= 0xFFFFFFFB;
        sLodTexCoordFnBase = 0;
        return;
    }

    sLodDrawFlags |= 4;
    sLodTexCoordFnBase = 6;
    sAmbientAlphaScale = 0.003921569f * (f32)value;
}

void LOD::UnkClass_804645CC::setLodDepthScale(s16 value) {
    s16 local = value;
    OSs16tof32(&local, &sAmbientIntensityScale);
}

// Loads the texture of a selector.
void LOD::UnkClass_804645CC::buildLodTexObj(LodTexSel* sel, GXTexMapID map,
                                            f32 lodBias) {
    int idxA;
    int idxB;
    nw4r::g3d::ResTex tex;

    if ((sel->mFlags & 0x20) != 0) {
        // Animated texture.
        LODCurve::getTexKey(&idxA, &idxB, sel->mTexAnim);
        if ((sel->mFlags & 0x10) != 0) {
            if (sLodTexPlttInfo != NULL) {
                tex = sLodTexPlttInfo[idxA].GetResTex();
            } else {
                tex = LodCurrentResFile->GetResTex(0);
            }
        } else {
            tex = LodCurrentResFile->GetResTex(idxA);
        }
    } else {
        idxA = sel->mTexIndex;
        idxB = sel->mPlttIndex;
        if ((sel->mFlags & 0x10) != 0) {
            if (sLodTexPlttInfo != NULL) {
                tex = sLodTexPlttInfo[idxA].GetResTex();
            } else {
                tex = LodCurrentResFile->GetResTex(0);
            }
        } else {
            tex = LodCurrentResFile->GetResTex(idxA);
        }
    }

    GXTexObj texObj;
    f32 minLod;
    f32 maxLod;
    GXBool mipMap;
    if (tex.IsCIFmt()) {
        // Colour-index textures: fetch/refresh the palette, then build a CI
        // texture object with the shared TLUT slot.
        nw4r::g3d::ResPltt pltt;
        if ((sel->mFlags & 0x10) != 0) {
            if (sLodTexPlttInfo != NULL) {
                tex = sLodTexPlttInfo[idxA].GetResTex();
            } else {
                pltt = tex.GetParent().GetResPltt(0);
            }
        } else {
            pltt = tex.GetParent().GetResPltt(idxB);
        }

        void* image;
        u16 width;
        u16 height;
        GXCITexFmt ciFmt;
        tex.GetTexObjCIParam(&image, &width, &height, &ciFmt, &minLod,
                             &maxLod, &mipMap);
        u32 tlutName = GX_TLUT0;
        if (ciFmt == GX_TF_C14X2) {
            tlutName = GX_BIGTLUT0;
        }

        GXTlutObj tlutObj;
        GXInitTlutObj(&tlutObj, pltt.GetPlttData(), pltt.GetFmt(),
                      pltt.GetNumEntries());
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
        tex.GetTexObjParam(&image, &width, &height, &fmt, &minLod, &maxLod,
                           &mipMap);
        GXInitTexObj(&texObj, image, width, height, fmt,
                     (GXTexWrapMode)((sel->mFlags >> 0) & 3),
                     (GXTexWrapMode)((sel->mFlags >> 2) & 3), mipMap);
    }

    if (mipMap != 0) {
        GXInitTexObjLOD(&texObj, GX_LIN_MIP_LIN, GX_LINEAR, minLod, maxLod,
                        lodBias, GX_FALSE, GX_FALSE, GX_ANISO_1);
    } else {
        GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f,
                        0.0f, 0.0f, GX_FALSE, GX_FALSE,
                        GX_ANISO_1);
    }
    GXLoadTexObj(&texObj, map);
}

// Extra stage that multiplies the previous register-0 result by the lit colour.
static inline void setupRascReg0Stage(GXTevStageID stage, GXTevScale scale) {
    GXSetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

void LOD::UnkClass_804645CC::setupLodTev(LodStateRec* rec) {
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
                if ((tex[i].mFlags & 0x40) != 0) {
                    GXSetIndTexOrder((GXIndTexStageID)numIndStages,
                                     (GXTexCoordID)i, (GXTexMapID)i);
                    sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
                    buildLodTexObj(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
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
                    GXSetIndTexMtx((GXIndTexMtxID)(numIndStages + 1), offset,
                                   1);
                    numIndStages++;
                    ind++;
                } else {
                    sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
                    GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i,
                                  (GXTexMapID)i, GX_COLOR0A0);
                    buildLodTexObj(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
                    if ((tex[i + 1].mFlags & 0x40) != 0) {
                        if (i == last &&
                            (rec->mFlags & 0x8) == 0) {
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

        if ((tex[i].mFlags & 0x40) != 0) {
            GXSetIndTexOrder((GXIndTexStageID)numIndStages, (GXTexCoordID)i,
                             (GXTexMapID)i);
            sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
            GXSetIndTexCoordScale((GXIndTexStageID)numIndStages, GX_ITS_1,
                                  GX_ITS_1);
            buildLodTexObj(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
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
            if ((rec->mFlags & 0x8) != 0) {
                if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                    sLodTevStageMask &= ~(1u << numTevStages);
                    GXSetTevDirect((GXTevStageID)numTevStages);
                }
                setupRascReg0Stage((GXTevStageID)numTevStages, (GXTevScale)rec->mTevScale);
                numTevStages++;
            }
        } else if ((rec->mFlags & 0x10) != 0) {
            if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                sLodTevStageMask &= ~(1u << numTevStages);
                GXSetTevDirect((GXTevStageID)numTevStages);
            }
            GXSetTevOrder((GXTevStageID)numTevStages, GX_TEXCOORD_NULL,
                          GX_TEXMAP_NULL, GX_COLOR0A0);
            GXSetTevColorIn((GXTevStageID)numTevStages, GX_CC_ZERO,
                            GX_CC_RASC, GX_CC_C0, GX_CC_ZERO);
            GXSetTevColorOp((GXTevStageID)numTevStages, GX_TEV_ADD, GX_TB_ZERO,
                            GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
            GXSetTevAlphaIn((GXTevStageID)numTevStages, GX_CA_ZERO, GX_CA_RASA,
                            GX_CA_A0, GX_CA_ZERO);
            GXSetTevAlphaOp((GXTevStageID)numTevStages, GX_TEV_ADD, GX_TB_ZERO,
                            GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
            numTevStages++;
            sLodTexGenTable[tex[i].mTexGen]((GXTexCoordID)i, &tex[i]);
            GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i,
                          (GXTexMapID)i, GX_COLOR0A0);
            buildLodTexObj(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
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
            GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i,
                          (GXTexMapID)i, GX_COLOR0A0);
            buildLodTexObj(&tex[i], (GXTexMapID)i, rec->mTexLodBias);
            if ((sLodTevStageMask & (1u << numTevStages)) != 0) {
                sLodTevStageMask &= ~(1u << numTevStages);
                GXSetTevDirect((GXTevStageID)numTevStages);
            }
            if ((rec->mFlags & 0x8) != 0) {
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
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                      GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_ONE,
                        GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                        (GXTevScale)rec->mTevScale, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_KONST,
                        GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
    }

    GXSetNumTevStages((u8)numTevStages);
    GXSetNumTexGens((u8)numTexGens);
    GXSetNumIndStages((u8)numIndStages);
}

void LOD::UnkClass_80466348::setColorChanRegReg1() {
    if (sLastColorChanMode != 1) {
        sLastColorChanMode = 1;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodLightMask1, (GXDiffuseFn)sLodDiffuseFnTable[1],
                      (GXAttnFn)sLodAttnFnTable[1]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegReg2() {
    if (sLastColorChanMode != 2) {
        sLastColorChanMode = 2;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodLightMask0, (GXDiffuseFn)sLodDiffuseFnTable[0],
                      (GXAttnFn)sLodAttnFnTable[0]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegVtx1() {
    if (sLastColorChanMode != 3) {
        sLastColorChanMode = 3;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodLightMask1, (GXDiffuseFn)sLodDiffuseFnTable[1],
                      (GXAttnFn)sLodAttnFnTable[1]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegVtx2() {
    if (sLastColorChanMode != 4) {
        sLastColorChanMode = 4;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodLightMask0, (GXDiffuseFn)sLodDiffuseFnTable[0],
                      (GXAttnFn)sLodAttnFnTable[0]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegReg3() {
    if (sLastColorChanMode != 5) {
        sLastColorChanMode = 5;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodLightMask2, (GXDiffuseFn)sLodDiffuseFnTable[2],
                      (GXAttnFn)sLodAttnFnTable[2]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegVtx3() {
    if (sLastColorChanMode != 6) {
        sLastColorChanMode = 6;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodLightMask2, (GXDiffuseFn)sLodDiffuseFnTable[2],
                      (GXAttnFn)sLodAttnFnTable[2]);
    }
}

void LOD::UnkClass_80466348::setColorChanDisable() {
    if (sLastColorChanMode != 7) {
        sLastColorChanMode = 7;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

void LOD::UnkClass_80466348::setAlphaChanVtx() {
    if (sLastAlphaChanMode != 1) {
        sLastAlphaChanMode = 1;
        GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

void LOD::UnkClass_80466348::setAlphaChanReg() {
    if (sLastAlphaChanMode != 2) {
        sLastAlphaChanMode = 2;
        GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

// TEV setup of one texture; each returns the number of stages it takes.
u32 LOD::UnkClass_80466348::tevStageTexRasc(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexC0AlphaA0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexKonstC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexKonstSubC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_SUB, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexMulC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexAlpha(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXA, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexKonstOnly(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexRascReg0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG0);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageTexRascReg1(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageC0C1Tex(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_C1, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageC0C1TexAlpha(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_C1, GX_CC_TEXA, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageC0TexAlphaBlend(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageKonstTexReg1(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageRascTexC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

u32 LOD::UnkClass_80466348::tevStageRascTexSubC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_SUB, GX_TB_ZERO, scale, GX_TRUE, out);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
    return 1;
}

void LOD::UnkClass_80466348::setupVtxDescPosTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosClrTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosNrmTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosNrmClrTex(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosNrmTex2(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosNrmClrTex2(GXAttrType attrType, s32 count) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosClrIndexed(GXAttrType attrType, s32 count) {
    // stream types and a run of indexed texcoords.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), GX_INDEX8);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPnPosTex(GXAttrType attrType, s32 count) {
    // index (direct) plus position and a run of texcoords fed directly from
    // this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPnPosClrTex(GXAttrType attrType, s32 count) {
    // index (direct), position + color0 fed directly from this object's
    // attribute data, and a run of texcoords.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPnPosNrmTex(GXAttrType attrType, s32 count) {
    // index (direct), position + normal fed directly from this object's
    // attribute data, and a run of texcoords.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPnPosNrmClrTex(GXAttrType attrType, s32 count) {
    // index (direct), position, normal, color0 and a run of texcoords,
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPnPosNrmTex3(GXAttrType attrType, s32 count) {
    // index (direct), position + normal fed directly from this object's
    // attribute data, and a run of texcoords.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPnPosNrmClrTex3(GXAttrType attrType, s32 count) {
    // index (direct), position, normal, color0 and a run of texcoords, all
    // fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setAlphaCompareAlways() {
    // Alpha test: always pass.
    GXSetAlphaCompare(GX_ALWAYS, 0xff, GX_AOP_AND, GX_ALWAYS, 0xff);
}

void LOD::UnkClass_80466348::setAlphaCompareGe80() {
    // Alpha test: src alpha >= 0x80 AND <= 0xff.
    GXSetAlphaCompare(GX_GEQUAL, 0x80, GX_AOP_AND, GX_LEQUAL, 0xff);
}

void LOD::UnkClass_80466348::setAlphaCompareGe1() {
    // Alpha test: src alpha >= 1 AND <= 0xff.
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 0xff);
}

void LOD::UnkClass_80466348::setBlendModeNone() {
    // Blend: disabled (opaque).
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
}

void LOD::UnkClass_80466348::setBlendModeBlend() {
    // Blend: standard alpha blend (src alpha over dst).
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

void LOD::UnkClass_80466348::setBlendModeAdd() {
    // Blend: additive (src * srcAlpha + dst).
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
}

void LOD::UnkClass_80466348::setBlendModeReplace() {
    // Blend: src colour replaces dst (src * srcColor).
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCCLR, GX_BL_ZERO, GX_LO_NOOP);
}

void LOD::UnkClass_80466348::setBlendModeSubtract() {
    // Blend: subtract (dst - src * srcAlpha).
    GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

void LOD::UnkClass_80466348::setTexGenMtx2x4Field(GXTexCoordID coord, const LodTexSel* sel) {
    // The texture coordinate of the same number.
    GXSetTexCoordGen2(coord, GX_TG_MTX2x4, (GXTexGenSrc)(coord + GX_TG_TEX0), GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
}

void LOD::UnkClass_80466348::setTexGenMtx3x4Nrm(GXTexCoordID coord, const LodTexSel* sel) {
    // The normal, normalized, then through the first post-transform matrix.
    GXSetTexCoordGen2(coord, GX_TG_MTX3x4, GX_TG_NRM, GX_TEXMTX0, GX_TRUE, GX_PTTEXMTX0);
}

void LOD::UnkClass_80466348::setTexGenMtx3x4Pos(GXTexCoordID coord, const LodTexSel* sel) {
    // Projection of the position.
    GXSetTexCoordGen2(coord, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
}

// The texture coordinate through an animated matrix.
void LOD::UnkClass_80466348::loadTexMtxAndSetGen(GXTexCoordID coord, const LodTexSel* sel) {
    Mtx mtx;
    UnkClass_8046368C::dispatchLodPair(mtx, sel->mTexMtx);
    GXLoadTexMtxImm(mtx, GX_TEXMTX1, GX_MTX_2x4);
    GXSetTexCoordGen2(coord, GX_TG_MTX2x4, (GXTexGenSrc)(coord + GX_TG_TEX0), GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
}

void LOD::UnkClass_80466348::loadTexMtxImmPos(const Mtx mtx) { GXLoadTexMtxImm(mtx, 30, GX_MTX_3x4); }

void LOD::UnkClass_80466348::loadTexMtxConcat(const Mtx mtx) {
    Mtx texMtx;
    PSMTXConcat(sLodFixedTexMtx.m, mtx, texMtx);
    GXLoadTexMtxImm(texMtx, 30, GX_MTX_3x4);
}

// Ambient colour of a record: scaled by the light colour of the map or not, and
// darkened by the fade alpha or not. The composite ones also apply the alpha of
// the element.
void LOD::UnkClass_80466348::setAmbColorScaled1(GXColor* color) {
    s32 r = (s32)(sAmbientIntensityScale * ((f32)color->r * sAmbientScaleLut.r));
    s32 g = (s32)(sAmbientIntensityScale * ((f32)color->g * sAmbientScaleLut.g));
    s32 b = (s32)(sAmbientIntensityScale * ((f32)color->b * sAmbientScaleLut.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorDirect(GXColor* color) {
    GXColor out = { color->r, color->g, color->b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorScaled2(GXColor* color) {
    s32 r = (s32)(sAmbientIntensityScale * ((f32)color->r * sAmbientAltScaleLut.r));
    s32 g = (s32)(sAmbientIntensityScale * ((f32)color->g * sAmbientAltScaleLut.g));
    s32 b = (s32)(sAmbientIntensityScale * ((f32)color->b * sAmbientAltScaleLut.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorScaledAlpha1(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sAmbientAlpha;
    scale = scale * sAmbientIntensityScale;
    s32 r = (s32)(scale * ((f32)color->r * sAmbientScaleLut.r));
    s32 g = (s32)(scale * ((f32)color->g * sAmbientScaleLut.g));
    s32 b = (s32)(scale * ((f32)color->b * sAmbientScaleLut.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorAlphaSimple(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sAmbientAlpha;
    GXColor out = {
        (u8)(s32)((f32)color->r * scale),
        (u8)(s32)((f32)color->g * scale),
        (u8)(s32)((f32)color->b * scale),
        (u8)sAmbientAlpha,
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorScaledAlpha2(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sAmbientAlpha;
    scale = scale * sAmbientIntensityScale;
    s32 r = (s32)(scale * ((f32)color->r * sAmbientAltScaleLut.r));
    s32 g = (s32)(scale * ((f32)color->g * sAmbientAltScaleLut.g));
    s32 b = (s32)(scale * ((f32)color->b * sAmbientAltScaleLut.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorWithAlpha1(GXColor* color) {
    s32 r = (s32)((f32)color->r * sAmbientScaleLut.r * sAmbientIntensityScale);
    s32 g = (s32)((f32)color->g * sAmbientScaleLut.g * sAmbientIntensityScale);
    s32 b = (s32)((f32)color->b * sAmbientScaleLut.b * sAmbientIntensityScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = {
        (u8)r,
        (u8)g,
        (u8)b,
        (u8)(s32)((f32)sAmbientAlpha * sAmbientAlphaScale),
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorWithAlpha0(GXColor* color) {
    f32 conv = (f32)sAmbientAlpha;
    f32 scaled = conv * sAmbientAlphaScale;
    GXColor out = {
        color->r,
        color->g,
        color->b,
        (u8)(s32)scaled,
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorWithAlpha2(GXColor* color) {
    s32 r = (s32)((f32)color->r * sAmbientAltScaleLut.r * sAmbientIntensityScale);
    s32 g = (s32)((f32)color->g * sAmbientAltScaleLut.g * sAmbientIntensityScale);
    s32 b = (s32)((f32)color->b * sAmbientAltScaleLut.b * sAmbientIntensityScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = {
        (u8)r,
        (u8)g,
        (u8)b,
        (u8)(s32)((f32)sAmbientAlpha * sAmbientAlphaScale),
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorComposite1(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sAmbientAlpha;
    scale = scale * sAmbientIntensityScale;
    scale = sAmbientAlphaScale * scale;
    s32 r = (s32)(scale * ((f32)color->r * sAmbientScaleLut.r));
    s32 g = (s32)(scale * ((f32)color->g * sAmbientScaleLut.g));
    s32 b = (s32)(scale * ((f32)color->b * sAmbientScaleLut.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorComposite2(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sAmbientAlpha;
    scale = scale * sAmbientAlphaScale;
    GXColor out = {
        (u8)(s32)((f32)color->r * scale),
        (u8)(s32)((f32)color->g * scale),
        (u8)(s32)((f32)color->b * scale),
        (u8)sAmbientAlpha,
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorComposite3(GXColor* color) {
    f32 scale = 0.003921569f * (f32)sAmbientAlpha;
    scale = scale * sAmbientIntensityScale;
    scale = sAmbientAlphaScale * scale;
    s32 r = (s32)(scale * ((f32)color->r * sAmbientAltScaleLut.r));
    s32 g = (s32)(scale * ((f32)color->g * sAmbientAltScaleLut.g));
    s32 b = (s32)(scale * ((f32)color->b * sAmbientAltScaleLut.b));
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setTevSwapRedAlpha() {
    // Identity swap tables: every channel maps to red except alpha.
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
}

void LOD::UnkClass_80466348::setTevSwapIdentity() {
    // Identity swap tables: red->red, green->green, blue->blue, alpha->alpha.
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

void LOD::UnkClass_80466348::setCurrentMtxCached(s32 mtx) {
    // Cache the current-matrix value; only re-issue GXSetCurrentMtx when it changes.
    if (sCachedCurrentMtx != mtx) {
        sCachedCurrentMtx = mtx;
        GXSetCurrentMtx(mtx);
    }
}
