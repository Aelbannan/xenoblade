// Auto-scaffolded catalog TU for monolib/src/scn/CVirtualLightObj
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"

// ---------------------------------------------------------------------------
// CVirtualLightObj constructor: default light state - white color, unit
// intensity, disabled slot index (-1).
// ---------------------------------------------------------------------------
CVirtualLightObj::CVirtualLightObj() {
    mColor.r = 1.0f;
    mColor.g = 1.0f;
    mColor.b = 1.0f;
    mColor.a = 1.0f;
    mIntensity = 1.0f;
    mByte18 = 1;
    mByte19 = 0;
    mTint.r = 1.0f;
    mTint.g = 1.0f;
    mTint.b = 1.0f;
    mTint.a = 1.0f;
    mField2C = 0;
    mField30 = -1;
}

// ---------------------------------------------------------------------------
// Resolve the virtual light's current color (returned by value). Lights whose type byte
// is 0 use the static black color; otherwise the two color triples (ambient
// at +0x04, diffuse at +0x1C) are scaled by the intensity at +0x14 and the
// alpha is the product of +0x10 and +0x28.
// ---------------------------------------------------------------------------
ml::CCol4 CVirtualLightObj::getColor() {
    if (mByte18 == 0) {
        return ml::CCol4::black;
    }
    return mColor * mTint * mIntensity;
}

// ---------------------------------------------------------------------------
// Query whether this virtual light still carries its default (white) state.
// Returns the "default" sentinel while the color fields are untouched, and
// the "white" sentinel once any field has been customized.
// ---------------------------------------------------------------------------
f32 CVirtualLightObj::getSentinel() {
    if (mIntensity <= 0.0f) {
        return 0.0f;
    }
    if (0.0f == mTint.r &&
        0.0f == mTint.g &&
        0.0f == mTint.b) {
        return 0.0f;
    }
    if (0.0f == mColor.r &&
        0.0f == mColor.g &&
        0.0f == mColor.b) {
        return 0.0f;
    }
    return 1.0f;
}

// ---------------------------------------------------------------------------
// setupLightVtxFormat: configure the GX vertex description / attribute formats for
// the given vertex format. Always enables POS and CLR0 as direct data; mode 1
// additionally enables TEX0, mode 2 additionally enables TEX0 and TEX1.
// ---------------------------------------------------------------------------
void setupLightVtxFormat(GXVtxFmt fmt, int mode) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    switch (mode) {
    case 0:
        GXSetVtxAttrFmt(fmt, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        break;
    case 1:
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(fmt, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        break;
    case 2:
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXSetVtxAttrFmt(fmt, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(fmt, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        break;
    }
}
// ---------------------------------------------------------------------------
// setupLightTevColor: configure a TEV stage's color combine op and inputs for one
// of seven blend modes. All modes use ADD with zero bias/scale, clamped; only
// the color input register combination differs per mode.
// ---------------------------------------------------------------------------
void setupLightTevColor(GXTevStageID stage, int mode, GXTevRegID reg) {
    switch (mode) {
    case 0:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        break;
    case 1:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        break;
    case 2:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
        break;
    case 3:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
        break;
    case 4:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASA, GX_CC_C0, GX_CC_ZERO);
        break;
    case 5:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        break;
    case 6:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        break;
    }
}
// ---------------------------------------------------------------------------
// setupLightTevAlpha: configure a TEV stage's alpha combine op and inputs for one
// of five blend modes. All modes use ADD with zero bias/scale, clamped; only
// the alpha input register combination differs per mode.
// ---------------------------------------------------------------------------
void setupLightTevAlpha(GXTevStageID stage, int mode, GXTevRegID reg) {
    switch (mode) {
    case 0:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        break;
    case 1:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        break;
    case 2:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        break;
    case 3:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        break;
    case 4:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        break;
    }
}
// ---------------------------------------------------------------------------
// drawFlatQuad: draw a flat quad (4 vertices, fmt 0) covering the rect
// (x, y, w, h) at z = 0, colored with the scaled RGBA color. Position is
// written as s16 triples and color as 4 u8 bytes into the GX FIFO pipe.
// ---------------------------------------------------------------------------
void drawFlatQuad(const ml::CRect16* rect, const ml::CCol4* color) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3s16(rect->getLeft(), rect->getTop(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
    GXPosition3s16(rect->getRight(), rect->getTop(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
    GXPosition3s16(rect->getRight(), rect->getBottom(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
    GXPosition3s16(rect->getLeft(), rect->getBottom(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
}
// ---------------------------------------------------------------------------
// drawTexturedQuad: draw a textured quad (4 vertices, fmt 0) covering the rect
// (x, y, w, h) at z = 0, colored with the scaled RGBA color and UVs taken
// from the four texture coordinates (u0, v0, u1, v1).
// ---------------------------------------------------------------------------
void drawTexturedQuad(const ml::CRect16* rect, const ml::CCol4* color, const ml::CCol4* st) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    // Per-vertex texture coordinates: (u0,v0), (u1,v0), (u1,v1), (u0,v1).
    // MWCC materializes this array on the stack (retail keeps the dead stores)
    // while writing the FIFO from the register copies.
    f32 uv[8];
    uv[0] = st->r;
    uv[1] = st->g;
    uv[2] = st->b;
    uv[3] = st->g;
    GXPosition3s16(rect->getLeft(), rect->getTop(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
    GXTexCoord2f32(uv[0], uv[1]);
    GXPosition3s16(rect->getRight(), rect->getTop(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
    GXTexCoord2f32(uv[2], uv[3]);
    uv[4] = st->b;
    uv[5] = st->a;
    uv[6] = st->r;
    uv[7] = st->a;
    GXPosition3s16(rect->getRight(), rect->getBottom(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
    GXTexCoord2f32(uv[4], uv[5]);
    GXPosition3s16(rect->getLeft(), rect->getBottom(), 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
    GXTexCoord2f32(uv[6], uv[7]);
}
