#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <revolution/GX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/core/CResEntry.hpp"
#include "monolib/core/CEffectPool.hpp"

// Texture-matrix source for the effect draw entry points (drawViewBands,
// drawScreenTint, drawViewFan, drawViewCopies): the bound texture, its texgen
// index (negative: none) and wrap mode, plus the texture scroll/repeat the
// draw workers turn into the 2x4 texture matrix built in place at 0x24.
// The node-walk renderers in EffectScene build one on the stack.
struct TexMtxSrc {
    // Default source: no wrap, zero scroll, unit repeat.
    void init(CResEntry* res, s8 index) {
        mTex = res;
        mIndex = index;
        mWrap = GX_CLAMP;
        mTrans.set(0.0f, 0.0f, 0.0f);
        mScale.set(1.0f, 1.0f, 0.0f);
    }

    // Texture scroll from a UV pair.
    void setTrans(const f32* uv) {
        mTrans.set(uv[0], uv[1], 0.0f);
    }

    void loadTexture(GXTexMapID map) {
        if (mTex != nullptr) {
            mTex->loadTexture(mIndex, map, mWrap);
        }
    }

    // Texture matrix from the scroll and the repeat.
    ml::CMat34& calcMtx() {
        mMtx.setScale(mScale.x, mScale.y, mScale.z);
        mMtx.addTranslation(mTrans);
        return mMtx;
    }

    CResEntry* mTex; // 0x00 resource the texture belongs to
    s8 mIndex;        // 0x04
    GXTexWrapMode mWrap; // 0x08
    ml::CVec3 mTrans; // 0x0C texture scroll
    ml::CVec3 mScale; // 0x18 texture repeat
    ml::CMat34 mMtx;  // 0x24
};

class CScn;
struct CDrawCtx;
class IRandomizer;
namespace ml { struct CMat44; struct CCol4; }

// Screen effects: each copies the view into a texture and draws it back, tinted by color.
void drawViewBands(CScn* desktop, const ml::CVec3* pos, const ml::CVec3* dir, const ml::CCol4* color, s32 halfRes,
                   TexMtxSrc* mtxSrc); // name-guess
void drawViewCopies(CScn* desktop, f32 alpha, const ml::CVec3* pos, const ml::CCol4* color, s32 density,
                     s32 halfRes, TexMtxSrc* mtxSrc, IRandomizer* randomizer); // name-guess
void drawViewFan(CScn* desktop, const ml::CVec3* pos, const ml::CCol4* color, f32 alpha, f32 alphaMax, s32 halfRes,
                 TexMtxSrc* mtxSrc); // name-guess
void drawScreenTint(CScn* desktop, const ml::CCol4* color, s32 mode, s32 halfRes, TexMtxSrc* mtxSrc); // name-guess

// Draws the view, tinted by color, over a fan of size around pos (CLytBind.cpp).
void drawScreenMarker(CScn* desktop, const ml::CVec3* pos, const ml::CCol4* color, const ml::CVec3* size,
                      s32 clamp, s32 halfRes, TexMtxSrc* mtxSrc, f32 angleDeg, f32 alpha, f32 vertRot);

// Sets the four TEV swap tables to the same choice of colour channels.
static inline void setTevSwapTables(GXTevColorChan red, GXTevColorChan green, GXTevColorChan blue) { // name-guess
    GXSetTevSwapModeTable(GX_TEV_SWAP0, red, green, blue, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, red, green, blue, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, red, green, blue, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, red, green, blue, GX_CH_ALPHA);
}

// GX projection / texture-matrix state helpers (DbgProj.cpp).
void DbgSetTevSwapMode(s32 mode);
void DbgCopyCamProj(ml::CMat44& mtx, CScn* scene);
void getProjMatrix(ml::CMat44& mtx, s32 update, f32 width, f32 height);
ml::CMat34* getTexMtx(int update, const ml::CVec3* repeat);
void DbgSetPerspectiveProj(CScn* src);
void DbgPushPerspective(Mtx mtx);
void pushProjMtx(s32 update, f32 width, f32 height);
void DbgPushOrtho(Mtx mtx);

// Second texture of the draw workers: a GX texture map, negative for none.
static inline bool isTexMapSet(s16 texMap) {
    return texMap >= 0;
}

// Vertices are given in screen coordinates.
static inline void loadIdentityMtx() { // name-guess
    Mtx mtx;
    PSMTXIdentity(mtx);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
}

// Vertices have a position, a colour if `color` is GX_DIRECT, and one texture coordinate.
static inline void setVertexFormat1(GXAttrType color) { // name-guess
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, color);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
}

// The same with two texture coordinates.
static inline void setVertexFormat2(GXAttrType color) { // name-guess
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, color);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
}

// One texture coordinate generator: the view, repeated `repeat` times.
static inline void setTexGen1(s32 update, const ml::CVec3* repeat) { // name-guess
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXLoadTexMtxImm(getTexMtx(update, repeat)->mtx, GX_TEXMTX0, GX_MTX_2x4);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
}

// Two texture coordinate generators: the view through texgen 0, repeated `repeat`
// times, and the second texture through texgen 1 with tex's own matrix (NULL: none).
static inline void setTexGen2(s32 update, const ml::CVec3* repeat, TexMtxSrc* tex) {
    if (tex == nullptr) {
        GXSetNumTexGens(2);
        GXSetNumTevStages(2);
        GXLoadTexMtxImm(getTexMtx(update, repeat)->mtx, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY);
    } else {
        GXSetNumTexGens(2);
        GXSetNumTevStages(2);
        GXLoadTexMtxImm(getTexMtx(update, repeat)->mtx, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GXLoadTexMtxImm(tex->calcMtx().mtx, GX_TEXMTX1, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX1);
    }
}

// Second TEV stage: the first stage's colour, its alpha multiplied by texMap's.
static inline void setTevStage2(s32 texMap) {
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, (GXTexMapID)texMap, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}
