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

// mpfsys render-state globals (SDA-relative linker symbols). Plain
// global-scope externs - MWCC does not mangle global-scope variable names,
// so they emit the exact retail lbl_eu_* symbols without extern "C".
extern u8* sDispListPtrTableBase;
extern s32 MpfTevSetupState;
extern s16 MpfBoundTextureIndex;
extern s16 MpfGfxMode;
extern s16 MpfFogIndex;
extern u32 MpfTevZModeFlags;
// Ambient-color / key-color globals used by func_80474E24/E68/74DAC. The
// effective compiled header (libs/monolib/include/...) does not declare
// these, so they are declared here like the other lbl_* externs in this file.
extern GXColor sMpfAmbientColor0;
extern GXColor sMpfAmbientColor1;
extern GXColor sMpfKeyColor;
extern u32 MpfTevEntryTable;
extern u16* sBillboardTexCoordTable;

// Embedded-subobject pointer cache (written by initMpfDrawBuffer in
// code_8047BB54.cpp); func_80471FCC registers `this` here.
extern void* sMpfsysDrawState;

// Per-view render state shared by the layer draw path. MpfMapResFile holds
// the active map ResFile handle table (indexed by texture slot),
// sBillboardCornerTable the per-view display-list offset table (12-byte entries),
// and sMpfProbeRefVec3 the scratch camera block used by pushLayerDraw.
extern void* sMpfDrawDataBase;
extern u32* sMpfDispListBitMaskTable;
extern u32 sLastBillDrawData;
extern f32 sBillboardProbeScaleA;
extern u32 sBillboardProbeScaleB;
// Active map ResFile handle (single 4-byte sbss object).
extern void* MpfMapResFile;
extern u8 sMpfProbeRefVec3[];
extern ml::CMat34 sMpfIdentityMatrix; // identity matrix (defined at the bottom of this TU)

// sdata2 constants used by the five functions below.
// Random-scale float constants (defined at the bottom of this TU).

// nw4r assertion strings for setupMapTexture.
extern const char sTexPaletteFileName[];
extern const char sNw4rTexLoaderFileName[];
extern const char sNw4rAssertTexLoaderMsg[];
extern const char sSymbolMarkPanicFunc[];
extern const char sMpfPlttFileName[];
extern const char sPlttPanicFuncName[];
extern const char sNw4rPanicFileStr[4];
extern const char sPanicRefStr[4];
extern char sMpfRefTag0[4];
extern char sMpfRefTag1[4];
extern char sMpfRefTag2[4];

// Retail-named imports. These resolve against retail symbols (Scn_HasCamItem is
// defined in scn/CScn.cpp, func_80477F80 in MPFDrawDisplayList.cpp,
// pushLayerDraw is still retail at 0x80474064); extern "C" keeps the call-site
// relocs verbatim (MWCC would otherwise re-mangle the `__` names with the
// parameter encoding).
// Current-scene getter (scn TU) and its env-light controller push.
extern "C" CScn* Scn_GetCurrentScene();
// Layer-draw push: UnkClass_80471EC8::pushLayerDraw (defined below), called
// on the map descriptor with (frame+0x9C, a5, a6, f1) from submitDraw.






// Scratch camera block layout used by pushLayerDraw/drawMapLayer (at
// sMpfProbeRefVec3).
struct MpfsysMtxWords {
    union {
        Mtx m;
        u32 w[12];
    };
};
struct MpfsysCamBlock {
    ml::CVec3 trans;    // +0x00 translation extracted from the view matrix
    ml::CVec3 axis;     // +0x0C billboard axis (transformed in place)
    MpfsysMtxWords rot; // +0x18 rotation-only copy of the view matrix
    MpfsysMtxWords inv; // +0x48 inverted view matrix
};


// Opaque white TEV K-color shared by drawMapLayer and loadTevKColor
// ([.sdata2] 0x8066A7A0, this TU's first .sdata2 object).
static const GXColor sMpfWhiteColor = {0xFF, 0xFF, 0xFF, 0xFF};

// Uploads the texture for display-list entry `texIndex` to texMap `texMap`.
// CI-format textures get their palette loaded as a TLUT first; mipmapped
// textures receive LOD parameters derived from `lodBias`.

void mpfsys::UnkClass_80471EC8::setupMapTexture(int texIndex, int texMap, f32 lodBias) {
    // Resolve the active map's texture dictionary entry.
    nw4r::g3d::ResTex tex =
        ((nw4r::g3d::ResFile*)MpfMapResFile)->GetResTex(texIndex);
    if (tex.ptr() == NULL) {
        nw4r::db::Panic(sTexPaletteFileName, 0x26, sNw4rTexLoaderFileName, sNw4rPanicFileStr,
                        sMpfRefTag0);
    }

    GXTexObj texObj;
    f32 minLod;
    f32 maxLod;
    u8 mipmap;
    if (tex.ref().flag & nw4r::g3d::ResTexData::FLAG_CIFMT) {
        if (tex.ptr() == NULL) {
            nw4r::db::Panic(sTexPaletteFileName, 0x26, sNw4rTexLoaderFileName, sNw4rPanicFileStr,
                            sMpfRefTag0);
        }
        // Palette name: relative offset resolved against the tex data (null
        // when the offset is 0).
        const char* plttName = (tex.ref().name != 0)
                                   ? (const char*)tex.ptr() + tex.ref().name
                                   : NULL;

        void* imgData;
        GXCITexFmt ciFmt;

        u16 width;
        u16 height;
        nw4r::g3d::ResPltt pltt = tex.GetParent().GetResPltt(plttName);
        tex.GetTexObjCIParam(&imgData, &width, &height, &ciFmt, &minLod,
                             &maxLod, &mipmap);

        u16 numEntries;
        GXTlutFmt plttFmt;
        // C14X2 entries use the 0x10-entry TLUT slot.
        u32 tlutName = 0;
        if (ciFmt == (GXCITexFmt)0xA) {
            tlutName = 0x10;
        }

        // Palette entries / format / data offset, each access guarded by an
        // assertion on the resolved ResPltt.
        if (pltt.ptr() == NULL) {
            nw4r::db::Panic(sNw4rAssertTexLoaderMsg, 0x2A, sSymbolMarkPanicFunc, sPanicRefStr,
                            sMpfRefTag2);
        }
        numEntries = pltt.ref().numEntries;
        if (pltt.ptr() == NULL) {
            nw4r::db::Panic(sNw4rAssertTexLoaderMsg, 0x2A, sSymbolMarkPanicFunc, sPanicRefStr,
                            sMpfRefTag2);
        }
        plttFmt = pltt.ref().fmt;
        if (pltt.ptr() == NULL) {
            nw4r::db::Panic(sMpfPlttFileName, 0x2A, sPlttPanicFuncName, sPanicRefStr,
                            sMpfRefTag1);
        }
        u32 tblOfs = pltt.ref().toPlttData;
        const void* table = (tblOfs != 0)
                                ? (const char*)pltt.ptr() + tblOfs
                                : NULL;

        GXTlutObj tlutObj;
        GXInitTlutObj(&tlutObj, (void*)table, plttFmt, numEntries);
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

// Display-list entry table shape: { count, offset } pairs indexed by the
// caller; the offset is relative to the UnkClass_80471EC8 instance held in
// sMpfDrawDataBase, and each item is a 4-byte record whose low s16 is a
// texture index.
struct MpfsysTevItem {
    u16 id;
    u16 field_0x2;
};
struct MpfsysTevEntry {
    u32 count;
    u32 ofs;
};

void mpfsys::UnkClass_80471EC8::setupLayerDraw(s32 index, f32 scale) {
    // Per-layer textured-draw setup: invalidate the cached texture index,
    // lazily install the fullscreen TEV/vertex-desc state for mode 6, then
    // feed every item of display-list entry `index` to setupMapTexture with
    // the given scale.
    MpfBoundTextureIndex = -1;
    // The cached-index store above may alias the entry table, so the count
    // is re-read from the table rather than merged with the offset load.
    MpfsysTevItem* items =
        (MpfsysTevItem*)((u8*)sMpfDrawDataBase +
                         ((MpfsysTevEntry*)&MpfTevEntryTable)[index].ofs);
    u32 count = ((MpfsysTevEntry*)&MpfTevEntryTable)[index].count;
    if (MpfTevSetupState != 1) {
        GXSetNumTevStages(1);
        MpfTevSetupState = 1;
    }
    if (MpfGfxMode != 6) {
        GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)0x8, (GXTevColorArg)0xF);
        GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
        GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6, (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
        GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, (GXBool)1, (GXTevRegID)0);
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
    for (u32 i = 0; i < count; i++) {
        mpfsys::UnkClass_80471EC8::setupMapTexture(items[i].id, i, scale);
    }
}

// Camera setup + full GX state push for the map layer draw. The retail
// symbol is Fv-annotated but actually receives (self, texBase, srcMtx, a6,
// a7, swapMode, fovScale); literal mangled name kept (func_8047233C
// precedent). Mirrors the prologue of pushLayerDraw, then configures the
// fixed TEV/vertex/light pipeline and refreshes scene fog.
void mpfsys::UnkClass_80471EC8::drawMapLayer(
    UnkDesc8047BB54* self, nw4r::g3d::ResFile* texBase, const Mtx srcMtx, UnkSceneDataObj* a6,
    u8* a7, u32 swapMode, f32 fovScale) {
    MpfsysCamBlock* cam = (MpfsysCamBlock*)sMpfProbeRefVec3;
    MpfsysMtxWords* src = (MpfsysMtxWords*)srcMtx;
    // Sub-block pointers and leading source words are cached across the
    // PSMTXInverse / PSMTXMultVec calls; keeping these live matches the
    // retail callee-saved register allocation (r21-r25/r31).
    ml::CVec3* trans = &cam->trans;
    ml::CVec3* axis = &cam->axis;
    MpfsysMtxWords* rot = &cam->rot;
    // Leading source words cached across the PSMTXInverse call; retail keeps
    // these four in callee-saved registers and replays them for the
    // rotation-only copy below.
    u32 w0 = src->w[0];
    u32 w1 = src->w[1];
    u32 w2 = src->w[2];
    u32 w3 = src->w[3];

    // Full copy of the source view matrix into cam->inv, inverted in place.
    for (int i = 0; i < 12; i++) {
        cam->inv.w[i] = src->w[i];
    }
    MpfMapResFile = texBase;
    PSMTXInverse(cam->inv.m, cam->inv.m);

    // Rotation-only copy: the cached leading words are replayed, and the
    // translation column is cleared with the shared zero constant.
    rot->w[0] = w0;
    rot->w[1] = w1;
    rot->w[2] = w2;
    rot->w[3] = w3;
    for (int i = 4; i < 12; i++) {
        rot->w[i] = src->w[i];
    }
    rot->m[0][3] = 0.0f;
    rot->m[1][3] = 0.0f;
    rot->m[2][3] = 0.0f;

    // Translation column of the source matrix, then billboard axis (0,0,1)
    // pushed through the rotation part.
    const f32* pf = (const f32*)srcMtx;
    trans->x = pf[3];
    trans->y = pf[7];
    trans->z = pf[11];
    axis->x = 0.0f;
    axis->y = 0.0f;
    axis->z = (-1.0f);
    PSMTXMultVec(cam->rot.m, (Vec*)axis, (Vec*)axis);

    f32 lenSq = axis->z * axis->z +
                (axis->x * axis->x + axis->y * axis->y);
    if (lenSq == 0.0f) {
        // Component-wise copy keeps the shared zero-vector loads inline
        // (retail never calls the CVec3 assignment operator here).
        const ml::CVec3& z = ml::CVec3::zero;
        axis->x = z.x;
        axis->y = z.y;
        axis->z = z.z;
    } else {
        PSVECNormalize((Vec*)axis, (Vec*)axis);
    }

    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(cam->inv.m, 0);
    sMpfDrawDataBase = self;

    f32 lenSq2 = axis->x * axis->x + axis->y * axis->y +
                 axis->z * axis->z;

    // Refresh the display-list pointer table via the two-level offset chase.
    u8* base = (u8*)self;
    sDispListPtrTableBase = base + *(u32*)(base + *(u32*)(base + 0x1C));
    sBillboardCornerTable = (Vec*)(base + *(u32*)(base + *(u32*)(base + 0x24)));
    sBillboardTexCoordTable = (u16*)(base + *(u32*)(base + *(u32*)(base + 0xC)));
    MpfTevEntryTable = (u32)(base + *(u32*)(base + *(u32*)(base + 0x2C)));
    sBillboardProbeScaleA = 1.0f / lenSq2;
    // FOV: tan of the scaled half-angle; its scaled store lands right after
    // the call, ahead of GXClearVtxDesc (retail schedule).
    f32 halfFov = 0.5f * (fovScale * ml::deg2rad);
    f32 t = (f32)tan(0.024543693f * (40.743664f * halfFov));
    *(f32*)&sBillboardProbeScaleB = 2.0f * t;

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
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_POS, 0x3c, GX_FALSE,
                      0x7d);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, (GXTevColorArg)0xF, (GXTevColorArg)0xA,
                    (GXTevColorArg)0x8, (GXTevColorArg)0xF);
    GXSetTevColorOp(GX_TEVSTAGE0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2,
                    GX_TRUE, GX_TEVREG0);
    GXSetTevAlphaIn(GX_TEVSTAGE0, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x6,
                    (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
    GXSetTevAlphaOp(GX_TEVSTAGE0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0,
                    GX_TRUE, GX_TEVREG0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, (GXLightID)1,
                  GX_DF_NONE, GX_AF_SPOT);

    // Push light 1 with the shared key colour and refresh channel colours.
    GXColor keyColor = {0, 0, 0, 0xFF};
    GXLightObj lightObj;
    GXInitLightColor(&lightObj, keyColor);
    GXLoadLightObjImm(&lightObj, GX_LIGHT1);

    ((mpfsys::UnkClass_80471EC8*)sMpfsysDrawState)->getLayerColors(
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
    MpfDrawWalkConfig = (MPFDrawCfg*)a7;
    MpfSlotChainHead = (MPFDrawSlot*)a6;

    GXColor kColor = sMpfWhiteColor;
    GXSetTevKColor(GX_KCOLOR0, kColor);

    GXSetArray((GXAttr)0xD, sDispListPtrTableBase, 8);
    GXSetTevKColorSel(GX_TEVSTAGE0, (GXTevKColorSel)0xC);
    GXSetTevKColorSel(GX_TEVSTAGE1, (GXTevKColorSel)0xD);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, (GXTevKAlphaSel)0x1C);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, (GXTevKAlphaSel)0x1D);

    if (swapMode == 0) {
        // Identity tables (mode 0 renders unswapped).
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    } else {
        // R/R/R/A tables.
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    }

    // Refresh the scene env-light controller, then reload fog state 0x40.
    Scn_GetCurrentScene()->mLgtCtrl->scnLgtEnterMode20();
    MpfFogIndex = 0;
    nw4r::g3d::G3DState::LoadFog(0x40);
}


// Map-object overlay consumed by pushLayerDraw: +0x24 holds the offset to
// the display-list header record.
struct MpfsysDrawSrc {
    u8 field_0x0[0x24];
    u32 field_0x24; // offset from the object to the display-list header
};
// Display-list header record reached through field_0x24: base offset for the
// view-slot table and an auxiliary offset for the palette/index table.
struct MpfsysDlHead {
    u32 field_0x0; // offset from the object to the display-list base
    u8 field_0x4[0xC - 0x4];
    u32 field_0xC; // offset from the object to the index table
};
// Plain matrix wrapper: whole-struct assignment compiles to inline word
// copies (the union variant emitted an out-of-line operator= call).
struct MpfsysMtxPair {
    Mtx m;
};
// View overlay for the shared scratch camera block (same layout as
// MpfsysCamBlock).
struct MpfsysCamView {
    ml::CVec3 trans; // +0x00 translation extracted from the view matrix
    ml::CVec3 axis;  // +0x0C billboard axis (transformed in place)
    MpfsysMtxPair rot; // +0x18 rotation-only copy of the view matrix
    MpfsysMtxPair inv; // +0x48 inverted view matrix
};

// Layer-draw push, retail member of UnkClass_80471EC8: Fv-annotated but
// actually receives (self, frame+0x9C, a5, a6, f1) from func_80471FCC.
// Inverts a copy of the view-frame matrix, derives the billboard axis by
// transforming the constant (0, 0, 1) vector through the rotation part,
// then publishes the FOV scale factors and display-list pointers.
void mpfsys::UnkClass_80471EC8::pushLayerDraw(
    void* viewMtx, void* a5, void* a6,
    f32 fovScale) {
    MpfsysCamBlock* cam = (MpfsysCamBlock*)sMpfProbeRefVec3;
    MpfsysMtxWords* src = (MpfsysMtxWords*)viewMtx;
    MpfsysMtxWords* inv = &cam->inv;

    // Cleared render-flags value published below; retail materializes it in
    // a callee-saved register ahead of the matrix-word loads.
    u32 flags = 0;

    // Buffer the source matrix words: retail batches all twelve loads ahead
    // of the render-global stores.
    u32 w0 = src->w[0];
    u32 w1 = src->w[1];
    u32 w2 = src->w[2];
    u32 w3 = src->w[3];
    u32 w4 = src->w[4];
    u32 w5 = src->w[5];
    u32 w6 = src->w[6];
    u32 w7 = src->w[7];
    u32 w8 = src->w[8];
    u32 w9 = src->w[9];
    u32 w10 = src->w[10];
    u32 w11 = src->w[11];

    MpfTevZModeFlags = flags;
    MpfDrawWalkConfig = (MPFDrawCfg*)a6;
    MpfSlotChainHead = (MPFDrawSlot*)a5;

    // Invert a copy of the source view matrix into cam->inv.
    inv->w[0] = w0;
    inv->w[1] = w1;
    inv->w[2] = w2;
    inv->w[3] = w3;
    inv->w[4] = w4;
    inv->w[5] = w5;
    inv->w[6] = w6;
    inv->w[7] = w7;
    inv->w[8] = w8;
    inv->w[9] = w9;
    inv->w[10] = w10;
    inv->w[11] = w11;
    PSMTXInverse(inv->m, inv->m);

    // Rotation-only copy (translation column zeroed).
    cam->rot.w[0] = src->w[0];
    cam->rot.w[1] = src->w[1];
    cam->rot.w[2] = src->w[2];
    cam->rot.w[3] = src->w[3];
    cam->rot.w[4] = src->w[4];
    cam->rot.w[5] = src->w[5];
    cam->rot.w[6] = src->w[6];
    cam->rot.w[7] = src->w[7];
    cam->rot.w[8] = src->w[8];
    cam->rot.w[9] = src->w[9];
    cam->rot.w[10] = src->w[10];
    cam->rot.w[11] = src->w[11];
    cam->rot.m[0][3] = 0.0f;
    cam->rot.m[1][3] = 0.0f;
    cam->rot.m[2][3] = 0.0f;

    // Translation column of the source matrix, then billboard axis (0,0,1)
    // transformed in place through the rotation part.
    cam->trans.x = src->m[0][3];
    cam->trans.y = src->m[1][3];
    cam->trans.z = src->m[2][3];
    cam->axis.x = 0.0f;
    cam->axis.y = 0.0f;
    cam->axis.z = (-1.0f);
    PSMTXMultVec(cam->rot.m, (Vec*)&cam->axis, (Vec*)&cam->axis);

    f32 lenSq = cam->axis.z * cam->axis.z +
                (cam->axis.x * cam->axis.x + cam->axis.y * cam->axis.y);
    if (lenSq == 0.0f) {
        // Component-wise copy keeps the shared zero-vector loads inline
        // (retail never calls the CVec3 assignment operator here).
        cam->axis.x = ml::CVec3::zero.x;
        cam->axis.y = ml::CVec3::zero.y;
        cam->axis.z = ml::CVec3::zero.z;
    } else {
        PSVECNormalize((Vec*)&cam->axis, (Vec*)&cam->axis);
    }

    // FOV: tan of the scaled half-angle, plus the inverse-square term.
    f32 lenSq2 = cam->axis.x * cam->axis.x + cam->axis.y * cam->axis.y +
                 cam->axis.z * cam->axis.z;
    f32 tanArg = 0.024543693f *
                 (40.743664f * (0.5f * (fovScale * ml::deg2rad)));
    sBillboardProbeScaleA = 1.0f / lenSq2;
    f32 t = (f32)tan(tanArg);

    sMpfDrawDataBase = this;
    *(f32*)&sBillboardProbeScaleB = 2.0f * t;

    // Refresh the display-list pointer table via the two-level offset chase:
    // field_0x24 points at a header whose entries are offsets from the object
    // itself. Also publish the instance flag-array pointer.
    u8* obj = (u8*)this;
    MpfsysDlHead* head =
        (MpfsysDlHead*)(obj + ((MpfsysDrawSrc*)obj)->field_0x24);
    sBillboardCornerTable = (Vec*)(obj + head->field_0x0);
    sBillboardTexCoordTable = (u16*)(obj + head->field_0xC);
    sMpfDispListBitMaskTable = ((mpfsys::UnkClass_80471EC8*)sMpfsysDrawState)->mFlags;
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
void mpfsys::UnkClass_80471EC8::loadLayerMatrix(int idx, s32 layerIdx,
                                                   f32 scale, u8 layerSel) {
    ml::CVec3* ofs = (ml::CVec3*)&sBillboardCornerTable[idx];
    Mtx m;
    Mtx out;
    f32 zero = 0.0f;
    f32 diag;
    if (scale == zero) {
        diag = 1.0f;
    } else {
        // Scale factor grows with the masked index sum (converted through the
        // shared unsigned int -> double helper constants).
        u32 v = ((u32)idx + layerIdx) & MpfBillboardIndexMask;
        diag = 1.0f + scale * ((f32)v * MpfBillboardInvCount);
    }
    // Store order mirrors the retail schedule: off-diagonal zeros first,
    // then the diagonal, then row 2.
    m[0][1] = zero;
    m[0][2] = zero;
    m[0][3] = zero;
    m[1][0] = zero;
    m[1][2] = zero;
    m[1][3] = zero;
    m[0][0] = diag;
    m[1][1] = diag;
    m[2][0] = zero;
    m[2][1] = zero;
    m[2][2] = diag;
    m[2][3] = zero;
    m[0][3] = ofs->x;
    m[1][3] = ofs->y;
    m[2][3] = ofs->z;

    PSMTXConcat(sMpfIdentityMatrix.m, m, out);
    GXLoadPosMtxImm(out, 3);
    if (layerIdx != 0) {
        mpfsys::UnkClass_80471EC8* inst = (mpfsys::UnkClass_80471EC8*)sMpfsysDrawState;
        u8* ent = (u8*)inst->getLayerRecord(layerSel);
        ent += (((u32)idx + layerIdx) & MpfBillboardIndexMask) * 0xB4;
        PSMTXConcat(m, *(Mtx*)(ent + 0x84), out);
        PSMTXConcat(sMpfIdentityMatrix.m, out, out);
        GXLoadPosMtxImm(out, 6);
        PSMTXConcat(m, *(Mtx*)(ent + 0x54), out);
        PSMTXConcat(sMpfIdentityMatrix.m, out, out);
        GXLoadPosMtxImm(out, 9);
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




// [.sdata] 0x80663858-0x80663868
GXColor sMpfKeyColor = { 0xFF, 0xFF, 0xFF, 0xFF }; // name-guess: shared TEV key color whose alpha setKeyAlpha overwrites
char sMpfRefTag0[4] = {'r', 'e', 'f', '\0'}; // name-guess: "ref" Panic vararg at setupMapTexture check 1
char sMpfRefTag1[4] = {'r', 'e', 'f', '\0'}; // name-guess: adjacent "ref" string, no remaining code ref
char sMpfRefTag2[4] = {'r', 'e', 'f', '\0'}; // name-guess: adjacent "ref" string, no remaining code ref

// [.bss]
ml::CMat34 sMpfIdentityMatrix; // name-guess: (empty inline ctor -> empty TU static initializer) 0x30 matrix passed as the PSMTXConcat identity operand

// [.sbss] 0x80665860-0x80665888 (0x28 = 40B) zero-fill
u32 sLastBillDrawData;
u32* sMpfDispListBitMaskTable;
u32 MpfTevEntryTable;
u32 MpfTevZModeFlags;
MPFDrawSlot* MpfSlotChainHead;
MPFDrawCfg* MpfDrawWalkConfig;
GXColor sMpfAmbientColor0; // name-guess: first GXColor output of getLayerColors, pushed by resetAmbient
GXColor sMpfAmbientColor1; // name-guess: second GXColor output of getLayerColors, pushed by applyAmbient
f32 sBillboardProbeScaleA;
u32 sBillboardProbeScaleB;

