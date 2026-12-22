// LOD terrain-render state manager (monolib/src/lod/UnkClass_8046368C).
//
// Private downstream fork decompilation.  Every entry point keeps its retail
// (shortened) "...Fv" mangled name via extern "C"; the real ABI arguments are
// passed explicitly, per docs/MWCC_CASES.md "Fv ABI note" (Metrowerks
// passes extra registers even on Fv names; data tables reference the short
// names).
//
// The unit owns the camera basis vectors, the view matrices and the per-record
// matrix tables (.bss), and drives a bank of sbss pointer/flag globals shared
// with the neighbouring LOD translation units.

#include <harness_catalog.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_triangular.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "monolib/lod/code_804645CC.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"
#include "monolib/effect/code_804CC2B8.hpp"

struct LodSdata2F32 { f32 v; };
struct LodSdata2U32 { u32 v; };
__attribute__((section(".sdata2"), used))
extern const LodSdata2F32 sLodScale = { 40.743664f };
__attribute__((section(".sdata2"), used))
extern const f32 sLodPad = 0.0f;
__attribute__((section(".sdata2"), used))
extern const LodSdata2U32 sLodMask = { 0x000000FEu };

// sbss state globals (small data, r13-relative).
// ---------------------------------------------------------------------------
extern "C" u8* sLodCacheTailFlag;  // vertex pool base (def: u32 in CLODCacheManagerS.cpp)

// ---------------------------------------------------------------------------
// [.bss] 0x80657FB0-0x80658348 (0x398): camera basis, view matrices and the
// per-record matrix tables.
// ---------------------------------------------------------------------------
ml::CVec3 sLodGlobalVecA;            // camera right axis (x axis in view space)
ml::CVec3 sLodVec3Scratch;           // camera up axis (y axis in view space)
ml::CVec3 sLodCameraEyePos;          // camera position
ml::CMat34 sLodFixedViewMatrix;      // inverse of the camera matrix
ml::CMat34 LodViewMatrix;
f32 LodFadeScalars[4];
f32 LodMatrixWorkArea[8][3][4];
f32 LodBillboardMatrixTable[8][3][4]; // normal matrices of the current record

// ---------------------------------------------------------------------------
// Retail dispatch tables (.data).
// ---------------------------------------------------------------------------
typedef s32 (*LodPickFn)(void*);

// ---------------------------------------------------------------------------
// Small record layouts.
// ---------------------------------------------------------------------------
typedef struct LodRec18 {
    u32 id;      // 0x00
    u16 f04;     // 0x04
    u16 kind;    // 0x06
    u8 gap08[0x10];
} LodRec18; // stride 0x18

typedef struct LodCacheObj {
    u32 f00;
    u32 f04;
    u32 f08;
    u32 f0C;
    u32 f10;
    u32 f14;
    u32 f18;
    u32 f1C;
    u32 f20;
    u32 f24;
} LodCacheObj;

typedef struct LodDrawParam {
    u32 flags;   // 0x00
    u32 f04;     // 0x04
    u32 f08;     // 0x08
    s16 f0C;     // 0x0C
    s16 f0E;     // 0x0E
    u32 f10;     // 0x10
    u32 f14;     // 0x14
    s16 f18;     // 0x18
    s16 f1A;     // 0x1A
    u8 f1C;      // 0x1C
    u8 f1D;      // 0x1D
    u8 f1E;      // 0x1E
    u8 f1F;      // 0x1F
} LodDrawParam;

typedef struct LodPickObj {
    u32 off;     // 0x00
    u16 f04;     // 0x04
    u16 kind;    // 0x06
} LodPickObj;

// [.data] 0x8056D71C-0x8056D728 (12B): retail pick-dispatch table.  Retail
// split object's .data section is align 4; MWCC would otherwise emit align 8
// for a u32[3], so force __declspec(align(4)).
__declspec(align(4)) LodPickFn LodPickDispatchTable[3] = {
    (LodPickFn)&LOD::UnkClass_8046368C::isRangeActive,
    (LodPickFn)&LOD::UnkClass_80468434::dispatchLodRecords,
    (LodPickFn)&LOD::UnkClass_8046368C::isRangeActive,
};


typedef struct LodVtxPool {
    u32 f00;
    u32 version;
} LodVtxPool;

// ===========================================================================
// us-8046773c  func_8046376C  (rotation table entry, angle in f1)
// ===========================================================================
void LOD::UnkClass_8046368C::setLodRotation(Mtx mtx, f32 angle) {
    f32 s = nw4r::math::SinFIdx(sLodScale.v * angle);
    f32 c = nw4r::math::CosFIdx(sLodScale.v * angle);
    mtx[0][0] = c;
    mtx[0][1] = -s;
    mtx[1][0] = s;
    mtx[1][1] = c;
}

// ===========================================================================
// us-804677b8  func_804637E8  (index lookup + tail call)
// ===========================================================================
f32 LOD::UnkClass_8046368C::getLodCacheObject(s32 index) {
    u32 entry = sLodPairOffsets[index];
    u16 kind = sLodPairTable[entry + 1];
    return LOD::CLODCacheManagerS::catmullRomBin(&sLodCacheRecords[kind]);
}

// Normalize a view axis; a zero-length axis becomes ml::CVec3::zero.
static inline void normalizeLodAxis(ml::CVec3& axis) {
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z == 0.0f) {
        axis.setZero();
    } else {
        PSVECNormalize((Vec*)&axis, (Vec*)&axis);
    }
}

// ===========================================================================
// us-804677e4  setupLodFrame  (frame setup: matrices, vertex formats, GX)
// ===========================================================================
void LOD::UnkClass_8046368C::setupLodFrame(
    const Mtx* input, u8* records78, u8* records84, u8* texBase70,
    u8* clrBase74, u8* matsAC, u8* records7C, u32 val8C, u32 val88) {
    LodDrawRecords18 = records78;
    LodStateFlags = 0;
    sLodFixedViewMatrix = *(const ml::CMat34*)input;
    LodObjectRecords = records84;
    LodTexCoordArray = texBase70;
    LodColorArray = clrBase74;
    LodMatrixRecordBase = (LOD::LodDirEntry*)matsAC;
    LodDrawRecords48 = records7C;
    LodMatrixIndexTable = val88;
    LodMatrixDataTable = val8C;

    sLodFixedViewMatrix.invert(&sLodFixedViewMatrix);
    GXSetCurrentMtx(0);
    LodVtxPool* pool = (LodVtxPool*)sLodCacheTailFlag;
    LOD::UnkClass_8046368C::selectLinearLookup();

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    if (pool->version >= 0x3EE) {
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
        LodNormalStride = 6;
        if (pool->version >= 0x3EF) {
            LOD::UnkClass_8046368C::selectCubicLookup();
        }
    } else {
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
        LodNormalStride = 12;
    }

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX2, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX3, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX4, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX5, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX6, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX7, GX_TEX_ST, GX_F32, 0);

    GXSetZCompLoc(GX_FALSE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);

    // Split the camera matrix into its position and rotation parts, then rotate
    // the x/y axes into view space.
    ml::CMat34 rot = *(const ml::CMat34*)input;
    sLodCameraEyePos.x = rot.m[0][3];
    sLodCameraEyePos.y = rot.m[1][3];
    sLodCameraEyePos.z = rot.m[2][3];
    rot.m[0][3] = 0.0f;
    rot.m[1][3] = 0.0f;
    rot.m[2][3] = 0.0f;

    sLodGlobalVecA.set(1.0f, 0.0f, 0.0f);
    sLodVec3Scratch.set(0.0f, 1.0f, 0.0f);
    PSMTXMultVec(rot.mtx, (Vec*)&sLodGlobalVecA, (Vec*)&sLodGlobalVecA);
    PSMTXMultVec(rot.mtx, (Vec*)&sLodVec3Scratch, (Vec*)&sLodVec3Scratch);
    normalizeLodAxis(sLodGlobalVecA);
    normalizeLodAxis(sLodVec3Scratch);

    LodCurrentRecordId = (u32)-1;
    LodCachedDistance = 1000000.0f;
    GXLoadPosMtxImm(sLodFixedViewMatrix.mtx, 0);
}

// ===========================================================================
// us-80467bf4  uploadLodMatrix  (matrix slot upload with 1-entry cache)
// ===========================================================================
void uploadLodMatrix(s32 index, s32 offset, const Mtx* mtx) {
    s32 slot = (index << 3) + ((LodMatrixSlotBias + offset) & 7);

    if ((LodStateFlags & 0x4) && LodMatrixCacheSlot == slot &&
        LodMatrixCachePtr == mtx) {
        return;
    }

    u8* record = (u8*)LodMatrixRecordBase + slot * 0xB4;
    Mtx work[3];
    PSMTXConcat(LodViewMatrix.mtx, *mtx, work[0]);
    PSMTXConcat(work[0], *(const Mtx*)(record + 0x1A4), work[1]);
    PSMTXConcat(work[0], *(const Mtx*)(record + 0x174), work[2]);

    u32 mtxId = 6;
    for (s32 i = 0; i < 3; ++i) {
        Mtx& normal = LodBillboardMatrixTable[i];
        Mtx t;
        PSMTXConcat(sLodFixedViewMatrix.mtx, work[i], t);
        GXLoadPosMtxImm(t, mtxId);
        PSMTXInverse(t, normal);
        PSMTXTranspose(normal, t);
        GXLoadNrmMtxImm(t, mtxId);
        mtxId += 3;
    }

    LodMatrixCacheSlot = slot;
    LodMatrixCachePtr = mtx;
    LodStateFlags |= 0x4;
}

// ===========================================================================
// us-80467d14  dispatchLodDraw  (per-record draw dispatch)
// ===========================================================================
void LOD::UnkClass_8046368C::dispatchLodDraw(LodDrawParam* p) {
    LodRec18* rec = (LodRec18*)(LodDrawRecords18 + p->f18 * 0x18);

    if (LodCurrentRecordId != rec->id) {
        LodStateFlags |= 0x01;
        LodStateFlags &= ~0xC2;
    } else {
        LodStateFlags &= ~0xC1;
    }

    LodMatrixSlotBias = p->f1A;
    LodFadeAlpha = p->f0C;
    setLodColorFactor(p->f0E);

    if (p->flags & 0x1000) {
        LodFadeGroupA = p->f1E;
        if (p->flags & 0x2000) {
            LodFadeGroupB = p->f1F;
            LodFadeGroupValue = p->f1C;
            LodStateFlags |= 0x40;
        }
        LodDrawDispatchTable[rec->kind - 2](sLodCacheTailFlag + rec->id,
                                       LodDrawRecords48 + p->f1A * 0x48);
        if ((LodStateFlags & 0x40) && !(LodStateFlags & 0x80)) {
            p->flags &= ~0x2000u;
        }
    } else {
        LodDrawDispatchTable[rec->kind - 2](sLodCacheTailFlag + rec->id,
                                       LodDrawRecords48 + p->f1A * 0x48);
    }

    LodCurrentRecordId = rec->id;
}

// ===========================================================================
// us-80467e80  bindLodCache  (cache object bind + dispatch)
// ===========================================================================
void LOD::UnkClass_8046368C::bindLodCache(u32 index, u32 value) {
    LodStateFlags |= 0x3;
    LodCurrentResFile = (u8*)((u32*)LodObjectRecords + index * 3 + 2);

    LodCacheObj* obj = (LodCacheObj*)((u32*)LodObjectRecords + index * 3)[3];
    u8* addr824 = (u8*)obj + obj->f24;
    u8* addr820 = (u8*)obj + obj->f0C;
    u8* addr81C = (u8*)obj + obj->f04;
    LodStateRecords = addr81C;
    LodTexSelRecords = addr820;
    LodIndTexMtxRecords = addr824;

    LOD::CLODCacheManagerS::initLodTables((u8*)obj + obj->f20);

    LodMatrixSlotBias = value;
    LodDrawDispatchTable[1]((u8*)obj + obj->f1C, LodDrawRecords48 + value * 0x48);
}

// ===========================================================================
// us-80467f30  func_80463F60  (pick dispatch, tail call)
// ===========================================================================
s32 LOD::UnkClass_8046368C::dispatchLodPick(const LodPickObj* obj) {
    return LodPickDispatchTable[obj->kind - 2](sLodCacheTailFlag + obj->off);
}

// ===========================================================================
// us-80467f5c  func_80463F8C  (conditional scalar updates, args in f1..f3)
// ===========================================================================
void setLodFadeScalars(f32 a, f32 b, f32 c) {
    if (0.0f != a) {
        LodFadeScalars[0] = a;
        LodStateFlags |= 0x8;
    }
    if (0.0f != b) {
        LodStateFlags |= 0x10;
        LodFadeScalars[1] = b;
    }
    if (0.0f == c) {
        return;
    }
    LodStateFlags |= 0x20;
    LodFadeScalars[2] = c;
}

// ===========================================================================
// us-80467fc8  func_80463FF8  (range crosses the distance limit?)
// ===========================================================================
s32 LOD::UnkClass_8046368C::isRangeActive(const LOD::LodDrawHeader* obj) {
    if (obj->field_0x24 & 0x2) {
        return isLodRangeStraddlesLimit((s32)obj->start * 60,
                                        (s32)obj->field_0x20 * 60);
    }
    return 1;
}

// ===========================================================================
// us-8046803c  bindLodVertexArrays  (register vertex arrays with GX)
// ===========================================================================
void bindLodVertexArrays(s32 count) {
    if (!(LodStateFlags & 0x2)) {
        LodStateFlags |= 0x2;
        GXSetArray(GX_VA_CLR0, LodColorArray, 4);
        s32 i = 0;
        while (i < count) {
            GXSetArray((GXAttr)(GX_VA_TEX0 + i), LodTexCoordArray, 8);
            ++i;
        }
        LodTexcoordHighWater = count;
    } else {
        s32 i = LodTexcoordHighWater;
        while (i < count) {
            GXSetArray((GXAttr)(GX_VA_TEX0 + i), LodTexCoordArray, 8);
            ++i;
        }
        if (LodTexcoordHighWater < count) {
            LodTexcoordHighWater = count;
        }
    }
    GXSetCullMode(GX_CULL_NONE);
}

// ===========================================================================
// us-804680f8  updateLodFade  (flag-driven fade update, returns "unchanged")
// ===========================================================================
s32 updateLodFade(u32 arg) {
    if (arg & 0x4) {
        s32 v = LodFadeAlpha;
        if (v == 0) {
            return 1;
        }
        if (v != 0xFF) {
            setLodFadeAlpha(v);
        }
    }

    if (LodStateFlags & 0x38) {
        if (arg & 0x78) {
            if ((arg & 0x18) == 0x18) {
                if (1.0f == LodFadeScalars[2]) {
                    return 1;
                }
                scaleLodFadeAlpha(1.0f - LodFadeScalars[2]);
                return 0;
            }
            if ((arg & 0x60) == 0x60) {
                if (1.0f != LodFadeScalars[2]) {
                    scaleLodFadeAlpha(LodFadeScalars[2]);
                }
                return 0;
            }
            for (s32 i = 0; i < 2; ++i) {
                if (LodStateFlags & (8u << i)) {
                    if (arg & (8u << i)) {
                        if (1.0f == LodFadeScalars[i]) {
                            return 1;
                        }
                        scaleLodFadeAlpha(1.0f - LodFadeScalars[i]);
                        return 0;
                    }
                    if (arg & (0x20u << i)) {
                        if (1.0f != LodFadeScalars[i]) {
                            scaleLodFadeAlpha(LodFadeScalars[i]);
                        }
                        return 0;
                    }
                } else if (arg & (0x20u << i)) {
                    return 1;
                }
            }
        }
    } else if (arg & 0x60) {
        return 1;
    }
    return 0;
}

// ===========================================================================
// us-8046828c  getLodFadeRatio  (fade ratio by group id)
// ===========================================================================
s32 getLodFadeRatio(s32 a, u32 b) {
    if (LodStateFlags & 0x40) {
        if ((s32)LodFadeGroupA == a) {
            if ((s32)LodFadeGroupValue >= (s32)b || b == 0) {
                return 0;
            }
            LodStateFlags |= 0x80;
            scaleLodFadeAlpha((f32)(s32)LodFadeGroupValue / (f32)(s32)b);
        } else if ((s32)LodFadeGroupB == a) {
            if ((s32)LodFadeGroupValue >= (s32)b || b == 0) {
                return 1;
            }
            LodStateFlags |= 0x80;
            scaleLodFadeAlpha(1.0f - (f32)(s32)LodFadeGroupValue / (f32)(s32)b);
        } else {
            return 1;
        }
    } else if ((s32)LodFadeGroupA != a) {
        return 1;
    }
    return 0;
}

// ===========================================================================
// us-804683a8  applyLodRangeFade  (range fade with entry/exit interpolation)
// ===========================================================================
s32 applyLodRangeFade(s32 a, s32 b, s32 da, s32 db) {
    if (a > b) {
        if (a <= LodDistanceLimit) {
            if (da != 0) {
                if (a + da > LodDistanceLimit) {
                    setLodFadeAlpha(255 - ((a + da - LodDistanceLimit) * 255) / da);
                } else {
                    LOD::UnkClass_804645CC::resetLodFlags();
                }
            } else {
                LOD::UnkClass_804645CC::resetLodFlags();
            }
            return 0;
        }
        if (b >= LodDistanceLimit) {
            if (db != 0) {
                if (b - db < LodDistanceLimit) {
                    setLodFadeAlpha(((b - LodDistanceLimit) * 255) / db);
                } else {
                    LOD::UnkClass_804645CC::resetLodFlags();
                }
            } else {
                LOD::UnkClass_804645CC::resetLodFlags();
            }
            return 0;
        }
    } else if (a <= LodDistanceLimit && b >= LodDistanceLimit) {
        if (da != 0 && a + da > LodDistanceLimit) {
            setLodFadeAlpha(255 - ((a + da - LodDistanceLimit) * 255) / da);
            return 0;
        }
        if (db != 0 && b - db < LodDistanceLimit) {
            setLodFadeAlpha(((b - LodDistanceLimit) * 255) / db);
            return 0;
        }
        LOD::UnkClass_804645CC::resetLodFlags();
        return 0;
    }
    return 1;
}

// ===========================================================================
// us-804684ec  isLodRangeStraddlesLimit  (does [a,b] straddle the distance limit?)
// ===========================================================================
s32 isLodRangeStraddlesLimit(s32 a, s32 b) {
    s32 lim;
    if (a > b) {
        lim = LodDistanceLimit;
        if (a <= lim) {
            return 1;
        }
        if (b >= lim) {
            return 1;
        }
    } else {
        lim = LodDistanceLimit;
        if (a <= lim) {
            if (b >= lim) {
                return 1;
            }
        }
    }
    return 0;
}

// ===========================================================================
// us-8046853c  static initializer  (construct the two 8x0x30 BSS work arrays)
// ===========================================================================
namespace {
struct LodMatrixTableInit {
    LodMatrixTableInit() {
        __construct_array(LodMatrixWorkArea, (ConstructorDestructor)cfCam_nopCtorSlot, NULL, 0x30, 8);
        __construct_array(LodBillboardMatrixTable, (ConstructorDestructor)cfCam_nopCtorSlot, NULL, 0x30, 8);
    }
};
LodMatrixTableInit sLodMatrixTableInit;
}
