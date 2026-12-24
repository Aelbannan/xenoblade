#pragma once

#include <types.h>
#include <revolution/gx/GXTypes.h>

// S10 TEV colour wrapper used by UI pane-colour globals and locals.
struct CColorS10 : public GXColorS10 {
    CColorS10() {}
    CColorS10(u32 rgba);
    CColorS10(s16 _r, s16 _g, s16 _b, s16 _a) {
        a = _a;
        b = _b;
        g = _g;
        r = _r;
    }
    CColorS10(const GXColorS10& rhs) : GXColorS10(rhs) {}
    CColorS10& operator=(const GXColorS10& rhs) {
        GXColorS10::operator=(rhs);
        return *this;
    }
};

// Lean public header for the colour helper defined in kyoshin/CItemBoxGrid.cpp.
// Single canonical declaration -- do NOT re-declare it anywhere else (C
// linkage: a second declaration with different parameter types is a hard
// "illegal function overloading" error). Retail name is unmangled.
extern "C" {

// Copies the four s16 channels of a TEV colour (halfword by halfword). The source
// is a reference: callers pass the by-value result of PaneMatGetS16Quad directly.
void CopyVec4s(GXColorS10& dst, const GXColorS10& src);

} // extern "C"
