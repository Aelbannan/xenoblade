#pragma once
#include "monolib/math/CMat34.hpp"

#include <types.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include <revolution/MTX.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include "nw4r/math/math_types.h"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"

// Global-scope LOD distance-cull helper (defined in UnkClass_8046368C.cpp).
// Returns non-zero when the distance range [a, b] straddles the shared LOD
// distance limit (LodDistanceLimit).
s32 isLodRangeStraddlesLimit(s32 a, s32 b);

// LOD render-state helpers defined in sibling LOD TUs.  The retail symbol map
// keeps their C++ mangled names, so plain global-scope declarations with the
// matching signatures resolve to the retail symbols.
s32 updateLodFade(u32 arg);
s32 getLodFadeRatio(s32 a, u32 b);
s32 applyLodRangeFade(s32 a, s32 b, s32 da, s32 db);
void selectLodTexCoord(s32 value);
void uploadLodMatrix(s32 index, s32 offset, const f32 (*mtx)[3][4]);
void bindLodVertexArrays(s32 count);

// Scene-resource current-data getter (monolib/src/scn/code_804BC9EC.cpp).
// C linkage so the 0-arg call emits the retail name unmangled (a C++ 0-arg
// declaration would mangle to getScnHandle__Fv__Fv).

// LOD renderer state shared by the LOD TUs: defined in UnkClass_8046368C.cpp
// (record tables, matrices), code_804645CC.cpp (GX state) and
// code_80468434.cpp (LodFixedMatrixTable).

// Per-record render-state entry (stride 0x2C) consumed by applyLodRecState.
struct LodStateRec {
    u16 field_0x00;  // texture-selector table index
    u16 field_0x02;  // texture/stage count
    u8 field_0x04;   // blend-mode table select
    u8 field_0x05;   // cull mode
    u8 field_0x06;   // channel-control table select
    u8 field_0x07;   // fog id
    u8 field_0x08;   // TEV scale for the extra combiner stage
    u8 field_0x09;   // texcoord handler index
    u8 field_0x0A;   // texture / light index
    u16 field_0x0C;  // flags: 0x40 fade update, 0x20 colour dirty, 0x02 z-test
    u8 pad_0E[0x10 - 0x0E];
    GXColor field_0x10;  // material colour
    GXColor field_0x14;  // ambient colour
    f32 field_0x18;  // texture LOD bias
    u16 field_0x1C;  // indirect-texture matrix index
    u16 field_0x1E;  // fade-distance cache index
    u8 pad_20[0x2C - 0x20];
};

// Indirect-texture matrix entry (stride 0x24).
struct LodIndTexMtxEntry {
    f32 field_0x00;
    f32 field_0x04;
    u8 pad_08[0x24 - 0x08];
};

// Texture selector record consumed by buildLodTexObj.
struct LodTexSel {
    u16 field_0x00;  // texture index
    u16 field_0x02;  // palette index
    u8 field_0x04;   // render-state dispatch index
    u8 field_0x05;   // TEV stage setup index
    u8 field_0x06;   // TEV constant-colour select
    u8 field_0x07;   // bits: 0x20 = cached indices, 0x10 = pltt-info array,
                     // 0x40 = indirect, 0x03/0x0C = wrap modes
    u16 field_0x08;  // texture matrix index (UnkClass_8046368C::dispatchLodPair)
    u16 field_0x0A;
};

// [.bss]
extern ml::CMat34 sLodFixedViewMatrix;          // fixed LOD view matrix
extern ml::CMat34 LodViewMatrix;            // shared view matrix
extern f32 LodFadeScalars[4];               // per-group fade scalars
extern ml::CMat34 LodMatrixWorkArea[8];      // per-record matrix work area
extern ml::CMat34 LodBillboardMatrixTable[8]; // billboard matrix table
extern ml::CCol4 sAmbientScaleLut;          // active light colour 1
extern ml::CCol4 sAmbientAltScaleLut;       // active light colour 3
extern int sLodAttnFnTable[3];              // per-light GXAttnFn
extern int sLodDiffuseFnTable[3];           // per-light GXDiffuseFn
extern ml::CMat34 sLodFogRamp;                 // fog/colour ramp (written by sinit)
extern ml::CMat34 sLodFixedTexMtx;          // camera projection texture matrix
extern ml::CMat34 LodFixedMatrixTable;       // fixed LOD matrix
// [.sbss]
extern u8* LodCurrentObject;                // most recent object pointer
extern u8* LodTexCoordArray;                // texcoord array (stride 8)
extern u8* LodColorArray;                   // colour array (stride 4)
extern LODTypeDesc18* LodDrawRecords18;     // type descriptors
extern LODElem48* LodDrawRecords48;         // element descriptors
extern nw4r::g3d::ResFile* LodCurrentResFile;               // current object record + 8 (bound ResFile)
extern LOD::LODG3dMgr* LodObjectRecords;                // object records (stride 0xC)
extern const u16* LodMatrixIndexTable;      // element index -> LodMatrixDataTable index
extern LODOut48* LodMatrixDataTable;        // animated elements
extern s32 LodTexcoordHighWater;            // texcoord array high-water mark
extern s32 LodObjectIndex;                  // object index / record selector
extern s32 LodMatrixCacheSlot;              // cached matrix slot
extern const Mtx* LodMatrixCachePtr;        // cached matrix pointer
extern s32 LodMatrixSlotBias;               // spawn-direction table index bias
extern f32 LodCachedDistance;               // cached LOD distance value
extern s32 LodFadeAlpha;
extern LOD::UnkClass_8046A530* LodMatrixRecordBase; // swinging and wandering points
extern u32 LodStateFlags;                   // LOD dirty flags
extern u32 LodCurrentRecordId;
extern s32 LodDistanceLimit;
extern u32 LodFadeGroupA;
extern u32 LodFadeGroupB;
extern u32 LodFadeGroupValue;
extern s16 LodNormalStride;                 // vertex-array stride
extern s32 sLastTexCoordSel;                // last selectLodTexCoord value
extern s32 sLastStateRec;                   // last applied state record
extern s32 sLastBlendRec;                   // last applied blend record
extern s32 sLastColorChanMode;
extern s32 sLastAlphaChanMode;
extern f32 sAmbientIntensityScale;
extern u32 sLodDrawFlags;                   // bit0 arrays bound, bit1 faded
extern u32 sLodLightMask0;
extern u32 sLodLightMask1;
extern u32 sLodLightMask2;
extern u32 sLodTevStageMask;                // indirect TEV stages in use
extern s32 sLastFogIndex;
extern f32 sLastLodDistance;
extern u32 sLodTexCoordFnBase;              // texcoord handler table base (0 or 6)
extern f32 sAmbientAlphaScale;
extern const nw4r::g3d::ResTexPlttInfo* sLodTexPlttInfo;                 // bound ResTexPlttInfo
extern LOD::LODG3dMgr* sLodG3dMgr;                      // current LODG3dMgr
extern s32 sAmbientAlpha;
extern s32 sCachedCurrentMtx;
extern LodStateRec* LodStateRecords;                 // state records (stride 0x2C)
extern LodTexSel* LodTexSelRecords;                // texture-select records
extern LodIndTexMtxEntry* LodIndTexMtxRecords;             // indirect tex-mtx records (stride 0x24)
namespace LOD {
class UnkClass_80468434;

// Per-type LOD pointer tables: LodBufferBase / LodDrawRecords18 are the
// first entries; the helpers index them at stride 0x18 with byte arithmetic.
extern "C" {
extern const u32 sLodMask;           // visibility flag mask
extern u8* LodBufferBase;          // base of the current LOD shared buffer
}

// Moves a billboard with the swinging and wandering points
// (sLodBillboardPosFuncTable, indexed by the record's field_0x29).
struct LodDrawRec;
typedef void (*LodD9B0Fn)(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);

// Record-draw dispatch table (target dispatchLodRecord): called with the
// stream command; returns the next command.
typedef UnkClass_80468434* (*LodD980Fn)(UnkClass_80468434* cmd);

// Cross-TU LOD/scene entry points referenced by the record-draw helpers.
// ColiLodBuildRecordMatrix has an unmangled retail symbol (C linkage).
extern "C" {
void ColiLodBuildRecordMatrix(void* mtx, void* record);
}

// Object + records used by submitLodBillMtx (stride-0x68 record array selected
// through the per-type pointer tables).
struct LodRec1 {      // stride 0x68
    u16 field_0x0;    // 0x00 flags (bit 2 = concat + submit)
    u8  field_0x2;    // 0x02 transform type (sColiXformDispatch index)
    u8  field_0x3;    // 0x03 matrix slot
    u16 field_0x4;    // 0x04 parent matrix index (1-based; 0 = none)
    u8  pad_06[0x68 - 0x06];
};

// Header of a draw object in the LOD buffer. The arrays with three entries are
// indexed by LodObjectIndex (one command stream per draw pass).
struct LodDrawObject {
    u16 mFlags;              // 0x00 bit 4: has record matrices, bits 0-3: texture matrix
    u16 mTexCount;           // 0x02 texcoord arrays
    u16 mRecordCount;        // 0x04
    u16 mCommandCounts[3];   // 0x06
    u32 mPosOffset;          // 0x0C vertex arrays, 0 = absent
    u32 mNrmOffset;          // 0x10
    u32 mTexOffset;          // 0x14
    u32 mClrOffset;          // 0x18
    u32 mCommandOffsets[3];  // 0x1C
    u32 mRecordOffset;       // 0x28 LodRec1 array
};


// First 0x18 bytes of the billboard commands (drawLodBillDual, drawLodBillNorm,
// drawLodBillView1C, drawLodBillView48).
struct LodDrawHeader {
    u8  field_0x0;    // 0x00
    u8  field_0x1;    // 0x01 flags (bit1 = distance cull, bit7 = group fade)
    u16 field_0x2;    // 0x02 record index / loop count
    u16 field_0x4;    // 0x04 cull distance
    u16 field_0x6;    // 0x06
    u16 field_0x8;    // 0x08 cull distance
    u16 field_0xA;    // 0x0A cull distance
    u8  field_0xC;    // 0x0C
    u8  field_0xD;    // 0x0D
    union {
        struct {
            u8 field_0xE;    // 0x0E (byte view)
            u8 field_0xF;    // 0x0F
        };
        u16 field_0xE_u16;   // 0x0E 16-bit matrix-select index
    };
    u16 field_0x10;   // 0x10 group id
    u16 field_0x12;   // 0x12 group id
    u8  field_0x14;   // 0x14
    u8  field_0x15;   // 0x15
    u16 field_0x16;   // 0x16 flags
};

// 0x2C-stride LOD draw record viewed by the billboard renderers (the +0x1C
// / +0x48 record views).  The same memory is also addressed through
// LodRenderRecord's byte/word fields by the cull helpers.
struct LodDrawRec {
    ml::CVec3 mPos;   // 0x00
    f32 field_0xC;    // 0x0C
    f32 field_0x10;   // 0x10
    f32 field_0x14;   // 0x14
    f32 field_0x18;   // 0x18
    u16 field_0x1C[4];// 0x1C..0x22 colour indices
    u8  field_0x24[4];// 0x24..0x27 texcoord indices
    u8  field_0x28;   // 0x28
    u8  field_0x29;   // 0x29
    u8  field_0x2A;   // 0x2A billboard matrix index
    u8  field_0x2B;   // 0x2B
};

// Billboard command with the matrix of its object already loaded.
struct LodBillboardCmd {
    LodDrawHeader mHeader;    // 0x00
    u8 field_0x18[4];
    LodDrawRec mRecords[1];   // 0x1C, mHeader.field_0x2 entries
};

// Billboard command that brings its own matrix.
struct LodMtxBillboardCmd {
    LodDrawHeader mHeader;    // 0x00
    f32 mMtx[3][4];           // 0x18
    LodDrawRec mRecords[1];   // 0x48, mHeader.field_0x2 entries
};

// Per-type render dispatch table (.data): the visibility-cull entry points
// (dispatchLodRecords walks it).  Each entry takes (command, visible flag out)
// and returns the next command of the stream.
typedef UnkClass_80468434* (*LodDispatchFn)(UnkClass_80468434* cmd, u8* visible);

/**
 * One record of the LOD object's record array (retail stride 0x2C).  The
 * object header (offsets 0x00..0x1A) aliases record[0]; only the fields
 * touched by the matched helpers are declared, the rest is opaque padding.
 */
struct LodRenderRecord {
    u8  field_0x0;         // 0x00
    u8  field_0x1;         // 0x01 flags (bit 1 = distance-cull enabled)
    u16 field_0x2;         // 0x02 record index / count
    u16 field_0x4;         // 0x04 cull distance
    u8  field_0x6;         // 0x06
    u8  field_0x7;         // 0x07
    u16 field_0x8;         // 0x08 cull distance
    u16 field_0xA;         // 0x0A cull distance
    u32 field_0xC;         // 0x0C display-list offset
    u32 field_0x10;        // 0x10 display-list size
    u16 field_0x14;        // 0x14 current-matrix index
    u16 field_0x16;        // 0x16 flags (bit 1 = distance cull, bit 7 = group fade)
    u8  field_0x18;        // 0x18
    u8  field_0x19;        // 0x19
    u16 field_0x1A;        // 0x1A
    u16 field_0x1C;        // 0x1C colour index / matrix words
    u8  field_0x1E[2];     // 0x1E
    u16 field_0x20;        // 0x20
    u16 field_0x22;        // 0x22
    u8  field_0x24;        // 0x24 fog/alpha byte
    u8  field_0x25[3];     // 0x25..0x27
    u32 field_0x28;        // 0x28 byte offset to the per-record array
};

class UnkClass_80468434 {
public:
    LodRenderRecord records[8];  // record array; header fields alias record[0]

    // Stream commands are walked through plain function-pointer tables
    // (sLodBatchDrawFuncTable / sLodCullFuncTable), so every handler is a
    // static function taking the command and returning the next one.
    static UnkClass_80468434* drawLodBillDual(UnkClass_80468434* cmd);
    static s32 dispatchLodRecords(LodDrawObject* obj);
    static UnkClass_80468434* drawLodBillNorm(UnkClass_80468434* cmd);
    static UnkClass_80468434* drawLodBillView1C(UnkClass_80468434* cmd);
    static UnkClass_80468434* drawLodBillView48(UnkClass_80468434* cmd);
    static UnkClass_80468434* renderLodBatchAlt(UnkClass_80468434* cmd);
    static UnkClass_80468434* renderLodBatch(UnkClass_80468434* cmd);
    static UnkClass_80468434* cullLodRecordA(UnkClass_80468434* cmd, u8* visible);
    static UnkClass_80468434* cullLodRecordB(UnkClass_80468434* cmd, u8* visible);
    static UnkClass_80468434* cullLodEntry(UnkClass_80468434* cmd, u8* visible);
    static UnkClass_80468434* cullLodEntryAlt(UnkClass_80468434* cmd, u8* visible);
    static void copySpawnPos(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);
    static void transformSpawnPos(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);
    static void transformSpawnPosAlt(ml::CVec3* pos, ml::CVec3* corner, LodDrawRec* rec, s32 index);
    static void submitLodBillMtx(u32 idx, const LODElem48* elem, u8 arg2);
    static void dispatchLodRecord(LodDrawObject* obj, LODElem48* elem);
};

} // namespace LOD

// [.data] record dispatch tables (defined in code_80468434.cpp).
extern LOD::LodD980Fn sLodBatchDrawFuncTable[];
extern LOD::LodDispatchFn sLodCullFuncTable[];
extern LOD::LodD9B0Fn sLodBillboardPosFuncTable[];
