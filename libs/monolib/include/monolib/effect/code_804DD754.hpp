#pragma once

#include <types.h>

// One degree of a sin/cos table: the value at that degree and the slope to the
// next one, so fractional degrees are linearly interpolated.
struct CESinCosEntry {
    f32 value;
    f32 delta;
};

extern CESinCosEntry sGradSinTable[360];
extern CESinCosEntry sCosTable[360];

// Fills both tables.
extern "C" void CEBuildSinCos(void);

// Sine and cosine from the one-degree tables, interpolated.
static inline f32 sinTbl(f32 rad) {
    f32 deg = rad * 57.29578f;
    s32 whole = (s32)deg;
    s32 index = whole % 360;
    f32 frac = deg - whole;
    if (index < 0) index += 360;
    return frac * sGradSinTable[index].delta + sGradSinTable[index].value;
}

static inline f32 cosTbl(f32 rad) {
    f32 deg = rad * 57.29578f;
    s32 whole = (s32)deg;
    s32 index = whole % 360;
    f32 frac = deg - whole;
    if (index < 0) index += 360;
    return frac * sCosTable[index].delta + sCosTable[index].value;
}
