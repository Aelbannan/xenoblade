#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include <monolib/lod/LODCurve.hpp>

class CScn;
struct LodTexSel;
struct LodStateRec;
struct LODElem;
struct LODElemDesc;
struct LODTypeDesc;
struct LODAnimElem;

void setLodWeatherAlphas(s16 mode, f32 weatherA, f32 weatherB, f32 any);

namespace LOD {
class LODG3dMgr;
class LODSwing;
struct LODBillboard;

// Draw code of the elements: dispatch by type, time of day, texture matrices. (name-guess)
class LODElemDraw {
public:
    static void selectHermiteCurves();
    static void selectLinearCurves();
    // sLodTexMtxCurveTable: apply the value of a curve to a texture matrix.
    static void addMtxTransX(Mtx mtx, f32 value);
    static void addMtxTransY(Mtx mtx, f32 value);
    static void buildTexMtx(Mtx mtx, s32 index);
    static void setMtxRotation(Mtx mtx, f32 angle);
    static f32 getCurveValue(s32 index);
    static void beginDraw(const Mtx* cameraMtx, LODTypeDesc* types, LODG3dMgr* g3dMgr, u8* texCoords, u8* colors, LODSwing* swings, LODElemDesc* elems, LODAnimElem* animElems, const u16* animIndices);
    static void drawElement(LODElem* p);
    static void drawBlockElement(u32 slot, u32 elemIndex, f32 scale);
    static s32 isTypeShown(const LODTypeDesc* obj);
    static bool isBillboardShown(const LODBillboard* rec);
};

// A single billboard, drawn without a command stream; and the GX state of all
// draw code. (name-guess)
struct LODBillboard {
    u16 mStateIndex;
    u16 mVtxLayout;     // selectLodVtxLayout
    u16 mTexCoords[4];
    f32 mHalfWidth;
    f32 mTop;
    f32 mViewOffset;
    f32 mBottom;
    u16 mColorIndex;
    u16 mStartMinute;
    u16 mEndMinute;
    u8  mFadeInMinutes;
    u8  mFadeOutMinutes;
    u8  mFlags;
    u8  pad_25[3];
    u16 mGroup;
    u16 mGroupFadeFrames;

    static void drawFacing(LODBillboard* rec, LODElemDesc* obj);
    static void drawUpright(LODBillboard* rec, LODElemDesc* obj);
    static void resetTevSwap();
    static void bindArrays();
    static void clearFade();
    static void applyState(s32 value);
    static void beginDraw(CScn* item, LODG3dMgr* lights);
    static void loadTexture(LodTexSel* sel, GXTexMapID map, f32 lodBias);
    static void setAmbientScale(s16 value);
    static void setupTev(LodStateRec* rec);
};

// Value of a curve at sLodFrame.
typedef f32 (*LODCurveFn)(const LODCurve* rec);

// Draws an element: (draw object or billboard, LODElemDesc).
typedef void (*LodDrawFn)(void*, void*);

} // namespace LOD

// By LODTypeDesc::mKind - 2 (LODElemDraw.cpp).
extern LOD::LodDrawFn LodDrawTable[3];
