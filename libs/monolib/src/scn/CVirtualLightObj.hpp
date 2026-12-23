#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CRect16.hpp"
#include "monolib/scn/CVirtualLightObj.hpp"
#include "libs/monolib/src/scn/CLightEnv.hpp"
#include <revolution/GX.h>

// Screen-quad GX setup / draw helpers (CVirtualLightObj.cpp).
void setupLightVtxFormat(GXVtxFmt fmt, int mode);
void setupLightTevColor(GXTevStageID stage, int mode, GXTevRegID reg);
void setupLightTevAlpha(GXTevStageID stage, int mode, GXTevRegID reg);
void drawFlatQuad(const ml::CRect16* rect, const ml::CCol4* color);
void drawTexturedQuad(const ml::CRect16* rect, const ml::CCol4* color, const ml::CCol4* st);
