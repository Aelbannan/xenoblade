#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include <monolib/lod/CLODCacheManagerS.hpp>

class CScn;
struct LodTexSel;
struct LodStateRec;
struct LODElem;
struct LODElemDesc;
struct LODTypeDesc;
struct LODAnimElem;

void setLodFadeScalars(s16 mode, f32 a, f32 b, f32 c);

namespace LOD {
class LODG3dMgr;
class LODSwing;

// name-guess (all structs of this header): place of a table in the curve data.
struct LODTableRef {
    u32 offset;   // from LODCacheHeader
    u32 count;
};

// The curves of a file or of a block.
struct LODCacheHeader {
    LODTableRef curves;       // 0x00 LODCurve
    LODTableRef linearKeys;   // 0x08 LODLinearKey
    LODTableRef listOffsets;  // 0x10 u32, start of each curve list
    LODTableRef lists;        // 0x18 u16, count and curve indices
    LODTableRef hermiteKeys;  // 0x20 LODHermiteKey
    LODTableRef texKeys;      // 0x28 LODTexKey
    LODTableRef visibleKeys;  // 0x30 LODVisibleKey

    template <typename T> T* getData(const LODTableRef& table) { return (T*)((u8*)this + table.offset); }
};

struct LODBillboard;

// Key of a linear curve.
struct LODLinearKey {
    f32 mValue;       // 0x00
    u16 mFrame;       // 0x04
};

// Key of a Hermite curve.
struct LODHermiteKey {
    f32 mValue;       // 0x00
    f32 mTangentOut;  // 0x04
    f32 mTangentIn;   // 0x08
    u16 mFrame;       // 0x0C
};

// Key of a texture curve.
struct LODTexKey {
    s16 mValue;       // 0x00 number of the key, decides which one is nearer
    s16 mTexIndex;    // 0x02
    s16 mPlttIndex;   // 0x04
    u16 mFrame;       // 0x06
};

// Key of a visibility curve.
struct LODVisibleKey {
    s16 mVisible;     // 0x00
    u16 mFrame;       // 0x02
};

// Draw code of the elements: dispatch by type, time of day, texture matrices. (name-guess)
class LODElemDraw {
public:
    static void selectCubicLookup();
    static void selectLinearLookup();
    // sLodRecordDispatchTable: apply the value of a curve to a texture matrix.
    static void addMtxTransX(Mtx mtx, f32 value);
    static void addMtxTransY(Mtx mtx, f32 value);
    static void dispatchLodPair(Mtx mtx, s32 index);
    static void setLodRotation(Mtx mtx, f32 angle);
    static f32 getLodCacheObject(s32 index);
    static void setupLodFrame(const Mtx* input, LODTypeDesc* types, LODG3dMgr* g3dMgr, u8* texCoords, u8* colors, LODSwing* swings, LODElemDesc* elems, LODAnimElem* outs, const u16* outIndices);
    static void dispatchLodDraw(LODElem* p);
    static void bindLodCache(u32 index, u32 value, f32 scale);
    static s32 dispatchLodPick(const LODTypeDesc* obj);
    static bool isRecordVisible(const LODBillboard* rec);
};

// A single billboard, drawn without a command stream; and the GX state of all
// draw code. (name-guess)
struct LODBillboard {
    u16 mStateIndex;
    u16 mTexCoordSel;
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

    static void drawLodRecordExt(LODBillboard* rec, LODElemDesc* obj);
    static void drawLodRecord(LODBillboard* rec, LODElemDesc* obj);
    static void updateLodState();
    static void refreshLodView();
    static void resetLodFlags();
    static void applyLodRecState(s32 value);
    static void setupLodTexFog(CScn* item, LODG3dMgr* lights);
    static void buildLodTexObj(LodTexSel* sel, GXTexMapID map, f32 lodBias);
    static void setAmbientScale(s16 value);
    static void setupLodTev(LodStateRec* rec);
};

// Value of a curve at sLodFrame.
typedef f32 (*LODRecordFn)(const LODCurve* rec);

// Draws an element: (draw object or billboard, LODElemDesc).
typedef void (*LodDrawFn)(void*, void*);

} // namespace LOD

// By LODTypeDesc::mKind - 2 (LODElemDraw.cpp).
extern LOD::LodDrawFn LodDrawDispatchTable[3];
