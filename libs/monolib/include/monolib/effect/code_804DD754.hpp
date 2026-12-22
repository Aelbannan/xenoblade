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
