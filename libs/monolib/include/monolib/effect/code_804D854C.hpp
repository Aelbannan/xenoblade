#pragma once

#include <types.h>
#include <revolution/GX.h>

// Owner header for the effect fog (monolib/src/effect/code_804D854C.cpp) and the
// effect draw context (monolib/src/effect/code_804D8B28.cpp).
class CScn;
struct ExtendedTexObj;
namespace ml {
struct CVec2;
}

// code_804D854C.cpp
void pushEffectFog(int enable);

// Draw context built on the stack by the marker/overlay draw entry points
// (code_804EE558.cpp, code_804F0258.cpp): the owning scene, the
// texture-work buffer allocated for the view rect, and the half-resolution
// flag.
struct CDrawCtx {
    CScn* mScene;       // 0x00 owning scene (tex-work manager at +0x6c)
    ExtendedTexObj* mTexBuf;  // 0x04 texture-work buffer
    u8 mHalfRes;        // 0x08 buffer is half the view size
};

// code_804D8B28.cpp
void snapTexCursor(CScn* desktop);
void restoreTexCursor(CScn* desktop);
void releaseEffectDrawTex(CDrawCtx* draw);
void initEffectDrawCtx(CDrawCtx* draw);
int setupEffectDrawCtx(CDrawCtx* draw, CScn* desktop, s32 halfRes);
void blitEffectViewRect(CDrawCtx* draw, GXTexMapID texMap, const ml::CVec2* scale);
