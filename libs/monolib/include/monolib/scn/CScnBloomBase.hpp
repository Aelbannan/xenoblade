#pragma once

#include <types.h>
#include <revolution/GX.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CRect16.hpp"

class CScnTexWorkMan;
struct ExtendedTexObj;

// Bloom parameters shared by the scene-filter bloom (CScnBloom) and the
// scene-root bloom (CScnBloomView). Not polymorphic: retail gives it RTTI only
// as a listed base of CScnBloom, with an empty base list of its own.
class CScnBloomBase {
public:
    CScnBloomBase();
    ~CScnBloomBase();

    void initParams();
    int extractBright(CScnTexWorkMan* work, ExtendedTexObj** bufs, int maxBufs, const ml::CRect16* rect,
                      u32 cutLevels);

    ml::CCol4 mColor;    // 0x00 colour of the bloom layers
    u8 mMinLevel;        // 0x10 grey levels kept by the bright pass (name-guess)
    u8 mMaxLevel;        // 0x11
    u8 pad_12[2];
    u32 mTexFormat;      // 0x14
    u32 mMinFilter;      // 0x18
    u32 mMagFilter;      // 0x1C
    u8 mFourTap;         // 0x20 blur with four samples instead of one
    u8 mPassNum;         // 0x21 number of blurred copies, each half the size of the last
    u8 pad_22[2];
    f32 mBlurStep;       // 0x24 distance of the samples, in pixels
    u32 mBlurTexFormat;  // 0x28
    u32 mBlurMinFilter;  // 0x2C
    s32 mBlurMagFilter;  // 0x30
    s32 mBlendType;      // 0x34
    u32 mBlendSrc;       // 0x38
    u32 mBlendDst;       // 0x3C
    u32 mBlendOp;        // 0x40
    u32 mTileDivisor;    // 0x44 size of the first copy: screen size / mTileDivisor
}; // size = 0x48
