// State shared by the LOD draw code: the view, the element that is drawn and the
// fades. Dispatches the elements to the draw code of their type.

#include <types.h>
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

const u32 sLodHideFlags = 0xFE;

LODFileHeader* LodFile;
LOD::LodDrawObject* LodCurrentObject;
u8* LodTexCoordArray;
u8* LodColorArray;
LODTypeDesc* LodTypeDescs;
LODElemDesc* LodElemDescs;
nw4r::g3d::ResFile* LodCurrentResFile;
LOD::LODG3dMgr* LodG3dMgr;
const u16* LodAnimIndices;
LODAnimElem* LodAnimElems;
s32 LodTexCoordArrayCount;
s32 LodDrawChain;
s32 LodSwingMtxChain;
const Mtx* LodSwingMtxBase;
s32 LodElemIndex;
f32 LodNodeMtxFrame;
s32 LodNearAlpha;
LOD::LODSwing* LodSwings;
u32 LodStateFlags;
u32 LodCurrentTypeData;
s32 LodTimeOfDay;
u32 LodGroup;
u32 LodPrevGroup;
u32 LodGroupFrame;
s16 LodNormalStride;

ml::CVec3 sLodCameraRight;
ml::CVec3 sLodCameraUp;
ml::CVec3 sLodCameraEyePos;
ml::CMat34 sLodViewMtx;      // world to camera
ml::CMat34 LodElemMtx;
f32 LodWeatherAlphas[4];
ml::CMat34 LodNodeMtxs[8];
ml::CMat34 LodInvNodeMtxs[8]; // camera to node

// Tests whether the draw data of a type is shown at the current time of day.
typedef s32 (*LodShownFn)(void*);

// By LODTypeDesc::mKind - 2.
LOD::LodDrawFn LodDrawTable[3] = {
    (LOD::LodDrawFn)&LOD::LODBillboard::drawFacing,
    (LOD::LodDrawFn)&LOD::LODObjectDraw::drawObject,
    (LOD::LodDrawFn)&LOD::LODBillboard::drawUpright,
};
LodShownFn LodShownTable[3] = {
    (LodShownFn)&LOD::LODElemDraw::isBillboardShown,
    (LodShownFn)&LOD::LODObjectDraw::isObjectShown,
    (LodShownFn)&LOD::LODElemDraw::isBillboardShown,
};

// Normalizes an axis; a null one stays null.
static inline void normalizeLodAxis(ml::CVec3& axis) {
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z == 0.0f) {
        axis.setZero();
    } else {
        PSVECNormalize(axis, axis);
    }
}

// Start of a draw pass.
void LOD::LODElemDraw::beginDraw(
    const Mtx* cameraMtx, LODTypeDesc* types, LODG3dMgr* g3dMgr, u8* texCoords,
    u8* colors, LODSwing* swings, LODElemDesc* elems, LODAnimElem* animElems, const u16* animIndices) {
    LodTypeDescs = types;
    LodStateFlags = 0;
    sLodViewMtx = *(const ml::CMat34*)cameraMtx;
    LodG3dMgr = g3dMgr;
    LodTexCoordArray = texCoords;
    LodColorArray = colors;
    LodSwings = swings;
    LodElemDescs = elems;
    LodAnimIndices = animIndices;
    LodAnimElems = animElems;

    sLodViewMtx.invert(&sLodViewMtx);
    GXSetCurrentMtx(GX_PNMTX0);
    LODFileHeader* file = LodFile;
    LOD::LODElemDraw::selectLinearCurves();

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    if (file->mVersion >= 1006) {
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
        LodNormalStride = 6;
        if (file->mVersion >= 1007) {
            LOD::LODElemDraw::selectHermiteCurves();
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

    // Position of the camera, and its x and y axes in the world.
    ml::CMat34 rot = *(const ml::CMat34*)cameraMtx;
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

    LodCurrentTypeData = (u32)-1;
    LodNodeMtxFrame = 1000000.0f;
    GXLoadPosMtxImm(sLodViewMtx.mtx, GX_PNMTX0);
}

// Loads the matrices of something that swings: the fixed point of the chain and its
// two moving points.
void loadLodSwingMtx(s32 set, s32 chain, const Mtx* mtx) {
    s32 slot = (set << 3) + ((LodElemIndex + chain) & 7);

    if ((LodStateFlags & LOD_STATE_SWING_MTX) && LodSwingMtxChain == slot &&
        LodSwingMtxBase == mtx) {
        return;
    }

    const LOD::LODSwingChain* swing = &LodSwings->mChains[slot];
    ml::CMat34 work[3];
    PSMTXConcat(LodElemMtx.mtx, *mtx, work[0].mtx);
    ml::CMat34::mul(work[1], swing->mMidMtx, work[0]);
    ml::CMat34::mul(work[2], swing->mTipMtx, work[0]);

    u32 mtxId = 6;
    for (int i = 0; i < 3; i++) {
        ml::CMat34 t;
        ml::CMat34::mul(t, work[i], sLodViewMtx);
        GXLoadPosMtxImm(t.mtx, mtxId);
        ml::CMat34& inv = LodInvNodeMtxs[i];
        PSMTXInverse(t.mtx, inv.mtx);
        PSMTXTranspose(inv.mtx, t.mtx);
        GXLoadNrmMtxImm(t.mtx, mtxId);
        mtxId += 3;
    }

    LodSwingMtxChain = slot;
    LodSwingMtxBase = mtx;
    LodStateFlags |= LOD_STATE_SWING_MTX;
}

// Draws an element of the file.
void LOD::LODElemDraw::drawElement(LODElem* p) {
    LODTypeDesc* rec = &LodTypeDescs[p->mSlot];

    if (LodCurrentTypeData != rec->mData) {
        LodStateFlags |= LOD_STATE_NEW_OBJECT;
        LodStateFlags &= ~(LOD_STATE_ARRAYS | LOD_STATE_GROUP_FADE | LOD_STATE_GROUP_FADING);
    } else {
        LodStateFlags &= ~(LOD_STATE_NEW_OBJECT | LOD_STATE_GROUP_FADE | LOD_STATE_GROUP_FADING);
    }

    LodElemIndex = p->mIndex;
    LodNearAlpha = p->mNearAlpha;
    setLodElementAlpha(p->mAlpha);

    if (p->mFlags & LODElem::FLAG_HAS_GROUPS) {
        LodGroup = p->mGroup;
        if (p->mFlags & LODElem::FLAG_GROUP_FADE) {
            LodPrevGroup = p->mPrevGroup;
            LodGroupFrame = p->mGroupFrame;
            LodStateFlags |= LOD_STATE_GROUP_FADE;
        }
        LodDrawTable[rec->mKind - 2](LodFile->getData<void>(rec->mData),
                                       &LodElemDescs[p->mIndex]);
        if ((LodStateFlags & LOD_STATE_GROUP_FADE) && !(LodStateFlags & LOD_STATE_GROUP_FADING)) {
            p->mFlags &= ~LODElem::FLAG_GROUP_FADE;
        }
    } else {
        LodDrawTable[rec->mKind - 2](LodFile->getData<void>(rec->mData),
                                       &LodElemDescs[p->mIndex]);
    }

    LodCurrentTypeData = rec->mData;
}

// Draws an element of a block.
void LOD::LODElemDraw::drawBlockElement(u32 slot, u32 elemIndex, f32 scale) {
    LodStateFlags |= LOD_STATE_NEW_OBJECT | LOD_STATE_ARRAYS;
    LodCurrentResFile = &LodG3dMgr->mBlocks[slot].mResFile;

    LODBlockHeader* block = LodG3dMgr->mBlocks[slot].mBlock;
    LodIndTexMtxEntry* indTexMtx = block->getData<LodIndTexMtxEntry>(block->mIndTexMtxOffset);
    LodTexSel* texSel = block->getData<LodTexSel>(block->mTexSelOffset);
    LodStateRec* state = block->getData<LodStateRec>(block->mStateOffset);
    LodStateRecords = state;
    LodTexSelRecords = texSel;
    LodIndTexMtxRecords = indTexMtx;

    LOD::LODCurve::setTables(block->getData<LOD::LODCacheHeader>(block->mCurveOffset));

    LodElemIndex = elemIndex;
    LodDrawTable[1](block->getData<void>(block->mDrawObjOffset), &LodElemDescs[elemIndex]);
}

s32 LOD::LODElemDraw::isTypeShown(const LODTypeDesc* obj) {
    return LodShownTable[obj->mKind - 2](LodFile->getData<void>(obj->mData));
}

void setLodWeatherAlphas(s16 mode, f32 weatherA, f32 weatherB, f32 any) {
    if (0.0f != weatherA) {
        LodWeatherAlphas[0] = weatherA;
        LodStateFlags |= LOD_STATE_WEATHER_A;
    }
    if (0.0f != weatherB) {
        LodStateFlags |= LOD_STATE_WEATHER_B;
        LodWeatherAlphas[1] = weatherB;
    }
    if (0.0f == any) {
        return;
    }
    LodStateFlags |= LOD_STATE_WEATHER_ANY;
    LodWeatherAlphas[2] = any;
}

bool LOD::LODElemDraw::isBillboardShown(const LOD::LODBillboard* rec) {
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
        LodTexCoordArrayCount = count;
    } else {
        s32 i = LodTexCoordArrayCount;
        while (i < count) {
            GXSetArray((GXAttr)(GX_VA_TEX0 + i), LodTexCoordArray, 8);
            ++i;
        }
        if (LodTexCoordArrayCount < count) {
            LodTexCoordArrayCount = count;
        }
    }
    GXSetCullMode(GX_CULL_NONE);
}

// Fades by the closeness of the camera and by the weather the
// command is for (LOD_COMMAND_WEATHER_A).
bool applyLodWeatherFade(u32 flags) {
    if (flags & LOD_COMMAND_NEAR_FADE) {
        s32 v = LodNearAlpha;
        if (v == 0) {
            return true;
        }
        if (v != 0xFF) {
            setLodFadeAlpha(v);
        }
    }

    if (LodStateFlags & (LOD_STATE_WEATHER_A | LOD_STATE_WEATHER_B | LOD_STATE_WEATHER_ANY)) {
        if (flags & (LOD_COMMAND_NOT_WEATHER_A | LOD_COMMAND_NOT_WEATHER_B |
                     LOD_COMMAND_WEATHER_A | LOD_COMMAND_WEATHER_B)) {
            if ((flags & (LOD_COMMAND_NOT_WEATHER_A | LOD_COMMAND_NOT_WEATHER_B)) ==
                (LOD_COMMAND_NOT_WEATHER_A | LOD_COMMAND_NOT_WEATHER_B)) {
                if (1.0f == LodWeatherAlphas[2]) {
                    return true;
                }
                scaleLodFadeAlpha(1.0f - LodWeatherAlphas[2]);
                return false;
            }
            if ((flags & (LOD_COMMAND_WEATHER_A | LOD_COMMAND_WEATHER_B)) ==
                (LOD_COMMAND_WEATHER_A | LOD_COMMAND_WEATHER_B)) {
                if (1.0f != LodWeatherAlphas[2]) {
                    scaleLodFadeAlpha(LodWeatherAlphas[2]);
                }
                return false;
            }
            for (s32 i = 0; i < 2; ++i) {
                if (LodStateFlags & (LOD_STATE_WEATHER_A << i)) {
                    if (flags & (LOD_COMMAND_NOT_WEATHER_A << i)) {
                        if (1.0f == LodWeatherAlphas[i]) {
                            return true;
                        }
                        scaleLodFadeAlpha(1.0f - LodWeatherAlphas[i]);
                        return false;
                    }
                    if (flags & (LOD_COMMAND_WEATHER_A << i)) {
                        if (1.0f != LodWeatherAlphas[i]) {
                            scaleLodFadeAlpha(LodWeatherAlphas[i]);
                        }
                        return false;
                    }
                } else if (flags & (LOD_COMMAND_WEATHER_A << i)) {
                    return true;
                }
            }
        }
    } else if (flags & (LOD_COMMAND_WEATHER_A | LOD_COMMAND_WEATHER_B)) {
        return true;
    }
    return false;
}

// Fades in the current group of the element and fades out the one before it.
bool applyLodGroupFade(s32 group, u32 frames) {
    if (LodStateFlags & LOD_STATE_GROUP_FADE) {
        if ((s32)LodGroup == group) {
            if ((s32)LodGroupFrame >= (s32)frames || frames == 0) {
                return false;
            }
            LodStateFlags |= LOD_STATE_GROUP_FADING;
            scaleLodFadeAlpha((f32)(s32)LodGroupFrame / (f32)(s32)frames);
        } else if ((s32)LodPrevGroup == group) {
            if ((s32)LodGroupFrame >= (s32)frames || frames == 0) {
                return true;
            }
            LodStateFlags |= LOD_STATE_GROUP_FADING;
            scaleLodFadeAlpha(1.0f - (f32)(s32)LodGroupFrame / (f32)(s32)frames);
        } else {
            return true;
        }
    } else if ((s32)LodGroup != group) {
        return true;
    }
    return false;
}

// Fades by the time of day.
bool applyLodTimeFade(s32 start, s32 end, s32 fadeIn, s32 fadeOut) {
    if (start > end) {
        if (start <= LodTimeOfDay) {
            if (fadeIn != 0) {
                if (start + fadeIn > LodTimeOfDay) {
                    setLodFadeAlpha(255 - ((start + fadeIn - LodTimeOfDay) * 255) / fadeIn);
                } else {
                    LOD::LODBillboard::clearFade();
                }
            } else {
                LOD::LODBillboard::clearFade();
            }
            return false;
        }
        if (end >= LodTimeOfDay) {
            if (fadeOut != 0) {
                if (end - fadeOut < LodTimeOfDay) {
                    setLodFadeAlpha(((end - LodTimeOfDay) * 255) / fadeOut);
                } else {
                    LOD::LODBillboard::clearFade();
                }
            } else {
                LOD::LODBillboard::clearFade();
            }
            return false;
        }
    } else if (start <= LodTimeOfDay && end >= LodTimeOfDay) {
        if (fadeIn != 0 && start + fadeIn > LodTimeOfDay) {
            setLodFadeAlpha(255 - ((start + fadeIn - LodTimeOfDay) * 255) / fadeIn);
            return false;
        }
        if (fadeOut != 0 && end - fadeOut < LodTimeOfDay) {
            setLodFadeAlpha(((end - LodTimeOfDay) * 255) / fadeOut);
            return false;
        }
        LOD::LODBillboard::clearFade();
        return false;
    }
    return true;
}

bool isLodTimeInRange(s32 start, s32 end) {
    s32 now;
    if (start > end) {
        now = LodTimeOfDay;
        if (start <= now) {
            return true;
        }
        if (end >= now) {
            return true;
        }
    } else {
        now = LodTimeOfDay;
        if (start <= now) {
            if (end >= now) {
                return true;
            }
        }
    }
    return false;
}
