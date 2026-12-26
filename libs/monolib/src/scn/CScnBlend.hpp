#pragma once

#include <monolib/scn/CScnFilter.hpp>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CCol3.hpp"

// Colour of the quad (alpha 0 skips the filter), and the tint that is taken from the picture when it
// is drawn through a texture. (name-guess)
struct BlendColors {
    ml::CCol4 color;    // 0x38
    ml::CCol3 tint;     // 0x48
};


// name-guess
enum BlendFlag {
    BLEND_TO_TEXTURE = 0x1,
    BLEND_HALF_SIZE = 0x2
};

struct CScnBlend : public CScnFilter {
    CScnBlend();
    virtual ~CScnBlend();
    virtual void drawFilter(CScn* scene);

    void setRenderToTexture(int enable);
    void setHalfSize(u32 enable);

    u8 pad_18[0x38 - 0x18];
    BlendColors mColors;   // 0x38
    u8 mBlendFlags;     // 0x54 BlendFlag
    u8 pad_55[3];
    u32 mTexFormat;     // 0x58 of the copy of the view
    s32 mBlendType;     // 0x5C
    u32 mBlendSrc;      // 0x60
    u32 mBlendDst;      // 0x64
    u32 mBlendOp;       // 0x68
};
