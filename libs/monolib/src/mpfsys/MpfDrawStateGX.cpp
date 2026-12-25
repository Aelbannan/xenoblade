#include "nw4r_g3d.mch"
// monolib/src/mpfsys/MpfDrawStateGX: second half of the MpfDrawState

#include "monolib/mpfsys/MpfDrawState.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/math/CMat34.hpp"
#include <harness_catalog.h>

#include <revolution/GX.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/vec.h>
#include <revolution/os/OSCache.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/g3d_state.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_restex.h>
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// Tables of the map descriptor; every offset is relative to the descriptor.
struct MpfsysTevItem {
    u16 id; // texture index
    u16 pad_02;
};
struct MpfsysTevEntry {
    s32 count;
    u32 ofs; // to `count` items
};

// name-guess: colour of the TEV constant that setKeyAlpha changes.
GXColor sMpfKeyColor = { 0xFF, 0xFF, 0xFF, 0xFF };

MpfFileHeader* sMpfDrawDataBase;
u8* sDispListPtrTableBase;
nw4r::g3d::ResFile* MpfMapResFile;
ml::CVec3* sBillboardCornerTable;
u16* sBillboardTexCoordTable;
s32 MpfTevSetupState;
s16 MpfBoundTextureIndex;
s16 MpfGfxMode;
s16 MpfFogIndex;
void* sLastBillDrawData;
u32* sMpfDispListBitMaskTable;
MpfsysTevEntry* MpfTevEntryTable;
u32 MpfTevZModeFlags;
MPFDrawSlot* MpfSlotChainHead;
u8* MpfDrawWalkConfig;
GXColor sMpfAmbientColor0; // first colour of getLayerColors (name-guess)
GXColor sMpfAmbientColor1; // second colour of getLayerColors (name-guess)
f32 sBillboardProbeScaleA;
f32 sBillboardProbeScaleB;

// Camera of the current draw, taken apart by setMpfCamera.
ml::CVec3 sMpfProbeRefVec3;     // position
ml::CVec3 sColiProbeCoefVec;    // unit view direction
ml::CMat34 sMpfCameraRotMatrix; // world matrix without the translation (name-guess)
ml::CMat34 sMpfViewMatrix;      // world to view (name-guess)

// name-guess
static inline void setMpfCamera(const ml::CMat34& world) {
    sMpfViewMatrix = world;
    sMpfViewMatrix.invert(&sMpfViewMatrix);
    sMpfCameraRotMatrix = world;
    sMpfCameraRotMatrix.m[0][3] = 0.0f;
    sMpfCameraRotMatrix.m[1][3] = 0.0f;
    sMpfCameraRotMatrix.m[2][3] = 0.0f;
    sMpfProbeRefVec3.x = world.m[0][3];
    sMpfProbeRefVec3.y = world.m[1][3];
    sMpfProbeRefVec3.z = world.m[2][3];
    sColiProbeCoefVec.set(0.0f, 0.0f, -1.0f);
    sMpfCameraRotMatrix.mul(sColiProbeCoefVec, sColiProbeCoefVec);
    sColiProbeCoefVec.normalizeSub();
}

// Opaque white TEV K-color shared by drawMapLayer and loadTevKColor.
static const GXColor sMpfWhiteColor = {0xFF, 0xFF, 0xFF, 0xFF};

// Uploads the texture for display-list entry `texIndex` to texMap `texMap`.
// CI-format textures get their palette loaded as a TLUT first; mipmapped
// textures receive LOD parameters derived from `lodBias`.

void mpfsys::MpfDrawState::setupMapTexture(int texIndex, int texMap, f32 lodBias) {
    // Resolve the active map's texture dictionary entry.
    nw4r::g3d::ResTex tex = MpfMapResFile->GetResTex(texIndex);

    GXTexObj texObj;
    f32 minLod;
    f32 maxLod;
    u8 mipmap;
    if (tex.IsCIFmt()) {
        void* imgData;
        GXCITexFmt ciFmt;

        u16 width;
        u16 height;
        // The palette shares the texture's name.
        nw4r::g3d::ResPltt pltt = tex.GetParent().GetResPltt(tex.GetName());
        tex.GetTexObjCIParam(&imgData, &width, &height, &ciFmt, &minLod, &maxLod, &mipmap);

        u32 tlutName = 0;
        if (ciFmt == GX_TF_C14X2) {
            tlutName = 0x10;
        }

        GXTlutObj tlutObj;
        GXInitTlutObj(&tlutObj, pltt.GetPlttData(), pltt.GetFmt(), pltt.GetNumEntries());
        GXLoadTlut(&tlutObj, tlutName);
        GXInitTexObjCI(&texObj, imgData, width, height, (GXTexFmt)ciFmt,
                       GX_REPEAT, GX_REPEAT, (GXBool)mipmap,
                       tlutName);
    } else {
        void* imgData;
        u16 width;
        u16 height;
        GXTexFmt fmt;
        tex.GetTexObjParam(&imgData, &width, &height, &fmt, &minLod, &maxLod, &mipmap);
        GXInitTexObj(&texObj, imgData, width, height, fmt, GX_REPEAT, GX_REPEAT, (GXBool)mipmap);
    }

    if (mipmap != 0) {
        GXInitTexObjLOD(&texObj, GX_LIN_MIP_LIN, GX_LINEAR, minLod, maxLod,
                        lodBias, GX_FALSE, GX_FALSE, GX_ANISO_1);
    } else {
        f32 lod = 0.0f;
        GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, lod, lod, lod, GX_FALSE, GX_FALSE, GX_ANISO_1);
    }
    GXLoadTexObj(&texObj, (GXTexMapID)texMap);
}

void mpfsys::MpfDrawState::bindTexture(int texIndex, f32 texScale) {
    if (MpfBoundTextureIndex == texIndex) {
        return;
    }
    if (texIndex == -1) {
        return;
    }
    MpfBoundTextureIndex = texIndex;
    mpfsys::MpfDrawState::setupMapTexture(texIndex, 0, texScale);
}

// Binds the textures of list `index` to the texture maps, starting at map 0.
void mpfsys::MpfDrawState::setupLayerDraw(s32 index, f32 scale) {
    MpfsysTevItem* items = sMpfDrawDataBase->getData<MpfsysTevItem>(MpfTevEntryTable[index].ofs);
    MpfBoundTextureIndex = -1;
    s32 count = MpfTevEntryTable[index].count;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (MpfGfxMode != 6) {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        GXSetArray(GX_VA_TEX0, sDispListPtrTableBase, 0x8);
        MpfGfxMode = 6;
        if (MpfTevZModeFlags & MPF_STATE_ONE_COLOR) {
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
            MpfTevZModeFlags &= ~MPF_STATE_ONE_COLOR;
        }
    }
    for (s32 i = 0; i < count; i++) {
        mpfsys::MpfDrawState::setupMapTexture(items[i].id, i, scale);
    }
}

// Camera setup and full GX state for one map layer pass: publishes the
// descriptor's tables, configures the fixed TEV/vertex/light pipeline and
// refreshes the scene fog.
void mpfsys::MpfDrawState::drawMapLayer(
    MpfFileHeader* desc, nw4r::g3d::ResFile* texBase, const ml::CMat34& camera, MPFDrawSlot* slotChain,
    u8* drawCfg, u32 swapMode, f32 fovScale) {
    MpfMapResFile = texBase;
    setMpfCamera(camera);

    GXSetCurrentMtx(GX_PNMTX0);
    GXLoadPosMtxImm(sMpfViewMatrix.mtx, GX_PNMTX0);

    sMpfDrawDataBase = desc;
    sDispListPtrTableBase = desc->getData<u8>(*desc->getData<u32>(desc->ofsTexCoords));
    MpfsysVtxTables* tables = desc->getData<MpfsysVtxTables>(desc->ofsVtxTables);
    sBillboardCornerTable = desc->getData<ml::CVec3>(tables->ofsCorners);
    sBillboardTexCoordTable = desc->getData<u16>(tables->ofsColors);
    MpfTevEntryTable = desc->getData<MpfsysTevEntry>(desc->ofsTexLists);
    sBillboardProbeScaleA = 1.0f / ml::CVec3::dot(sColiProbeCoefVec, sColiProbeCoefVec);
    f32 halfFov = fovScale * ml::deg2rad;
    halfFov = 0.5f * halfFov;
    sBillboardProbeScaleB = 2.0f * nw4r::math::TanRad(halfFov);

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB565, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGB, GX_RGBA6, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGB, GX_RGB565, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetAlphaCompare(GX_GEQUAL, 0x80, GX_AOP_AND, GX_LEQUAL, 0xff);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetNumTexGens(1);
    GXSetNumIndStages(0);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);

    // Light 0 takes the shared key colour and refresh channel colours.
    GXColor keyColor = {0, 0, 0, 0xFF};
    GXLightObj lightObj;
    GXInitLightColor(&lightObj, keyColor);
    GXLoadLightObjImm(&lightObj, GX_LIGHT0);

    sMpfsysDrawState->getLayerColors(&sMpfAmbientColor0, &sMpfAmbientColor1);

    GXColor ambColor = sMpfAmbientColor0;
    GXSetChanAmbColor(GX_COLOR0, ambColor);
    GXSetChanMatColor(GX_COLOR0, keyColor);

    // Invalidate cached render-state and publish per-view parameters.
    MpfBoundTextureIndex = -1;
    MpfTevSetupState = 1;
    MpfGfxMode = 0;
    MpfTevZModeFlags = 0;
    sLastBillDrawData = nullptr;
    MpfDrawWalkConfig = drawCfg;
    MpfSlotChainHead = slotChain;

    GXColor kColor = sMpfWhiteColor;
    GXSetTevKColor(GX_KCOLOR0, kColor);

    GXSetArray(GX_VA_TEX0, sDispListPtrTableBase, 8);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_K1_A);

    if (swapMode != 0) {
        // Red in every channel.
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    } else {
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    }

    // Refresh the scene env-light controller, then reload fog state 0x40.
    CScn::getCurrentScene()->mLgtCtrl->useOutdoorFog();
    MpfFogIndex = 0;
    nw4r::g3d::G3DState::LoadFog(0x40);
}

// Publishes the camera and the descriptor's tables for the display-list pass.
void mpfsys::MpfDrawState::pushLayerDraw(
    MpfFileHeader* desc, const ml::CMat34& camera, MPFDrawSlot* slotChain, u8* drawCfg, f32 fovScale) {
    MpfTevZModeFlags = 0;
    MpfDrawWalkConfig = drawCfg;
    MpfSlotChainHead = slotChain;
    setMpfCamera(camera);

    f32 lenSq = ml::CVec3::dot(sColiProbeCoefVec, sColiProbeCoefVec);
    f32 halfFov = 0.5f * (fovScale * ml::deg2rad);
    sBillboardProbeScaleA = 1.0f / lenSq;
    sBillboardProbeScaleB = 2.0f * nw4r::math::TanRad(halfFov);

    sMpfDrawDataBase = desc;
    MpfsysVtxTables* tables = desc->getData<MpfsysVtxTables>(desc->ofsVtxTables);
    sBillboardCornerTable = desc->getData<ml::CVec3>(tables->ofsCorners);
    sBillboardTexCoordTable = desc->getData<u16>(tables->ofsColors);
    sMpfDispListBitMaskTable = sMpfsysDrawState->mFlags;
}

// Quads with their own colours, positions and colours direct.
void mpfsys::MpfDrawState::setupGfxMode0() {
    if (MpfGfxMode == 0) {
        return;
    }
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetArray(GX_VA_TEX0, sDispListPtrTableBase, 0x8);
    MpfGfxMode = 0;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (MpfTevZModeFlags & MPF_STATE_ONE_COLOR) {
        GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
        MpfTevZModeFlags &= ~MPF_STATE_ONE_COLOR;
    }
}

// Models in one colour.
void mpfsys::MpfDrawState::setupGfxMode1() {
    if (MpfGfxMode == 1) {
        return;
    }
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    MpfGfxMode = 1;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (!(MpfTevZModeFlags & MPF_STATE_ONE_COLOR)) {
        GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
        MpfTevZModeFlags |= MPF_STATE_ONE_COLOR;
    }
}

// Models with vertex colours, tinted.
void mpfsys::MpfDrawState::setupGfxMode2() {
    if (MpfGfxMode == 2) {
        return;
    }
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG1);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_C0, GX_CC_C1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    MpfGfxMode = 2;
    if (MpfTevSetupState != 2) {
        GXSetNumTevStages(2);
        MpfTevSetupState = 2;
    }
    if (MpfTevZModeFlags & MPF_STATE_ONE_COLOR) {
        GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
        MpfTevZModeFlags &= ~MPF_STATE_ONE_COLOR;
    }
}

// As mode 1, with a matrix for every vertex.
void mpfsys::MpfDrawState::setupGfxMode3() {
    if (MpfGfxMode == 3) {
        return;
    }
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    MpfGfxMode = 3;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (!(MpfTevZModeFlags & MPF_STATE_ONE_COLOR)) {
        GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
        MpfTevZModeFlags |= MPF_STATE_ONE_COLOR;
    }
}

// As mode 2, with a matrix for every vertex.
void mpfsys::MpfDrawState::setupGfxMode4() {
    if (MpfGfxMode == 4) {
        return;
    }
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG1);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_C0, GX_CC_C1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    MpfGfxMode = 4;
    if (MpfTevSetupState != 2) {
        GXSetNumTevStages(2);
        MpfTevSetupState = 2;
    }
    if (MpfTevZModeFlags & MPF_STATE_ONE_COLOR) {
        GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
        MpfTevZModeFlags &= ~MPF_STATE_ONE_COLOR;
    }
}

// Indexed positions, colours and texture coordinates.
void mpfsys::MpfDrawState::setupGfxMode5() {
    if (MpfGfxMode == 5) {
        return;
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetArray(GX_VA_TEX0, sDispListPtrTableBase, 0x8);
    MpfGfxMode = 5;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (MpfTevZModeFlags & MPF_STATE_ONE_COLOR) {
        GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
        MpfTevZModeFlags &= ~MPF_STATE_ONE_COLOR;
    }
}

// Translucent drawing.
void mpfsys::MpfDrawState::enableAlphaBlend() {
    if (!(MpfTevZModeFlags & MPF_STATE_BLEND)) {
        GXSetAlphaCompare(GX_GEQUAL, 0x1, GX_AOP_AND, GX_LEQUAL, 0xff);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        MpfTevZModeFlags |= MPF_STATE_BLEND;
    }
}

// Opaque drawing with an alpha test.
void mpfsys::MpfDrawState::disableAlphaBlend() {
    if (MpfTevZModeFlags & MPF_STATE_BLEND) {
        GXSetAlphaCompare(GX_GEQUAL, 0x80, GX_AOP_AND, GX_LEQUAL, 0xff);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
        MpfTevZModeFlags &= ~MPF_STATE_BLEND;
    }
}

// Place of a billboard in the wind cycle (name-guess).
static inline u32 getCycleSlot(u32 slot) {
    return slot & MpfBillboardIndexMask;
}

// Matrix of the model at corner `idx` (position matrix 3). With `layerIdx` the matrices of the swinging
// chain follow in 6 and 9.
void mpfsys::MpfDrawState::loadLayerMatrix(int idx, s32 layerIdx,
                                                   f32 scale, u8 layerSel) {
    const ml::CVec3& corner = sBillboardCornerTable[idx];
    ml::CMat34 model;
    if (scale) {
        // The scale grows with the billboard's place in the wind cycle.
        f32 step = MpfBillboardInvCount;
        f32 phase = getCycleSlot(idx + layerIdx);
        scale *= phase * step;
        f32 size = 1.0f + scale;
        model.setScale(size, size, size);
        model.replaceTranslation(corner);
    } else {
        model.setTranslation(corner.x, corner.y, corner.z);
    }

    ml::CMat34 out;
    ml::CMat34::mul(out, model, sMpfViewMatrix);
    GXLoadPosMtxImm(out.mtx, GX_PNMTX1);
    if (layerIdx != 0) {
        MpfsysLayerRec* rec = &sMpfsysDrawState->getLayerRecord(layerSel)[getCycleSlot(idx + layerIdx)];
        ml::CMat34::mul(out, rec->mMtxB, model);
        ml::CMat34::mul(out, out, sMpfViewMatrix);
        GXLoadPosMtxImm(out.mtx, GX_PNMTX2);
        ml::CMat34::mul(out, rec->mMtxA, model);
        ml::CMat34::mul(out, out, sMpfViewMatrix);
        GXLoadPosMtxImm(out.mtx, GX_PNMTX3);
    }
}

// Back to full alpha after setKeyAlpha.
void mpfsys::MpfDrawState::loadTevKColor() {
    GXColor color = sMpfWhiteColor;
    GXSetTevKColor(GX_KCOLOR0, color);
}

// Tints models without vertex colours with colour `index` of the map.
void mpfsys::MpfDrawState::applyMatColor(int index) {
    u16 rgb565 = sBillboardTexCoordTable[index];
    GXColor color = {0, 0, 0, 0xFF};
    color.r = ((rgb565 >> 11) & 0x1F) << 3;
    color.g = ((rgb565 >> 5) & 0x3F) << 2;
    color.b = (rgb565 & 0x1F) << 3;
    GXSetChanMatColor(GX_COLOR0, color);
}

// Tints models with vertex colours.
void mpfsys::MpfDrawState::applyTevColor(int index) {
    u16 rgb565 = sBillboardTexCoordTable[index];
    GXColor color = {0, 0, 0, 0xFF};
    color.r = ((rgb565 >> 11) & 0x1F) << 3;
    color.g = ((rgb565 >> 5) & 0x3F) << 2;
    color.b = (rgb565 & 0x1F) << 3;
    GXSetTevColor(GX_TEVREG0, color);
}

// Alpha of everything drawn next, 0 to 1.
void mpfsys::MpfDrawState::setKeyAlpha(f32 value) {
    sMpfKeyColor.a = (u8)(s32)(255.0f * value);
    GXColor color = sMpfKeyColor;
    GXSetTevKColor(GX_KCOLOR0, color);
}

void mpfsys::MpfDrawState::setFogIndex(u8 fogIdx) {
    if ((s32)MpfFogIndex == (s32)fogIdx) {
        return;
    }
    MpfFogIndex = (s16)fogIdx;
    if (fogIdx != 0) {
        nw4r::g3d::G3DState::LoadFog((s32)fogIdx - 1);
    } else {
        nw4r::g3d::G3DState::LoadFog(0x40);
    }
}

void mpfsys::MpfDrawState::resetAmbient(void) {
    u32 flags = MpfTevZModeFlags;
    if (flags & MPF_STATE_SECOND_AMBIENT) {
        MpfTevZModeFlags = flags & ~MPF_STATE_SECOND_AMBIENT;
        GXColor color = sMpfAmbientColor0;
        GXSetChanAmbColor(GX_COLOR0, color);
    }
}

// Second ambient colour, for materials with flag 8.
void mpfsys::MpfDrawState::applyAmbient(void) {
    if (!(MpfTevZModeFlags & MPF_STATE_SECOND_AMBIENT)) {
        GXColor color = sMpfAmbientColor1;
        GXSetChanAmbColor(GX_COLOR0, color);
        MpfTevZModeFlags |= MPF_STATE_SECOND_AMBIENT;
    }
}

void mpfsys::MpfDrawState::resetTevSwap() {
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

// Writes depth.
void mpfsys::MpfDrawState::disableZMode() {
    if (!(MpfTevZModeFlags & MPF_STATE_Z_READ_ONLY)) {
        return;
    }
    MpfTevZModeFlags &= ~MPF_STATE_Z_READ_ONLY;
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

// Tests depth without writing it.
void mpfsys::MpfDrawState::enableZMode() {
    if (MpfTevZModeFlags & MPF_STATE_Z_READ_ONLY) {
        return;
    }
    MpfTevZModeFlags |= MPF_STATE_Z_READ_ONLY;
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
}
