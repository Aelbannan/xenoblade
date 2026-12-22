#pragma once
#include "monolib/math/CMat34.hpp"

#include <types.h>
#include <revolution/MTX.h>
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

namespace LOD {

// Shared LOD spawn-direction table entry (retail stride 0x24).  The direction
// vector lives at +0x0C; copySpawnPos spreads a spawn position along it.
struct LodDirEntry {
    u8 pad_00[0x0C];
    nw4r::math::VEC3 dir;   // 0x0C direction
    f32 field_0x18;         // 0x18
    u8 pad_1C[0x24 - 0x1C];
};

// LOD renderer state defined in code_80468434.cpp (.bss 0x80657FD8, .sbss
// 0x8066576C).  Every LOD TU reads these through this one declaration.
}  // namespace LOD
// [.bss]
extern ml::CMat34 sLodFixedViewMatrix;          // fixed LOD view matrix
extern ml::CMat34 LodViewMatrix;            // shared view matrix
extern f32 LodFadeScalars[4];               // per-group fade scalars
extern f32 LodMatrixWorkArea[8][3][4];      // per-record matrix work area
extern f32 LodBillboardMatrixTable[8][3][4]; // billboard matrix table
extern f32 sAmbientScaleLut[4];             // head of the tex-mtx work area
extern f32 sAmbientAltScaleLut[4];          // per-channel ambient scale LUT (written by sinit)
extern int sLodAttnFnTable[3];              // per-light GXAttnFn
extern int sLodDiffuseFnTable[3];           // per-light GXDiffuseFn
extern f32 sLodFogRamp[12];                 // fog/colour ramp (written by sinit)
extern f32 sLodFixedTexMtx[3][4];           // fixed texture matrix
extern f32 LodFixedMatrixTable[3][4];       // fixed LOD matrix
extern f32 sBillboardViewMatrix[3][4];
// [.sbss]
extern u8* LodCurrentObject;                // most recent object pointer
extern u8* LodTexCoordArray;                // texcoord array (stride 8)
extern u8* LodColorArray;                   // colour array (stride 4)
extern u8* LodDrawRecords18;                // draw records (stride 0x18)
extern u8* LodDrawRecords48;                // draw records (stride 0x48)
extern u8* LodCurrentResFile;               // current object record + 8 (bound ResFile)
extern u8* LodObjectRecords;                // object records (stride 0xC)
extern u32 LodMatrixIndexTable;             // matrix-index pointer table base
extern u32 LodMatrixDataTable;              // matrix-data pointer table base
extern s32 LodTexcoordHighWater;            // texcoord array high-water mark
extern s32 LodObjectIndex;                  // object index / record selector
extern s32 LodMatrixCacheSlot;              // cached matrix slot
extern const Mtx* LodMatrixCachePtr;        // cached matrix pointer
extern s32 LodMatrixSlotBias;               // spawn-direction table index bias
extern f32 LodCachedDistance;               // cached LOD distance value
extern s32 LodFadeAlpha;
extern LOD::LodDirEntry* LodMatrixRecordBase; // matrix records (stride 0xB4)
extern u32 LodStateFlags;                   // LOD dirty flags
extern u32 LodCurrentRecordId;
extern s32 LodDistanceLimit;
extern u32 LodFadeGroupA;
extern u32 LodFadeGroupB;
extern u32 LodFadeGroupValue;
extern s16 LodNormalStride;                 // vertex-array stride
extern s32 sLastTexCoordSel;                // last selectLodTexCoord value
extern u32 sLastStateRec;                   // last applied state record
extern u32 sLastBlendRec;                   // last applied blend record
extern u32 sLastColorChanMode;
extern u32 sLastAlphaChanMode;
extern f32 sAmbientIntensityScale;
extern u32 sLodDrawFlags;                   // bit0 arrays bound, bit1 faded
extern u32 sLodLightMask0;
extern u32 sLodLightMask1;
extern u32 sLodLightMask2;
extern u32 sLodTevStageMask;                // indirect TEV stages in use
extern u32 sLastFogIndex;
extern f32 sLastLodDistance;
extern u32 sLodTexCoordFnBase;              // texcoord handler table base (0 or 6)
extern f32 sAmbientAlphaScale;
extern u32 sLodTexPlttInfo;                 // bound ResTexPlttInfo
extern u32 sLodG3dMgr;                      // current LODG3dMgr
extern u32 sAmbientAlpha;
extern s32 sCachedCurrentMtx;
extern u8* LodStateRecords;                 // state records (stride 0x2C)
extern u8* LodTexSelRecords;                // texture-select records
extern u8* LodIndTexMtxRecords;             // indirect tex-mtx records (stride 0x24)
// [.data] nw4r g3d assertion strings (refreshPaletteBinding in LODMemMan.cpp)
extern char sResTexPlttInfoOffsetStr[0x18];
extern char sLodMemPanicFuncName[0x20];
extern char sG3dRestexplttinfoAcFileNameB[0x18];
extern char sLodObjectNotValidFmt[0x20];
extern char sG3dRestexpltinfoAcFileName[0x18];
extern char sLodMemInfoNullMsg[0x30];
extern char sG3dRestexplttinfoAcFileName[0x18];
extern char sLodMemManAlign4AssertMsg[0x28];
extern char sG3dResmatAcFileName[0x10];
extern char sLodMemPanicMsgB[0x10];
extern char sObjectNotValidFmt[0x20];
namespace LOD {
class UnkClass_80468434;

// Per-type LOD pointer tables: sLodCacheTailFlag / LodDrawRecords18 are the
// first entries; the helpers index them at stride 0x18 with byte arithmetic.
extern "C" {
extern const f32 lbl_eu_8066A650;    // spawn spread scale
extern const u32 lbl_eu_8066A5F0;    // visibility flag mask
extern u8* sLodCacheTailFlag;          // per-type pointer table base (stride 0x18)
extern const f32 lbl_eu_8066A64C;    // 0.0f
extern const f32 lbl_eu_8066A648;    // 1.0f
}

// Per-record draw dispatch table (target drawLodBillView1C): entry index is the
// record's field_0x29; called with (r3, r4, r5, r6).
typedef void (*LodD9B0Fn)(void*, void*, void*, u32);

// Record-draw dispatch table (target dispatchLodRecord): called with the
// stream command; returns the next command (retail ignores it).
typedef UnkClass_80468434* (*LodD980Fn)(UnkClass_80468434* cmd);

// Cross-TU LOD/scene entry points referenced by the record-draw helpers.
// ColiLodBuildRecordMatrix / ScnData_FwdB7E0C have unmangled retail symbols (C linkage).
extern "C" {
void ColiLodBuildRecordMatrix(void* mtx, void* record);
void ScnData_FwdB7E0C(void* res, void* viewData, void* renderParams);
}

// Object + records used by submitLodBillMtx (stride-0x68 record array selected
// through the per-type pointer tables).
struct LodRec1 {      // stride 0x68
    u16 field_0x0;    // 0x00 flags (bit 2 = concat + submit)
    u16 field_0x2;    // 0x02 (unused by this helper)
    u16 field_0x4;    // 0x04 parent matrix index (1-based; 0 = none)
    u8  pad_06[0x68 - 0x06];
};


// Object-header view used by the record-draw helpers drawLodBillView1C /
// drawLodBillNorm / drawLodBillView48.  Reads the header bytes with the widths
// those helpers use; aliases records[0] of UnkClass_80468434.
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
    u8  field_0x18;   // 0x18 (matrix bytes)
    u8  field_0x19;   // 0x19
    u16 field_0x1A;   // 0x1A
    u16 field_0x1C;   // 0x1C
    u16 start;       // 0x1E range start
    u16 field_0x20;   // 0x20
    u16 field_0x22;   // 0x22
    u8  field_0x24;   // 0x24
    u8  field_0x25[0x2C - 0x25];
};

// 0x2C-stride LOD draw record viewed by the billboard renderers (the +0x1C
// / +0x48 record views).  The same memory is also addressed through
// LodRenderRecord's byte/word fields by the cull helpers.
struct LodDrawRec {
    f32 field_0x0;    // 0x00
    f32 field_0x4;    // 0x04
    f32 field_0x8;    // 0x08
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
    static s32 dispatchLodRecords(u8* obj);
    static UnkClass_80468434* drawLodBillNorm(UnkClass_80468434* cmd);
    static UnkClass_80468434* drawLodBillView1C(UnkClass_80468434* cmd);
    static UnkClass_80468434* drawLodBillView48(UnkClass_80468434* cmd);
    static UnkClass_80468434* renderLodBatchAlt(UnkClass_80468434* cmd);
    static UnkClass_80468434* renderLodBatch(UnkClass_80468434* cmd);
    static UnkClass_80468434* cullLodRecordA(UnkClass_80468434* cmd, u8* visible);
    static UnkClass_80468434* cullLodRecordB(UnkClass_80468434* cmd, u8* visible);
    static UnkClass_80468434* cullLodEntry(UnkClass_80468434* cmd, u8* visible);
    static UnkClass_80468434* cullLodEntryAlt(UnkClass_80468434* cmd, u8* visible);
    static void transformSpawnPos(Vec* out, Vec* vec, const Vec* src, s32 idx);
    static void transformSpawnPosAlt(Vec* out, Vec* vec, const Vec* src, s32 idx);
    static void submitLodBillMtx(u32 idx, const f32* srcMtx, u8 arg2);
    static void dispatchLodRecord(UnkClass_80468434* obj, u8* viewSrc);
};

} // namespace LOD

// [.data] record dispatch tables (defined in code_80468434.cpp).
extern LOD::LodD980Fn sLodBatchDrawFuncTable[];
extern LOD::LodDispatchFn sLodCullFuncTable[];
extern LOD::LodD9B0Fn sLodBillboardPosFuncTable[];
