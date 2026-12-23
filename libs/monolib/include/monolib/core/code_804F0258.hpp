#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <revolution/GX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/core/code_804DEDA8.hpp"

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

    bool hasTexture() const {
        return mTex != NULL && mIndex >= 0;
    }

    void loadTexture(GXTexMapID map) {
        if (mTex != NULL) {
            SchedTexLoadCached(mTex, mIndex, map, mWrap);
        }
    }

    CTexLoader* mTex; // 0x00
    s8 mIndex;        // 0x04
    GXTexWrapMode mWrap; // 0x08 SchedTexLoadCached wrap mode
    ml::CVec3 mTrans; // 0x0C texture scroll
    ml::CVec3 mScale; // 0x18 texture repeat
    Mtx mMtx;         // 0x24
};

class CScn;
struct CDrawCtx;
class IRandomizer;
namespace ml { struct CMat34; struct CMat44; struct CCol4; }

// Screen effects: each copies the view into a texture and draws it back, tinted by color.
void drawGradBands(CScn* desktop, ml::CVec3* pos, ml::CVec3* dir, ml::CCol4* color, s32 halfRes,
                   TexMtxSrc* mtxSrc);
void drawMarkerEntry(CScn* desktop, f32 alpha, const ml::CVec3* pos, const ml::CCol4* color, s32 density,
                     s32 halfRes, TexMtxSrc* mtxSrc, IRandomizer* randomizer);
void blitTexQuad(CScn* desktop, ml::CVec3* pos, ml::CCol4* color, f32 alpha, f32 alphaMax, s32 halfRes,
                 TexMtxSrc* mtxSrc);
void drawGradQuad(CScn* desktop, ml::CCol4* color, s32 mode, s32 halfRes, TexMtxSrc* mtxSrc);

// GX projection / texture-matrix state helpers (code_804F3988.cpp).
void DbgSetTevSwapMode(s32 mode);
void DbgCopyCamProj(Mtx44 mtx, CScn* scene);
void getProjMatrix(ml::CMat44& mtx, s32 update, f32 width, f32 height);
ml::CMat34* getTexMtx(int update, const ml::CVec3* repeat);
void DbgSetPerspectiveProj(CScn* src);
void DbgPushPerspective(Mtx mtx);
void pushProjMtx(s32 update, f32 width, f32 height);
void DbgPushOrtho(Mtx mtx);
