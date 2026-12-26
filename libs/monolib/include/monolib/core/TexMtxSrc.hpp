#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <revolution/GX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/core/CResEntry.hpp"
#include "monolib/core/CEffectPool.hpp"

// Second texture of the effects below: which one (mIndex negative: none), its wrap mode, and the
// scroll and repeat that calcMtx makes a matrix of. Made by the render functions of EffectScene.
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
    s8 mIndex;        // 0x04 in that resource
    GXTexWrapMode mWrap; // 0x08
    ml::CVec3 mTrans; // 0x0C texture scroll
    ml::CVec3 mScale; // 0x18 texture repeat
    ml::CMat34 mMtx;  // 0x24
};

class CScn;
struct CDrawCtx;
class IRandomizer;
namespace ml { struct CMat44; struct CCol4; }

// Screen effects: each copies the view into a texture and draws it back, tinted by color. The alpha of the
// texture of mtxSrc, if it has one, is multiplied in.
// In a lower resolution, `res` from 0.01 to 1 each way, over a quad at pos.
void drawViewBlur(CScn* scene, const ml::CVec3* pos, const ml::CVec3* res, const ml::CCol4* color, s32 halfRes,
                   TexMtxSrc* mtxSrc); // name-guess
// Stretched outwards from pos, by another random amount up to `reach` at every point of the edge.
void drawViewStreaks(CScn* scene, f32 reach, const ml::CVec3* pos, const ml::CCol4* color, s32 density,
                     s32 halfRes, TexMtxSrc* mtxSrc, IRandomizer* randomizer); // name-guess
// Enlarged about pos: width / step copies, each `step` wider than the last and half as opaque.
void drawViewZoom(CScn* scene, const ml::CVec3* pos, const ml::CCol4* color, f32 width, f32 step, s32 halfRes,
                 TexMtxSrc* mtxSrc); // name-guess
// Tinted only. `channel`: ColorChannel.
void drawScreenTint(CScn* scene, const ml::CCol4* color, s32 channel, s32 halfRes, TexMtxSrc* mtxSrc); // name-guess

// Over an octagon (a square with a second texture) around pos, with the picture in its middle shifted by `shift`
// sizes along angleDeg. `fit`: one that does not fit on the screen is shrunk, not cut. `vertRot` turns the octagon.
// (CLytBind.cpp)
void drawViewWarp(CScn* scene, const ml::CVec3* pos, const ml::CCol4* color, const ml::CVec3* size,
                  s32 fit, s32 halfRes, TexMtxSrc* mtxSrc, f32 angleDeg, f32 shift, f32 vertRot); // name-guess

// Sets the four TEV swap tables to the same choice of colour channels.
static inline void setTevSwapTables(GXTevColorChan red, GXTevColorChan green, GXTevColorChan blue) { // name-guess
    GXSetTevSwapModeTable(GX_TEV_SWAP0, red, green, blue, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, red, green, blue, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, red, green, blue, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, red, green, blue, GX_CH_ALPHA);
}

// GX projection / texture-matrix state helpers (DbgProj.cpp). `inSubRect`: fitted to the part of the frame buffer
// that the GX cache draws into.
void DbgSetTevSwapMode(s32 channel); // ColorChannel
void DbgCopyCamProj(ml::CMat44& mtx, CScn* scene);
void getProjMatrix(ml::CMat44& mtx, s32 inSubRect, f32 width, f32 height);
ml::CMat34* getTexMtx(int inSubRect, const ml::CVec3* repeat);
void DbgSetPerspectiveProj(CScn* src);
void DbgPushPerspective(Mtx mtx);
void pushProjMtx(s32 inSubRect, f32 width, f32 height);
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
static inline void setTexGen1(s32 inSubRect, const ml::CVec3* repeat) { // name-guess
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXLoadTexMtxImm(getTexMtx(inSubRect, repeat)->mtx, GX_TEXMTX0, GX_MTX_2x4);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
}

// Two texture coordinate generators: the view through texgen 0, repeated `repeat`
// times, and the second texture through texgen 1 with tex's own matrix (NULL: none).
static inline void setTexGen2(s32 inSubRect, const ml::CVec3* repeat, TexMtxSrc* tex) {
    if (tex == nullptr) {
        GXSetNumTexGens(2);
        GXSetNumTevStages(2);
        GXLoadTexMtxImm(getTexMtx(inSubRect, repeat)->mtx, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY);
    } else {
        GXSetNumTexGens(2);
        GXSetNumTevStages(2);
        GXLoadTexMtxImm(getTexMtx(inSubRect, repeat)->mtx, GX_TEXMTX0, GX_MTX_2x4);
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
