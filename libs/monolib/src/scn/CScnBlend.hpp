#pragma once

#include <monolib/scn/CScnFilter.hpp>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CCol3.hpp"

// Blend color (RGBA, drawn as the flat quad color; alpha 0 skips the filter)
// plus the per-channel tint for the render-to-texture path.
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
    u32 mTexFormat;     // 0x58 of the copy of the view
    s32 mBlendType;     // 0x5C
    u32 mBlendSrc;      // 0x60
    u32 mBlendDst;      // 0x64
    u32 mBlendOp;       // 0x68
};
