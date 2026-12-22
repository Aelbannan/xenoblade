// Sin/cos degree tables for the effect matrix utilities, plus the effect
// system's paired-single vector lerps.

#include <harness_catalog.h>
#include <monolib/math/CVec3.hpp>
#include <monolib/math/CVec4.hpp>
#include "monolib/effect/code_804DB938.hpp"
#include "monolib/effect/code_804DD754.hpp"
#include <math.h>

CESinCosEntry sGradSinTable[360];
CESinCosEntry sCosTable[360];

// ---------------------------------------------------------------------------
// Sin/cos table initializer: fill value = sin/cos(i degrees) for every
// integer degree and delta = value[i+1] - value[i] (wrapping 359 -> 0).
// ---------------------------------------------------------------------------

extern "C" void CEBuildSinCos(void) {
    f32 prevSin;
    f32 prevCos;
    int i;
    for (i = 0; i < 360; i++) {
        sGradSinTable[i].value = (f32)sin(0.017453292f * (f32)i);
        sCosTable[i].value = (f32)cos(0.017453292f * (f32)i);
        if (i != 0) {
            sGradSinTable[i - 1].delta = sGradSinTable[i].value - prevSin;
            sCosTable[i - 1].delta = sCosTable[i].value - prevCos;
        }
        prevSin = sGradSinTable[i].value;
        prevCos = sCosTable[i].value;
    }
    sGradSinTable[359].delta = sGradSinTable[0].value - prevSin;
    sCosTable[359].delta = sCosTable[0].value - prevCos;
}

// ---------------------------------------------------------------------------
// Paired-single vector lerps: out = a + (b - a) * t.  The retail bodies are
// psq_l/ps_sub/ps_madds0 kernels that MWCC cannot emit from scalar C++ (the
// auto-vectorizer keeps lfs/fsubs/fmadds), so the Wii/MWCC build ships the
// retail kernel via the isolated PS backend; the scalar lerp below is the
// PC/NONMATCHING fallback.
// ---------------------------------------------------------------------------

#include "monolib/effect/code_804DD754_ps.inl"
