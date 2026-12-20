#pragma once

#include <types.h>
#include <revolution/GX.h>

typedef void (*LodTexCoordSetup)(s32, s32);

// LOD fade / colour-factor state setters (defined in code_804645CC.cpp).
void setLodFadeAlpha(s32 value);
void scaleLodFadeAlpha(f32 scale);
void setLodColorFactor(s32 value);
extern "C" LodTexCoordSetup sLodTexCoordSetupTable[];

// LOD material/vertex-format state setters (defined in code_804645CC.cpp).
namespace LOD {
class UnkClass_8046368C;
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
    static void setCurrentMtxCached(s32 mtx);
};
}
