#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <revolution/GX.h>
#include "monolib/math/CVec3.hpp"

// Texture-matrix source for the effect draw entry points (drawGradBands,
// drawGradQuad, blitTexQuad, drawMarkerEntry): the bound texture, its texgen
// index (negative: none) and wrap mode, plus the texture scroll/repeat the
// draw workers turn into the 2x4 texture matrix built in place at 0x24.
// The node-walk renderers in code_804CC2B8 build one on the stack.
struct CTexLoader;

struct TexMtxSrc {
    // Default source: no wrap, zero scroll, unit repeat.
    void init(CTexLoader* tex, s8 index) {
        mTex = tex;
        mIndex = index;
        mWrap = GX_CLAMP;
        mTrans.set(0.0f, 0.0f, 0.0f);
        mScale.set(1.0f, 1.0f, 0.0f);
    }

    // Texture scroll from a UV pair.
    void setTrans(const f32* uv) {
        mTrans.set(uv[0], uv[1], 0.0f);
    }

    CTexLoader* mTex; // 0x00
    s8 mIndex;        // 0x04
    GXTexWrapMode mWrap; // 0x08 SchedTexLoadCached wrap mode
    ml::CVec3 mTrans; // 0x0C texture scroll
    ml::CVec3 mScale; // 0x18 texture repeat
    Mtx mMtx;         // 0x24
};

// Draw size: only the extent at +0xC is read by the draw entry points.
struct TexDrawSize {
    u8 pad_0x00[0x0c];
    f32 field_0x0c;
};

// Screen-aligned quad payload drawn by drawGradQuad.
struct DrawQuad {
    f32 x;         // 0x00
    f32 y;         // 0x04
    f32 z;         // 0x08
    f32 field_0xc; // 0x0c size-like
};

class CScn;
struct CDrawCtx;
namespace ml { struct CMat34; }

// Texture scroll pair read by getTexMtx (the gradient quad passes its UV
// origin).
struct TexScaleParam {
    f32 x; // 0x00
    f32 y; // 0x04
};

// .bss tables defined in code_804EE558.cpp, filled lazily here.
extern f32 sMarkerGradientRamp[12];
extern f32 sDefaultDrawQuad[4];
extern f32 sTexScaleParams[4];
extern f32 sTexScaleMatrix[12];
extern f32 sTexScaleOutput[4];

// Marker / overlay draw entry points (code_804F0258.cpp).
void drawGradBands(CScn* desktop, ml::CVec3* pos, ml::CVec3* dir, TexDrawSize* size,
                   void* material, TexMtxSrc* mtxSrc);
void drawMarkerEntry(CScn* desktop, f32 alpha, const ml::CVec3* pos, const TexDrawSize* size,
                     const f32* color, void* material, TexMtxSrc* mtxSrc, const void* clampInfo);
void blitTexQuad(CScn* desktop, ml::CVec3* pos, TexDrawSize* size, f32 alpha, f32 alphaMax,
                 void* material, TexMtxSrc* mtxSrc);
void drawGradQuad(CScn* desktop, DrawQuad* quad, s32 mode, void* material, TexMtxSrc* mtxSrc);

// Direct-FIFO quad workers.
void emitGradQuad(int texMap, CDrawCtx* drawCtx, const ml::CVec3* pos, const f32* gradDir,
                  const f32* uvOrigin, const f32* color, int boundFlag, int flag,
                  TexMtxSrc* mtxCtx, u8 mode);
void streamGradStrip(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const f32* rgba,
                     s32 boundFlag, TexMtxSrc* mtxSrc, f32 alpha, f32 alphaMax);
void drawTexQuad(s32 texMap, CDrawCtx* draw, const DrawQuad* quad, s16 mode, TexMtxSrc* ctx);

// GX projection / texture-matrix state helpers.
void DbgSetTevSwapMode(s32 mode);
void DbgCopyCamProj(Mtx44 mtx, CScn* scene);
void getProjMatrix(Mtx44 mtx, s32 update, f32 bottom, f32 top);
ml::CMat34* getTexMtx(int update, TexScaleParam* params);
void DbgSetPerspectiveProj(CScn* src);
void DbgPushPerspective(Mtx mtx);
void pushProjMtx(s32 update, f32 bottom, f32 top);
void DbgPushOrtho(Mtx mtx);
