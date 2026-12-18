#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"

// Texture-matrix source for the effect draw entry points (drawGradBands,
// drawGradQuad, blitTexQuad, drawMarkerEntry): the bound texture, its texgen
// index (negative: none) and wrap mode, plus the texture scroll/repeat the
// draw workers turn into the 2x4 texture matrix built in place at 0x24.
// The node-walk renderers in code_804CC2B8 build one on the stack.
struct TexMtxSrc {
    // Default source: no wrap, zero scroll, unit repeat.
    void init(void* tex, s8 index) {
        mTex = tex;
        mIndex = index;
        mWrap = 0;
        mTrans.set(0.0f, 0.0f, 0.0f);
        mScale.set(1.0f, 1.0f, 0.0f);
    }

    // Texture scroll from a UV pair.
    void setTrans(const f32* uv) {
        mTrans.set(uv[0], uv[1], 0.0f);
    }

    void* mTex;       // 0x00
    s8 mIndex;        // 0x04
    u32 mWrap;        // 0x08 SchedTexLoadCached wrap mode
    ml::CVec3 mTrans; // 0x0C texture scroll
    ml::CVec3 mScale; // 0x18 texture repeat
    Mtx mMtx;         // 0x24
};

// Draw size: only the extent at +0xC is read by the draw entry points.
struct TexDrawSize {
    u8 pad_0x00[0x0c];
    f32 field_0x0c;
};
