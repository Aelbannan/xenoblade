#pragma once

#include <types.h>
#include <revolution/GX.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/core/CViewFrame.hpp" // ml::CRect

// Opaque render-work object (CScnTexWorkMan instance) that the bloom code only
// forwards to the texture-work helpers; no fields are accessed here.
struct CTexWorkObj;

// Bloom parameters shared by the scene-filter bloom (CScnBloom) and the
// scene-root bloom (CScnBloomView). Not polymorphic: retail gives it RTTI only
// as a listed base of CScnBloom, with an empty base list of its own.
class CScnBloomBase {
public:
    CScnBloomBase();
    ~CScnBloomBase();

    void initParams();
    int extractBright(CTexWorkObj* work, GXTexObj** bufs, int maxBufs, ml::CRect* rect,
                      u32 flag);

    ml::CCol4 mColor;       // 0x00
    u8 mBlendMode;          // 0x10
    u8 mFilterType;         // 0x11
    u8 pad_12[2];
    u32 mTexFormat;         // 0x14 - texture format id passed to TexMan_AllocBuffer_0208
    u32 mUnk18;             // 0x18
    u32 mUnk1C;             // 0x1C
    u8 mEnabled;            // 0x20
    u8 mRenderMode;         // 0x21
    u8 pad_22[2];
    f32 mThreshold;         // 0x24
    u32 mBlurSamples;       // 0x28
    u32 mUnk2C;             // 0x2C
    s32 mUnk30;             // 0x30
    s32 mUnk34;             // 0x34 (signed: compared with cmpwi against 3)
    u32 mUnk38;             // 0x38
    u32 mUnk3C;             // 0x3C
    u32 mUnk40;             // 0x40
    u32 mUnk44;             // 0x44
}; // size = 0x48

// Texture-work and TEV helpers the bloom TUs call (retail C-linkage names).
extern "C" {
void TexMan_SnapCursor_0314(CTexWorkObj* obj);
GXTexObj* TexMan_AllocBuffer_0208(CTexWorkObj* obj, u16 w, u16 h, u32 fmt);
void TexMan_ReleaseArg_02D8(void* self, void* arg);
void TexObj_BlitViewRect(GXTexObj* tex, int p2, int p3);
void TexObj_BlitRect(GXTexObj* tex, ml::CRect* rect, u8 p3, u8 p4);
void setupLightTevColor(int a, int b, int c);
void setupLightTevAlpha(int a, int b, int c);
void setupLightVtxFormat(int a, int b);
void drawTexturedQuad(ml::CRect* rect, ml::CCol4* p2, ml::CCol4* p3);
}
