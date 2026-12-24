#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>

// LOD fade / colour-factor state setters.
void setLodFadeAlpha(s32 value);
void scaleLodFadeAlpha(f32 scale);
void setLodColorFactor(s32 value);

// LOD material/vertex-format state setters.
struct LodTexSel;
namespace LOD {
class LODElemDraw;
// GX state of the draw code (name-guess). Most of them are entries of the tables in
// code_804645CC.cpp, which a LodStateRec or LodTexSel indexes.
struct LODGXState {
    static void setColorChanRegReg1();
    static void setColorChanRegReg2();
    static void setColorChanRegVtx1();
    static void setColorChanRegVtx2();
    static void setColorChanRegReg3();
    static void setColorChanRegVtx3();
    static void setColorChanDisable();
    static void setAlphaChanVtx();
    static void setAlphaChanReg();
    static u32 tevStageTexRasc(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexC0AlphaA0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexKonstC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexKonstSubC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexMulC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexAlpha(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexKonstOnly(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexRascReg0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageTexRascReg1(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageC0C1Tex(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageC0C1TexAlpha(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageC0TexAlphaBlend(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageKonstTexReg1(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageRascTexC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
    static u32 tevStageRascTexSubC0(GXTevStageID stage, GXTevRegID out, GXTevScale scale, GXTevKColorSel sel);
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
    static void setTexGenMtx2x4Field(GXTexCoordID coord, const LodTexSel* sel);
    static void setTexGenMtx3x4Nrm(GXTexCoordID coord, const LodTexSel* sel);
    static void setTexGenMtx3x4Pos(GXTexCoordID coord, const LodTexSel* sel);
    static void loadTexMtxAndSetGen(GXTexCoordID coord, const LodTexSel* sel);
    static void loadTexMtxImmPos(const Mtx mtx);
    static void loadTexMtxConcat(const Mtx mtx);
    static void setAmbColorScaled1(GXColor* color);
    static void setAmbColorDirect(GXColor* color);
    static void setAmbColorScaled2(GXColor* color);
    static void setAmbColorScaledAlpha1(GXColor* color);
    static void setAmbColorAlphaSimple(GXColor* color);
    static void setAmbColorScaledAlpha2(GXColor* color);
    static void setAmbColorWithAlpha1(GXColor* color);
    static void setAmbColorWithAlpha0(GXColor* color);
    static void setAmbColorWithAlpha2(GXColor* color);
    static void setAmbColorComposite1(GXColor* color);
    static void setAmbColorComposite2(GXColor* color);
    static void setAmbColorComposite3(GXColor* color);
    static void setTevSwapRedAlpha();
    static void setTevSwapIdentity();
    static void setCurrentMtxCached(s32 mtx);
};
}
