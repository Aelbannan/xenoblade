#include <harness_catalog.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"
#include "monolib/math/CVec2.hpp"

CVirtualLightObj::CVirtualLightObj() {
    mColor.r = 1.0f;
    mColor.g = 1.0f;
    mColor.b = 1.0f;
    mColor.a = 1.0f;
    mIntensity = 1.0f;
    mEnabled = 1;
    mTintLocked = 0;
    mTint.r = 1.0f;
    mTint.g = 1.0f;
    mTint.b = 1.0f;
    mTint.a = 1.0f;
    mType = TYPE_NONE;
    mField30 = -1;
}

ml::CCol4 CVirtualLightObj::getColor() const {
    if (mEnabled == 0) {
        return ml::CCol4::black;
    }
    return mColor * mTint * mIntensity;
}

f32 CVirtualLightObj::isLit() {
    if (mIntensity <= 0.0f) {
        return 0.0f;
    }
    if (0.0f == mTint.r && 0.0f == mTint.g && 0.0f == mTint.b) {
        return 0.0f;
    }
    if (0.0f == mColor.r && 0.0f == mColor.g && 0.0f == mColor.b) {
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
    case LIGHT_TEV_COLOR_RAS:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        break;
    case LIGHT_TEV_COLOR_TEX:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        break;
    case LIGHT_TEV_COLOR_RAS_TEX:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
        break;
    case LIGHT_TEV_COLOR_RAS_ALPHA:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
        break;
    case LIGHT_TEV_COLOR_REG0_ALPHA:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_RASA, GX_CC_C0, GX_CC_ZERO);
        break;
    case LIGHT_TEV_COLOR_PREV:
        GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        break;
    case LIGHT_TEV_COLOR_PREV_TEX:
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
    case LIGHT_TEV_ALPHA_RAS:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        break;
    case LIGHT_TEV_ALPHA_TEX:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        break;
    case LIGHT_TEV_ALPHA_RAS_TEX:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        break;
    case LIGHT_TEV_ALPHA_PREV:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        break;
    case LIGHT_TEV_ALPHA_PREV_TEX:
        GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, reg);
        GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        break;
    }
}
// ---------------------------------------------------------------------------
// putVertex (name guess): one quad vertex at z = 0 with the colour as RGBA8,
// and the same with a texture coordinate.
// ---------------------------------------------------------------------------
static inline void putVertex(s16 x, s16 y, const ml::CCol4* color) {
    GXPosition3s16(x, y, 0);
    GXColor4u8((u8)(255.0f * color->r), (u8)(255.0f * color->g), (u8)(255.0f * color->b),
               (u8)(255.0f * color->a));
}

static inline void putVertex(s16 x, s16 y, const ml::CCol4* color, const ml::CVec2& uv) {
    putVertex(x, y, color);
    GXTexCoord2f32(uv.x, uv.y);
}

// ---------------------------------------------------------------------------
// drawFlatQuad: draw a flat quad (4 vertices, fmt 0) covering the rect
// (x, y, w, h) at z = 0, colored with the scaled RGBA color. Position is
// written as s16 triples and color as 4 u8 bytes into the GX FIFO pipe.
// ---------------------------------------------------------------------------
void drawFlatQuad(const ml::CRect16* rect, const ml::CCol4* color) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    putVertex(rect->getLeft(), rect->getTop(), color);
    putVertex(rect->getRight(), rect->getTop(), color);
    putVertex(rect->getRight(), rect->getBottom(), color);
    putVertex(rect->getLeft(), rect->getBottom(), color);
}
// ---------------------------------------------------------------------------
// drawTexturedQuad: draw a textured quad (4 vertices, fmt 0) covering the rect
// (x, y, w, h) at z = 0, colored with the scaled RGBA color and UVs taken
// from the four texture coordinates (u0, v0, u1, v1).
// ---------------------------------------------------------------------------
void drawTexturedQuad(const ml::CRect16* rect, const ml::CCol4* color, const ml::CCol4* st) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    putVertex(rect->getLeft(), rect->getTop(), color, ml::CVec2(st->r, st->g));
    putVertex(rect->getRight(), rect->getTop(), color, ml::CVec2(st->b, st->g));
    putVertex(rect->getRight(), rect->getBottom(), color, ml::CVec2(st->b, st->a));
    putVertex(rect->getLeft(), rect->getBottom(), color, ml::CVec2(st->r, st->a));
}
