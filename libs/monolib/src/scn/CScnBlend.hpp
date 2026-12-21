#pragma once

#include <monolib/scn/CScnFilter.hpp>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CCol3.hpp"

// Blend color (RGBA, drawn as the flat quad color; alpha 0 skips the filter)
// plus the per-channel tint for the render-to-texture path. CCol3's nameless
// member aggregate makes MWCC struct-copy the tint via lwz/stw.
struct RectRegion {
    ml::CCol4 color;    // 0x38
    ml::CCol3 tint;     // 0x48
};


struct CScnBlend : public CScnFilter {
    CScnBlend();
    virtual ~CScnBlend();
    virtual void drawFilter(CScn* scene);

    void setRenderToTexture(int enable);  // mBlendFlags bit 0
    void setHalfSize(u32 enable);         // mBlendFlags bit 1

    u8 pad_18[0x38 - 0x18];
    RectRegion mRect;   // 0x38
    u8 mBlendFlags;     // 0x54 bit0: render-to-texture, bit1: halve target size
    u8 pad_55[3];
    u32 field_0x58;     // texture format passed to the tex-work allocator
    s32 field_0x5C;     // blend mode (compared against 3 for the two-stage path)
    u32 field_0x60;
    u32 field_0x64;
    u32 field_0x68;     // retail sizeof is 0x6C (scnLgtSetBlendBloom allocates 0x6C)
};
