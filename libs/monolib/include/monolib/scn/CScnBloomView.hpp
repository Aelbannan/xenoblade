#pragma once

#include "monolib/scn/CScnBloomBase.hpp"
#include "monolib/math/CVec3.hpp"

class CScn;

// Bloom post-process owned by CScnRootNw4r (0x94 bytes), bound to one view.
// name-guess: retail gives it no RTTI, so the class name is ours.
class CScnBloomView : public CScnBloomBase {
public:
    CScnBloomView(CScn* scene);
    ~CScnBloomView();

    void renderFullRes();
    void renderCached();
    void drawBlurPass(ExtendedTexObj* tex, ml::CRect16* rect);
    void renderHalfRes();

    CScn* mScene;           // 0x48 - owning scene
    ExtendedTexObj* mTexture; // 0x4C - current screen texture
    u8 mUnk50;              // 0x50
    u8 pad_51[3];
    ml::CCol4 mClearColor;  // 0x54 - clear/background color
    u8 mFlags;              // 0x64 - flags byte (bit 2: extra bloom pass)
    u8 pad_65[3];
    ml::CCol4 mBlurColor;   // 0x68 - blur tint color
    ml::CVec3 mBlurScale;   // 0x78 - blur offset scale (x/y/z)
    u32 mViewportX;         // 0x84
    u32 mViewportY;         // 0x88
    u32 mViewportW;         // 0x8C
    u32 mViewportH;         // 0x90
}; // size = 0x94
