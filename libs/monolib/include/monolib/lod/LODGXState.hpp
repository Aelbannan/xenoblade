#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>

// LOD fade / colour-factor state setters.
void setLodFadeAlpha(s32 value);
void scaleLodFadeAlpha(f32 scale);
void setLodElementAlpha(s32 value);

// LOD material/vertex-format state setters.
struct LodTexSel;
namespace LOD {
class LODElemDraw;
// GX state of the draw code (name-guess). Most of them are entries of the tables in
// LODGXState.cpp, which a LodStateRec or LodTexSel indexes.
struct LODGXState {
    static void setColorChanMap();
    static void setColorChanMapAmbient();
    static void setColorChanMapVtx();
    static void setColorChanMapAmbientVtx();
    static void setColorChanIndoor();
    static void setColorChanIndoorVtx();
    static void setColorChanUnlit();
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
    static void setBlendModeMultiply();
    static void setBlendModeSubtract();
    static void setTexGenTexCoord(GXTexCoordID coord, const LodTexSel* sel);
    static void setTexGenEnvMap(GXTexCoordID coord, const LodTexSel* sel);
    static void setTexGenProjected(GXTexCoordID coord, const LodTexSel* sel);
    static void setTexGenAnimated(GXTexCoordID coord, const LodTexSel* sel);
    static void loadEnvMapTexMtx(const Mtx mtx);
    static void loadProjectedTexMtx(const Mtx mtx);
    static void setAmbColorMap(GXColor* color);
    static void setAmbColorPlain(GXColor* color);
    static void setAmbColorIndoor(GXColor* color);
    static void setAmbColorMapDark(GXColor* color);
    static void setAmbColorPlainDark(GXColor* color);
    static void setAmbColorIndoorDark(GXColor* color);
    static void setAmbColorMapAlpha(GXColor* color);
    static void setAmbColorPlainAlpha(GXColor* color);
    static void setAmbColorIndoorAlpha(GXColor* color);
    static void setAmbColorMapAlphaDark(GXColor* color);
    static void setAmbColorPlainAlphaDark(GXColor* color);
    static void setAmbColorIndoorAlphaDark(GXColor* color);
    static void setTevSwapRedAlpha();
    static void setTevSwapIdentity();
    static void setCurrentMtxCached(s32 mtx);
};
}
