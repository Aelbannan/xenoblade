#include "nw4r_g3d.mch"
// monolib/src/mpfsys/code_804774D0: second half of the UnkClass_80471EC8
// methods (map texture/layer draw + GX state helpers). Its own TU in retail: the
// .sdata2 pool restarts at 0x8066A7A0 (0.0/0.5/2.0/255 pooled again).

#include "monolib/mpfsys/UnkClass_80471EC8.hpp"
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

// Ambient-color / key-color globals used by func_80474E24/E68/74DAC. The
// effective compiled header (libs/monolib/include/...) does not declare
// these, so they are declared here like the other lbl_* externs in this file.
// Tables of the map descriptor; every offset is relative to the descriptor.
struct MpfsysTevItem {
    u16 id; // texture index
    u16 field_0x2;
};
struct MpfsysTevEntry {
    s32 count;
    u32 ofs; // to `count` items
};

extern GXColor sMpfAmbientColor0;
extern GXColor sMpfAmbientColor1;
extern GXColor sMpfKeyColor;
extern MpfsysTevEntry* MpfTevEntryTable;


extern u32 sLastBillDrawData;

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

// Opaque white TEV K-color shared by drawMapLayer and loadTevKColor
// ([.sdata2] 0x8066A7A0, this TU's first .sdata2 object).
static const GXColor sMpfWhiteColor = {0xFF, 0xFF, 0xFF, 0xFF};

// Uploads the texture for display-list entry `texIndex` to texMap `texMap`.
// CI-format textures get their palette loaded as a TLUT first; mipmapped
// textures receive LOD parameters derived from `lodBias`.

void mpfsys::UnkClass_80471EC8::setupMapTexture(int texIndex, int texMap, f32 lodBias) {
    // Resolve the active map's texture dictionary entry.
    nw4r::g3d::ResTex tex =
        MpfMapResFile->GetResTex(texIndex);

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
        tex.GetTexObjCIParam(&imgData, &width, &height, &ciFmt, &minLod,
                             &maxLod, &mipmap);

        // C14X2 entries use the 0x10-entry TLUT slot.
        u32 tlutName = 0;
        if (ciFmt == (GXCITexFmt)0xA) {
            tlutName = 0x10;
        }

        GXTlutObj tlutObj;
        GXInitTlutObj(&tlutObj, pltt.GetPlttData(), pltt.GetFmt(), pltt.GetNumEntries());
        GXLoadTlut(&tlutObj, tlutName);
        GXInitTexObjCI(&texObj, imgData, width, height, (GXTexFmt)ciFmt,
                       (GXTexWrapMode)1, (GXTexWrapMode)1, (GXBool)mipmap,
                       tlutName);
    } else {
        void* imgData;
        u16 width;
        u16 height;
        GXTexFmt fmt;
        tex.GetTexObjParam(&imgData, &width, &height, &fmt, &minLod, &maxLod,
                           &mipmap);
        GXInitTexObj(&texObj, imgData, width, height, fmt, (GXTexWrapMode)1,
                     (GXTexWrapMode)1, (GXBool)mipmap);
    }

    if (mipmap != 0) {
        GXInitTexObjLOD(&texObj, (GXTexFilter)5, (GXTexFilter)1, minLod, maxLod,
                        lodBias, GX_FALSE, GX_FALSE, (GXAnisotropy)0);
    } else {
        f32 lod = 0.0f;
        GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, lod, lod, lod, GX_FALSE,
                        GX_FALSE, (GXAnisotropy)0);
    }
    GXLoadTexObj(&texObj, (GXTexMapID)texMap);
}

// Static member definition (declared in UnkClass_80471EC8.hpp).
void mpfsys::UnkClass_80471EC8::bindTexture(int texIndex, f32 texScale) {
    if (MpfBoundTextureIndex == texIndex) {
        return;
    }
    if (texIndex == -1) {
        return;
    }
    MpfBoundTextureIndex = texIndex;
    mpfsys::UnkClass_80471EC8::setupMapTexture(texIndex, 0, texScale);
}
// End bindTexture.

void mpfsys::UnkClass_80471EC8::setupLayerDraw(s32 index, f32 scale) {
    // Per-layer textured-draw setup: invalidate the cached texture index,
    // lazily install the fullscreen TEV/vertex-desc state for mode 6, then
    // feed every item of display-list entry `index` to setupMapTexture with
    // the given scale.
    MpfsysTevItem* items = (MpfsysTevItem*)(sMpfDrawDataBase + MpfTevEntryTable[index].ofs);
    MpfBoundTextureIndex = -1;
    s32 count = MpfTevEntryTable[index].count;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (MpfGfxMode != 6) {
        GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
        GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
        GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
        GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
        GXClearVtxDesc();
        GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x1);
        GXSetVtxDesc((GXAttr)0xB, (GXAttrType)0x1);
        GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
        GXSetArray((GXAttr)0xD, sDispListPtrTableBase, 0x8);
        MpfGfxMode = 6;
        if (MpfTevZModeFlags & 0x10) {
            GXSetChanCtrl((GXChannelID)0, (GXBool)1, (GXColorSrc)0, (GXColorSrc)1, (GXLightID)1, (GXDiffuseFn)0, (GXAttnFn)2);
            MpfTevZModeFlags &= ~0x10;
        }
    }
    for (s32 i = 0; i < count; i++) {
        mpfsys::UnkClass_80471EC8::setupMapTexture(items[i].id, i, scale);
    }
}

// Camera setup and full GX state for one map layer pass: publishes the
// descriptor's tables, configures the fixed TEV/vertex/light pipeline and
// refreshes the scene fog.
void mpfsys::UnkClass_80471EC8::drawMapLayer(
    UnkDesc8047BB54* desc, nw4r::g3d::ResFile* texBase, const ml::CMat34& camera, UnkSceneDataObj* slotChain,
    u8* drawCfg, u32 swapMode, f32 fovScale) {
    MpfMapResFile = texBase;
    setMpfCamera(camera);

    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(sMpfViewMatrix.mtx, 0);

    sMpfDrawDataBase = (u8*)desc;
    sDispListPtrTableBase = (u8*)desc + *(u32*)((u8*)desc + desc->field_0x1C);
    MpfsysVtxTables* tables = (MpfsysVtxTables*)((u8*)desc + desc->field_0x24);
    sBillboardCornerTable = (ml::CVec3*)((u8*)desc + tables->ofsCorners);
    sBillboardTexCoordTable = (u16*)((u8*)desc + tables->ofsColors);
    MpfTevEntryTable = (MpfsysTevEntry*)((u8*)desc + desc->field_0x2C);
    sBillboardProbeScaleA = 1.0f / ml::CVec3::dot(sColiProbeCoefVec, sColiProbeCoefVec);
    f32 halfFov = fovScale * ml::deg2rad;
    halfFov = 0.5f * halfFov;
    sBillboardProbeScaleB = 2.0f * nw4r::math::TanRad(halfFov);

    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x1);
    GXSetVtxDesc((GXAttr)0xB, (GXAttrType)0x1);
    GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
    GXSetVtxAttrFmt((GXVtxFmt)0, (GXAttr)0x9, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)0, (GXAttr)0xB, (GXCompCnt)0x0, (GXCompType)0x0, 0);
    GXSetVtxAttrFmt((GXVtxFmt)0, (GXAttr)0xD, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)1, (GXAttr)0x9, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)1, (GXAttr)0xB, (GXCompCnt)0x0, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)1, (GXAttr)0xD, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)2, (GXAttr)0x9, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)2, (GXAttr)0xB, (GXCompCnt)0x0, (GXCompType)0x0, 0);
    GXSetVtxAttrFmt((GXVtxFmt)2, (GXAttr)0xD, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)3, (GXAttr)0x9, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)3, (GXAttr)0xD, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)4, (GXAttr)0x9, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetVtxAttrFmt((GXVtxFmt)4, (GXAttr)0xB, (GXCompCnt)0x0, (GXCompType)0x1, 0);
    GXSetVtxAttrFmt((GXVtxFmt)4, (GXAttr)0xD, (GXCompCnt)0x1, (GXCompType)0x4, 0);
    GXSetAlphaCompare((GXCompare)0x6, 0x80, GX_AOP_AND, (GXCompare)0x3, 0xff);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetNumTexGens(1);
    GXSetNumIndStages(0);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c, GX_FALSE,
                      0x7d);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, (GXTevColorArg)0xF, (GXTevColorArg)0xA,
                    (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp(GX_TEVSTAGE0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2,
                    GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6,
                    (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp(GX_TEVSTAGE0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0,
                    GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, (GXLightID)1,
                  GX_DF_NONE, GX_AF_NONE);

    // Light 0 takes the shared key colour and refresh channel colours.
    GXColor keyColor = {0, 0, 0, 0xFF};
    GXLightObj lightObj;
    GXInitLightColor(&lightObj, keyColor);
    GXLoadLightObjImm(&lightObj, GX_LIGHT0);

    sMpfsysDrawState->getLayerColors(
        &sMpfAmbientColor0, &sMpfAmbientColor1);

    GXColor ambColor = sMpfAmbientColor0;
    GXSetChanAmbColor(GX_COLOR0, ambColor);
    GXSetChanMatColor(GX_COLOR0, keyColor);

    // Invalidate cached render-state and publish per-view parameters.
    MpfBoundTextureIndex = -1;
    MpfTevSetupState = 1;
    MpfGfxMode = 0;
    MpfTevZModeFlags = 0;
    sLastBillDrawData = 0;
    MpfDrawWalkConfig = drawCfg;
    MpfSlotChainHead = (MPFDrawSlot*)slotChain;

    GXColor kColor = sMpfWhiteColor;
    GXSetTevKColor(GX_KCOLOR0, kColor);

    GXSetArray((GXAttr)0xD, sDispListPtrTableBase, 8);
    GXSetTevKColorSel(GX_TEVSTAGE0, (GXTevKColorSel)0xC);
    GXSetTevKColorSel(GX_TEVSTAGE1, (GXTevKColorSel)0xD);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, (GXTevKAlphaSel)0x1C);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, (GXTevKAlphaSel)0x1D);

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
    Scn_GetCurrentScene()->mLgtCtrl->scnLgtEnterMode20();
    MpfFogIndex = 0;
    nw4r::g3d::G3DState::LoadFog(0x40);
}


// Publishes the camera and the descriptor's tables for the display-list pass.
void mpfsys::UnkClass_80471EC8::pushLayerDraw(
    UnkDesc8047BB54* desc, const ml::CMat34& camera, UnkSceneDataObj* slotChain, u8* drawCfg, f32 fovScale) {
    MpfTevZModeFlags = 0;
    MpfDrawWalkConfig = drawCfg;
    MpfSlotChainHead = (MPFDrawSlot*)slotChain;
    setMpfCamera(camera);

    f32 lenSq = ml::CVec3::dot(sColiProbeCoefVec, sColiProbeCoefVec);
    f32 halfFov = 0.5f * (fovScale * ml::deg2rad);
    sBillboardProbeScaleA = 1.0f / lenSq;
    sBillboardProbeScaleB = 2.0f * nw4r::math::TanRad(halfFov);

    sMpfDrawDataBase = (u8*)desc;
    MpfsysVtxTables* tables = (MpfsysVtxTables*)((u8*)desc + desc->field_0x24);
    sBillboardCornerTable = (ml::CVec3*)((u8*)desc + tables->ofsCorners);
    sBillboardTexCoordTable = (u16*)((u8*)desc + tables->ofsColors);
    sMpfDispListBitMaskTable = sMpfsysDrawState->mFlags;
}

void mpfsys::UnkClass_80471EC8::setupGfxMode0() {
    if (MpfGfxMode == 0) {
        return;
    }
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)0);
    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x1);
    GXSetVtxDesc((GXAttr)0xB, (GXAttrType)0x1);
    GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
    GXSetArray((GXAttr)0xD, sDispListPtrTableBase, 0x8);
    MpfGfxMode = 0;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (MpfTevZModeFlags & 0x10) {
        GXSetChanCtrl((GXChannelID)0, (GXBool)1, (GXColorSrc)0, (GXColorSrc)1, (GXLightID)1, (GXDiffuseFn)0, (GXAttnFn)2);
        MpfTevZModeFlags &= ~0x10;
    }
}

void mpfsys::UnkClass_80471EC8::setupGfxMode1() {
    // Fullscreen TEV stage-0 / vertex-desc setup (idempotent per state 1).
    if (MpfGfxMode == 1) {
        return;
    }
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)0);
    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
    MpfGfxMode = 1;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (!(MpfTevZModeFlags & 0x10)) {
        GXSetChanCtrl((GXChannelID)0, (GXBool)1, (GXColorSrc)0, (GXColorSrc)0, (GXLightID)1, (GXDiffuseFn)0, (GXAttnFn)2);
        MpfTevZModeFlags |= 0x10;
    }
}

void mpfsys::UnkClass_80471EC8::setupGfxMode2() {
    // Fullscreen TEV two-stage setup (idempotent per state 2).
    if (MpfGfxMode == 2) {
        return;
    }
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)2);
    GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)2);
    GXSetTevColorIn((GXTevStageID)1, (GXTevColorArg)0xF, (GXTevColorArg)0x2, (GXTevColorArg)0x4, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)1, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevAlphaIn((GXTevStageID)1, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x2);
    GXSetTevAlphaOp((GXTevStageID)1, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)0);
    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xB, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
    MpfGfxMode = 2;
    if (MpfTevSetupState != 2) {
        GXSetNumTevStages(2);
        MpfTevSetupState = 2;
    }
    if (MpfTevZModeFlags & 0x10) {
        GXSetChanCtrl((GXChannelID)0, (GXBool)1, (GXColorSrc)0, (GXColorSrc)1, (GXLightID)1, (GXDiffuseFn)0, (GXAttnFn)2);
        MpfTevZModeFlags &= ~0x10;
    }
}

void mpfsys::UnkClass_80471EC8::setupGfxMode3() {
    // Fullscreen TEV stage-0 / vertex-desc setup (idempotent per state 3).
    if (MpfGfxMode == 3) {
        return;
    }
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)0);
    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)0x0, (GXAttrType)0x1);
    GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
    MpfGfxMode = 3;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (!(MpfTevZModeFlags & 0x10)) {
        GXSetChanCtrl((GXChannelID)0, (GXBool)1, (GXColorSrc)0, (GXColorSrc)0, (GXLightID)1, (GXDiffuseFn)0, (GXAttnFn)2);
        MpfTevZModeFlags |= 0x10;
    }
}

void mpfsys::UnkClass_80471EC8::setupGfxMode4() {
    // Fullscreen TEV two-stage setup with a texture order on stage 1
    // (idempotent per state 4).
    if (MpfGfxMode == 4) {
        return;
    }
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)2);
    GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)2);
    GXSetTevOrder((GXTevStageID)1, (GXTexCoordID)0xFF, (GXTexMapID)0xFF, (GXChannelID)4);
    GXSetTevColorIn((GXTevStageID)1, (GXTevColorArg)0xF, (GXTevColorArg)0x2, (GXTevColorArg)0x4, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)1, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevAlphaIn((GXTevStageID)1, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x2);
    GXSetTevAlphaOp((GXTevStageID)1, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)0);
    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)0x0, (GXAttrType)0x1);
    GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xB, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
    MpfGfxMode = 4;
    if (MpfTevSetupState != 2) {
        GXSetNumTevStages(2);
        MpfTevSetupState = 2;
    }
    if (MpfTevZModeFlags & 0x10) {
        GXSetChanCtrl((GXChannelID)0, (GXBool)1, (GXColorSrc)0, (GXColorSrc)1, (GXLightID)1, (GXDiffuseFn)0, (GXAttnFn)2);
        MpfTevZModeFlags &= ~0x10;
    }
}

void mpfsys::UnkClass_80471EC8::setupGfxMode5() {
    // Fullscreen TEV stage-0 / vertex-desc setup (idempotent per state 5);
    // position attribute arrives as direct u16 pairs like the texcoord.
    if (MpfGfxMode == 5) {
        return;
    }
    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)0x9, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xB, (GXAttrType)0x2);
    GXSetVtxDesc((GXAttr)0xD, (GXAttrType)0x2);
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)0);
    GXSetArray((GXAttr)0xD, sDispListPtrTableBase, 0x8);
    MpfGfxMode = 5;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (MpfTevZModeFlags & 0x10) {
        GXSetChanCtrl((GXChannelID)0, (GXBool)1, (GXColorSrc)0, (GXColorSrc)1, (GXLightID)1, (GXDiffuseFn)0, (GXAttnFn)2);
        MpfTevZModeFlags &= ~0x10;
    }
}

void mpfsys::UnkClass_80471EC8::enableAlphaBlend() {
    // One-shot alpha/blend setup: when the 0x2 flag is clear, push the
    // transparent-overlay blend state and set the flag.
    if (!(MpfTevZModeFlags & 0x2)) {
        GXSetAlphaCompare(GX_GEQUAL, 0x1, GX_AOP_AND, GX_LEQUAL, 0xff);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        MpfTevZModeFlags |= 0x2;
    }
}

void mpfsys::UnkClass_80471EC8::disableAlphaBlend() {
    // One-shot alpha/blend teardown: when the 0x2 flag is set, push the
    // opaque blend state and clear the flag.
    if (MpfTevZModeFlags & 0x2) {
        GXSetAlphaCompare(GX_GEQUAL, 0x80, GX_AOP_AND, GX_LEQUAL, 0xff);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
        MpfTevZModeFlags &= ~0x2;
    }
}

// View-slot matrix upload. idx selects a slot in the shared view-entry table;
// builds a translation (+ optional scale) matrix from the slot's offset vector
// and uploads it as position matrix 3. When layerIdx is non-zero, the layer's
// animated matrices at +0x84 / +0x54 are concatenated with it and uploaded as
// position matrices 6 and 9.
// Place of a billboard in the wind cycle (name-guess).
static inline u32 getCycleSlot(u32 slot) {
    return slot & MpfBillboardIndexMask;
}

void mpfsys::UnkClass_80471EC8::loadLayerMatrix(int idx, s32 layerIdx,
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
    GXLoadPosMtxImm(out.mtx, 3);
    if (layerIdx != 0) {
        MpfsysLayerRec* rec = &sMpfsysDrawState->getLayerRecord(layerSel)[getCycleSlot(idx + layerIdx)];
        ml::CMat34::mul(out, rec->mMtxB, model);
        ml::CMat34::mul(out, out, sMpfViewMatrix);
        GXLoadPosMtxImm(out.mtx, 6);
        ml::CMat34::mul(out, rec->mMtxA, model);
        ml::CMat34::mul(out, out, sMpfViewMatrix);
        GXLoadPosMtxImm(out.mtx, 9);
    }
}

void mpfsys::UnkClass_80471EC8::loadTevKColor() {
    // Push the shared constant key color (RGBA latch) as TEV K-color 0.
    GXColor color = sMpfWhiteColor;
    GXSetTevKColor((GXTevKColorID)0, color);
}

void mpfsys::UnkClass_80471EC8::applyMatColor() {
    // Push the channel-material colour for the table entry selected by the
    // receiver value itself: r3 is consumed as an index, never dereferenced.
    u16 rgb565 = sBillboardTexCoordTable[(u32)this];
    GXColor color = {0, 0, 0, 0xFF};
    color.r = ((rgb565 >> 11) & 0x1F) << 3;
    color.g = ((rgb565 >> 5) & 0x3F) << 2;
    color.b = (rgb565 & 0x1F) << 3;
    GXSetChanMatColor(GX_COLOR0, color);
}

void mpfsys::UnkClass_80471EC8::applyTevColor() {
    // Same RGB565->GXColor expansion as func_80474CF4 (alpha byte from
    // an opaque-black initializer), pushed as TEV register colour 0.
    u16 rgb565 = sBillboardTexCoordTable[(u32)this];
    GXColor color = {0, 0, 0, 0xFF};
    color.r = ((rgb565 >> 11) & 0x1F) << 3;
    color.g = ((rgb565 >> 5) & 0x3F) << 2;
    color.b = (rgb565 & 0x1F) << 3;
    GXSetTevColor(GX_TEVREG0, color);
}

// TEV key-color alpha setter. Scales 255 by the argument,
// stores the converted byte as the alpha of the shared key color
// (sMpfKeyColor), then pushes that color as TEV K-color 0.
void mpfsys::UnkClass_80471EC8::setKeyAlpha(f32 value) {
    sMpfKeyColor.a = (u8)(s32)(255.0f * value);
    GXColor color = sMpfKeyColor;
    GXSetTevKColor(GX_KCOLOR0, color);
}

void mpfsys::UnkClass_80471EC8::setFogIndex(u8 fogIdx) {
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

void mpfsys::UnkClass_80471EC8::resetAmbient(void) {
    // One-shot ambient-color push: when the 0x20 "ambient set" flag is set,
    // clear it and push the shared ambient color (lbl_eu_80665878) for
    // channel 0.
    u32 flags = MpfTevZModeFlags;
    if (flags & 0x20) {
        MpfTevZModeFlags = flags & ~0x20;
        GXColor color = sMpfAmbientColor0;
        GXSetChanAmbColor(GX_COLOR0, color);
    }
}

void mpfsys::UnkClass_80471EC8::applyAmbient(void) {
    // One-shot ambient-color push: when the 0x20 flag is clear, push the
    // shared ambient color (sMpfAmbientColor1) for channel 0, then set the flag.
    if (!(MpfTevZModeFlags & 0x20)) {
        GXColor color = sMpfAmbientColor1;
        GXSetChanAmbColor(GX_COLOR0, color);
        MpfTevZModeFlags |= 0x20;
    }
}

void mpfsys::UnkClass_80471EC8::resetTevSwap() {
    // Install the default TEV swap-mode tables: identity (R,G,B,A) for all
    // four swap selectors.
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

void mpfsys::UnkClass_80471EC8::disableZMode() {
    // One-shot Z-mode disable: when the 0x40 "Z configured" flag is set,
    // clear it and push GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE).
    if (!(MpfTevZModeFlags & 0x40)) {
        return;
    }
    MpfTevZModeFlags &= ~0x40;
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

void mpfsys::UnkClass_80471EC8::enableZMode() {
    // One-shot Z-mode enable: when the 0x40 flag is clear, set it and push
    // GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE).
    if (MpfTevZModeFlags & 0x40) {
        return;
    }
    MpfTevZModeFlags |= 0x40;
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
}




// [.sdata] 0x80663858-0x8066385C
GXColor sMpfKeyColor = { 0xFF, 0xFF, 0xFF, 0xFF }; // name-guess: shared TEV key color whose alpha setKeyAlpha overwrites

// [.sbss] 0x80665838-0x80665888
mpfsys::UnkClass_80471EC8* sMpfsysDrawState;
u32 sMpfsysUnusedWord; // name-guess: retail reserves the word but nothing reads or writes it
u8* sMpfDrawDataBase;
u8* sDispListPtrTableBase;
nw4r::g3d::ResFile* MpfMapResFile;
ml::CVec3* sBillboardCornerTable;
u16* sBillboardTexCoordTable;
s32 MpfTevSetupState;
s16 MpfBoundTextureIndex;
s16 MpfGfxMode;
s16 MpfFogIndex;
u32 sLastBillDrawData;
u32* sMpfDispListBitMaskTable;
MpfsysTevEntry* MpfTevEntryTable;
u32 MpfTevZModeFlags;
MPFDrawSlot* MpfSlotChainHead;
u8* MpfDrawWalkConfig;
GXColor sMpfAmbientColor0; // name-guess: first GXColor output of getLayerColors, pushed by resetAmbient
GXColor sMpfAmbientColor1; // name-guess: second GXColor output of getLayerColors, pushed by applyAmbient
f32 sBillboardProbeScaleA;
f32 sBillboardProbeScaleB;

