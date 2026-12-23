#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/lod/UnkClass_8046D144.hpp"
#include "monolib/lod/code_804645CC.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"
#include "monolib/scn/code_804BC9EC.hpp"

using namespace LOD;

// Builds the matrix of every record of a draw object in LodMatrixWorkArea; a
// record that names a parent (1-based) is placed in the parent's space.
static inline void buildLodRecordMatrices(const LodDrawObject* obj) { // name-guess
    LodRec1* rec = (LodRec1*)(LodCurrentObject + obj->mRecordOffset);
    for (int i = 0; i < obj->mRecordCount; i++, rec++) {
        ColiLodBuildRecordMatrix(&LodMatrixWorkArea[i], rec);
        if (rec->field_0x4 != 0) {
            ml::CMat34::mul(LodMatrixWorkArea[i], LodMatrixWorkArea[i], LodMatrixWorkArea[rec->field_0x4 - 1]);
        }
    }
    LodCachedDistance = sLodThresholdDist;
}

// Uploads the position and normal matrix of every record flagged with bit 0.
// Inlined in retail: written out in dispatchLodRecord its loop variables get other registers.
static inline void uploadLodRecordMatrices(const LodDrawObject* obj) { // name-guess
    LodRec1* rec = (LodRec1*)(LodCurrentObject + obj->mRecordOffset);
    for (int i = 0; i < obj->mRecordCount; i++, rec++) {
        if (rec->field_0x0 & 1) {
            ml::CMat34 work;
            ml::CMat34::mul(work, LodMatrixWorkArea[i], LodViewMatrix);
            ml::CMat34::mul(work, work, sLodFixedViewMatrix);
            GXLoadPosMtxImm(work.mtx, rec->field_0x3 + 3);
            ml::CMat34& inv = LodBillboardMatrixTable[i];
            PSMTXInverse(work.mtx, inv.mtx);
            PSMTXTranspose(inv.mtx, work.mtx);
            GXLoadNrmMtxImm(work.mtx, rec->field_0x3 + 3);
        }
    }
}

// ===========================================================================
// us-8046c404  dispatchLodRecord  (record render dispatch)
// Stores the object as current, sets the view matrix (from the matrix table or
// the element's own rotation and position), uploads it, builds and uploads the
// per-record matrices, registers the vertex arrays and runs the draw command
// stream through sLodBatchDrawFuncTable.
// ===========================================================================
void LOD::UnkClass_80468434::dispatchLodRecord(LodDrawObject* obj,
                                                LODElem48* elem) {
    LodCurrentObject = (u8*)obj;
    u16 count = obj->mCommandCounts[LodObjectIndex];
    if (count == 0) {
        return;
    }

    if (elem->field_0x44 & 0x20) {
        LodViewMatrix = LodMatrixDataTable[LodMatrixIndexTable[LodMatrixSlotBias]].mMtx;
    } else {
        LodViewMatrix.set(elem->mMtx[0], elem->mMtx[1], elem->mMtx[2], elem->mPos.x,
                          elem->mMtx[3], elem->mMtx[4], elem->mMtx[5], elem->mPos.y,
                          elem->mMtx[6], elem->mMtx[7], elem->mMtx[8], elem->mPos.z);
    }

    ml::CMat34 posMtx;
    ml::CMat34 nrmMtx;
    ml::CMat34::mul(posMtx, LodViewMatrix, sLodFixedViewMatrix);
    GXLoadPosMtxImm(posMtx.mtx, 3);
    PSMTXInverse(posMtx.mtx, LodFixedMatrixTable.mtx);
    PSMTXTranspose(LodFixedMatrixTable.mtx, nrmMtx.mtx);
    GXLoadNrmMtxImm(nrmMtx.mtx, 3);

    if (obj->mFlags & 0x10) {
        // The record matrices depend on the animation time only.
        if (LodStateFlags & 1) {
            buildLodRecordMatrices(obj);
        } else {
            f32 dist = sLodThresholdDist;
            if (LodCachedDistance != dist) {
                buildLodRecordMatrices(obj);
            }
        }

        uploadLodRecordMatrices(obj);
    }

    if (obj->mFlags & 0xF) {
        if (obj->mFlags & 7) {
            ((UnkClass_80466348*)&nrmMtx)->loadTexMtxImmPos();
        } else {
            ((UnkClass_80466348*)&posMtx)->loadTexMtxConcat();
        }
    }

    UnkClass_804645CC::setLodDepthScale(elem->field_0x3C);
    LodObjectRecords->setLightScale(elem->field_0x3E);

    if (LodStateFlags & 1) {
        if (obj->mPosOffset != 0) {
            GXSetArray(GX_VA_POS, LodCurrentObject + obj->mPosOffset, 12);
        }
        if (obj->mNrmOffset != 0) {
            GXSetArray(GX_VA_NRM, LodCurrentObject + obj->mNrmOffset, LodNormalStride);
        }
        if (obj->mClrOffset != 0) {
            GXSetArray(GX_VA_CLR0, LodCurrentObject + obj->mClrOffset, 4);
        }
        if (obj->mTexOffset != 0) {
            for (int i = 0; i < obj->mTexCount; i++) {
                GXSetArray((GXAttr)(GX_VA_TEX0 + i), LodCurrentObject + obj->mTexOffset, 8);
            }
        }
    } else if (LodStateFlags & 2) {
        if (obj->mClrOffset != 0) {
            GXSetArray(GX_VA_CLR0, LodCurrentObject + obj->mClrOffset, 4);
        }
        if (obj->mTexOffset != 0) {
            for (int i = 0; i < obj->mTexCount; i++) {
                GXSetArray((GXAttr)(GX_VA_TEX0 + i), LodCurrentObject + obj->mTexOffset, 8);
            }
        }
        LodStateFlags &= ~2;
    }
    LodStateFlags &= ~4;

    // Each command returns the next one.
    UnkClass_80468434* cmd = (UnkClass_80468434*)((u8*)obj + obj->mCommandOffsets[LodObjectIndex]);
    for (int i = 0; i < count; i++) {
        cmd = sLodBatchDrawFuncTable[cmd->records[0].field_0x0](cmd);
    }
}

// ===========================================================================
// us-8046c8fc  dispatchLodRecords  (record dispatch loop)
// Stores the object pointer, reads the count at u16[obj + idx*2 + 6], then
// walks the command stream at obj + u32[obj + idx*4 + 0x1C]: each command's first byte selects
// a render function from sLodCullFuncTable which is called with (p, &flag) and
// whose return value becomes the next pointer.  Returns the flag byte.
// ===========================================================================
s32 LOD::UnkClass_80468434::dispatchLodRecords(LodDrawObject* obj) {
    LodCurrentObject = (u8*)obj;
    s32 n = obj->mCommandCounts[LodObjectIndex];
    if (n != 0) {
        u8 flag = 0;
        UnkClass_80468434* cmd = (UnkClass_80468434*)((u8*)obj + obj->mCommandOffsets[LodObjectIndex]);
        for (s32 i = 0; i < n; i++) {
            cmd = sLodCullFuncTable[cmd->records[0].field_0x0](cmd, &flag);
        }
        return flag;
    }
    return 0;
}

// ===========================================================================
// us-8046c9a4  renderLodBatch  (per-object visibility + render)
// When the visibility mask has bit 1 of the u16 flag set,
// the distance/fade helpers gate an early return of cmd+0x24; otherwise the
// record's display list is submitted.  Bit 7 gates a group fade check.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::renderLodBatch(UnkClass_80468434* cmd) {
    UnkClass_80468434* result = reinterpret_cast<UnkClass_80468434*>(&cmd->records[0].field_0x24);
    if ((cmd->records[0].field_0x16 & sLodMask) != 0) {
        if ((cmd->records[0].field_0x16 & 2) != 0) {
            if (applyLodRangeFade(cmd->records[0].field_0x2 * 0x3c,
                              cmd->records[0].field_0x4 * 0x3c,
                              cmd->records[0].field_0x6 * 0x3c,
                              cmd->records[0].field_0x7 * 0x3c) != 0) {
                return result;
            }
        } else {
            LOD::UnkClass_804645CC::resetLodFlags();
        }
        if (updateLodFade(cmd->records[0].field_0x16) != 0) {
            return result;
        }
        if ((cmd->records[0].field_0x16 & 0x80) != 0) {
            if (getLodFadeRatio(*(u16*)&cmd->records[0].field_0x18,
                              cmd->records[0].field_0x1A) != 0) {
                return result;
            }
        }
    } else {
        LOD::UnkClass_804645CC::resetLodFlags();
    }
    selectLodTexCoord(cmd->records[0].field_0x8);
    LOD::UnkClass_804645CC::applyLodRecState(cmd->records[0].field_0xA);
    UnkClass_80466348::setCurrentMtxCached(cmd->records[0].field_0x14 + 3);
    GXCallDisplayList(LodCurrentObject + cmd->records[0].field_0xC,
                      cmd->records[0].field_0x10);
    return result;
}

// ===========================================================================
// us-8046caa0  renderLodBatchAlt  (per-object visibility + render, record 2)
// Same guard chain as renderLodBatch but returns cmd+0x58, uses the fade
// group ids at records[1].field_0x20/0x22, uploads the matrix at cmd+0x1C
// from bytes at cmd+0x18/0x19, and resets the cached-matrix sentinel
// (sCachedCurrentMtx) to -1 after submitting the display list.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::renderLodBatchAlt(UnkClass_80468434* cmd) {
    UnkClass_80468434* result = reinterpret_cast<UnkClass_80468434*>(&cmd->records[2].field_0x0);
    if ((cmd->records[0].field_0x16 & sLodMask) != 0) {
        if ((cmd->records[0].field_0x16 & 2) != 0) {
            if (applyLodRangeFade(cmd->records[0].field_0x2 * 0x3c,
                              cmd->records[0].field_0x4 * 0x3c,
                              cmd->records[0].field_0x6 * 0x3c,
                              cmd->records[0].field_0x7 * 0x3c) != 0) {
                return result;
            }
        } else {
            LOD::UnkClass_804645CC::resetLodFlags();
        }
        if (updateLodFade(cmd->records[0].field_0x16) != 0) {
            return result;
        }
        if ((cmd->records[0].field_0x16 & 0x80) != 0) {
            if (getLodFadeRatio(cmd->records[1].field_0x20,
                              cmd->records[1].field_0x22) != 0) {
                return result;
            }
        }
    } else {
        LOD::UnkClass_804645CC::resetLodFlags();
    }
    uploadLodMatrix((s32)cmd->records[0].field_0x18 >> 1,
                  cmd->records[0].field_0x19,
                  (const f32 (*)[3][4])&cmd->records[0].field_0x1C);
    selectLodTexCoord(cmd->records[0].field_0x8);
    LOD::UnkClass_804645CC::applyLodRecState(cmd->records[0].field_0xA);
    GXCallDisplayList(LodCurrentObject + cmd->records[0].field_0xC,
                      cmd->records[0].field_0x10);
    sCachedCurrentMtx = -1;
    return result;
}


// [.data] 0x8056D980: command handlers, by command type.
LodD980Fn sLodBatchDrawFuncTable[6] = {
    &LOD::UnkClass_80468434::renderLodBatch,
    &LOD::UnkClass_80468434::drawLodBillDual,
    &LOD::UnkClass_80468434::drawLodBillView1C,
    &LOD::UnkClass_80468434::renderLodBatchAlt,
    &LOD::UnkClass_80468434::drawLodBillNorm,
    &LOD::UnkClass_80468434::drawLodBillView48,
};

LodDispatchFn sLodCullFuncTable[6] = {
    &LOD::UnkClass_80468434::cullLodRecordA,
    &LOD::UnkClass_80468434::cullLodEntry,
    &LOD::UnkClass_80468434::cullLodEntry,
    &LOD::UnkClass_80468434::cullLodRecordB,
    &LOD::UnkClass_80468434::cullLodEntryAlt,
    &LOD::UnkClass_80468434::cullLodEntryAlt,
};

LodD9B0Fn sLodBillboardPosFuncTable[4] = {
    &LOD::UnkClass_80468434::copySpawnPos,
    &LOD::UnkClass_80468434::transformSpawnPos,
    &LOD::UnkClass_80468434::transformSpawnPosAlt,
    0,
};

// [.bss] 0x806583E0: inverse of the current matrix.
ml::CMat34 LodFixedMatrixTable;
ml::CVec3 sMpfProbeRefVec3; // (empty inline ctors -> empty TU static initializer)
ml::CVec3 sColiProbeCoefVec;
f32 sBillboardViewMatrix[3][4];

// ===========================================================================
// us-8046cbac  drawLodBillDual  (billboard record draw, dual normal + facing)
// Same guard chain as drawLodBillView1C; the billboard uses two transformed
// direction normals (X and Y axes) and each record may lean toward the
// matrix translation column by field_0x14 (a normalized offset added to the
// base position).  Returns the +0x1C record view.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::drawLodBillDual(UnkClass_80468434* cmd) {
    LodDrawHeader* h = (LodDrawHeader*)cmd;
    // Grouping keeps the scaled index as the add's first operand
    // (retail: mulli r4,r4,0x2c; add r4,r4,r3; addi r0,r4,0x1C).
    UnkClass_80468434* next = reinterpret_cast<UnkClass_80468434*>((u8*)cmd + (h->field_0x2 * 0x2c + 0x1c));

    // Visibility guard chain (mirrors the cull helpers' checks).
    if ((h->field_0x1 & sLodMask) != 0) {
        if ((h->field_0x1 & 2) != 0) {
            if (applyLodRangeFade(h->field_0x8 * 0x3c, h->field_0xA * 0x3c,
                              h->field_0xC * 0x3c, h->field_0xD * 0x3c) != 0) {
                return next;
            }
        } else {
            LOD::UnkClass_804645CC::resetLodFlags();
        }
        if (updateLodFade(h->field_0x1) != 0) {
            return next;
        }
        if ((h->field_0x1 & 0x80) != 0) {
            if (getLodFadeRatio(h->field_0x10, h->field_0x12) != 0) {
                return next;
            }
        }
    } else {
        LOD::UnkClass_804645CC::resetLodFlags();
    }

    // Matrix slot + matrix select (u16 at +0x0E indexes LodBillboardMatrixTable,
    // zero selects the fixed LodFixedMatrixTable table).
    UnkClass_80466348::setCurrentMtxCached((h->field_0xE_u16 + 1) * 3);
    const nw4r::math::MTX34* mtx;
    if (h->field_0xE_u16 != 0) {
        mtx = LodBillboardMatrixTable[h->field_0xE_u16 - 1];
    } else {
        mtx = LodFixedMatrixTable;
    }

    selectLodTexCoord(h->field_0x6);
    LOD::UnkClass_804645CC::applyLodRecState(h->field_0x4);
    s32 texCount = h->field_0x6 >> 8;
    bindLodVertexArrays(texCount);
    s32 count = h->field_0x2;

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

    LodDrawRec* r = (LodDrawRec*)((u8*)cmd + 0x1C);
    GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
    for (s32 i = 0; i < count; i++, r++) {
        nw4r::math::VEC3Scale(corner[0], axisX, r->field_0xC);
        nw4r::math::VEC3Scale(corner[4], axisY, r->field_0x10);
        nw4r::math::VEC3Scale(corner[1], axisY, r->field_0x18);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        if ((r->field_0x2B & 1) != 0) {
            sLodBillboardPosFuncTable[r->field_0x29](&pos, corner, r, i);
        } else {
            pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        }
        if (r->field_0x14) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, viewPos, pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->field_0x14);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y,
                           pos.z + corner[k].z);
            GXColor1u16(r->field_0x1C[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->field_0x24[k]);
            }
        }
    }
    return next;
}

// ===========================================================================
// us-8046d108  drawLodBillView1C  (billboard record draw, +0x1C view)
// Guard chain returns the +0x1C record view; the direction normal is the
// transformed X axis of a matrix selected by the u16 at header +0x0E, and
// each record either dispatches through sLodBillboardPosFuncTable (bit 0 of +0x2B) or
// copies its position base directly.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::drawLodBillView1C(UnkClass_80468434* cmd) {
    LodDrawHeader* h = (LodDrawHeader*)cmd;
    // Grouping the byte offset keeps (idx * 0x2C) as the add's first operand.
    UnkClass_80468434* next = reinterpret_cast<UnkClass_80468434*>((u8*)cmd + (h->field_0x2 * 0x2c + 0x1c));

    // Visibility guard chain (mirrors the cull helpers' checks).
    if ((h->field_0x1 & sLodMask) != 0) {
        if ((h->field_0x1 & 2) != 0) {
            if (applyLodRangeFade(h->field_0x8 * 0x3c, h->field_0xA * 0x3c,
                              h->field_0xC * 0x3c, h->field_0xD * 0x3c) != 0) {
                return next;
            }
        } else {
            LOD::UnkClass_804645CC::resetLodFlags();
        }
        if (updateLodFade(h->field_0x1) != 0) {
            return next;
        }
        if ((h->field_0x1 & 0x80) != 0) {
            if (getLodFadeRatio(h->field_0x10, h->field_0x12) != 0) {
                return next;
            }
        }
    } else {
        LOD::UnkClass_804645CC::resetLodFlags();
    }

    // Matrix slot + matrix select (u16 at +0x0E indexes LodBillboardMatrixTable,
    // zero selects the fixed LodFixedMatrixTable table).
    UnkClass_80466348::setCurrentMtxCached((h->field_0xE_u16 + 1) * 3);

    const nw4r::math::MTX34* mtx;
    if (h->field_0xE_u16 != 0) {
        mtx = LodBillboardMatrixTable[h->field_0xE_u16 - 1];
    } else {
        mtx = LodFixedMatrixTable;
    }

    selectLodTexCoord(h->field_0x6);
    LOD::UnkClass_804645CC::applyLodRecState(h->field_0x4);
    s32 texCount = h->field_0x6 >> 8;
    bindLodVertexArrays(texCount);
    s32 count = h->field_0x2;

    // The quad, and in the last element the offset of its upper edge.
    ml::CVec3 corner[5];
    ml::CVec3 axisX(1.0f, 0.0f, 0.0f);
    ml::CVec3 viewPos(mtx->_03, mtx->_13, mtx->_23);
    nw4r::math::VEC3TransformNormal(axisX, mtx, axisX);
    axisX.normalizeSub();
    ml::CVec3 pos;
    ml::CVec3 offset;

    LodDrawRec* r = (LodDrawRec*)((u8*)cmd + 0x1C);
    GXBegin(GX_QUADS, GX_VTXFMT0, count * 4);
    for (s32 i = 0; i < count; i++, r++) {
        nw4r::math::VEC3Scale(corner[0], axisX, r->field_0xC);
        corner[4].set(0.0f, r->field_0x10, 0.0f);
        corner[1].set(0.0f, r->field_0x18, 0.0f);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        if ((r->field_0x2B & 1) != 0) {
            sLodBillboardPosFuncTable[r->field_0x29](&pos, corner, r, i);
        } else {
            pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        }
        if (r->field_0x14) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, viewPos, pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->field_0x14);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y,
                           pos.z + corner[k].z);
            GXColor1u16(r->field_0x1C[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->field_0x24[k]);
            }
        }
    }
    return next;
}

// ===========================================================================
// us-8046d5f0  drawLodBillNorm  (billboard record draw, dual normal)
// Same guard chain as drawLodBillView48; the quad uses two transformed direction
// normals (X and Y axes) so the billboard can orient freely.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::drawLodBillNorm(UnkClass_80468434* cmd) {
    LodDrawHeader* h = (LodDrawHeader*)cmd;
    // Grouping the byte offset keeps (idx * 0x2C) as the add's first operand.
    UnkClass_80468434* next = reinterpret_cast<UnkClass_80468434*>((u8*)cmd + (h->field_0x2 * 0x2c + 0x48));

    // Visibility guard chain (mirrors the cull helpers' checks).
    if ((h->field_0x1 & sLodMask) != 0) {
        if ((h->field_0x1 & 2) != 0) {
            if (applyLodRangeFade(h->field_0x8 * 0x3c, h->field_0xA * 0x3c,
                              h->field_0xC * 0x3c, h->field_0xD * 0x3c) != 0) {
                return next;
            }
        } else {
            LOD::UnkClass_804645CC::resetLodFlags();
        }
        if (updateLodFade(h->field_0x1) != 0) {
            return next;
        }
        if ((h->field_0x1 & 0x80) != 0) {
            if (getLodFadeRatio(h->field_0x10, h->field_0x12) != 0) {
                return next;
            }
        }
    } else {
        LOD::UnkClass_804645CC::resetLodFlags();
    }

    // Visible: upload the matrix slot and set up colour/texcoord state.
    uploadLodMatrix((s32)h->field_0xE >> 1, h->field_0xF,
                  (const f32 (*)[3][4])&h->field_0x18);
    selectLodTexCoord(h->field_0x6);
    LOD::UnkClass_804645CC::applyLodRecState(h->field_0x4);
    s32 texCount = h->field_0x6 >> 8;
    bindLodVertexArrays(texCount);
    s32 count = h->field_0x2;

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

    LodDrawRec* r = (LodDrawRec*)((u8*)cmd + 0x48);
    for (s32 i = 0; i < count; i++, r++) {
        const ml::CVec3& quadX = axesX[r->field_0x2A];
        const ml::CVec3& quadY = axesY[r->field_0x2A];
        UnkClass_80466348::setCurrentMtxCached(r->field_0x2A * 3 + 6);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        nw4r::math::VEC3Scale(corner[0], quadX, r->field_0xC);
        nw4r::math::VEC3Scale(corner[4], quadY, r->field_0x10);
        nw4r::math::VEC3Scale(corner[1], quadY, r->field_0x18);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        if (r->field_0x14) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, viewPos[r->field_0x2A], pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->field_0x14);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y,
                           pos.z + corner[k].z);
            GXColor1u16(r->field_0x1C[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->field_0x24[k]);
            }
        }
    }
    return next;
}

// ===========================================================================
// us-8046db2c  drawLodBillView48  (billboard record draw, +0x48 view)
// Guard chain identical to the cull helpers; on visible, uploads the matrix
// slot + texcoord state and emits the record's billboard quad.  The quad
// corners are the scaled direction normal spread around two base vectors
// (record +0x10 / +0x18 heights) and the position base is record +0x0.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::drawLodBillView48(UnkClass_80468434* cmd) {
    LodDrawHeader* h = (LodDrawHeader*)cmd;
    // Grouping the byte offset keeps (idx * 0x2C) as the add's first operand
    // (retail: add r4, r4, r3; addi r31, r4, 0x48).
    UnkClass_80468434* next = reinterpret_cast<UnkClass_80468434*>((u8*)cmd + (h->field_0x2 * 0x2c + 0x48));

    // Visibility guard chain (mirrors the cull helpers' checks).
    if ((h->field_0x1 & sLodMask) != 0) {
        if ((h->field_0x1 & 2) != 0) {
            if (applyLodRangeFade(h->field_0x8 * 0x3c, h->field_0xA * 0x3c,
                              h->field_0xC * 0x3c, h->field_0xD * 0x3c) != 0) {
                return next;
            }
        } else {
            LOD::UnkClass_804645CC::resetLodFlags();
        }
        if (updateLodFade(h->field_0x1) != 0) {
            return next;
        }
        if ((h->field_0x1 & 0x80) != 0) {
            if (getLodFadeRatio(h->field_0x10, h->field_0x12) != 0) {
                return next;
            }
        }
    } else {
        LOD::UnkClass_804645CC::resetLodFlags();
    }

    // Visible: upload the matrix slot and set up colour/texcoord state.
    uploadLodMatrix((s32)h->field_0xE >> 1, h->field_0xF,
                  (const f32 (*)[3][4])&h->field_0x18);
    selectLodTexCoord(h->field_0x6);
    LOD::UnkClass_804645CC::applyLodRecState(h->field_0x4);
    s32 texCount = h->field_0x6 >> 8;
    bindLodVertexArrays(texCount);
    s32 count = h->field_0x2;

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

    LodDrawRec* r = (LodDrawRec*)((u8*)cmd + 0x48);
    for (s32 i = 0; i < count; i++, r++) {
        const ml::CVec3& quadX = axesX[r->field_0x2A];
        UnkClass_80466348::setCurrentMtxCached(r->field_0x2A * 3 + 6);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        nw4r::math::VEC3Scale(corner[0], quadX, r->field_0xC);
        corner[4].set(0.0f, r->field_0x10, 0.0f);
        corner[1].set(0.0f, r->field_0x18, 0.0f);
        nw4r::math::VEC3Sub(corner[2], corner[1], corner[0]);
        nw4r::math::VEC3Add(corner[1], corner[1], corner[0]);
        nw4r::math::VEC3Sub(corner[3], corner[4], corner[0]);
        nw4r::math::VEC3Add(corner[0], corner[0], corner[4]);

        pos.set(r->mPos.x, r->mPos.y, r->mPos.z);
        if (r->field_0x14) {
            // Move the quad towards the viewer.
            nw4r::math::VEC3Sub(offset, viewPos[r->field_0x2A], pos);
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, r->field_0x14);
            nw4r::math::VEC3Add(pos, pos, offset);
        }

        for (s32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y,
                           pos.z + corner[k].z);
            GXColor1u16(r->field_0x1C[k]);
            for (s32 t = 0; t < texCount; t++) {
                GXTexCoord1x8(r->field_0x24[k]);
            }
        }
    }
    return next;
}

// ===========================================================================
// us-8046dffc  cullLodRecordA  (record-A visibility cull)
// When the object's distance-cull flag (u16@0x16 bit 1) is set, the range
// [u16@0x2 * 60, u16@0x4 * 60] is tested against the shared LOD distance
// limit and *out is set on a hit; when the flag is clear the record is always
// visible (*visible = 1).  Returns the next command at cmd+0x24.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::cullLodRecordA(UnkClass_80468434* cmd, u8* visible) {
    UnkClass_80468434* result = reinterpret_cast<UnkClass_80468434*>(&cmd->records[0].field_0x24);
    if ((cmd->records[0].field_0x16 & 0x2) != 0) {
        if (isLodRangeStraddlesLimit(cmd->records[0].field_0x2 * 0x3c,
                          cmd->records[0].field_0x4 * 0x3c) != 0) {
            *visible = 1;
        }
        return result;
    }
    *visible = 1;
    return result;
}

// ===========================================================================
// us-8046e074  cullLodRecordB  (record-B visibility cull)
// Same shape as cullLodRecordA; returns the next command at cmd+0x58.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::cullLodRecordB(UnkClass_80468434* cmd, u8* visible) {
    UnkClass_80468434* result = reinterpret_cast<UnkClass_80468434*>(&cmd->records[2].field_0x0);
    if ((cmd->records[0].field_0x16 & 0x2) != 0) {
        if (isLodRangeStraddlesLimit(cmd->records[0].field_0x2 * 0x3c,
                          cmd->records[0].field_0x4 * 0x3c) != 0) {
            *visible = 1;
        }
        return result;
    }
    *visible = 1;
    return result;
}

// ===========================================================================
// us-8046e0ec  cullLodEntry  (per-record visibility cull)
// The record index (u16@0x2) selects an entry of the 0x2C-byte record array;
// when the record-level cull flag (u8@0x1 bit 1) is set the range
// [u16@0x8 * 60, u16@0xA * 60] is tested against the LOD distance limit.
// Returns the render-record pointer at record+0x1C.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::cullLodEntry(UnkClass_80468434* cmd, u8* visible) {
    UnkClass_80468434* result = reinterpret_cast<UnkClass_80468434*>((u8*)cmd + (cmd->records[0].field_0x2 * 0x2c + 0x1c));
    if ((cmd->records[0].field_0x1 & 0x2) != 0) {
        if (isLodRangeStraddlesLimit(cmd->records[0].field_0x8 * 0x3c,
                          cmd->records[0].field_0xA * 0x3c) != 0) {
            *visible = 1;
        }
        return result;
    }
    *visible = 1;
    return result;
}

// ===========================================================================
// us-8046e170  cullLodEntryAlt  (second per-record visibility cull)
// Same shape as cullLodEntry; returns the render-record pointer at
// record+0x48 (the next record's +0x1C).
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::cullLodEntryAlt(UnkClass_80468434* cmd, u8* visible) {
    // record = cmd + idx * 0x2C; return &record->field_0x1C + 0x2C (the next
    // record's view).  Parenthesised (scaled + 0x48) unit keeps the scaled
    // value as the add's first operand (retail: add r5, r5, r3).
    UnkClass_80468434* result = reinterpret_cast<UnkClass_80468434*>((u8*)cmd + (cmd->records[0].field_0x2 * 0x2c + 0x48));
    if ((cmd->records[0].field_0x1 & 0x2) != 0) {
        if (isLodRangeStraddlesLimit(cmd->records[0].field_0x8 * 0x3c,
                          cmd->records[0].field_0xA * 0x3c) != 0) {
            *visible = 1;
        }
        return result;
    }
    *visible = 1;
    return result;
}

// ===========================================================================
// us-8046e1f4  copySpawnPos  (billboard position on a wandering point)
// The upper edge height scales how far the billboard follows the point.
// ===========================================================================
void LOD::UnkClass_80468434::copySpawnPos(ml::CVec3* pos, ml::CVec3* corner,
                                                LodDrawRec* rec, s32 index) {
    const LODWalkElem_8046A530* walk = &LodMatrixRecordBase->mWalks[(index + LodMatrixSlotBias) & 7];
    nw4r::math::VEC3Scale(*pos, walk->mPos, 1.0f / 3.0f * rec->field_0xC);
    *pos += rec->mPos;
}

// ===========================================================================
// us-8046e250  transformSpawnPos  (billboard on a swinging chain)
// Turns the first and the last corner with the chain's upper matrix.
// ===========================================================================
void LOD::UnkClass_80468434::transformSpawnPos(ml::CVec3* pos, ml::CVec3* corner,
                                                LodDrawRec* rec, s32 index) {
    const LODElement_8046A530* elem = &LodMatrixRecordBase->mElems[(index + LodMatrixSlotBias) & 4];
    nw4r::math::VEC3TransformNormal(corner[0], elem->mMtxA, corner[0]);
    nw4r::math::VEC3TransformNormal(corner[3], elem->mMtxA, corner[3]);
    pos->set(rec->mPos.x, rec->mPos.y, rec->mPos.z);
}

// ===========================================================================
// us-8046e2e8  transformSpawnPosAlt  (billboard on a swinging chain, second set)
// The same for the second and third corner, with the chains of type 1.
// ===========================================================================
void LOD::UnkClass_80468434::transformSpawnPosAlt(ml::CVec3* pos, ml::CVec3* corner,
                                                LodDrawRec* rec, s32 index) {
    const LODElement_8046A530* elem = &LodMatrixRecordBase->mElems[((index + LodMatrixSlotBias) & 4) + 8];
    nw4r::math::VEC3TransformNormal(corner[1], elem->mMtxA, corner[1]);
    nw4r::math::VEC3TransformNormal(corner[2], elem->mMtxA, corner[2]);
    pos->set(rec->mPos.x, rec->mPos.y, rec->mPos.z);
}

// ===========================================================================
// us-8046e384  submitLodBillMtx  (collision matrix submit)
// Builds the record matrices of the given draw object and hands the matrix of
// every record flagged with bit 2 to the scene collision.
// ===========================================================================
void LOD::UnkClass_80468434::submitLodBillMtx(u32 idx, const LODElem48* elem,
                                                u8 arg2) {
    LodDrawObject* obj = (LodDrawObject*)(LodBufferBase + LodDrawRecords18[idx].field_0x0);
    LodCurrentObject = (u8*)obj;

    buildLodRecordMatrices(obj);

    LodRec1* rec = (LodRec1*)(LodCurrentObject + obj->mRecordOffset);
    ml::CMat34 work;
    work.set(elem->mMtx[0], elem->mMtx[1], elem->mMtx[2], elem->mPos.x,
             elem->mMtx[3], elem->mMtx[4], elem->mMtx[5], elem->mPos.y,
             elem->mMtx[6], elem->mMtx[7], elem->mMtx[8], elem->mPos.z);
    for (int i = 0; i < obj->mRecordCount; i++, rec++) {
        if (rec->field_0x0 & 4) {
            ml::CMat34::mul(work, LodMatrixWorkArea[i], work);
            getScnHandle()->updateMover(arg2, (const CColiMtx*)&work);
        }
    }
}
