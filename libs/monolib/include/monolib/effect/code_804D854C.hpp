#pragma once

#include <types.h>
#include <revolution/GX.h>

// Owner header for monolib/src/effect/code_804D854C.cpp: the effect draw
// context and its fog / texture-work helpers.
class CScn;
struct ExtendedTexObj;
namespace ml {
struct CVec2;
}

// Draw context built on the stack by the marker/overlay draw entry points
// (code_804EE558.cpp, code_804F0258.cpp): the owning scene, the
// texture-work buffer allocated for the view rect, and the half-resolution
// flag.
struct CDrawCtx {
    CScn* mScene;       // 0x00 owning scene (tex-work manager at +0x6c)
    ExtendedTexObj* mTexBuf;  // 0x04 texture-work buffer
    u8 mHalfRes;        // 0x08 buffer is half the view size
};

void snapTexCursor(CScn* desktop);
void restoreTexCursor(CScn* desktop);
void pushEffectFog(int type, int flag);
void releaseEffectDrawTex(CDrawCtx* draw);
void initEffectDrawCtx(CDrawCtx* draw);
int setupEffectDrawCtx(CDrawCtx* draw, CScn* desktop, void* material);
void blitEffectViewRect(CDrawCtx* draw, GXTexMapID texMap, const ml::CVec2* scale);
