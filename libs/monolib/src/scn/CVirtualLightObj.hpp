#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CRect16.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"
#include "libs/monolib/src/scn/CLightEnv.hpp"
#include <revolution/GX.h>

// name-guess: what a TEV stage puts out. Two names stand for their product.
enum LightTevColor {
    LIGHT_TEV_COLOR_RAS,
    LIGHT_TEV_COLOR_TEX,
    LIGHT_TEV_COLOR_RAS_TEX,
    LIGHT_TEV_COLOR_RAS_ALPHA,  // colour and alpha of the vertices
    LIGHT_TEV_COLOR_REG0_ALPHA, // GX_TEVREG0 and alpha of the vertices
    LIGHT_TEV_COLOR_PREV,
    LIGHT_TEV_COLOR_PREV_TEX
};
// name-guess
enum LightTevAlpha {
    LIGHT_TEV_ALPHA_RAS,
    LIGHT_TEV_ALPHA_TEX,
    LIGHT_TEV_ALPHA_RAS_TEX,
    LIGHT_TEV_ALPHA_PREV,
    LIGHT_TEV_ALPHA_PREV_TEX
};

// Screen-quad GX setup / draw helpers (CVirtualLightObj.cpp).
void setupLightVtxFormat(GXVtxFmt fmt, int mode);
void setupLightTevColor(GXTevStageID stage, int mode, GXTevRegID reg);
void setupLightTevAlpha(GXTevStageID stage, int mode, GXTevRegID reg);
void drawFlatQuad(const ml::CRect16* rect, const ml::CCol4* color);
void drawTexturedQuad(const ml::CRect16* rect, const ml::CCol4* color, const ml::CCol4* st);
