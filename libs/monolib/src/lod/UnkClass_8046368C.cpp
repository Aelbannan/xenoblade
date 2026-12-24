// State shared by the LOD draw code: the view, the element that is drawn and the
// fades. Dispatches the elements to the draw code of their type.

#include <harness_catalog.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_triangular.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "monolib/lod/code_804645CC.hpp"
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/lod/UnkClass_8046D144.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"
#include "monolib/effect/code_804CC2B8.hpp"

extern const u32 sLodMask = 0xFE;

LODFileHeader* LodBufferBase;  // current file
u8* LodCurrentObject;
u8* LodTexCoordArray;
u8* LodColorArray;
LODTypeDesc* LodTypeDescs;
LODElemDesc* LodElemDescs;
nw4r::g3d::ResFile* LodCurrentResFile;
LOD::LODG3dMgr* LodObjectRecords;
const u16* LodMatrixIndexTable;
LODAnimElem* LodMatrixDataTable;
s32 LodTexcoordHighWater;
s32 LodObjectIndex;
s32 LodMatrixCacheSlot;
const Mtx* LodMatrixCachePtr;
s32 LodMatrixSlotBias;
f32 LodNodeMtxFrame;
s32 LodFadeAlpha;
LOD::UnkClass_8046A530* LodMatrixRecordBase;
u32 LodStateFlags;
u32 LodCurrentRecordId;
s32 LodTimeOfDay;
u32 LodFadeGroupA;
u32 LodFadeGroupB;
u32 LodFadeGroupValue;
s16 LodNormalStride;

ml::CVec3 sLodCameraRight;            // camera right axis (x axis in view space)
ml::CVec3 sLodCameraUp;           // camera up axis (y axis in view space)
ml::CVec3 sLodCameraEyePos;          // camera position
ml::CMat34 sLodFixedViewMatrix;      // inverse of the camera matrix
ml::CMat34 LodViewMatrix;
f32 LodFadeScalars[4];
ml::CMat34 LodMatrixWorkArea[8];
ml::CMat34 LodBillboardMatrixTable[8]; // normal matrices of the current record

// Tests whether the draw data of a type is shown at the current time of day.
typedef s32 (*LodPickFn)(void*);

// By LODTypeDesc::mKind - 2.
LOD::LodDrawFn LodDrawDispatchTable[3] = {
    (LOD::LodDrawFn)&LOD::UnkClass_804645CC::drawLodRecordExt,
    (LOD::LodDrawFn)&LOD::UnkClass_80468434::dispatchLodRecord,
    (LOD::LodDrawFn)&LOD::UnkClass_804645CC::drawLodRecord,
};
LodPickFn LodPickDispatchTable[3] = {
    (LodPickFn)&LOD::UnkClass_8046368C::isRecordVisible,
    (LodPickFn)&LOD::UnkClass_80468434::dispatchLodRecords,
    (LodPickFn)&LOD::UnkClass_8046368C::isRecordVisible,
};

// Normalize a view axis; a zero-length axis becomes ml::CVec3::zero.
static inline void normalizeLodAxis(ml::CVec3& axis) {
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z == 0.0f) {
        axis.setZero();
    } else {
        PSVECNormalize((Vec*)&axis, (Vec*)&axis);
    }
}

// Start of a draw pass.
void LOD::UnkClass_8046368C::setupLodFrame(
    const Mtx* input, LODTypeDesc* types, LODG3dMgr* g3dMgr, u8* texCoords,
    u8* colors, UnkClass_8046A530* swings, LODElemDesc* elems, LODAnimElem* outs, const u16* outIndices) {
    LodTypeDescs = types;
    LodStateFlags = 0;
    sLodFixedViewMatrix = *(const ml::CMat34*)input;
    LodObjectRecords = g3dMgr;
    LodTexCoordArray = texCoords;
    LodColorArray = colors;
    LodMatrixRecordBase = swings;
    LodElemDescs = elems;
    LodMatrixIndexTable = outIndices;
    LodMatrixDataTable = outs;

    sLodFixedViewMatrix.invert(&sLodFixedViewMatrix);
    GXSetCurrentMtx(0);
    LODFileHeader* file = LodBufferBase;
    LOD::UnkClass_8046368C::selectLinearLookup();

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    if (file->mVersion >= 0x3EE) {
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
        LodNormalStride = 6;
        if (file->mVersion >= 0x3EF) {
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

    sLodCameraRight.set(1.0f, 0.0f, 0.0f);
    sLodCameraUp.set(0.0f, 1.0f, 0.0f);
    PSMTXMultVec(rot.mtx, (Vec*)&sLodCameraRight, (Vec*)&sLodCameraRight);
    PSMTXMultVec(rot.mtx, (Vec*)&sLodCameraUp, (Vec*)&sLodCameraUp);
    normalizeLodAxis(sLodCameraRight);
    normalizeLodAxis(sLodCameraUp);

    LodCurrentRecordId = (u32)-1;
    LodNodeMtxFrame = 1000000.0f;
    GXLoadPosMtxImm(sLodFixedViewMatrix.mtx, 0);
}

// Loads the matrices of something that swings: the fixed point of the chain and its
// two moving points.
void uploadLodMatrix(s32 index, s32 offset, const Mtx* mtx) {
    s32 slot = (index << 3) + ((LodMatrixSlotBias + offset) & 7);

    if ((LodStateFlags & 0x4) && LodMatrixCacheSlot == slot &&
        LodMatrixCachePtr == mtx) {
        return;
    }

    const LOD::LODElement_8046A530* record = &LodMatrixRecordBase->mElems[slot];
    ml::CMat34 work[3];
    PSMTXConcat(LodViewMatrix.mtx, *mtx, work[0].mtx);
    ml::CMat34::mul(work[1], record->mMtxB, work[0]);
    ml::CMat34::mul(work[2], record->mMtxA, work[0]);

    u32 mtxId = 6;
    for (int i = 0; i < 3; i++) {
        ml::CMat34 t;
        ml::CMat34::mul(t, work[i], sLodFixedViewMatrix);
        GXLoadPosMtxImm(t.mtx, mtxId);
        ml::CMat34& normal = LodBillboardMatrixTable[i];
        PSMTXInverse(t.mtx, normal.mtx);
        PSMTXTranspose(normal.mtx, t.mtx);
        GXLoadNrmMtxImm(t.mtx, mtxId);
        mtxId += 3;
    }

    LodMatrixCacheSlot = slot;
    LodMatrixCachePtr = mtx;
    LodStateFlags |= 0x4;
}

// Draws an element of the file.
void LOD::UnkClass_8046368C::dispatchLodDraw(LODElem* p) {
    LODTypeDesc* rec = &LodTypeDescs[p->mSlot];

    if (LodCurrentRecordId != rec->mData) {
        LodStateFlags |= 0x01;
        LodStateFlags &= ~0xC2;
    } else {
        LodStateFlags &= ~0xC1;
    }

    LodMatrixSlotBias = p->mIndex;
    LodFadeAlpha = p->mNearAlpha;
    setLodColorFactor(p->mAlpha);

    if (p->mFlags & 0x1000) {
        LodFadeGroupA = p->mGroup;
        if (p->mFlags & 0x2000) {
            LodFadeGroupB = p->mPrevGroup;
            LodFadeGroupValue = p->mGroupFrame;
            LodStateFlags |= 0x40;
        }
        LodDrawDispatchTable[rec->mKind - 2](LodBufferBase->getData<void>(rec->mData),
                                       &LodElemDescs[p->mIndex]);
        if ((LodStateFlags & 0x40) && !(LodStateFlags & 0x80)) {
            p->mFlags &= ~0x2000u;
        }
    } else {
        LodDrawDispatchTable[rec->mKind - 2](LodBufferBase->getData<void>(rec->mData),
                                       &LodElemDescs[p->mIndex]);
    }

    LodCurrentRecordId = rec->mData;
}

// Draws an element of a block.
void LOD::UnkClass_8046368C::bindLodCache(u32 index, u32 value, f32 scale) {
    LodStateFlags |= 0x3;
    LodCurrentResFile = &LodObjectRecords->mChildren[index].mResFile;

    LODBlockHeader* block = LodObjectRecords->mChildren[index].mBlock;
    LodIndTexMtxEntry* indTexMtx = block->getData<LodIndTexMtxEntry>(block->mIndTexMtxOffset);
    LodTexSel* texSel = block->getData<LodTexSel>(block->mTexSelOffset);
    LodStateRec* state = block->getData<LodStateRec>(block->mStateOffset);
    LodStateRecords = state;
    LodTexSelRecords = texSel;
    LodIndTexMtxRecords = indTexMtx;

    LOD::LODCurve::initLodTables(block->getData<u8>(block->mCurveOffset));

    LodMatrixSlotBias = value;
    LodDrawDispatchTable[1](block->getData<void>(block->mDrawObjOffset), &LodElemDescs[value]);
}

s32 LOD::UnkClass_8046368C::dispatchLodPick(const LODTypeDesc* obj) {
    return LodPickDispatchTable[obj->mKind - 2](LodBufferBase->getData<void>(obj->mData));
}

void setLodFadeScalars(s16 mode, f32 a, f32 b, f32 c) {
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

s32 LOD::UnkClass_8046368C::isRecordVisible(const LOD::UnkClass_804645CC* rec) {
    if (rec->mFlags & 0x2) {
        return isLodTimeInRange(rec->mStartMinute * 60, rec->mEndMinute * 60);
    }
    return 1;
}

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

// Fades by the closeness of the camera and by the look of the map the command
// belongs to. True when it is not shown.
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

// Fades by the group of the element. True when it is not shown.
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

// Fades by the time of day. True when it is not shown.
s32 applyLodTimeFade(s32 a, s32 b, s32 da, s32 db) {
    if (a > b) {
        if (a <= LodTimeOfDay) {
            if (da != 0) {
                if (a + da > LodTimeOfDay) {
                    setLodFadeAlpha(255 - ((a + da - LodTimeOfDay) * 255) / da);
                } else {
                    LOD::UnkClass_804645CC::resetLodFlags();
                }
            } else {
                LOD::UnkClass_804645CC::resetLodFlags();
            }
            return 0;
        }
        if (b >= LodTimeOfDay) {
            if (db != 0) {
                if (b - db < LodTimeOfDay) {
                    setLodFadeAlpha(((b - LodTimeOfDay) * 255) / db);
                } else {
                    LOD::UnkClass_804645CC::resetLodFlags();
                }
            } else {
                LOD::UnkClass_804645CC::resetLodFlags();
            }
            return 0;
        }
    } else if (a <= LodTimeOfDay && b >= LodTimeOfDay) {
        if (da != 0 && a + da > LodTimeOfDay) {
            setLodFadeAlpha(255 - ((a + da - LodTimeOfDay) * 255) / da);
            return 0;
        }
        if (db != 0 && b - db < LodTimeOfDay) {
            setLodFadeAlpha(((b - LodTimeOfDay) * 255) / db);
            return 0;
        }
        LOD::UnkClass_804645CC::resetLodFlags();
        return 0;
    }
    return 1;
}

s32 isLodTimeInRange(s32 a, s32 b) {
    s32 lim;
    if (a > b) {
        lim = LodTimeOfDay;
        if (a <= lim) {
            return 1;
        }
        if (b >= lim) {
            return 1;
        }
    } else {
        lim = LodTimeOfDay;
        if (a <= lim) {
            if (b >= lim) {
                return 1;
            }
        }
    }
    return 0;
}
