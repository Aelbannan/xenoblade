// Decompilation of monolib/src/lod/code_804645CC
// LOD::UnkClass_804645CC - LOD billboard/quad renderer state + draw routines.
//
// Retail symbols use shortened Fv names in symbols.txt (the DOL is stripped),
// while several entry points receive data in r3/r4/f1.  These explicit retail
// name entry points model the extra ABI values as ordinary C++ parameters, as
// documented in docs/MWCC_CASES.md.  Register usage follows the retail
// ABI (r3 is the first explicit value).

#include <harness_catalog.h>
#include <types.h>
#include <revolution/GX.h>
#include <revolution/gx/GXTev.h>
#include <revolution/gx/GXAttr.h>
#include <revolution/gx/GXGeometry.h>
#include <revolution/gx/GXTransform.h>
#include <revolution/os/OSFastCast.h>
#include <revolution/MTX.h>
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/g3d_camera.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/res/g3d_restex.h>
#include "monolib/lod/code_804645CC.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"
#include "monolib/lod/UnkClass_8046D144.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"

using namespace LOD;

// drawLodRecordExt (0x8046859C) and drawLodRecord (0x80468B54) are separate
// preceding TUs (each has its own 8-byte .sdata2 0.0f pool at 0x8066A608 and
// 0x8066A610).

// Reset all four TEV swap-mode tables to the identity RGBA mapping.
void LOD::UnkClass_804645CC::updateLodState() {
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
}

void selectLodTexCoord(s32 value) {
    if (lbl_eu_806657D0 == value) {
        return;
    }

    s32 lowBit = value & 1;
    LodTexCoordSetup handler = sLodTexCoordSetupTable[((u32)value >> 1) & 0x1F];
    s32 highByte = value >> 8;
    lbl_eu_806657D0 = value;
    handler(lowBit + 2, highByte);
}

// ---------------------------------------------------------------------------
// Imports used by the Fv-named draw entry points below.
// ---------------------------------------------------------------------------

// Panic message strings (nw4r asserts inside the texture loader).
extern const char lbl_eu_8052CF10[];
extern const char lbl_eu_8052CEF4[];
extern const char lbl_eu_8052CF6C[];
extern const char lbl_eu_8052CF50[];
extern const char lbl_eu_80661E98[];
extern const char lbl_eu_80661EA8[];

extern f32 sAmbientScaleLut[4];  // per-channel ambient scale LUT; head of the tex-mtx work area (0x38 / 0x68 blocks)
extern u32 lbl_eu_80665780;     // bound ResFile pointer

// reloadChildGxLights is a real LOD::LODG3dMgr member (UnkClass_8046D144.hpp).
extern "C" void fetchSampleXY__Q23LOD17CLODCacheManagerSFv(s32* outA,
                                                           s32* outB);

struct CScnEnvLgtCtrlResList;  // scene env-controller list owner (scnLgtEnterMode20 target)
extern "C" nw4r::g3d::ScnGroup* getScnRootSlot10(CScn* scn);
extern "C" void scnLgtEnterMode20(CScnEnvLgtCtrlResList* ctrl);

typedef void (*LodCallFn)();  // no-arg dispatch-table entry


// Per-record render-state entry (stride 0x2C) consumed by applyLodRecState.
struct LodStateRec {
    u16 field_0x00;  // texture-selector table index
    u16 field_0x02;  // texture/stage count
    u8 field_0x04;   // blend-mode table select
    u8 field_0x05;   // cull mode
    u8 field_0x06;   // channel-control table select
    u8 field_0x07;   // fog id
    u8 field_0x08;   // TEV scale for the extra combiner stage
    u8 field_0x09;   // texcoord handler index
    u8 field_0x0A;   // texture / light index
    u16 field_0x0C;  // flags: 0x40 fade update, 0x20 colour dirty, 0x02 z-test
    u8 pad_0E[0x10 - 0x0E];
    union {
        u32 raw;
        GXColor color;
    } field_0x10;  // material colour
    u8 pad_14[0x18 - 0x14];
    f32 field_0x18;  // texture LOD bias
    u16 field_0x1C;  // indirect-texture matrix index
    u16 field_0x1E;  // fade-distance cache index
};

// Indirect-texture matrix entry (stride 0x24).
struct LodIndTexMtxEntry {
    f32 field_0x00;
    f32 field_0x04;
    u8 pad_08[0x24 - 0x08];
};

// Work area shared by the LOD texture-matrix/fog pass: scale words followed
// by the incoming tex-matrix and the scene projection tex-matrix.
struct LodTexMatrixWork {
    u32 mScaleLut[14];              // 0x00..0x37
    f32 mTexMatrix[3][4];           // 0x38..0x67
    nw4r::math::MTX34 mProjection;  // 0x68..0x97
};

// Texture selector record consumed by buildLodTexObj.
struct LodTexSel {
    union {
        struct {
            u16 field_0x00;
            u16 field_0x02;
            u8 field_0x04;  // render-state dispatch index
            u8 field_0x05;  // TEV stage setup index
            u8 field_0x06;  // TEV constant-colour select
            u8 field_0x07;  // bits: 0x20 = cached indices, 0x10 = pltt-info array,
                            // 0x40 = indirect, 0x03/0xC0 = wrap modes
        };
        u8 raw_00[0x08];
    };
    u16 pad_08;
    u16 field_0x0A;
};

// ---------------------------------------------------------------------------
// us-8046910c  setupLodTexFog  (frame tex-matrix + fog state setup)
// ---------------------------------------------------------------------------
void LOD::UnkClass_804645CC::setupLodTexFog(CScn* item, LodDrawObj* obj) {
    // Word copy of the active light's slot-1 and slot-3 colors (retail lwz/stw).
    const u32* color = (const u32*)item->mLightMan->mLight->mEnv.mSlotColors;
    u32* mtx = (u32*)sAmbientScaleLut;

    mtx[0] = color[4];
    mtx[1] = color[5];
    mtx[2] = color[6];
    mtx[3] = color[7];
    mtx[4] = color[12];
    mtx[5] = color[13];
    mtx[6] = color[14];
    mtx[7] = color[15];

    lbl_eu_806657D0 = -1;
    lbl_eu_806657D4 = -1;
    lbl_eu_806657D8 = -1;
    sLastColorChanMode = -1;
    sLastAlphaChanMode = 0;
    lbl_eu_806657F8 = -1;
    sCachedCurrentMtx = 0;
    lbl_eu_80665800 = (-1.0f);
    lbl_eu_80665804 = 0;
    lbl_eu_8066580C = 0;
    lbl_eu_806657E8 = 0;
    sAmbientAlpha = 0xFF;

    Vec v;
    v.x = 10000.0f;
    v.y = 10000.0f;
    v.z = 0.0f;
    PSMTXMultVec(lbl_eu_80657FD8.m, &v, &v);

    sLodLightMask0 = obj->field_0x410;
    sLodLightMask1 = obj->field_0x69C;
    sLodLightMask2 = obj->field_0x928;
    GXLoadTexMtxImm(((LodTexMatrixWork*)sAmbientScaleLut)->mTexMatrix,
                    0x40, GX_MTX_3x4);

    nw4r::g3d::Camera cam =
        ((nw4r::g3d::ScnRoot*)getScnRootSlot10(item))->GetCurrentCamera();
    cam.GetProjectionTexMtx(
        &((LodTexMatrixWork*)sAmbientScaleLut)->mProjection);

    scnLgtEnterMode20(item->mLgtCtrl);
    lbl_eu_806657FC = 1;
    nw4r::g3d::G3DState::LoadFog(0);
    lbl_eu_80665810 = (u32)obj;
}

void LOD::UnkClass_804645CC::refreshLodView() {
    if ((lbl_eu_806657E8 & 1) == 0) {
        if (sCachedCurrentMtx != 0) {
            sCachedCurrentMtx = 0;
            GXSetCurrentMtx(0);
        }
        GXSetCullMode(GX_CULL_NONE);
        GXSetArray(GX_VA_TEX0, (const void*)lbl_eu_80665770, 8);
        GXSetArray(GX_VA_CLR0, (const void*)lbl_eu_80665774, 4);
        lbl_eu_806657E8 |= 1;
    }
}

// Store 0xFF into the pending-value slot and clear flag bit 1 of the state word.
void LOD::UnkClass_804645CC::resetLodFlags() {
    sAmbientAlpha = 0xFF;
    lbl_eu_806657E8 &= ~2u;
}

// ---------------------------------------------------------------------------
// us-8046931c  applyLodRecState  (per-record render-state apply)
// ---------------------------------------------------------------------------
void LOD::UnkClass_804645CC::applyLodRecState(s32 value) {
    u8* tbl = (u8*)sLodTexCoordSetupTable;
    LodStateRec* rec = (LodStateRec*)(lbl_eu_8066581C + value * 0x2c);

    if ((rec->field_0x0C & 0x40) != 0) {
        f32 cur = LOD::UnkClass_8046368C::getLodCacheObject(rec->field_0x1E);
        f32 delta = 1.0f - cur;
        if (1.0f != delta) {
            s32 fade = sAmbientAlpha;
            sAmbientAlpha = (s32)((f32)fade * delta);
            lbl_eu_806657E8 |= 2;
        }
    }

    // Texcoord handler dispatch (shared table, +0xB0), then the light/
    // texture reload through the memory manager.
    LodCallFn* tblB0 = (LodCallFn*)(tbl + 0xB0);
    LodCallFn texCoordFn = tblB0[lbl_eu_80665804 + rec->field_0x09];
    texCoordFn();
    int lightIdx = ((int*)(tbl + 0x128))[rec->field_0x0A];
    ((LOD::LODG3dMgr*)lbl_eu_80665810)->reloadChildGxLights(lightIdx);

    if ((lbl_eu_806657E8 & 0xC) != 0) {
        if (lbl_eu_806657D8 == (u32)(value + 0xbb8)) {
            goto checkTail;
        }

        LodCallFn alphaFn = ((LodCallFn*)(tbl + 0x104))[rec->field_0x0A];
        alphaFn();
        GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_LEQUAL, 255);
        if (rec->field_0x04 != 0) {
            LodCallFn blendFn =
                *(LodCallFn*)(tbl + 0x98 + (((u32)rec->field_0x04 << 2) & 0xFF));
            blendFn();
        } else {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
                           GX_LO_CLEAR);
        }

        lbl_eu_806657D8 = (u32)(value + 0xbb8);
        if (lbl_eu_806657D4 == (u32)value) {
            goto checkTail;
        }
        goto applyState;
    } else {
        if (lbl_eu_806657D8 == (u32)value) {
            goto checkTail;
        }

        if (sLastAlphaChanMode != 3) {
            sLastAlphaChanMode = 3;
            GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX,
                          GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
        }
        LodCallFn chanFn = ((LodCallFn*)(tbl + 0x70))[rec->field_0x06];
        chanFn();
        LodCallFn blendFn2 = ((LodCallFn*)(tbl + 0x98))[rec->field_0x04];
        blendFn2();

        lbl_eu_806657D8 = (u32)value;
        if (lbl_eu_806657D4 == (u32)value) {
            goto checkTail;
        }
        goto applyState;
    }

checkTail:
    // Only refresh the material colour / fog when the distance changed.
    if ((rec->field_0x0C & 0x20) != 0 &&
        lbl_eu_80665800 != sLodThresholdDist) {
        goto applyState;
    }
    return;

applyState:
    GXSetChanMatColor(GX_COLOR0A0, rec->field_0x10.color);
    GXSetCullMode((GXCullMode)rec->field_0x05);
    if (rec->field_0x07 != 0) {
        if (lbl_eu_806657FC != rec->field_0x07) {
            lbl_eu_806657FC = rec->field_0x07;
            nw4r::g3d::G3DState::LoadFog(rec->field_0x07 - 1);
        }
    } else {
        if (lbl_eu_806657FC != 0) {
            lbl_eu_806657FC = 0;
            nw4r::g3d::G3DState::LoadFog(0x40);
        }
    }
    LodCallFn finalFn = ((LodCallFn*)(tbl + 0xE0))[rec->field_0x0A];
    finalFn();
    UnkClass_804645CC::setupLodTev(rec);

    u16 zFlags = rec->field_0x0C;
    GXSetZMode((GXBool)((zFlags >> 1) & 1), GX_LEQUAL, (GXBool)(zFlags & 1));

    lbl_eu_806657E8 &= ~1u;
    lbl_eu_806657D4 = (u32)value;
    lbl_eu_80665800 = sLodThresholdDist;
}

// ---------------------------------------------------------------------------
// us-804697d0  buildLodTexObj  (texture object build + bind)
// ---------------------------------------------------------------------------
void LOD::UnkClass_804645CC::buildLodTexObj(LodTexSel* sel, GXTexMapID map,
                                            f32 lodBias) {
    nw4r::g3d::ResTex tex;
    u16 idxA;
    u16 idxB;

    if ((sel->field_0x07 & 0x20) != 0) {
        // Indices live in the LOD cache manager's sample area.
        fetchSampleXY__Q23LOD17CLODCacheManagerSFv((s32*)&idxA, (s32*)&idxB);
    } else {
        idxA = sel->field_0x00;
        idxB = sel->field_0x02;
    }
    if ((sel->field_0x07 & 0x10) != 0) {
        if (lbl_eu_8066580C != 0) {
            nw4r::g3d::ResTexPlttInfo* infos =
                (nw4r::g3d::ResTexPlttInfo*)lbl_eu_8066580C;
            tex = infos[idxA].GetResTex();
        } else {
            tex = nw4r::g3d::ResFile((void*)lbl_eu_80665780).GetResTex(0);
        }
    } else {
        tex = nw4r::g3d::ResFile((void*)lbl_eu_80665780).GetResTex(idxA);
    }
    if (tex.ptr() == NULL) {
        nw4r::db::Panic(lbl_eu_8052CF10, 0x26, lbl_eu_8052CEF4,
                        lbl_eu_80661E98, "ref");
    }

    GXTexObj texObj;
    f32 minLod;
    f32 maxLod;
    GXBool mipMap;
    if (tex.ref().flag & 1) {
        // Colour-index textures: fetch/refresh the palette, then build a CI
        // texture object with the shared TLUT slot.
        nw4r::g3d::ResPltt pltt;
        if ((sel->field_0x07 & 0x10) != 0) {
            if (lbl_eu_8066580C != 0) {
                nw4r::g3d::ResTexPlttInfo* infos =
                    (nw4r::g3d::ResTexPlttInfo*)lbl_eu_8066580C;
                tex = infos[idxA].GetResTex();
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
        u32 tlutName = (ciFmt == GX_TF_C14X2) ? 0x10 : 0;

        if (pltt.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8052CF6C, 0x2a, lbl_eu_8052CF50,
                            lbl_eu_80661EA8, "ref");
        }
        u16 numEntries = pltt.ref().numEntries;
        if (pltt.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8052CF6C, 0x2a, lbl_eu_8052CF50,
                            lbl_eu_80661EA8, "ref");
        }
        GXTlutFmt tlutFmt = pltt.ref().fmt;
        if (pltt.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8052CF6C, 0x2a, lbl_eu_8052CF50,
                            lbl_eu_80661EA8, "ref");
        }

        GXTlutObj tlutObj;
        GXInitTlutObj(&tlutObj, pltt.ofs_to_ptr<void>(pltt.ref().toPlttData),
                      tlutFmt, numEntries);
        GXLoadTlut(&tlutObj, tlutName);

        GXInitTexObjCI(&texObj, image, width, height, (GXTexFmt)ciFmt,
                       (GXTexWrapMode)((sel->field_0x07 >> 0) & 3),
                       (GXTexWrapMode)((sel->field_0x07 >> 6) & 3), mipMap,
                       tlutName);
    } else {
        void* image;
        u16 width;
        u16 height;
        GXTexFmt fmt;
        tex.GetTexObjParam(&image, &width, &height, &fmt, &minLod, &maxLod,
                           &mipMap);
        GXInitTexObj(&texObj, image, width, height, fmt,
                     (GXTexWrapMode)((sel->field_0x07 >> 0) & 3),
                     (GXTexWrapMode)((sel->field_0x07 >> 6) & 3), mipMap);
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

// The retail table keeps these entry points under shortened Fv names while
// passing their real ABI values in the argument registers.  Keep the linker
// names explicit and model those values as ordinary C++ parameters.
void setLodFadeAlpha(s32 value) {
    sAmbientAlpha = value;
    lbl_eu_806657E8 |= 2;
}

// Scale the pending colour value: convert s32 to f32, scale, and round back to s32.
// (retail free function scaleLodFadeAlpha__Ff)
void scaleLodFadeAlpha(f32 scale) {
    s32 value = sAmbientAlpha;
    f32 fv = (f32)value;
    lbl_eu_806657E8 |= 2;
    sAmbientAlpha = (s32)(fv * scale);
}

// 0xFF clears the colourfulness flag; otherwise record the colour and its alpha
// divisor (6) into the shared state. (retail free function setLodColorFactor__Fl)
void setLodColorFactor(s32 value) {
    if (value == 0xFF) {
        lbl_eu_806657E8 &= 0xFFFFFFFB;
        lbl_eu_80665804 = 0;
        return;
    }

    lbl_eu_806657E8 |= 4;
    lbl_eu_80665804 = 6;
    sAmbientAlphaScale = 0.003921569f * (f32)value;
}

void LOD::UnkClass_804645CC::setLodDepthScale(s16 value) {
    s16 local = value;
    OSs16tof32(&local, &sAmbientIntensityScale);
}

extern "C" {
extern u8* lbl_eu_80665820;
extern u8* lbl_eu_80665824;
}
extern const float lbl_eu_8066A620;
extern u32 sLodTevStageSetupTable[19];
extern u32 sLodRenderStateDispatchTable[118];

// ---------------------------------------------------------------------------
// us-80469b90  setupLodTev  (per-stage TEV order/combiner configuration)
// ---------------------------------------------------------------------------
void LOD::UnkClass_804645CC::setupLodTev(UNKTYPE* recPtr) {
    LodStateRec* rec = (LodStateRec*)recPtr;
    u32 numTexGens = 0;
    u32 numTevStages = 0;
    u32 numIndStages = 0;
    u16 count = rec->field_0x02;

    if (count != 0) {
        numTexGens = count;
        LodTexSel* tex = (LodTexSel*)lbl_eu_80665820 + rec->field_0x00;
        LodIndTexMtxEntry* ind =
            (LodIndTexMtxEntry*)(lbl_eu_80665824 + rec->field_0x1C * 0x24);
        s32 i = 0;
        if (count > 1) {
            LodTexSel* cur = tex;
            for (i = 0; i <= count - 2; i++, cur++) {
                if ((tex[i].field_0x07 & 0x40) != 0) {
                    GXSetIndTexOrder((GXIndTexStageID)numIndStages,
                                     (GXTexCoordID)i, (GXTexMapID)i);
                    ((void (*)(u32, LodTexSel*))(
                        sLodRenderStateDispatchTable[tex[i].field_0x04]))(i,
                                                                       cur);
                    buildLodTexObj(&tex[i], (GXTexMapID)i, rec->field_0x18);
                    lbl_eu_806657F8 |= 1u << (numTevStages - 1);
                    GXSetTevIndWarp((GXTevStageID)(numTevStages - 1),
                                    (GXIndTexStageID)numIndStages, GX_TRUE,
                                    GX_FALSE,
                                    (GXIndTexMtxID)(numIndStages + 1));
                    f32 offset[2][3];
                    offset[0][0] = ind->field_0x00;
                    offset[0][1] = lbl_eu_8066A620;
                    offset[0][2] = lbl_eu_8066A620;
                    offset[1][0] = lbl_eu_8066A620;
                    offset[1][1] = ind->field_0x04;
                    offset[1][2] = lbl_eu_8066A620;
                    GXSetIndTexMtx((GXIndTexMtxID)(numIndStages + 1), offset,
                                   1);
                    numIndStages++;
                    ind++;
                } else {
                    ((void (*)(u32, LodTexSel*))(
                        sLodRenderStateDispatchTable[tex[i].field_0x04]))(i,
                                                                       cur);
                    GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i,
                                  (GXTexMapID)i, GX_COLOR0A0);
                    buildLodTexObj(&tex[i], (GXTexMapID)i, rec->field_0x18);
                    if (((cur + 1)->field_0x07 & 0x40) != 0) {
                        if (i == count - 2 &&
                            (rec->field_0x0C & 0x8) == 0) {
                            typedef u32 (*TevSetupFn)(GXTevStageID,
                                                      GXTevRegID,
                                                      GXTevScale,
                                                      GXTevKColorSel);
                            TevSetupFn fn =
                                (TevSetupFn)sLodTevStageSetupTable
                                    [tex[i].field_0x05];
                            numTevStages +=
                                fn((GXTevStageID)numTevStages, GX_TEVPREV,
                                   (GXTevScale)rec->field_0x08,
                                   (GXTevKColorSel)tex[i].field_0x06);
                        } else {
                            typedef u32 (*TevSetupFn)(GXTevStageID,
                                                      GXTevRegID,
                                                      GXTevScale,
                                                      GXTevKColorSel);
                            TevSetupFn fn =
                                (TevSetupFn)sLodTevStageSetupTable
                                    [tex[i].field_0x05];
                            numTevStages +=
                                fn((GXTevStageID)numTevStages, GX_TEVREG0,
                                   GX_CS_SCALE_1,
                                   (GXTevKColorSel)tex[i].field_0x06);
                        }
                    } else {
                        if ((lbl_eu_806657F8 & (1u << numTevStages)) != 0) {
                            lbl_eu_806657F8 &= ~(1u << numTevStages);
                            GXSetTevDirect((GXTevStageID)numTevStages);
                        }
                        typedef u32 (*TevSetupFn)(GXTevStageID, GXTevRegID,
                                                  GXTevScale,
                                                  GXTevKColorSel);
                        TevSetupFn fn =
                            (TevSetupFn)sLodTevStageSetupTable[tex[i].field_0x05];
                        numTevStages +=
                            fn((GXTevStageID)numTevStages, GX_TEVREG0,
                               GX_CS_SCALE_1,
                               (GXTevKColorSel)tex[i].field_0x06);
                    }
                }
            }
        }

        if ((tex[i].field_0x07 & 0x40) != 0) {
            GXSetIndTexOrder((GXIndTexStageID)numIndStages, (GXTexCoordID)i,
                             (GXTexMapID)i);
            ((void (*)(u32, LodTexSel*))(
                sLodRenderStateDispatchTable[tex[i].field_0x04]))(i, &tex[i]);
            GXSetIndTexCoordScale((GXIndTexStageID)numIndStages, GX_ITS_1,
                                  GX_ITS_1);
            buildLodTexObj(&tex[i], (GXTexMapID)i, rec->field_0x18);
            lbl_eu_806657F8 |= 1u << (numTevStages - 1);
            GXSetTevIndWarp((GXTevStageID)(numTevStages - 1),
                            (GXIndTexStageID)numIndStages, GX_TRUE, GX_FALSE,
                            (GXIndTexMtxID)(numIndStages + 1));
            f32 offset[2][3];
            offset[0][0] = ind->field_0x00;
            offset[0][1] = lbl_eu_8066A620;
            offset[0][2] = lbl_eu_8066A620;
            offset[1][0] = lbl_eu_8066A620;
            offset[1][1] = ind->field_0x04;
            offset[1][2] = lbl_eu_8066A620;
            GXSetIndTexMtx((GXIndTexMtxID)(numIndStages + 1), offset, 1);
            numIndStages++;
            if ((rec->field_0x0C & 0x8) != 0) {
                if ((lbl_eu_806657F8 & (1u << numTevStages)) != 0) {
                    lbl_eu_806657F8 &= ~(1u << numTevStages);
                    GXSetTevDirect((GXTevStageID)numTevStages);
                }
                GXSetTevOrder((GXTevStageID)numTevStages, GX_TEXCOORD_NULL,
                              GX_TEXMAP_NULL, GX_COLOR0A0);
                GXSetTevColorIn((GXTevStageID)numTevStages, GX_CC_ZERO,
                                GX_CC_RASC, GX_CC_C0, GX_CC_ZERO);
                GXSetTevColorOp((GXTevStageID)numTevStages, GX_TEV_ADD,
                                GX_TB_ZERO, (GXTevScale)rec->field_0x08,
                                GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn((GXTevStageID)numTevStages, GX_CA_ZERO,
                                GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
                GXSetTevAlphaOp((GXTevStageID)numTevStages, GX_TEV_ADD,
                                GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                GX_TEVPREV);
                numTevStages++;
            }
        } else if ((rec->field_0x0C & 0x10) != 0) {
            if ((lbl_eu_806657F8 & (1u << numTevStages)) != 0) {
                lbl_eu_806657F8 &= ~(1u << numTevStages);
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
            ((void (*)(u32, LodTexSel*))(
                sLodRenderStateDispatchTable[tex[i].field_0x04]))(i, &tex[i]);
            GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i,
                          (GXTexMapID)i, GX_COLOR0A0);
            buildLodTexObj(&tex[i], (GXTexMapID)i, rec->field_0x18);
            if ((lbl_eu_806657F8 & (1u << numTevStages)) != 0) {
                lbl_eu_806657F8 &= ~(1u << numTevStages);
                GXSetTevDirect((GXTevStageID)numTevStages);
            }
            typedef u32 (*TevSetupFn)(GXTevStageID, GXTevRegID, GXTevScale,
                                      GXTevKColorSel);
            TevSetupFn fn = (TevSetupFn)sLodTevStageSetupTable[tex[i].field_0x05];
            numTevStages +=
                fn((GXTevStageID)numTevStages, GX_TEVPREV,
                   (GXTevScale)rec->field_0x08,
                   (GXTevKColorSel)tex[i].field_0x06);
        } else {
            ((void (*)(u32, LodTexSel*))(
                sLodRenderStateDispatchTable[tex[i].field_0x04]))(i, &tex[i]);
            GXSetTevOrder((GXTevStageID)numTevStages, (GXTexCoordID)i,
                          (GXTexMapID)i, GX_COLOR0A0);
            buildLodTexObj(&tex[i], (GXTexMapID)i, rec->field_0x18);
            if ((lbl_eu_806657F8 & (1u << numTevStages)) != 0) {
                lbl_eu_806657F8 &= ~(1u << numTevStages);
                GXSetTevDirect((GXTevStageID)numTevStages);
            }
            if ((rec->field_0x0C & 0x8) != 0) {
                typedef u32 (*TevSetupFn)(GXTevStageID, GXTevRegID,
                                          GXTevScale, GXTevKColorSel);
                TevSetupFn fn =
                    (TevSetupFn)sLodTevStageSetupTable[tex[i].field_0x05];
                numTevStages +=
                    fn((GXTevStageID)numTevStages, GX_TEVREG0, GX_CS_SCALE_1,
                       (GXTevKColorSel)tex[i].field_0x06);
                if ((lbl_eu_806657F8 & (1u << numTevStages)) != 0) {
                    lbl_eu_806657F8 &= ~(1u << numTevStages);
                    GXSetTevDirect((GXTevStageID)numTevStages);
                }
                GXSetTevOrder((GXTevStageID)numTevStages, GX_TEXCOORD_NULL,
                              GX_TEXMAP_NULL, GX_COLOR0A0);
                GXSetTevColorIn((GXTevStageID)numTevStages, GX_CC_ZERO,
                                GX_CC_RASC, GX_CC_C0, GX_CC_ZERO);
                GXSetTevColorOp((GXTevStageID)numTevStages, GX_TEV_ADD,
                                GX_TB_ZERO, (GXTevScale)rec->field_0x08,
                                GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn((GXTevStageID)numTevStages, GX_CA_ZERO,
                                GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
                GXSetTevAlphaOp((GXTevStageID)numTevStages, GX_TEV_ADD,
                                GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                GX_TEVPREV);
                numTevStages++;
            } else {
                typedef u32 (*TevSetupFn)(GXTevStageID, GXTevRegID,
                                          GXTevScale, GXTevKColorSel);
                TevSetupFn fn =
                    (TevSetupFn)sLodTevStageSetupTable[tex[i].field_0x05];
                numTevStages +=
                    fn((GXTevStageID)numTevStages, GX_TEVPREV,
                       (GXTevScale)rec->field_0x08,
                       (GXTevKColorSel)tex[i].field_0x06);
            }
        }
    } else {
        numTevStages = 1;
        if ((lbl_eu_806657F8 & 1) != 0) {
            lbl_eu_806657F8 &= ~1u;
            GXSetTevDirect(GX_TEVSTAGE0);
        }
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                      GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_ONE,
                        GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO,
                        (GXTevScale)rec->field_0x08, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_KONST,
                        GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
    }

    GXSetNumTevStages((u8)numTevStages);
    GXSetNumTexGens((u8)numTexGens);
    GXSetNumIndStages((u8)numIndStages);
}

// ---------------------------------------------------------------------------
// LOD::UnkClass_80466348 (retail 0x8046A318..0x8046C404). Same TU as the
// code above: both halves share one .sdata2 pool (lbl_eu_8066A620..A630 are
// used by functions on both sides, including this half's sinit) and JP
// assigns the .data block to the combined unit.
//
// LOD material/vertex-format state setters: GX channel/alpha setup, TEV
// register combiners, vertex-descriptor setup, alpha/blend modes, tex-gen
// and matrix upload, ambient-color emission, and the TU's .ctors static
// initializer (sinit_804683E8).
//
// The shortened "...Fv" names in symbols.txt are placeholders: the entry
// points receive their real ABI arguments in the parameter registers (see
// docs/MWCC_CASES.md "Fv ABI note").  They are real static members of
// LOD::UnkClass_80466348 with those explicit parameters, so MWCC emits the
// accurate mangled names and the TU's .data dispatch tables link to them.

#include <harness_catalog.h>
#include <revolution/GX.h>
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/lod/code_804645CC.hpp"

namespace LOD {
struct UnkClass_8046368C;
struct UnkClass_80466348 {
    u8 field_0x0;   // ambient color R
    u8 field_0x1;   // ambient color G
    u8 field_0x2;   // ambient color B
    u8 field_0x3;   // unknown; unused by this TU
    u32 field_0x4;  // unknown; its address is used as the tex-gen source
    static void setColorChanRegReg1();
    static void setColorChanRegReg2();
    static void setColorChanRegVtx1();
    static void setColorChanRegVtx2();
    static void setColorChanRegReg3();
    static void setColorChanRegVtx3();
    static void setColorChanDisable();
    static void setAlphaChanVtx();
    static void setAlphaChanReg();
    static u32 tevStageTexRasc(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale);
    static u32 tevStageTexC0AlphaA0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale);
    static u32 tevStageTexKonstC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexKonstSubC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexMulC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale);
    static u32 tevStageTexAlpha(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale);
    static u32 tevStageTexKonstOnly(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexRascReg0(GXTevStageID stage, u32, GXTevScale scale);
    static u32 tevStageTexRascReg1(GXTevStageID stage, u32, GXTevScale scale);
    static u32 tevStageC0C1Tex(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageC0C1TexAlpha(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageC0TexAlphaBlend(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale);
    static u32 tevStageKonstTexReg1(GXTevStageID stage, u32, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageRascTexC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale);
    static u32 tevStageRascTexSubC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale);
    static void setupVtxDescPosTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPosClrTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPosNrmTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPosNrmClrTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPosNrmTex2(GXAttrType attrType, s32 count);
    static void setupVtxDescPosNrmClrTex2(GXAttrType attrType, s32 count);
    static void setupVtxDescPosClrIndexed(GXAttrType attrType, s32 count);
    static void setupVtxDescPnPosTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPnPosClrTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPnPosNrmTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPnPosNrmClrTex(GXAttrType attrType, s32 count);
    static void setupVtxDescPnPosNrmTex3(GXAttrType attrType, s32 count);
    static void setupVtxDescPnPosNrmClrTex3(GXAttrType attrType, s32 count);
    static void setAlphaCompareAlways();
    static void setAlphaCompareGe80();
    static void setAlphaCompareGe1();
    static void setBlendModeNone();
    static void setBlendModeBlend();
    static void setBlendModeAdd();
    static void setBlendModeReplace();
    static void setBlendModeSubtract();
    static void setTexGenMtx2x4Field(UnkClass_80466348* texCoordId);
    static void setTexGenMtx3x4Nrm(UnkClass_80466348* texCoordId);
    static void setTexGenMtx3x4Pos(UnkClass_80466348* texCoordId);
    static void loadTexMtxAndSetGen(UnkClass_80466348* texCoordId, const UnkClass_8046368C* arg);
    void loadTexMtxImmPos();
    void loadTexMtxConcat();
    static void setAmbColorScaled1(GXColor* color);
    static void setAmbColorDirect(GXColor* color);
    static void setAmbColorScaled2(GXColor* color);
    static void setAmbColorScaledAlpha1(GXColor* color);
    static void setAmbColorAlphaSimple(GXColor* color);
    static void setAmbColorScaledAlpha2(GXColor* color);
    static void setAmbColorWithAlpha1(UnkClass_80466348* obj);
    static void setAmbColorWithAlpha0(UnkClass_80466348* obj);
    static void setAmbColorWithAlpha2(UnkClass_80466348* obj);
    static void setAmbColorComposite1(GXColor* color);
    static void setAmbColorComposite2(GXColor* color);
    static void setAmbColorComposite3(GXColor* color);
    void setTevSwapRedAlpha();
    void setTevSwapIdentity();
    void setCurrentMtxCached();
};
}

using namespace LOD;

// ---- shared LOD renderer data (.bss, non-small-data access) ----
extern u32 sLodAttnFnTable[3];
extern u32 sLodDiffuseFnTable[3];
// per-channel ambient scale LUT (written by sinit)
extern f32 sAmbientAltScaleLut[3];
extern f32 sLodFogRamp[12]; // LOD fog/color ramp, written by sinit_804683E8
extern f32 sLodFixedTexMtx[3][4]; // fixed LOD texture matrix

// ---- shared sdata2 float constants (small-data pool) ----
extern const float lbl_eu_8066A620;
extern const float lbl_eu_8066A624;

// Builtin (f32) casts: retail's conversion idiom subtracts the 0x4330 magic
// with single rounding (fsubs), which only the builtin cast emits (a manual
// union emits double fsub + frsp and blows the schedule/size budget: tried,
// regressed the whole ambient family and broke the split budget). The builtin
// lowering pools TU-local copies of the magic doubles into this TU's .sdata2
// (0x10; retail references the value-equal blob entries lbl_eu_8066A628/A638
// instead) -- value-equal reloc drift, map-canonicalized per MWCC_CASES 7i /
// UnkVirtualFunc11 (retail fsubs => builtin cast). The named externs above are
// kept as documentation of the blob values.
inline f32 s32ToF_a628(s32 v) { return (f32)v; }
inline f32 u8ToF_a638(u8 v) { return (f32)v; }

// LOD record-pair dispatcher (defined in CLODCacheManagerS.cpp). Declared
// with C linkage to keep the retail mangled name; the extra ABI args are
// explicit per the MWCC_CASES "Fv ABI note".
// dispatchLodPair is a real LOD::UnkClass_8046368C member (CLODCacheManagerS.hpp).

void LOD::UnkClass_80466348::setColorChanRegReg1() {
    // Latch the "diffuse channel setup" state, then emit it once.
    if ((s32)sLastColorChanMode != 1) {
        sLastColorChanMode = 1;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodLightMask1, (GXDiffuseFn)sLodDiffuseFnTable[1],
                      (GXAttnFn)sLodAttnFnTable[1]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegReg2() {
    // Latch the "diffuse channel setup" state, then emit it once.
    if ((s32)sLastColorChanMode != 2) {
        sLastColorChanMode = 2;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodLightMask0, (GXDiffuseFn)sLodDiffuseFnTable[0],
                      (GXAttnFn)sLodAttnFnTable[0]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegVtx1() {
    // Latch the "diffuse channel setup" state, then emit it once.
    if ((s32)sLastColorChanMode != 3) {
        sLastColorChanMode = 3;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodLightMask1, (GXDiffuseFn)sLodDiffuseFnTable[1],
                      (GXAttnFn)sLodAttnFnTable[1]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegVtx2() {
    // Latch the "diffuse channel setup" state, then emit it once.
    if ((s32)sLastColorChanMode != 4) {
        sLastColorChanMode = 4;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodLightMask0, (GXDiffuseFn)sLodDiffuseFnTable[0],
                      (GXAttnFn)sLodAttnFnTable[0]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegReg3() {
    // Latch the "diffuse channel setup" state, then emit it once.
    if ((s32)sLastColorChanMode != 5) {
        sLastColorChanMode = 5;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG,
                      (GXLightID)sLodLightMask2, (GXDiffuseFn)sLodDiffuseFnTable[2],
                      (GXAttnFn)sLodAttnFnTable[2]);
    }
}

void LOD::UnkClass_80466348::setColorChanRegVtx3() {
    // Latch the "diffuse channel setup" state, then emit it once.
    if ((s32)sLastColorChanMode != 6) {
        sLastColorChanMode = 6;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX,
                      (GXLightID)sLodLightMask2, (GXDiffuseFn)sLodDiffuseFnTable[2],
                      (GXAttnFn)sLodAttnFnTable[2]);
    }
}

void LOD::UnkClass_80466348::setColorChanDisable() {
    // Latch the "diffuse+specular channel setup" state, then emit it once.
    if ((s32)sLastColorChanMode != 7) {
        sLastColorChanMode = 7;
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

void LOD::UnkClass_80466348::setAlphaChanVtx() {
    // Latch the "alpha channel setup" state, then emit it once.
    if ((s32)sLastAlphaChanMode != 1) {
        sLastAlphaChanMode = 1;
        GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

void LOD::UnkClass_80466348::setAlphaChanReg() {
    // Latch the "alpha channel setup" state, then emit it once.
    if ((s32)sLastAlphaChanMode != 2) {
        sLastAlphaChanMode = 2;
        GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

// TEV combiner: texel * raster colour and texel * raster alpha, written to
// the caller-supplied output register with the caller-supplied scale.
u32 LOD::UnkClass_80466348::tevStageTexRasc(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: (const-colour * texel) + texel-alpha colour, alpha = A0,
// written to the caller-supplied output register/scale.
u32 LOD::UnkClass_80466348::tevStageTexC0AlphaA0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: select the constant colour, (texel * KONST) + C0 colour,
// alpha = A0; output register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageTexKonstC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: select the constant colour, (texel * KONST) - C0 colour
// (SUB), (texel * KONST) + A0 alpha; output register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageTexKonstSubC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_SUB, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: texel * const-colour colour, texel-alpha + A0 alpha;
// output register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageTexMulC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: texel-alpha * texel colour, alpha = TEXA; output
// register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageTexAlpha(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXA, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: select the constant colour, texel * KONST colour,
// KONST + texel-alpha alpha; output register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageTexKonstOnly(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: texel * raster colour/alpha written to TEVREG0; the scale
// comes from the caller (r4 is a dead slot in the retail ABI).
u32 LOD::UnkClass_80466348::tevStageTexRascReg0(GXTevStageID stage, u32, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG0);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

// TEV combiner: texel * raster colour to TEVREG1, alpha = A0 to TEVREG0;
// scale from the caller (r4 is a dead slot in the retail ABI).
u32 LOD::UnkClass_80466348::tevStageTexRascReg1(GXTevStageID stage, u32, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

// TEV combiner: select the constant colour, C0 * C1 + texel colour,
// raster-alpha + A0 alpha; output register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageC0C1Tex(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_C1, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: select the constant colour, C0 * C1 + texel-alpha colour,
// raster-alpha + A0 alpha; output register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageC0C1TexAlpha(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_C1, GX_CC_TEXA, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: C0 * texel + texel-alpha + C0 colour, alpha = A0; output
// register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageC0TexAlphaBlend(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_C0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: select the constant colour, KONST * texel colour to TEVREG1,
// alpha = A0 to TEVREG0; scale from the caller (r4 is a dead ABI slot).
u32 LOD::UnkClass_80466348::tevStageKonstTexReg1(GXTevStageID stage, u32, GXTevScale scale, GXTevKColorSel sel) {
    GXSetTevKColorSel(stage, sel);
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, GX_TEVREG1);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    return 1;
}

// TEV combiner: texel * raster + C0 colour, alpha = A0; output
// register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageRascTexC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// TEV combiner: (texel * raster) - C0 colour (SUB), texel * raster + A0
// alpha; output register/scale from the caller.
u32 LOD::UnkClass_80466348::tevStageRascTexSubC0(GXTevStageID stage, GXTevRegID out_a, GXTevScale scale) {
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_C0);
    GXSetTevColorOp(stage, GX_TEV_SUB, GX_TB_ZERO, scale, GX_TRUE, out_a);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_A0);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out_a);
    return 1;
}

// Vertex-descriptor setup: clear, enable POS, then `count` texcoords fed
// directly from this object's attribute data (the vtx-desc type is the
// attrType argument; count arrives in r4 per the retail ...Fv ABI).
void LOD::UnkClass_80466348::setupVtxDescPosTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable position + a run of texcoords,
    // all fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosClrTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable position, color0 and a run of
    // texcoords, all fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosNrmTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable position, normal and a run of
    // texcoords, all fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

// Vertex-descriptor setup: clear, enable POS + NRM + CLR0, then `count`
// texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPosNrmClrTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable position, normal, color0 and a
    // run of texcoords, all fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosNrmTex2(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable position, normal and a run of
    // texcoords, all fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

// Vertex-descriptor setup: clear, enable POS + NRM + CLR0, then `count`
// texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPosNrmClrTex2(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable position, normal, color0 and a
    // run of texcoords, all fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

void LOD::UnkClass_80466348::setupVtxDescPosClrIndexed(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable position + color0 with fixed
    // stream types and a run of indexed texcoords.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), GX_INDEX8);
    }
}

// Vertex-descriptor setup: clear, enable PNMTXIDX + POS, then `count`
// texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPnPosTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable the position/normal matrix
    // index (direct) plus position and a run of texcoords fed directly from
    // this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

// Vertex-descriptor setup: clear, enable PNMTXIDX + POS + CLR0, then
// `count` texcoords fed directly from this object's attribute data.
// Vertex-descriptor setup: clear, enable PNMTXIDX + POS + CLR0, then
// `count` texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPnPosClrTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable the position/normal matrix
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

// Vertex-descriptor setup: clear, enable PNMTXIDX + POS + NRM, then
// `count` texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPnPosNrmTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable the position/normal matrix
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

// Vertex-descriptor setup: clear, enable PNMTXIDX + POS + NRM + CLR0, then
// `count` texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPnPosNrmClrTex(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable the position/normal matrix
    // index (direct), position, normal, color0 and a run of texcoords,
    // all fed directly from this object's attribute data.
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    GXSetVtxDesc(GX_VA_POS, attrType);
    GXSetVtxDesc(GX_VA_NRM, attrType);
    GXSetVtxDesc(GX_VA_CLR0, attrType);
    for (s32 i = 0; i < count; i++) {
        GXSetVtxDesc((GXAttr)(GX_VA_TEX0 + i), attrType);
    }
}

// Vertex-descriptor setup: clear, enable PNMTXIDX + POS + NRM, then
// `count` texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPnPosNrmTex3(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable the position/normal matrix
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

// Vertex-descriptor setup: clear, enable PNMTXIDX + POS + NRM + CLR0, then
// `count` texcoords fed directly from this object's attribute data.
void LOD::UnkClass_80466348::setupVtxDescPnPosNrmClrTex3(GXAttrType attrType, s32 count) {
    // Clear all vertex descriptors, then enable the position/normal matrix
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

void LOD::UnkClass_80466348::setTexGenMtx2x4Field(UnkClass_80466348* texCoordId) {
    // Tex-gen: mtx2x4; the texcoord id is `texCoordId` and the source is the
    // address of field_0x4.
    GXSetTexCoordGen2((GXTexCoordID)texCoordId, GX_TG_MTX2x4, (GXTexGenSrc)&texCoordId->field_0x4, 0x3C, GX_DISABLE, 0x7D);
}

void LOD::UnkClass_80466348::setTexGenMtx3x4Nrm(UnkClass_80466348* texCoordId) {
    // Tex-gen: normal source, mtx3x4, normalized (texcoord id in `texCoordId`).
    GXSetTexCoordGen2((GXTexCoordID)texCoordId, GX_TG_MTX3x4, GX_TG_NRM, 0x1E, GX_ENABLE, 0x40);
}

void LOD::UnkClass_80466348::setTexGenMtx3x4Pos(UnkClass_80466348* texCoordId) {
    // Fixed tex-gen setup; the texcoord id is carried in via `texCoordId` (as in
    // setTexGenMtx2x4Field/BC which pass `texCoordId` straight to GXSetTexCoordGen2).
    GXSetTexCoordGen2((GXTexCoordID)texCoordId, GX_TG_MTX3x4, GX_TG_POS, 0x1E, GX_DISABLE, 0x7D);
}

// Matrix-upload helper: build the LOD pair matrix via the record dispatcher,
// upload it as tex-mtx 0x21, and bind tex-gen with the caller's texcoord id.
void LOD::UnkClass_80466348::loadTexMtxAndSetGen(UnkClass_80466348* texCoordId,
                                                   const UnkClass_8046368C* arg) {
    // Build the LOD matrix in a scratch buffer, upload it, and bind tex-gen.
    s32 index = arg->field_0x8;
    Mtx mtx;
    ((UnkClass_8046368C*)&mtx)->dispatchLodPair(index);
    GXLoadTexMtxImm(mtx, 0x21, GX_MTX_2x4);
    GXSetTexCoordGen2((GXTexCoordID)texCoordId, GX_TG_MTX2x4, (GXTexGenSrc)&texCoordId->field_0x4, 0x21,
                      GX_DISABLE, 0x7D);
}

void LOD::UnkClass_80466348::loadTexMtxImmPos() { GXLoadTexMtxImm((const float(*)[4])this, 30, GX_MTX_3x4); }

void LOD::UnkClass_80466348::loadTexMtxConcat() {
    // Concatenate the fixed LOD matrix with this object's matrix, then upload it.
    Mtx mtx;
    PSMTXConcat(sLodFixedTexMtx, (const f32(*)[4])this, mtx);
    GXLoadTexMtxImm(mtx, 30, GX_MTX_3x4);
}

// The object's leading bytes are the ambient colour (a GXColor view of the
// same memory the tex-gen/matrix uploaders use as a matrix); the retail
// ...Fv entry point receives it in r3 per the MWCC_CASES "Fv ABI note".
void LOD::UnkClass_80466348::setAmbColorScaled1(GXColor* color) {
    // Ambient color: each RGB byte is scaled by its own LUT factor and the
    // shared s16-derived scale, then clamped to 255; alpha is the raw latch.
    s32 r = (s32)(u8ToF_a638(color->r) * sAmbientScaleLut[0] * sAmbientIntensityScale);
    s32 g = (s32)(u8ToF_a638(color->g) * sAmbientScaleLut[1] * sAmbientIntensityScale);
    s32 b = (s32)(u8ToF_a638(color->b) * sAmbientScaleLut[2] * sAmbientIntensityScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorDirect(GXColor* color) {
    // Build the color-and-alpha ambient color from this object's RGB bytes and
    // the shared alpha latch, then emit it.
    GXColor out = { color->r, color->g, color->b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorScaled2(GXColor* color) {
    // Ambient color: each RGB byte is scaled by its own LUT factor and the
    // shared s16-derived scale, then clamped to 255; alpha is the raw latch.
    s32 r = (s32)(u8ToF_a638(color->r) * sAmbientAltScaleLut[0] * sAmbientIntensityScale);
    s32 g = (s32)(u8ToF_a638(color->g) * sAmbientAltScaleLut[1] * sAmbientIntensityScale);
    s32 b = (s32)(u8ToF_a638(color->b) * sAmbientAltScaleLut[2] * sAmbientIntensityScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorScaledAlpha1(GXColor* color) {
    // Ambient color: each RGB byte is scaled by its LUT factor and the shared
    // alpha-derived scale (A630 * latch * 806657E4), then clamped to 255;
    // alpha is the raw latch.
    f32 scale = lbl_eu_8066A630 * s32ToF_a628((s32)sAmbientAlpha);
    scale = scale * sAmbientIntensityScale;
    s32 r = (s32)(u8ToF_a638(color->r) * sAmbientScaleLut[0] * scale);
    s32 g = (s32)(u8ToF_a638(color->g) * sAmbientScaleLut[1] * scale);
    s32 b = (s32)(u8ToF_a638(color->b) * sAmbientScaleLut[2] * scale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorAlphaSimple(GXColor* color) {
    // Ambient color: each RGB byte is scaled by the alpha latch (converted
    // through s32->f32) times the shared A630 factor; alpha stays raw.
    f32 scale = lbl_eu_8066A630 * (f32)(s32)sAmbientAlpha;
    GXColor out = {
        (u8)(s32)((f32)color->r * scale),
        (u8)(s32)((f32)color->g * scale),
        (u8)(s32)((f32)color->b * scale),
        (u8)sAmbientAlpha,
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorScaledAlpha2(GXColor* color) {
    // Ambient color: each RGB byte is scaled by its LUT factor and the shared
    // alpha-derived scale (A630 * latch * 806657E4), then clamped to 255;
    // alpha is the raw latch.
    f32 scale = lbl_eu_8066A630 * s32ToF_a628((s32)sAmbientAlpha);
    scale = scale * sAmbientIntensityScale;
    s32 r = (s32)(u8ToF_a638(color->r) * sAmbientAltScaleLut[0] * scale);
    s32 g = (s32)(u8ToF_a638(color->g) * sAmbientAltScaleLut[1] * scale);
    s32 b = (s32)(u8ToF_a638(color->b) * sAmbientAltScaleLut[2] * scale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorWithAlpha1(UnkClass_80466348* obj) {
    // Ambient color: each RGB byte is scaled by its LUT factor and 806657E4,
    // then clamped to 255; alpha is the latch scaled by 80665808.
    s32 r = (s32)((f32)(u8)obj->field_0x0 * sAmbientScaleLut[0] * sAmbientIntensityScale);
    s32 g = (s32)((f32)(u8)obj->field_0x1 * sAmbientScaleLut[1] * sAmbientIntensityScale);
    s32 b = (s32)((f32)(u8)obj->field_0x2 * sAmbientScaleLut[2] * sAmbientIntensityScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = {
        (u8)r,
        (u8)g,
        (u8)b,
        (u8)(s32)((f32)(s32)sAmbientAlpha * sAmbientAlphaScale),
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorWithAlpha0(UnkClass_80466348* obj) {
    f32 conv = s32ToF_a628((s32)sAmbientAlpha);
    f32 scaled = conv * sAmbientAlphaScale;
    GXColor color = {
        obj->field_0x0,
        obj->field_0x1,
        obj->field_0x2,
        (u8)(s32)scaled,
    };
    GXSetChanAmbColor(GX_COLOR0A0, color);
}

void LOD::UnkClass_80466348::setAmbColorWithAlpha2(UnkClass_80466348* obj) {
    // Ambient color: each RGB byte is scaled by its LUT factor and 806657E4,
    // then clamped to 255; alpha is the latch scaled by 80665808.
    s32 r = (s32)((f32)(u8)obj->field_0x0 * sAmbientAltScaleLut[0] * sAmbientIntensityScale);
    s32 g = (s32)((f32)(u8)obj->field_0x1 * sAmbientAltScaleLut[1] * sAmbientIntensityScale);
    s32 b = (s32)((f32)(u8)obj->field_0x2 * sAmbientAltScaleLut[2] * sAmbientIntensityScale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = {
        (u8)r,
        (u8)g,
        (u8)b,
        (u8)(s32)((f32)(s32)sAmbientAlpha * sAmbientAlphaScale),
    };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorComposite1(GXColor* color) {
    // Ambient color: each RGB byte is scaled by its LUT factor and the shared
    // alpha-derived scale (80665808 * A630 * latch * 806657E4), then clamped
    // to 255; alpha is the raw latch.
    f32 scale = lbl_eu_8066A630 * s32ToF_a628((s32)sAmbientAlpha);
    scale = scale * sAmbientIntensityScale;
    scale = sAmbientAlphaScale * scale;
    s32 r = (s32)(u8ToF_a638(color->r) * sAmbientScaleLut[0] * scale);
    s32 g = (s32)(u8ToF_a638(color->g) * sAmbientScaleLut[1] * scale);
    s32 b = (s32)(u8ToF_a638(color->b) * sAmbientScaleLut[2] * scale);
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    GXColor out = { (u8)r, (u8)g, (u8)b, (u8)sAmbientAlpha };
    GXSetChanAmbColor(GX_COLOR0A0, out);
}

void LOD::UnkClass_80466348::setAmbColorComposite2(GXColor* color) {
    // Ambient color: each RGB byte is scaled by the alpha latch (converted
    // through s32->f32) times the A630 and 80665808 factors; alpha stays raw.
    f32 scale = lbl_eu_8066A630 * (f32)(s32)sAmbientAlpha;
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
    // Ambient color: each RGB byte is scaled by its LUT factor and the shared
    // alpha-derived scale (80665808 * A630 * latch * 806657E4), then clamped
    // to 255; alpha is the raw latch.
    f32 scale = lbl_eu_8066A630 * s32ToF_a628((s32)sAmbientAlpha);
    scale = scale * sAmbientIntensityScale;
    scale = sAmbientAlphaScale * scale;
    s32 r = (s32)(u8ToF_a638(color->r) * sAmbientAltScaleLut[0] * scale);
    s32 g = (s32)(u8ToF_a638(color->g) * sAmbientAltScaleLut[1] * scale);
    s32 b = (s32)(u8ToF_a638(color->b) * sAmbientAltScaleLut[2] * scale);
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

void LOD::UnkClass_80466348::setCurrentMtxCached() {
    // Cache the current-matrix value; only re-issue GXSetCurrentMtx when it changes.
    if ((s32)sCachedCurrentMtx != (s32)(u32)this) {
        sCachedCurrentMtx = (u32)this;
        GXSetCurrentMtx((u32)this);
    }
}

// --- static initializer (.ctors) ---
// .ctors static initializer: fill the LOD fog/color ramp (sLodFogRamp)
// from the shared sdata2 float constants.
//
// KNOWN CEILING: the retail .o registers sinit_804683E8 in .ctors, but as a
// plain C-linkage free function MWCC emits no .ctors entry, so the unit's
// single unmatched data slot (data 99.5%) is deferred (see CNReqtaskCheck).
extern "C" void sinit_804683E8() {
    float* ramp = sLodFogRamp;
    ramp[0] = 0.5f;
    ramp[1] = lbl_eu_8066A620;
    ramp[2] = lbl_eu_8066A620;
    ramp[3] = 0.5f;
    ramp[4] = lbl_eu_8066A620;
    ramp[5] = (-0.5f);
    ramp[6] = lbl_eu_8066A620;
    ramp[7] = 0.5f;
    ramp[8] = lbl_eu_8066A620;
    ramp[9] = lbl_eu_8066A620;
    ramp[10] = lbl_eu_8066A620;
    ramp[11] = lbl_eu_8066A624;
}
// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// unit monolib/src/lod/UnkClass_80466348
// foreign refs

extern u32 sLodRenderStateDispatchTable[118];

// [.data] 0x258 bytes align 8
extern "C" LodTexCoordSetup sLodTexCoordSetupTable[13] = { (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPosTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPosClrTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPosNrmTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPosNrmClrTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPosNrmTex2, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPosNrmClrTex2, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPosClrIndexed, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPnPosTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPnPosClrTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPnPosNrmTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPnPosNrmClrTex, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPnPosNrmTex3, (LodTexCoordSetup)&LOD::UnkClass_80466348::setupVtxDescPnPosNrmClrTex3 };
u32 sLodTevStageSetupTable[19] = { (u32)&LOD::UnkClass_80466348::tevStageTexRasc, (u32)&LOD::UnkClass_80466348::tevStageTexC0AlphaA0, (u32)&LOD::UnkClass_80466348::tevStageTexKonstC0, (u32)&LOD::UnkClass_80466348::tevStageTexKonstSubC0, (u32)&LOD::UnkClass_80466348::tevStageTexMulC0, (u32)&LOD::UnkClass_80466348::tevStageTexAlpha, (u32)&LOD::UnkClass_80466348::tevStageTexKonstOnly, (u32)&LOD::UnkClass_80466348::tevStageTexRascReg0, (u32)&LOD::UnkClass_80466348::tevStageTexRascReg1, (u32)&LOD::UnkClass_80466348::tevStageC0C1Tex, (u32)&LOD::UnkClass_80466348::tevStageC0C1TexAlpha, (u32)&LOD::UnkClass_80466348::tevStageC0TexAlphaBlend, (u32)&LOD::UnkClass_80466348::tevStageKonstTexReg1, (u32)&LOD::UnkClass_80466348::tevStageRascTexC0, (u32)&LOD::UnkClass_80466348::tevStageRascTexSubC0, (u32)&LOD::UnkClass_80466348::setAlphaCompareAlways, (u32)&LOD::UnkClass_80466348::setAlphaCompareGe80, (u32)&LOD::UnkClass_80466348::setAlphaCompareGe1, 0x00000000 };
u32 sLodRenderStateDispatchTable[118] = { (u32)&LOD::UnkClass_80466348::setTexGenMtx2x4Field, (u32)&LOD::UnkClass_80466348::setTexGenMtx3x4Nrm, (u32)&LOD::UnkClass_80466348::setTexGenMtx3x4Nrm, (u32)&LOD::UnkClass_80466348::setTexGenMtx3x4Nrm, (u32)&LOD::UnkClass_80466348::setTexGenMtx3x4Pos, (u32)&LOD::UnkClass_80466348::loadTexMtxAndSetGen, (u32)&LOD::UnkClass_80466348::setBlendModeNone, (u32)&LOD::UnkClass_80466348::setBlendModeBlend, (u32)&LOD::UnkClass_80466348::setBlendModeAdd, (u32)&LOD::UnkClass_80466348::setBlendModeReplace, (u32)&LOD::UnkClass_80466348::setBlendModeSubtract, 0x00000000, (u32)&LOD::UnkClass_80466348::setAmbColorScaled1, (u32)&LOD::UnkClass_80466348::setAmbColorDirect, (u32)&LOD::UnkClass_80466348::setAmbColorScaled2, (u32)&LOD::UnkClass_80466348::setAmbColorScaledAlpha1, (u32)&LOD::UnkClass_80466348::setAmbColorAlphaSimple, (u32)&LOD::UnkClass_80466348::setAmbColorScaledAlpha2, (u32)&LOD::UnkClass_80466348::setAmbColorWithAlpha1, (u32)&LOD::UnkClass_80466348::setAmbColorWithAlpha0, (u32)&LOD::UnkClass_80466348::setAmbColorWithAlpha2, (u32)&LOD::UnkClass_80466348::setAmbColorComposite1, (u32)&LOD::UnkClass_80466348::setAmbColorComposite2, (u32)&LOD::UnkClass_80466348::setAmbColorComposite3, (u32)&LOD::UnkClass_80466348::setColorChanRegReg1, (u32)&LOD::UnkClass_80466348::setColorChanRegReg2, (u32)&LOD::UnkClass_80466348::setColorChanRegReg1, (u32)&LOD::UnkClass_80466348::setColorChanRegVtx1, (u32)&LOD::UnkClass_80466348::setColorChanRegVtx2, (u32)&LOD::UnkClass_80466348::setColorChanRegVtx1, (u32)&LOD::UnkClass_80466348::setColorChanRegReg3, (u32)&LOD::UnkClass_80466348::setColorChanRegVtx3, (u32)&LOD::UnkClass_80466348::setColorChanDisable, (u32)&LOD::UnkClass_80466348::setAlphaChanReg, (u32)&LOD::UnkClass_80466348::setAlphaChanReg, (u32)&LOD::UnkClass_80466348::setAlphaChanReg, (u32)&LOD::UnkClass_80466348::setAlphaChanVtx, (u32)&LOD::UnkClass_80466348::setAlphaChanVtx, (u32)&LOD::UnkClass_80466348::setAlphaChanVtx, (u32)&LOD::UnkClass_80466348::setAlphaChanReg, (u32)&LOD::UnkClass_80466348::setAlphaChanVtx, (u32)&LOD::UnkClass_80466348::setAlphaChanVtx, 0x00000001, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000001, 0x00000002, 0x00000002, 0xFFFFFFFF, 0x4E573452, 0x3A466169, 0x6C656420, 0x61737365, 0x7274696F, 0x6E202128, 0x28753332, 0x29702026, 0x20307831, 0x66290000, 0x00000000, 0x6733645F, 0x72657374, 0x65785F61, 0x632E6800, 0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E, 0x6F742076, 0x616C6964, 0x2E000000, 0x00000000, 0x6733645F, 0x72657374, 0x65785F61, 0x632E6800, 0x4E573452, 0x3A466169, 0x6C656420, 0x61737365, 0x7274696F, 0x6E202128, 0x28753332, 0x29702026, 0x20307831, 0x66290000, 0x6733645F, 0x72657370, 0x6C74745F, 0x61632E68, 0x00000000, 0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E, 0x6F742076, 0x616C6964, 0x2E000000, 0x6733645F, 0x72657370, 0x6C74745F, 0x61632E68, 0x00000000, 0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E, 0x6F742076, 0x616C6964, 0x2E000000, 0x6733645F, 0x72657370, 0x6C74745F, 0x61632E68, 0x00000000, 0x00000000 };

