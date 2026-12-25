#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/lod/LODManager.hpp"
#include "monolib/lod/LODGXState.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/LODObjectDraw.hpp"
#include "monolib/scn/CScnColiHandle.hpp"

using namespace LOD;

// Builds the matrix of every node of a draw object in LodMatrixWorkArea; a node
// that names a parent (1-based) is placed in the parent's space.
static inline void buildLodRecordMatrices(const LodDrawObject* obj) { // name-guess
    LodNode* rec = LodCurrentObject->getData<LodNode>(obj->mRecordOffset);
    for (int i = 0; i < obj->mRecordCount; i++, rec++) {
        ColiLodBuildRecordMatrix(&LodMatrixWorkArea[i], rec);
        if (rec->mParent != 0) {
            ml::CMat34::mul(LodMatrixWorkArea[i], LodMatrixWorkArea[i], LodMatrixWorkArea[rec->mParent - 1]);
        }
    }
    LodNodeMtxFrame = sLodFrame;
}

// Uploads the position and normal matrix of every node that is drawn with.
static inline void uploadLodRecordMatrices(const LodDrawObject* obj) { // name-guess
    LodNode* rec = LodCurrentObject->getData<LodNode>(obj->mRecordOffset);
    for (int i = 0; i < obj->mRecordCount; i++, rec++) {
        if (rec->mFlags & LodNode::FLAG_DRAWN) {
            ml::CMat34 work;
            ml::CMat34::mul(work, LodMatrixWorkArea[i], LodViewMatrix);
            ml::CMat34::mul(work, work, sLodFixedViewMatrix);
            GXLoadPosMtxImm(work.mtx, rec->mMtxSlot + 3);
            ml::CMat34& inv = LodBillboardMatrixTable[i];
            PSMTXInverse(work.mtx, inv.mtx);
            PSMTXTranspose(inv.mtx, work.mtx);
            GXLoadNrmMtxImm(work.mtx, rec->mMtxSlot + 3);
        }
    }
}

// Draws a draw object: sets up its matrices and vertex arrays, then runs the
// command stream of the current pass.
void LOD::LODObjectDraw::dispatchLodRecord(LodDrawObject* obj,
                                                LODElemDesc* elem) {
    LodCurrentObject = obj;
    u16 count = obj->mCommandCounts[LodObjectIndex];
    if (count == 0) {
        return;
    }

    if (elem->mFlags & LODElemDesc::FLAG_MOVING) {
        LodViewMatrix = LodMatrixDataTable[LodMatrixIndexTable[LodMatrixSlotBias]].mMtx;
    } else {
        LodViewMatrix.set(elem->mMtx[0], elem->mMtx[1], elem->mMtx[2], elem->mPos.x,
                          elem->mMtx[3], elem->mMtx[4], elem->mMtx[5], elem->mPos.y,
                          elem->mMtx[6], elem->mMtx[7], elem->mMtx[8], elem->mPos.z);
    }

    ml::CMat34 posMtx;
    ml::CMat34 nrmMtx;
    ml::CMat34::mul(posMtx, LodViewMatrix, sLodFixedViewMatrix);
    GXLoadPosMtxImm(posMtx.mtx, GX_PNMTX1);
    PSMTXInverse(posMtx.mtx, LodFixedMatrixTable.mtx);
    PSMTXTranspose(LodFixedMatrixTable.mtx, nrmMtx.mtx);
    GXLoadNrmMtxImm(nrmMtx.mtx, GX_PNMTX1);

    if (obj->mFlags & LodDrawObject::FLAG_HAS_NODES) {
        // The record matrices depend on the animation time only.
        if (LodStateFlags & LOD_STATE_NEW_OBJECT) {
            buildLodRecordMatrices(obj);
        } else {
            f32 dist = sLodFrame;
            if (LodNodeMtxFrame != dist) {
                buildLodRecordMatrices(obj);
            }
        }

        uploadLodRecordMatrices(obj);
    }

    if (obj->mFlags & 0xF) {
        if (obj->mFlags & 7) {
            LODGXState::loadTexMtxImmPos(nrmMtx.mtx);
        } else {
            LODGXState::loadTexMtxConcat(posMtx.mtx);
        }
    }

    LODBillboard::setAmbientScale(elem->mAmbientScale);
    LodObjectRecords->setLightScale(elem->mLightScale);

    if (LodStateFlags & LOD_STATE_NEW_OBJECT) {
        if (obj->mPosOffset != 0) {
            GXSetArray(GX_VA_POS, LodCurrentObject->getData<u8>(obj->mPosOffset), 12);
        }
        if (obj->mNrmOffset != 0) {
            GXSetArray(GX_VA_NRM, LodCurrentObject->getData<u8>(obj->mNrmOffset), LodNormalStride);
        }
        if (obj->mClrOffset != 0) {
            GXSetArray(GX_VA_CLR0, LodCurrentObject->getData<u8>(obj->mClrOffset), 4);
        }
        if (obj->mTexOffset != 0) {
            for (int i = 0; i < obj->mTexCount; i++) {
                GXSetArray((GXAttr)(GX_VA_TEX0 + i), LodCurrentObject->getData<u8>(obj->mTexOffset), 8);
            }
        }
    } else if (LodStateFlags & LOD_STATE_ARRAYS) {
        if (obj->mClrOffset != 0) {
            GXSetArray(GX_VA_CLR0, LodCurrentObject->getData<u8>(obj->mClrOffset), 4);
        }
        if (obj->mTexOffset != 0) {
            for (int i = 0; i < obj->mTexCount; i++) {
                GXSetArray((GXAttr)(GX_VA_TEX0 + i), LodCurrentObject->getData<u8>(obj->mTexOffset), 8);
            }
        }
        LodStateFlags &= ~LOD_STATE_ARRAYS;
    }
    LodStateFlags &= ~LOD_STATE_SWING_MTX;

    // Each command returns the next one.
    LodCommand* cmd = obj->getData<LodCommand>(obj->mCommandOffsets[LodObjectIndex]);
    for (int i = 0; i < count; i++) {
        cmd = sLodBatchDrawFuncTable[cmd->mType](cmd);
    }
}

// True when a command of the current pass is shown at the current time of day.
s32 LOD::LODObjectDraw::dispatchLodRecords(LodDrawObject* obj) {
    LodCurrentObject = obj;
    s32 n = obj->mCommandCounts[LodObjectIndex];
    if (n != 0) {
        u8 flag = 0;
        LodCommand* cmd = obj->getData<LodCommand>(obj->mCommandOffsets[LodObjectIndex]);
        for (s32 i = 0; i < n; i++) {
            cmd = sLodCullFuncTable[cmd->mType](cmd, &flag);
        }
        return flag;
    }
    return 0;
}

// Display list drawn with the matrix of a node.
LodCommand* LOD::LODObjectDraw::renderLodBatch(LodCommand* cmd) {
    LodNodeBatchCommand* batch = static_cast<LodNodeBatchCommand*>(cmd);
    LodCommand* next = batch + 1;
    if ((batch->mFlags & sLodMask) != 0) {
        if ((batch->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
            if (applyLodTimeFade(batch->mStartMinute * 60,
                              batch->mEndMinute * 60,
                              batch->mFadeInMinutes * 60,
                              batch->mFadeOutMinutes * 60) != 0) {
                return next;
            }
        } else {
            LOD::LODBillboard::resetLodFlags();
        }
        if (updateLodFade(batch->mFlags) != 0) {
            return next;
        }
        if ((batch->mFlags & LOD_COMMAND_GROUP) != 0) {
            if (getLodFadeRatio(batch->mGroup, batch->mGroupFadeFrames) != 0) {
                return next;
            }
        }
    } else {
        LOD::LODBillboard::resetLodFlags();
    }
    selectLodTexCoord(batch->mTexCoordSel);
    LOD::LODBillboard::applyLodRecState(batch->mStateIndex);
    LODGXState::setCurrentMtxCached(batch->mNodeMtx + 3);
    GXCallDisplayList(LodCurrentObject->getData<u8>(batch->mDisplayListOffset), batch->mDisplayListSize);
    return next;
}

// Display list that swings.
LodCommand* LOD::LODObjectDraw::renderLodBatchAlt(LodCommand* cmd) {
    LodMtxBatchCommand* batch = static_cast<LodMtxBatchCommand*>(cmd);
    LodCommand* next = batch + 1;
    if ((batch->mFlags & sLodMask) != 0) {
        if ((batch->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
            if (applyLodTimeFade(batch->mStartMinute * 60,
                              batch->mEndMinute * 60,
                              batch->mFadeInMinutes * 60,
                              batch->mFadeOutMinutes * 60) != 0) {
                return next;
            }
        } else {
            LOD::LODBillboard::resetLodFlags();
        }
        if (updateLodFade(batch->mFlags) != 0) {
            return next;
        }
        if ((batch->mFlags & LOD_COMMAND_GROUP) != 0) {
            if (getLodFadeRatio(batch->mGroup, batch->mGroupFadeFrames) != 0) {
                return next;
            }
        }
    } else {
        LOD::LODBillboard::resetLodFlags();
    }
    uploadLodMatrix(batch->mMtxSet >> 1, batch->mMtxElem, &batch->mMtx);
    selectLodTexCoord(batch->mTexCoordSel);
    LOD::LODBillboard::applyLodRecState(batch->mStateIndex);
    GXCallDisplayList(LodCurrentObject->getData<u8>(batch->mDisplayListOffset), batch->mDisplayListSize);
    sCachedCurrentMtx = -1;
    return next;
}


// Command handlers, by command type.
LodDrawCommandFn sLodBatchDrawFuncTable[6] = {
    &LOD::LODObjectDraw::renderLodBatch,
    &LOD::LODObjectDraw::drawLodBillDual,
    &LOD::LODObjectDraw::drawLodBillView1C,
    &LOD::LODObjectDraw::renderLodBatchAlt,
    &LOD::LODObjectDraw::drawLodBillNorm,
    &LOD::LODObjectDraw::drawLodBillView48,
};

LodCullCommandFn sLodCullFuncTable[6] = {
    &LOD::LODObjectDraw::cullLodRecordA,
    &LOD::LODObjectDraw::cullLodEntry,
    &LOD::LODObjectDraw::cullLodEntry,
    &LOD::LODObjectDraw::cullLodRecordB,
    &LOD::LODObjectDraw::cullLodEntryAlt,
    &LOD::LODObjectDraw::cullLodEntryAlt,
};

LodBillboardPosFn sLodBillboardPosFuncTable[4] = {
    &LOD::LODObjectDraw::copySpawnPos,
    &LOD::LODObjectDraw::transformSpawnPos,
    &LOD::LODObjectDraw::transformSpawnPosAlt,
    nullptr,
};

// Inverse of the current matrix.
ml::CMat34 LodFixedMatrixTable;

// Billboards that turn around both axes.
LodCommand* LOD::LODObjectDraw::drawLodBillDual(LodCommand* cmd) {
    LodNodeBillboardCommand* bill = static_cast<LodNodeBillboardCommand*>(cmd);
    LodCommand* next = (LodCommand*)((u8*)bill + (bill->mCount * sizeof(LodDrawRec) + sizeof(LodNodeBillboardCommand)));

    if ((bill->mFlags & sLodMask) != 0) {
        if ((bill->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
            if (applyLodTimeFade(bill->mStartMinute * 60, bill->mEndMinute * 60,
                              bill->mFadeInMinutes * 60, bill->mFadeOutMinutes * 60) != 0) {
                return next;
            }
        } else {
            LOD::LODBillboard::resetLodFlags();
        }
        if (updateLodFade(bill->mFlags) != 0) {
            return next;
        }
        if ((bill->mFlags & LOD_COMMAND_GROUP) != 0) {
            if (getLodFadeRatio(bill->mGroup, bill->mGroupFadeFrames) != 0) {
                return next;
            }
        }
    } else {
        LOD::LODBillboard::resetLodFlags();
    }

    LODGXState::setCurrentMtxCached((bill->mNodeMtx + 1) * 3);
    const nw4r::math::MTX34* mtx;
    if (bill->mNodeMtx != 0) {
        mtx = LodBillboardMatrixTable[bill->mNodeMtx - 1];
    } else {
        mtx = LodFixedMatrixTable;
    }

    selectLodTexCoord(bill->mTexCoordSel);
    LOD::LODBillboard::applyLodRecState(bill->mStateIndex);
    s32 texCount = bill->mTexCoordSel >> 8;
    bindLodVertexArrays(texCount);
    s32 count = bill->mCount;

    // The quad, and in the last element the offset of its upper edge.
    ml::CVec3 corner[5];
    ml::CVec3 axisX(1.0f, 0.0f, 0.0f);
    ml::CVec3 axisY(0.0f, 1.0f, 0.0f);
    ml::CVec3 viewPos(mtx->_03, mtx->_13, mtx->_23);
    nw4r::math::VEC3TransformNormal(axisX, mtx, axisX);
    nw4r::math::VEC3TransformNormal(axisY, mtx, axisY);
    axisX.normalizeSub();
    axisY.normalizeSub();
    ml::CVec3 pos;
    ml::CVec3 offset;

    LodDrawRec* r = bill->getRecords();
    GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
    for (s32 i = 0; i < count; i++, r++) {
        nw4r::math::VEC3Scale(corner[0], axisX, r->mHalfWidth);
        nw4r::math::VEC3Scale(corner[4], axisY, r->mTop);
        nw4r::math::VEC3Scale(corner[1], axisY, r->mBottom);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        if ((r->mFlags & LodDrawRec::FLAG_MOVES) != 0) {
            sLodBillboardPosFuncTable[r->mMoveType](&pos, corner, r, i);
        } else {
            pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        }
        if (r->mViewOffset) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, viewPos, pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->mViewOffset);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y, pos.z + corner[k].z);
            GXColor1u16(r->mColorIndices[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->mTexCoordIndices[k]);
            }
        }
    }
    return next;
}

// Billboards that stay upright.
LodCommand* LOD::LODObjectDraw::drawLodBillView1C(LodCommand* cmd) {
    LodNodeBillboardCommand* bill = static_cast<LodNodeBillboardCommand*>(cmd);
    LodCommand* next = (LodCommand*)((u8*)bill + (bill->mCount * sizeof(LodDrawRec) + sizeof(LodNodeBillboardCommand)));

    if ((bill->mFlags & sLodMask) != 0) {
        if ((bill->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
            if (applyLodTimeFade(bill->mStartMinute * 60, bill->mEndMinute * 60,
                              bill->mFadeInMinutes * 60, bill->mFadeOutMinutes * 60) != 0) {
                return next;
            }
        } else {
            LOD::LODBillboard::resetLodFlags();
        }
        if (updateLodFade(bill->mFlags) != 0) {
            return next;
        }
        if ((bill->mFlags & LOD_COMMAND_GROUP) != 0) {
            if (getLodFadeRatio(bill->mGroup, bill->mGroupFadeFrames) != 0) {
                return next;
            }
        }
    } else {
        LOD::LODBillboard::resetLodFlags();
    }

    LODGXState::setCurrentMtxCached((bill->mNodeMtx + 1) * 3);

    const nw4r::math::MTX34* mtx;
    if (bill->mNodeMtx != 0) {
        mtx = LodBillboardMatrixTable[bill->mNodeMtx - 1];
    } else {
        mtx = LodFixedMatrixTable;
    }

    selectLodTexCoord(bill->mTexCoordSel);
    LOD::LODBillboard::applyLodRecState(bill->mStateIndex);
    s32 texCount = bill->mTexCoordSel >> 8;
    bindLodVertexArrays(texCount);
    s32 count = bill->mCount;

    // The quad, and in the last element the offset of its upper edge.
    ml::CVec3 corner[5];
    ml::CVec3 axisX(1.0f, 0.0f, 0.0f);
    ml::CVec3 viewPos(mtx->_03, mtx->_13, mtx->_23);
    nw4r::math::VEC3TransformNormal(axisX, mtx, axisX);
    axisX.normalizeSub();
    ml::CVec3 pos;
    ml::CVec3 offset;

    LodDrawRec* r = bill->getRecords();
    GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
    for (s32 i = 0; i < count; i++, r++) {
        nw4r::math::VEC3Scale(corner[0], axisX, r->mHalfWidth);
        corner[4].set(0.0f, r->mTop, 0.0f);
        corner[1].set(0.0f, r->mBottom, 0.0f);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        if ((r->mFlags & LodDrawRec::FLAG_MOVES) != 0) {
            sLodBillboardPosFuncTable[r->mMoveType](&pos, corner, r, i);
        } else {
            pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        }
        if (r->mViewOffset) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, viewPos, pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->mViewOffset);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y, pos.z + corner[k].z);
            GXColor1u16(r->mColorIndices[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->mTexCoordIndices[k]);
            }
        }
    }
    return next;
}

// Swinging billboards that turn around both axes.
LodCommand* LOD::LODObjectDraw::drawLodBillNorm(LodCommand* cmd) {
    LodMtxBillboardCommand* bill = static_cast<LodMtxBillboardCommand*>(cmd);
    LodCommand* next = (LodCommand*)((u8*)bill + (bill->mCount * sizeof(LodDrawRec) + sizeof(LodMtxBillboardCommand)));

    if ((bill->mFlags & sLodMask) != 0) {
        if ((bill->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
            if (applyLodTimeFade(bill->mStartMinute * 60, bill->mEndMinute * 60,
                              bill->mFadeInMinutes * 60, bill->mFadeOutMinutes * 60) != 0) {
                return next;
            }
        } else {
            LOD::LODBillboard::resetLodFlags();
        }
        if (updateLodFade(bill->mFlags) != 0) {
            return next;
        }
        if ((bill->mFlags & LOD_COMMAND_GROUP) != 0) {
            if (getLodFadeRatio(bill->mGroup, bill->mGroupFadeFrames) != 0) {
                return next;
            }
        }
    } else {
        LOD::LODBillboard::resetLodFlags();
    }

    uploadLodMatrix(bill->mMtxSet >> 1, bill->mMtxElem, &bill->mMtx);
    selectLodTexCoord(bill->mTexCoordSel);
    LOD::LODBillboard::applyLodRecState(bill->mStateIndex);
    s32 texCount = bill->mTexCoordSel >> 8;
    bindLodVertexArrays(texCount);
    s32 count = bill->mCount;

    // One set per billboard matrix.
    ml::CVec3 axesX[3];
    ml::CVec3 axesY[3];
    ml::CVec3 viewPos[3];
    // The quad, and in the last element the offset of its upper edge.
    ml::CVec3 corner[5];
    ml::CVec3 axisX(1.0f, 0.0f, 0.0f);
    ml::CVec3 axisY(0.0f, 1.0f, 0.0f);
    ml::CVec3 pos;
    ml::CVec3 offset;
    for (s32 i = 0; i < 3; i++) {
        const nw4r::math::MTX34* mtx = LodBillboardMatrixTable[i];
        nw4r::math::VEC3TransformNormal(axesX[i], mtx, axisX);
        nw4r::math::VEC3TransformNormal(axesY[i], mtx, axisY);
        axesX[i].normalizeSub();
        axesY[i].normalizeSub();
        viewPos[i].x = mtx->_03;
        viewPos[i].y = mtx->_13;
        viewPos[i].z = mtx->_23;
    }

    LodDrawRec* r = bill->getRecords();
    for (s32 i = 0; i < count; i++, r++) {
        const ml::CVec3& quadX = axesX[r->mMtxIndex];
        const ml::CVec3& quadY = axesY[r->mMtxIndex];
        LODGXState::setCurrentMtxCached(r->mMtxIndex * 3 + 6);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        nw4r::math::VEC3Scale(corner[0], quadX, r->mHalfWidth);
        nw4r::math::VEC3Scale(corner[4], quadY, r->mTop);
        nw4r::math::VEC3Scale(corner[1], quadY, r->mBottom);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        if (r->mViewOffset) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, (const nw4r::math::VEC3*)&viewPos[r->mMtxIndex], pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->mViewOffset);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y, pos.z + corner[k].z);
            GXColor1u16(r->mColorIndices[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->mTexCoordIndices[k]);
            }
        }
    }
    return next;
}

// Swinging billboards that stay upright.
LodCommand* LOD::LODObjectDraw::drawLodBillView48(LodCommand* cmd) {
    LodMtxBillboardCommand* bill = static_cast<LodMtxBillboardCommand*>(cmd);
    LodCommand* next = (LodCommand*)((u8*)bill + (bill->mCount * sizeof(LodDrawRec) + sizeof(LodMtxBillboardCommand)));

    if ((bill->mFlags & sLodMask) != 0) {
        if ((bill->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
            if (applyLodTimeFade(bill->mStartMinute * 60, bill->mEndMinute * 60,
                              bill->mFadeInMinutes * 60, bill->mFadeOutMinutes * 60) != 0) {
                return next;
            }
        } else {
            LOD::LODBillboard::resetLodFlags();
        }
        if (updateLodFade(bill->mFlags) != 0) {
            return next;
        }
        if ((bill->mFlags & LOD_COMMAND_GROUP) != 0) {
            if (getLodFadeRatio(bill->mGroup, bill->mGroupFadeFrames) != 0) {
                return next;
            }
        }
    } else {
        LOD::LODBillboard::resetLodFlags();
    }

    uploadLodMatrix(bill->mMtxSet >> 1, bill->mMtxElem, &bill->mMtx);
    selectLodTexCoord(bill->mTexCoordSel);
    LOD::LODBillboard::applyLodRecState(bill->mStateIndex);
    s32 texCount = bill->mTexCoordSel >> 8;
    bindLodVertexArrays(texCount);
    s32 count = bill->mCount;

    // One set per billboard matrix.
    ml::CVec3 axesX[3];
    ml::CVec3 viewPos[3];
    // The quad, and in the last element the offset of its upper edge.
    ml::CVec3 corner[5];
    ml::CVec3 axisX(1.0f, 0.0f, 0.0f);
    ml::CVec3 pos;
    ml::CVec3 offset;
    for (s32 i = 0; i < 3; i++) {
        const nw4r::math::MTX34* mtx = LodBillboardMatrixTable[i];
        nw4r::math::VEC3TransformNormal(axesX[i], mtx, axisX);
        axesX[i].normalizeSub();
        viewPos[i].x = mtx->_03;
        viewPos[i].y = mtx->_13;
        viewPos[i].z = mtx->_23;
    }

    LodDrawRec* r = bill->getRecords();
    for (s32 i = 0; i < count; i++, r++) {
        const ml::CVec3& quadX = axesX[r->mMtxIndex];
        LODGXState::setCurrentMtxCached(r->mMtxIndex * 3 + 6);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        nw4r::math::VEC3Scale(corner[0], quadX, r->mHalfWidth);
        corner[4].set(0.0f, r->mTop, 0.0f);
        corner[1].set(0.0f, r->mBottom, 0.0f);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        if (r->mViewOffset) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, (const nw4r::math::VEC3*)&viewPos[r->mMtxIndex], pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->mViewOffset);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y, pos.z + corner[k].z);
            GXColor1u16(r->mColorIndices[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->mTexCoordIndices[k]);
            }
        }
    }
    return next;
}

LodCommand* LOD::LODObjectDraw::cullLodRecordA(LodCommand* cmd, u8* visible) {
    LodNodeBatchCommand* batch = static_cast<LodNodeBatchCommand*>(cmd);
    LodCommand* next = batch + 1;
    if ((batch->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
        if (isLodTimeInRange(batch->mStartMinute * 60, batch->mEndMinute * 60) != 0) {
            *visible = 1;
        }
        return next;
    }
    *visible = 1;
    return next;
}

LodCommand* LOD::LODObjectDraw::cullLodRecordB(LodCommand* cmd, u8* visible) {
    LodMtxBatchCommand* batch = static_cast<LodMtxBatchCommand*>(cmd);
    LodCommand* next = batch + 1;
    if ((batch->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
        if (isLodTimeInRange(batch->mStartMinute * 60, batch->mEndMinute * 60) != 0) {
            *visible = 1;
        }
        return next;
    }
    *visible = 1;
    return next;
}

LodCommand* LOD::LODObjectDraw::cullLodEntry(LodCommand* cmd, u8* visible) {
    LodNodeBillboardCommand* bill = static_cast<LodNodeBillboardCommand*>(cmd);
    LodCommand* next = (LodCommand*)((u8*)bill + (bill->mCount * sizeof(LodDrawRec) + sizeof(LodNodeBillboardCommand)));
    if ((bill->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
        if (isLodTimeInRange(bill->mStartMinute * 60, bill->mEndMinute * 60) != 0) {
            *visible = 1;
        }
        return next;
    }
    *visible = 1;
    return next;
}

LodCommand* LOD::LODObjectDraw::cullLodEntryAlt(LodCommand* cmd, u8* visible) {
    LodMtxBillboardCommand* bill = static_cast<LodMtxBillboardCommand*>(cmd);
    LodCommand* next = (LodCommand*)((u8*)bill + (bill->mCount * sizeof(LodDrawRec) + sizeof(LodMtxBillboardCommand)));
    if ((bill->mFlags & LOD_COMMAND_TIME_RANGE) != 0) {
        if (isLodTimeInRange(bill->mStartMinute * 60, bill->mEndMinute * 60) != 0) {
            *visible = 1;
        }
        return next;
    }
    *visible = 1;
    return next;
}

// Billboard on a wandering point. The upper edge height scales how far it follows
// the point.
void LOD::LODObjectDraw::copySpawnPos(ml::CVec3* pos, ml::CVec3* corner,
                                                LodDrawRec* rec, s32 index) {
    const LODWanderPoint* walk = &LodMatrixRecordBase->mWalks[(index + LodMatrixSlotBias) & 7];
    nw4r::math::VEC3Scale(*pos, walk->mPos, 1.0f / 3.0f * rec->mHalfWidth);
    *pos += rec->mPos;
}

// Billboard on a swinging chain: turns the first and the last corner with the
// upper matrix of the chain.
void LOD::LODObjectDraw::transformSpawnPos(ml::CVec3* pos, ml::CVec3* corner,
                                                LodDrawRec* rec, s32 index) {
    const LODSwingChain* elem = &LodMatrixRecordBase->mElems[(index + LodMatrixSlotBias) & 4];
    nw4r::math::VEC3TransformNormal(corner[0], elem->mMtxA, corner[0]);
    nw4r::math::VEC3TransformNormal(corner[3], elem->mMtxA, corner[3]);
    pos->set(rec->mPos.x, rec->mPos.y, rec->mPos.z);
}

// The same for the second and third corner, with the chains of type 1.
void LOD::LODObjectDraw::transformSpawnPosAlt(ml::CVec3* pos, ml::CVec3* corner,
                                                LodDrawRec* rec, s32 index) {
    const LODSwingChain* elem = &LodMatrixRecordBase->mElems[((index + LodMatrixSlotBias) & 4) + 8];
    nw4r::math::VEC3TransformNormal(corner[1], elem->mMtxA, corner[1]);
    nw4r::math::VEC3TransformNormal(corner[2], elem->mMtxA, corner[2]);
    pos->set(rec->mPos.x, rec->mPos.y, rec->mPos.z);
}

// Builds the node matrices of a draw object and hands those of the moving nodes to
// the scene collision.
void LOD::LODObjectDraw::submitLodBillMtx(u32 idx, const LODElemDesc* elem,
                                                u8 moverIndex) {
    LodDrawObject* obj = (LodDrawObject*)((u8*)LodBufferBase + LodTypeDescs[idx].mData);
    LodCurrentObject = obj;

    buildLodRecordMatrices(obj);

    LodNode* rec = LodCurrentObject->getData<LodNode>(obj->mRecordOffset);
    ml::CMat34 work;
    work.set(elem->mMtx[0], elem->mMtx[1], elem->mMtx[2], elem->mPos.x,
             elem->mMtx[3], elem->mMtx[4], elem->mMtx[5], elem->mPos.y,
             elem->mMtx[6], elem->mMtx[7], elem->mMtx[8], elem->mPos.z);
    for (int i = 0; i < obj->mRecordCount; i++, rec++) {
        if (rec->mFlags & LodNode::FLAG_MOVES_COLI) {
            ml::CMat34::mul(work, LodMatrixWorkArea[i], work);
            getScnHandle()->setMoverMatrix(moverIndex, (const CColiMtx*)&work);
        }
    }
}
