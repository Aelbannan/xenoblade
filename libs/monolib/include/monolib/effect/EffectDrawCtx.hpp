#pragma once

#include "monolib/scn/ExtendedTexObj.hpp"
#include <types.h>
#include <revolution/GX.h>

// Owner header for the effect fog (monolib/src/effect/EffectFog.cpp) and the
// effect draw context (monolib/src/effect/EffectDrawCtx.cpp).
class CScn;
struct ExtendedTexObj;
namespace ml {
struct CVec2;
}

// EffectFog.cpp
void pushEffectFog(int enable);

// Draw context built on the stack by the marker/overlay draw entry points
// (CLytBind.cpp, GradBands.cpp): the owning scene, the
// texture-work buffer allocated for the view rect, and the half-resolution
// flag.
struct CDrawCtx {
    CScn* mScene;       // 0x00 owning scene (tex-work manager at +0x6c)
    ExtendedTexObj* mTexBuf;  // 0x04 texture-work buffer
    u8 mHalfRes;        // 0x08 buffer is half the view size
};

// EffectDrawCtx.cpp
void snapTexCursor(CScn* desktop);
void restoreTexCursor(CScn* desktop);
void releaseEffectDrawTex(CDrawCtx* draw);
void initEffectDrawCtx(CDrawCtx* draw);
int setupEffectDrawCtx(CDrawCtx* draw, CScn* desktop, s32 halfRes);
void blitEffectViewRect(CDrawCtx* draw, GXTexMapID texMap, const ml::CVec2* scale);

// Blends the picture of the view over the screen, without depth test.
static inline void loadViewTexture(CDrawCtx* draw, s32 texMap) { // name-guess
    GXInitTexObjFilter(&draw->mTexBuf->mTexObj, GX_LINEAR, GX_LINEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXLoadTexObj(&draw->mTexBuf->mTexObj, (GXTexMapID)texMap);
}
