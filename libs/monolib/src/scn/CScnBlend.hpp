#pragma once

#include <monolib/scn/CScnFilter.hpp>
#include "monolib/math/CCol4.hpp"

// Blend color (RGBA, drawn as the flat quad color; alpha 0 skips the filter)
// plus the per-channel tint for the render-to-texture path. Anonymous
// aggregates make MWCC struct-copy it via lwz/stw.
struct RectRegion {
    ml::CCol4 color;    // 0x38
    struct {
        f32 tR;         // 0x48
        f32 tG;         // 0x4C
        f32 tB;         // 0x50
    };
};

struct CScnFilterHost;

struct CScnBlend : public CScnFilter {
    CScnBlend();
    virtual ~CScnBlend();
    virtual void drawFilter(CScnFilterHost* host);

    u8 pad_18[0x38 - 0x18];
    RectRegion mRect;   // 0x38
    u8 mFlags;          // 0x54 bit0: render-to-texture, bit1: halve target size
    u8 pad_55[3];
    u32 field_0x58;     // texture format passed to the tex-work allocator
    s32 field_0x5C;     // blend mode (compared against 3 for the two-stage path)
    u32 field_0x60;
    u32 field_0x64;
    u32 field_0x68;     // retail sizeof is 0x6C (scnLgtSetBlendBloom allocates 0x6C)
};
