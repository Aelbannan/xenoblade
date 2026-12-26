// State shared by the LOD draw code: the view, the element that is drawn and the
// fades. Dispatches the elements to the draw code of their type.

#include <harness_catalog.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_triangular.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "monolib/lod/LODGXState.hpp"
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/lod/LODManager.hpp"
#include "libs/monolib/src/lod/LODObjectDraw.hpp"
#include "monolib/effect/EffectScene.hpp"

const u32 sLodMask = 0xFE;

LODFileHeader* LodBufferBase;  // current file
LOD::LodDrawObject* LodCurrentObject;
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
LOD::LODSwing* LodMatrixRecordBase;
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
    (LOD::LodDrawFn)&LOD::LODBillboard::drawLodRecordExt,
    (LOD::LodDrawFn)&LOD::LODObjectDraw::dispatchLodRecord,
    (LOD::LodDrawFn)&LOD::LODBillboard::drawLodRecord,
};
LodPickFn LodPickDispatchTable[3] = {
    (LodPickFn)&LOD::LODElemDraw::isRecordVisible,
    (LodPickFn)&LOD::LODObjectDraw::dispatchLodRecords,
    (LodPickFn)&LOD::LODElemDraw::isRecordVisible,
};

// Normalize a view axis; a zero-length axis becomes ml::CVec3::zero.
static inline void normalizeLodAxis(ml::CVec3& axis) {
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z == 0.0f) {
        axis.setZero();
    } else {
        PSVECNormalize(axis, axis);
    }
}

// Start of a draw pass.
void LOD::LODElemDraw::setupLodFrame(
    const Mtx* input, LODTypeDesc* types, LODG3dMgr* g3dMgr, u8* texCoords,
    u8* colors, LODSwing* swings, LODElemDesc* elems, LODAnimElem* outs, const u16* outIndices) {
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
    GXSetCurrentMtx(GX_PNMTX0);
    LODFileHeader* file = LodBufferBase;
    LOD::LODElemDraw::selectLinearLookup();

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    if (file->mVersion >= 0x3EE) {
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
        LodNormalStride = 6;
        if (file->mVersion >= 0x3EF) {
            LOD::LODElemDraw::selectCubicLookup();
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
    PSMTXMultVec(rot.mtx, sLodCameraRight, sLodCameraRight);
    PSMTXMultVec(rot.mtx, sLodCameraUp, sLodCameraUp);
    normalizeLodAxis(sLodCameraRight);
    normalizeLodAxis(sLodCameraUp);

    LodCurrentRecordId = (u32)-1;
    LodNodeMtxFrame = 1000000.0f;
    GXLoadPosMtxImm(sLodFixedViewMatrix.mtx, GX_PNMTX0);
}

// Loads the matrices of something that swings: the fixed point of the chain and its
// two moving points.
void uploadLodMatrix(s32 index, s32 offset, const Mtx* mtx) {
    s32 slot = (index << 3) + ((LodMatrixSlotBias + offset) & 7);

    if ((LodStateFlags & LOD_STATE_SWING_MTX) && LodMatrixCacheSlot == slot &&
        LodMatrixCachePtr == mtx) {
        return;
    }

    const LOD::LODSwingChain* record = &LodMatrixRecordBase->mElems[slot];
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
    LodStateFlags |= LOD_STATE_SWING_MTX;
}

// Draws an element of the file.
void LOD::LODElemDraw::dispatchLodDraw(LODElem* p) {
    LODTypeDesc* rec = &LodTypeDescs[p->mSlot];

    if (LodCurrentRecordId != rec->mData) {
        LodStateFlags |= LOD_STATE_NEW_OBJECT;
        LodStateFlags &= ~(LOD_STATE_ARRAYS | LOD_STATE_GROUP_FADE | LOD_STATE_GROUP_FADING);
    } else {
        LodStateFlags &= ~(LOD_STATE_NEW_OBJECT | LOD_STATE_GROUP_FADE | LOD_STATE_GROUP_FADING);
    }

    LodMatrixSlotBias = p->mIndex;
    LodFadeAlpha = p->mNearAlpha;
    setLodColorFactor(p->mAlpha);

    if (p->mFlags & LODElem::FLAG_HAS_GROUPS) {
        LodFadeGroupA = p->mGroup;
        if (p->mFlags & LODElem::FLAG_GROUP_FADE) {
            LodFadeGroupB = p->mPrevGroup;
            LodFadeGroupValue = p->mGroupFrame;
            LodStateFlags |= LOD_STATE_GROUP_FADE;
        }
        LodDrawDispatchTable[rec->mKind - 2](LodBufferBase->getData<void>(rec->mData),
                                       &LodElemDescs[p->mIndex]);
        if ((LodStateFlags & LOD_STATE_GROUP_FADE) && !(LodStateFlags & LOD_STATE_GROUP_FADING)) {
            p->mFlags &= ~LODElem::FLAG_GROUP_FADE;
        }
    } else {
        LodDrawDispatchTable[rec->mKind - 2](LodBufferBase->getData<void>(rec->mData),
                                       &LodElemDescs[p->mIndex]);
    }

    LodCurrentRecordId = rec->mData;
}

// Draws an element of a block.
void LOD::LODElemDraw::bindLodCache(u32 index, u32 value, f32 scale) {
    LodStateFlags |= LOD_STATE_NEW_OBJECT | LOD_STATE_ARRAYS;
    LodCurrentResFile = &LodObjectRecords->mChildren[index].mResFile;

    LODBlockHeader* block = LodObjectRecords->mChildren[index].mBlock;
    LodIndTexMtxEntry* indTexMtx = block->getData<LodIndTexMtxEntry>(block->mIndTexMtxOffset);
    LodTexSel* texSel = block->getData<LodTexSel>(block->mTexSelOffset);
    LodStateRec* state = block->getData<LodStateRec>(block->mStateOffset);
    LodStateRecords = state;
    LodTexSelRecords = texSel;
    LodIndTexMtxRecords = indTexMtx;

    LOD::LODCurve::initLodTables(block->getData<LOD::LODCacheHeader>(block->mCurveOffset));

    LodMatrixSlotBias = value;
    LodDrawDispatchTable[1](block->getData<void>(block->mDrawObjOffset), &LodElemDescs[value]);
}

s32 LOD::LODElemDraw::dispatchLodPick(const LODTypeDesc* obj) {
    return LodPickDispatchTable[obj->mKind - 2](LodBufferBase->getData<void>(obj->mData));
}

void setLodFadeScalars(s16 mode, f32 a, f32 b, f32 c) {
    if (0.0f != a) {
        LodFadeScalars[0] = a;
        LodStateFlags |= LOD_STATE_LOOK_1;
    }
    if (0.0f != b) {
        LodStateFlags |= LOD_STATE_LOOK_2;
        LodFadeScalars[1] = b;
    }
    if (0.0f == c) {
        return;
    }
    LodStateFlags |= LOD_STATE_LOOK_ANY;
    LodFadeScalars[2] = c;
}

bool LOD::LODElemDraw::isRecordVisible(const LOD::LODBillboard* rec) {
    if (rec->mFlags & LOD_COMMAND_TIME_RANGE) {
        return isLodTimeInRange(rec->mStartMinute * 60, rec->mEndMinute * 60);
    }
    return true;
}

void bindLodVertexArrays(s32 count) {
    if (!(LodStateFlags & LOD_STATE_ARRAYS)) {
        LodStateFlags |= LOD_STATE_ARRAYS;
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
s32 updateLodFade(u32 flags) {
    if (flags & LOD_COMMAND_NEAR_FADE) {
        s32 v = LodFadeAlpha;
        if (v == 0) {
            return 1;
        }
        if (v != 0xFF) {
            setLodFadeAlpha(v);
        }
    }

    if (LodStateFlags & (LOD_STATE_LOOK_1 | LOD_STATE_LOOK_2 | LOD_STATE_LOOK_ANY)) {
        if (flags & (LOD_COMMAND_NOT_LOOK_1 | LOD_COMMAND_NOT_LOOK_2 | LOD_COMMAND_LOOK_1 | LOD_COMMAND_LOOK_2)) {
            if ((flags & (LOD_COMMAND_NOT_LOOK_1 | LOD_COMMAND_NOT_LOOK_2)) ==
                (LOD_COMMAND_NOT_LOOK_1 | LOD_COMMAND_NOT_LOOK_2)) {
                if (1.0f == LodFadeScalars[2]) {
                    return 1;
                }
                scaleLodFadeAlpha(1.0f - LodFadeScalars[2]);
                return 0;
            }
            if ((flags & (LOD_COMMAND_LOOK_1 | LOD_COMMAND_LOOK_2)) == (LOD_COMMAND_LOOK_1 | LOD_COMMAND_LOOK_2)) {
                if (1.0f != LodFadeScalars[2]) {
                    scaleLodFadeAlpha(LodFadeScalars[2]);
                }
                return 0;
            }
            for (s32 i = 0; i < 2; ++i) {
                if (LodStateFlags & (LOD_STATE_LOOK_1 << i)) {
                    if (flags & (LOD_COMMAND_NOT_LOOK_1 << i)) {
                        if (1.0f == LodFadeScalars[i]) {
                            return 1;
                        }
                        scaleLodFadeAlpha(1.0f - LodFadeScalars[i]);
                        return 0;
                    }
                    if (flags & (LOD_COMMAND_LOOK_1 << i)) {
                        if (1.0f != LodFadeScalars[i]) {
                            scaleLodFadeAlpha(LodFadeScalars[i]);
                        }
                        return 0;
                    }
                } else if (flags & (LOD_COMMAND_LOOK_1 << i)) {
                    return 1;
                }
            }
        }
    } else if (flags & (LOD_COMMAND_LOOK_1 | LOD_COMMAND_LOOK_2)) {
        return 1;
    }
    return 0;
}

// Fades by the group of the element. True when it is not shown.
s32 getLodFadeRatio(s32 a, u32 b) {
    if (LodStateFlags & LOD_STATE_GROUP_FADE) {
        if ((s32)LodFadeGroupA == a) {
            if ((s32)LodFadeGroupValue >= (s32)b || b == 0) {
                return 0;
            }
            LodStateFlags |= LOD_STATE_GROUP_FADING;
            scaleLodFadeAlpha((f32)(s32)LodFadeGroupValue / (f32)(s32)b);
        } else if ((s32)LodFadeGroupB == a) {
            if ((s32)LodFadeGroupValue >= (s32)b || b == 0) {
                return 1;
            }
            LodStateFlags |= LOD_STATE_GROUP_FADING;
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
                    LOD::LODBillboard::resetLodFlags();
                }
            } else {
                LOD::LODBillboard::resetLodFlags();
            }
            return 0;
        }
        if (b >= LodTimeOfDay) {
            if (db != 0) {
                if (b - db < LodTimeOfDay) {
                    setLodFadeAlpha(((b - LodTimeOfDay) * 255) / db);
                } else {
                    LOD::LODBillboard::resetLodFlags();
                }
            } else {
                LOD::LODBillboard::resetLodFlags();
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
        LOD::LODBillboard::resetLodFlags();
        return 0;
    }
    return 1;
}

bool isLodTimeInRange(s32 a, s32 b) {
    s32 lim;
    if (a > b) {
        lim = LodTimeOfDay;
        if (a <= lim) {
            return true;
        }
        if (b >= lim) {
            return true;
        }
    } else {
        lim = LodTimeOfDay;
        if (a <= lim) {
            if (b >= lim) {
                return true;
            }
        }
    }
    return false;
}
