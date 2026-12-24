#pragma once

#include <types.h>
#include <revolution/gx/GXTypes.h>

// S10 TEV colour wrapper used by UI pane-colour globals and locals.
struct CColorS10 : public GXColorS10 {
    CColorS10() {}
    CColorS10(u32 rgba) {
        a = rgba & 0xFF;
        b = (rgba >> 8) & 0xFF;
        g = (rgba >> 16) & 0xFF;
        r = (rgba >> 24) & 0xFF;
    }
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
