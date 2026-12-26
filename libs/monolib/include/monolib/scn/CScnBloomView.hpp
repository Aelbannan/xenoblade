#pragma once

#include "monolib/scn/CScnBloomBase.hpp"
#include "monolib/math/CVec3.hpp"

class CScn;

// Bloom post-process owned by CScnRootNw4r (0x94 bytes), bound to one view.
// name-guess: retail gives it no RTTI, so the class name is ours.
class CScnBloomView : public CScnBloomBase {
public:
    // name-guess
    enum Flag {
        FLAG_ON = 0x1,
        FLAG_BLUR_PASS = 0x4
    };

    CScnBloomView(CScn* scene);
    ~CScnBloomView();

    // name-guess: take the finished picture away; draw the bloom of what is drawn after that;
    // only the blur pass, over the picture.
    void captureScreen();
    void drawBloom();
    void drawBlurPass(ExtendedTexObj* tex, ml::CRect16* rect);
    void drawBlurOnly();

    CScn* mScene;              // 0x48
    ExtendedTexObj* mTexture;  // 0x4C the picture, from captureScreen to drawBloom
    u8 mUnk50;                 // 0x50
    u8 pad_51[3];
    ml::CCol4 mClearColor;     // 0x54 clear colour to restore
    u8 mFlags;                 // 0x64
    u8 pad_65[3];
    ml::CCol4 mBlurColor;      // 0x68 blur pass
    ml::CVec3 mBlurTint;       // 0x78
    u32 mBlurBlendType;        // 0x84
    u32 mBlurBlendSrc;         // 0x88
    u32 mBlurBlendDst;         // 0x8C
    u32 mBlurBlendOp;          // 0x90
}; // size = 0x94
