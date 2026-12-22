#include <types.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/lod/code_804645CC.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/code_80468434.hpp"
#include "monolib/scn/code_804BC9EC.hpp"

using namespace LOD;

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

    // Declaration order drives the stack-slot layout (first-declared gets
    // the highest offset): scratch, corners, normals/translation, pos/diff.
    nw4r::math::VEC3 scaled;
    nw4r::math::VEC3 corner[4];
    nw4r::math::VEC3 normalX;
    nw4r::math::VEC3 normalY;
    nw4r::math::VEC3 transCol;
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 diff;

    // Visibility guard chain (mirrors the cull helpers' checks).
    if ((h->field_0x1 & lbl_eu_8066A5F0) != 0) {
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
        mtx = (const nw4r::math::MTX34*)LodBillboardMatrixTable[h->field_0xE_u16 - 1];
    } else {
        mtx = (const nw4r::math::MTX34*)&LodFixedMatrixTable[0][0];
    }

    selectLodTexCoord(h->field_0x6);
    LOD::UnkClass_804645CC::applyLodRecState(h->field_0x4);
    s32 texCount = h->field_0x6 >> 8;
    bindLodVertexArrays(texCount);

    u32 count = h->field_0x2;

    // X/Y axis direction normals + translation column of the billboard
    // matrix; both normals are normalized (or zeroed when degenerate).
    // Corner slots double as scale temps: corner[0] holds the X-axis scale
    // and corner[1] the third Y-axis scale, so only one scratch VEC3 exists.
    normalX.x = 1.0f;
    normalX.y = 0.0f;
    normalX.z = 0.0f;
    normalY.x = 0.0f;
    normalY.y = 1.0f;
    normalY.z = 0.0f;
    // Right-to-left member order mirrors retail's load-descending /
    // store-ascending 3-float copy shape.
    f32 tcX, tcY, tcZ;
    tcZ = mtx->_23;
    tcY = mtx->_13;
    tcX = mtx->_03;
    transCol.x = tcX;
    transCol.y = tcY;
    transCol.z = tcZ;
    nw4r::math::VEC3TransformNormal(&normalX, mtx, &normalX);
    nw4r::math::VEC3TransformNormal(&normalY, mtx, &normalY);

    f32 lenSqX = normalX.x * normalX.x + normalX.y * normalX.y +
                 normalX.z * normalX.z;
    if (lenSqX == 0.0f) {
        normalX = *(nw4r::math::VEC3*)&ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)&normalX, (Vec*)&normalX);
    }
    f32 lenSqY = normalY.x * normalY.x + normalY.y * normalY.y +
                 normalY.z * normalY.z;
    if (lenSqY == 0.0f) {
        normalY = *(nw4r::math::VEC3*)&ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)&normalY, (Vec*)&normalY);
    }

    // Record billboard loop (records start at cmd + 0x1C).
    GXBegin(GX_QUADS, GX_VTXFMT0, (u16)(count * 4));
    LodDrawRec* recs = (LodDrawRec*)((u8*)cmd + 0x1c);
    for (u32 i = 0; i < count; i++) {
        LodDrawRec* r = &recs[i];

        nw4r::math::VEC3Scale(&corner[0], &normalX, r->field_0xC);
        nw4r::math::VEC3Scale(&scaled, &normalY, r->field_0x10);
        nw4r::math::VEC3Scale(&corner[1], &normalY, r->field_0x18);

        nw4r::math::VEC3Sub(&corner[3], &scaled, &corner[0]);
        nw4r::math::VEC3Sub(&corner[2], &corner[1], &corner[0]);
        nw4r::math::VEC3Add(&corner[1], &corner[1], &corner[0]);
        nw4r::math::VEC3Add(&corner[0], &corner[0], &scaled);

        if ((r->field_0x2B & 1) != 0) {
            sLodBillboardPosFuncTable[r->field_0x29](&pos, &corner[0], r, i);
        } else {
            pos.x = r->field_0x0;
            pos.y = r->field_0x4;
            pos.z = r->field_0x8;
        }
        if (r->field_0x14 != 0.0f) {
            // Lean the billboard toward the matrix translation column.
            nw4r::math::VEC3Sub(&diff, &transCol, &pos);
            f32 lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
            if (lenSq == 0.0f) {
                diff = *(nw4r::math::VEC3*)&ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)&diff, (Vec*)&diff);
            }
            nw4r::math::VEC3Scale(&diff, &diff, r->field_0x14);
            nw4r::math::VEC3Add(&pos, &pos, &diff);
        }

        for (u32 k = 0; k < 4; k++) {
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
// us-8046c404  dispatchLodRecord  (record render dispatch)
// Stores the object as current, selects the view matrix (from the matrix
// tables or the caller's argument), uploads it, assembles the per-record
// matrices, submits the display lists, registers the vertex arrays and
// dispatches the record's render functions through sLodBatchDrawFuncTable.
// ===========================================================================
void LOD::UnkClass_80468434::dispatchLodRecord(UnkClass_80468434* obj,
                                                u8* viewSrc) {
    LodRenderRecord& o = obj->records[0];
    u32 idx = LodObjectIndex;
    LodCurrentObject = (u8*)obj;
    u16 count = *(u16*)((u8*)obj + idx * 2 + 6);
    if (count == 0) {
        return;
    }

    // Select the view matrix: from the shared matrix tables (bit 5 of the
    // u16 at viewSrc+0x44) or copied from the caller's 12 floats.
    if ((*(u16*)(viewSrc + 0x44) & 0x20) != 0) {
        u8* p88 = *(u8**)((u8*)&LodMatrixIndexTable + LodMatrixSlotBias);
        u8* p8C = *(u8**)((u8*)&LodMatrixDataTable + LodMatrixSlotBias * 2);
        u8* src = p8C + *(u16*)(p88 + LodMatrixSlotBias * 2) * 0x48;
        u32* d = (u32*)&LodViewMatrix.m[0][0];
        u32* s = (u32*)src;
        for (u32 i = 0; i < 12; i++) {
            d[i] = s[i];
        }
    } else {
        f32* d = &LodViewMatrix.m[0][0];
        const f32* s = (const f32*)viewSrc;
        for (u32 i = 0; i < 12; i++) {
            d[i] = s[i];
        }
    }

    // Concatenate the fixed view matrix with the shared one and upload both
    // position and normal matrices.
    Mtx mtxA;
    PSMTXConcat(sLodFixedViewMatrix.m, LodViewMatrix.m, mtxA);
    GXLoadPosMtxImm(mtxA, 3);
    PSMTXInverse(mtxA, LodFixedMatrixTable);
    Mtx mtxB;
    PSMTXTranspose(LodFixedMatrixTable, mtxB);
    GXLoadNrmMtxImm(mtxB, 3);

    // Reassemble the per-record matrices when the object's bit 4 flag is set
    // and the matrix cache is stale (bit 0 of the dirty word) or the cached
    // distance value differs.
    if ((o.field_0x0 & 0x10) != 0) {
        if ((LodStateFlags & 1) != 0 ||
            LodCachedDistance != sLodThresholdDist) {
            LodRec1* records = (LodRec1*)(LodCurrentObject + o.field_0x28);
            for (u32 i = 0; i < o.field_0x4; i++) {
                LodRec1* rec = &records[i];
                f32* mtx = &LodMatrixWorkArea[i][0][0];
                ColiLodBuildRecordMatrix(mtx, rec);
                if (rec->field_0x4 != 0) {
                    PSMTXConcat(LodMatrixWorkArea[rec->field_0x4 - 1],
                                (const f32 (*)[4])mtx, (f32 (*)[4])mtx);
                }
            }
            LodCachedDistance = sLodThresholdDist;
        }
    }

    // Record loop: per-record matrix concat + GX matrix upload.
    LodRec1* records = (LodRec1*)(LodCurrentObject + o.field_0x28);
    for (u32 i = 0; i < o.field_0x4; i++) {
        LodRec1* rec = &records[i];
        if ((rec->field_0x0 & 1) != 0) {
            Mtx mtxC;
            PSMTXConcat(LodViewMatrix.m, LodMatrixWorkArea[i], mtxC);
            PSMTXConcat(mtxC, sLodFixedViewMatrix.m, mtxC);
            GXLoadPosMtxImm(mtxC, ((u8*)rec)[3] + 3);
            PSMTXInverse(mtxC, LodBillboardMatrixTable[0]);
            PSMTXTranspose(LodBillboardMatrixTable[0], mtxC);
            GXLoadNrmMtxImm(mtxC, ((u8*)rec)[3] + 3);
        }
    }

    // Register the vertex arrays.
    if (o.field_0x10 != 0) {
        GXSetArray(GX_VA_NRM, LodCurrentObject + o.field_0x10,
                   (u8)LodNormalStride);
    }
    if (o.field_0x18 != 0) {
        GXSetArray(GX_VA_CLR0, LodCurrentObject + o.field_0x18, 4);
    }
    if (o.field_0x14 != 0) {
        for (u32 i = 0; i < o.field_0x2; i++) {
            GXSetArray((GXAttr)(GX_VA_TEX0 + i),
                       LodCurrentObject + o.field_0x14, 8);
        }
    }

    // Dispatch the record's render functions through the byte stream at
    // obj + u32[obj + idx*4 + 0x1C]. Each callee returns the next command,
    // but retail discards it, so every call receives the first command.
    LodStateFlags &= ~2u;
    UnkClass_80468434* cmd = reinterpret_cast<UnkClass_80468434*>(
        (u8*)obj + *(u32*)((u8*)obj + idx * 4 + 0x1c));
    for (u32 i = 0; i < count; i++) {
        sLodBatchDrawFuncTable[cmd->records[0].field_0x0](cmd);
    }
}

// ===========================================================================
// us-8046e384  submitLodBillMtx  (billboard matrix assembly + submit)
// Resolves the render object for the given type index through the LOD
// per-type pointer tables (stride 0x18), stores it as the current object,
// assembles the per-record matrices in LodMatrixWorkArea, then copies the
// caller's view matrix and submits every record flagged with bit 2.
// ===========================================================================
void LOD::UnkClass_80468434::submitLodBillMtx(u32 idx, const f32* srcMtx,
                                                u8 arg2) {
    // Resolve the object: pool base + the u32 record table entry at
    // byte offset idx*0x18 of the draw-records pointer.
    u32 off = idx * 0x18;
    u8* p78 = LodDrawRecords18;
    u8* p68 = sLodCacheTailFlag;
    u8* obj = p68 + *(u32*)(p78 + off);
    LodCurrentObject = obj;

    LodRenderRecord* o = (LodRenderRecord*)obj;
    LodRec1* records = (LodRec1*)(obj + o->field_0x28);
    f32* mtx;
    LodRec1* rec;
    s32 i;

    // Loop 1: per-record setup; concatenate the parent matrix when the
    // record references one (parent index is 1-based).
    for (i = 0; i < o->field_0x4; i++) {
        mtx = &LodMatrixWorkArea[i][0][0];
        rec = &records[i];
        ColiLodBuildRecordMatrix(mtx, rec);
        if (rec->field_0x4 != 0) {
            PSMTXConcat(LodMatrixWorkArea[rec->field_0x4 - 1],
                        (const f32 (*)[4])mtx, (f32 (*)[4])mtx);
        }
    }

    // Cache the shared LOD distance value, then copy the caller's 3x4 view
    // matrix into a stack buffer (used for the billboard concatenation).
    LodCachedDistance = sLodThresholdDist;

    // Loop 2: re-derive the record array from the current-object global and
    // submit the records flagged with bit 2 (view matrix concat + scene
    // submit through the ScnRes wrapper).
    LodRec1* rec2 = (LodRec1*)(LodCurrentObject + o->field_0x28);

    Mtx work;
    f32* dst = &work[0][0];
    // Retail copies the caller matrix with a specific element permutation;
    // the loads are hoisted in reverse statement order into f11..f0.
    dst[11] = srcMtx[2];
    dst[10] = srcMtx[11];
    dst[9] = srcMtx[10];
    dst[8] = srcMtx[9];
    dst[7] = srcMtx[1];
    dst[6] = srcMtx[8];
    dst[5] = srcMtx[7];
    dst[4] = srcMtx[6];
    dst[3] = srcMtx[0];
    dst[2] = srcMtx[5];
    dst[1] = srcMtx[4];
    dst[0] = srcMtx[3];
    for (i = 0; i < o->field_0x4; i++) {
        if ((rec2[i].field_0x0 & 4) != 0) {
            PSMTXConcat(work, LodMatrixWorkArea[i], work);
            ScnData_FwdB7E0C(getScnHandle(), (u8*)(u32)arg2, (u8*)work);
        }
    }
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
    if ((h->field_0x1 & lbl_eu_8066A5F0) != 0) {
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

    u32 count = h->field_0x2;
    f32 zero = 0.0f;
    f32 one = 1.0f;

    // Direction normals + translation columns of the shared billboard
    // matrix table; normalize (or zero) the transformed X axis.
    nw4r::math::VEC3 dirs[3];
    nw4r::math::VEC3 trans[3];
    nw4r::math::VEC3 in(one, zero, zero);
    for (u32 i = 0; i < 3; i++) {
        nw4r::math::VEC3TransformNormal(
            &dirs[i], (const nw4r::math::MTX34*)LodBillboardMatrixTable[i], &in);
        f32 lenSq = dirs[i].x * dirs[i].x + dirs[i].y * dirs[i].y +
                    dirs[i].z * dirs[i].z;
        if (lenSq == zero) {
            dirs[i].x = ml::CVec3::zero.x;
            dirs[i].y = ml::CVec3::zero.y;
            dirs[i].z = ml::CVec3::zero.z;
        } else {
            PSVECNormalize((const Vec*)&dirs[i], (Vec*)&dirs[i]);
        }
        trans[i].x = LodBillboardMatrixTable[i][0][3];
        trans[i].y = LodBillboardMatrixTable[i][1][3];
        trans[i].z = LodBillboardMatrixTable[i][2][3];
    }

    // Record billboard loop (records start at cmd + 0x48).
    LodDrawRec* recs = (LodDrawRec*)((u8*)cmd + 0x48);
    for (u32 i = 0; i < count; i++) {
        LodDrawRec* r = &recs[i];
        u8 b = r->field_0x2A;
        UnkClass_80466348::setCurrentMtxCached(b * 3 + 6);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);

        nw4r::math::VEC3 scaled;
        nw4r::math::VEC3Scale(&scaled, &dirs[b], r->field_0xC);

        nw4r::math::VEC3 base1(zero, r->field_0x10, zero);
        nw4r::math::VEC3 base2(zero, r->field_0x18, zero);
        nw4r::math::VEC3 corner[4];
        nw4r::math::VEC3Add(&corner[0], &scaled, &base1);
        nw4r::math::VEC3Add(&corner[1], &base2, &scaled);
        nw4r::math::VEC3Sub(&corner[2], &base2, &scaled);
        nw4r::math::VEC3Sub(&corner[3], &base1, &scaled);

        nw4r::math::VEC3 pos(r->field_0x0, r->field_0x4, r->field_0x8);
        if (r->field_0x14 != zero) {
            // (retail applies a billboard facing adjustment here; the
            // touched stack slots are the corner array and the position)
            corner[0].x += r->field_0x14;
        }

        for (u32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y,
                           pos.z + corner[k].z);
            GXColor1u16(r->field_0x1C[k]);
            for (u32 t = 0; t < (u32)texCount; t++) {
                GXTexCoord1x8(r->field_0x24[k]);
            }
        }
    }
    return next;
}

namespace LOD {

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
    if ((h->field_0x1 & lbl_eu_8066A5F0) != 0) {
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

    u32 count = h->field_0x2;
    f32 zero = 0.0f;
    f32 one = 1.0f;

    // X/Y axis direction normals + translation columns of the shared
    // billboard matrix table.
    nw4r::math::VEC3 dirsA[3];
    nw4r::math::VEC3 dirsB[3];
    nw4r::math::VEC3 trans[3];
    nw4r::math::VEC3 inA(one, zero, zero);
    nw4r::math::VEC3 inB(zero, one, zero);
    for (u32 i = 0; i < 3; i++) {
        nw4r::math::VEC3TransformNormal(
            &dirsA[i], (const nw4r::math::MTX34*)LodBillboardMatrixTable[i], &inA);
        nw4r::math::VEC3TransformNormal(
            &dirsB[i], (const nw4r::math::MTX34*)LodBillboardMatrixTable[i], &inB);
        f32 lenSqA = dirsA[i].x * dirsA[i].x + dirsA[i].y * dirsA[i].y +
                     dirsA[i].z * dirsA[i].z;
        if (lenSqA == zero) {
            dirsA[i].x = ml::CVec3::zero.x;
            dirsA[i].y = ml::CVec3::zero.y;
            dirsA[i].z = ml::CVec3::zero.z;
        } else {
            PSVECNormalize((const Vec*)&dirsA[i], (Vec*)&dirsA[i]);
        }
        f32 lenSqB = dirsB[i].x * dirsB[i].x + dirsB[i].y * dirsB[i].y +
                     dirsB[i].z * dirsB[i].z;
        if (lenSqB == zero) {
            dirsB[i].x = ml::CVec3::zero.x;
            dirsB[i].y = ml::CVec3::zero.y;
            dirsB[i].z = ml::CVec3::zero.z;
        } else {
            PSVECNormalize((const Vec*)&dirsB[i], (Vec*)&dirsB[i]);
        }
        trans[i].x = LodBillboardMatrixTable[i][0][3];
        trans[i].y = LodBillboardMatrixTable[i][1][3];
        trans[i].z = LodBillboardMatrixTable[i][2][3];
    }

    // Record billboard loop (records start at cmd + 0x48).
    LodDrawRec* recs = (LodDrawRec*)((u8*)cmd + 0x48);
    for (u32 i = 0; i < count; i++) {
        LodDrawRec* r = &recs[i];
        u8 b = r->field_0x2A;
        UnkClass_80466348::setCurrentMtxCached(b * 3 + 6);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);

        nw4r::math::VEC3 scaledA;
        nw4r::math::VEC3 scaledB;
        nw4r::math::VEC3 scaledC;
        nw4r::math::VEC3Scale(&scaledA, &dirsA[b], r->field_0xC);
        nw4r::math::VEC3Scale(&scaledB, &dirsB[b], r->field_0x10);
        nw4r::math::VEC3Scale(&scaledC, &dirsB[b], r->field_0x18);

        nw4r::math::VEC3 corner[4];
        nw4r::math::VEC3Add(&corner[0], &scaledA, &scaledB);
        nw4r::math::VEC3Sub(&corner[1], &scaledA, &scaledB);
        nw4r::math::VEC3Add(&corner[2], &scaledC, &scaledA);
        nw4r::math::VEC3Sub(&corner[3], &scaledC, &scaledA);

        nw4r::math::VEC3 pos(r->field_0x0, r->field_0x4, r->field_0x8);
        if (r->field_0x14 != zero) {
            corner[0].x += r->field_0x14;
        }

        for (u32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y,
                           pos.z + corner[k].z);
            GXColor1u16(r->field_0x1C[k]);
            for (u32 t = 0; t < (u32)texCount; t++) {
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
    if ((h->field_0x1 & lbl_eu_8066A5F0) != 0) {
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
    u16 e = *(u16*)&h->field_0xE;
    UnkClass_80466348::setCurrentMtxCached((e + 1) * 3);

    const nw4r::math::MTX34* mtx;
    if (e != 0) {
        mtx = (const nw4r::math::MTX34*)LodBillboardMatrixTable[e - 1];
    } else {
        mtx = (const nw4r::math::MTX34*)&LodFixedMatrixTable[0][0];
    }

    selectLodTexCoord(h->field_0x6);
    LOD::UnkClass_804645CC::applyLodRecState(h->field_0x4);
    s32 texCount = h->field_0x6 >> 8;
    bindLodVertexArrays(texCount);

    u32 count = h->field_0x2;
    f32 zero = 0.0f;
    f32 one = 1.0f;

    // Single direction normal: transform {1,0,0} by the selected matrix and
    // normalize (or zero); keep the translation column.
    nw4r::math::VEC3 normal(one, zero, zero);
    nw4r::math::VEC3 transCol(mtx->_03, mtx->_13, mtx->_23);
    nw4r::math::VEC3TransformNormal(&normal, mtx, &normal);
    f32 lenSq = normal.x * normal.x + normal.y * normal.y +
                normal.z * normal.z;
    if (lenSq == zero) {
        normal.x = ml::CVec3::zero.x;
        normal.y = ml::CVec3::zero.y;
        normal.z = ml::CVec3::zero.z;
    } else {
        PSVECNormalize((const Vec*)&normal, (Vec*)&normal);
    }

    // Record billboard loop (records start at cmd + 0x1C).
    GXBegin(GX_QUADS, GX_VTXFMT0, (u16)(count * 4));
    LodDrawRec* recs = (LodDrawRec*)((u8*)cmd + 0x1c);
    for (u32 i = 0; i < count; i++) {
        LodDrawRec* r = &recs[i];

        nw4r::math::VEC3 scaled;
        nw4r::math::VEC3Scale(&scaled, &normal, r->field_0xC);

        nw4r::math::VEC3 base1(zero, r->field_0x10, zero);
        nw4r::math::VEC3 base2(zero, r->field_0x18, zero);
        nw4r::math::VEC3 corner[4];
        nw4r::math::VEC3Add(&corner[0], &scaled, &base1);
        nw4r::math::VEC3Add(&corner[1], &base2, &scaled);
        nw4r::math::VEC3Sub(&corner[2], &base2, &scaled);
        nw4r::math::VEC3Sub(&corner[3], &base1, &scaled);

        nw4r::math::VEC3 pos;
        if ((r->field_0x2B & 1) != 0) {
            sLodBillboardPosFuncTable[r->field_0x29](&pos, &corner[1], r, i);
        } else {
            pos.x = r->field_0x0;
            pos.y = r->field_0x4;
            pos.z = r->field_0x8;
        }
        if (r->field_0x14 != zero) {
            corner[0].x += r->field_0x14;
        }

        for (u32 k = 0; k < 4; k++) {
            GXPosition3f32(pos.x + corner[k].x, pos.y + corner[k].y,
                           pos.z + corner[k].z);
            GXColor1u16(r->field_0x1C[k]);
            for (u32 t = 0; t < (u32)texCount; t++) {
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
// us-8046e1f4  copySpawnPos  (spawn-position copy)
// Retail is a nofralloc paired-single kernel: it loads the spawn bias/table/
// spread globals, computes a dead dir*scale value, then stores in.x -> out.x
// and in.z -> out.z (the earlier psq_st results at out+0/out+8 are
// overwritten).  ps_cmpo0 is not expressible in high-level C++, so the body
// ships as an isolated PS backend (PLAN 17.6) with a scalar fallback; see
// code_80468434_ps.inl.
// ===========================================================================
#include "monolib/lod/code_80468434_ps.inl"

// ===========================================================================
// us-8046e250  transformSpawnPos  (spawn-position transform + copy)
// Transforms vec[0] and vec[3] in place by the matrix stored at +0x174 of the
// matrix record selected by bit 2 of (idx + bias), then copies src into out.
// ===========================================================================
void LOD::UnkClass_80468434::transformSpawnPos(Vec* out, Vec* vec,
                                                const Vec* src, s32 idx) {
    u8* record = (u8*)LodMatrixRecordBase + ((idx + LodMatrixSlotBias) & 4) * 0xb4;
    nw4r::math::VEC3TransformNormal((nw4r::math::VEC3*)&vec[0],
                                    (nw4r::math::MTX34*)(record + 0x174),
                                    (nw4r::math::VEC3*)&vec[0]);
    nw4r::math::VEC3TransformNormal((nw4r::math::VEC3*)&vec[3],
                                    (nw4r::math::MTX34*)(record + 0x174),
                                    (nw4r::math::VEC3*)&vec[3]);
    float x, y, z;
    z = src->z;
    y = src->y;
    x = src->x;
    out->x = x;
    out->y = y;
    out->z = z;
}

// ===========================================================================
// us-8046e2e8  transformSpawnPosAlt  (spawn-position transform + copy, record +8)
// Same shape as transformSpawnPos but transforms vec[1]/vec[2] using matrix record
// ((idx + bias) & 4) + 8.
// ===========================================================================
void LOD::UnkClass_80468434::transformSpawnPosAlt(Vec* out, Vec* vec,
                                                const Vec* src, s32 idx) {
    u8* record = (u8*)LodMatrixRecordBase + (((idx + LodMatrixSlotBias) & 4) + 8) * 0xb4;
    nw4r::math::VEC3TransformNormal((nw4r::math::VEC3*)&vec[1],
                                    (nw4r::math::MTX34*)(record + 0x174),
                                    (nw4r::math::VEC3*)&vec[1]);
    nw4r::math::VEC3TransformNormal((nw4r::math::VEC3*)&vec[2],
                                    (nw4r::math::MTX34*)(record + 0x174),
                                    (nw4r::math::VEC3*)&vec[2]);
    float x, y, z;
    z = src->z;
    y = src->y;
    x = src->x;
    out->x = x;
    out->y = y;
    out->z = z;
}

// ===========================================================================
// us-8046c8fc  dispatchLodRecords  (record dispatch loop)
// Stores the object pointer, reads the count at u16[obj + idx*2 + 6], then
// walks the command stream at obj + u32[obj + idx*4 + 0x1C]: each command's first byte selects
// a render function from sLodCullFuncTable which is called with (p, &flag) and
// whose return value becomes the next pointer.  Returns the flag byte.
// ===========================================================================
s32 LOD::UnkClass_80468434::dispatchLodRecords(u8* obj) {
    LodCurrentObject = obj;
    s32 n = *(u16*)(obj + LodObjectIndex * 2 + 6);
    if (n != 0) {
        u8 flag = 0;
        UnkClass_80468434* cmd = reinterpret_cast<UnkClass_80468434*>(
            obj + *(u32*)(obj + LodObjectIndex * 4 + 0x1c));
        for (s32 i = 0; i < n; i++) {
            cmd = sLodCullFuncTable[cmd->records[0].field_0x0](cmd, &flag);
        }
        return flag;
    }
    return 0;
}

// ===========================================================================
// us-8046c9a4  renderLodBatch  (per-object visibility + render)
// When the visibility mask (lbl_eu_8066A5F0) has bit 1 of the u16 flag set,
// the distance/fade helpers gate an early return of cmd+0x24; otherwise the
// record's display list is submitted.  Bit 7 gates a group fade check.
// ===========================================================================
UnkClass_80468434* LOD::UnkClass_80468434::renderLodBatch(UnkClass_80468434* cmd) {
    UnkClass_80468434* result = reinterpret_cast<UnkClass_80468434*>(&cmd->records[0].field_0x24);
    if ((cmd->records[0].field_0x16 & lbl_eu_8066A5F0) != 0) {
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
    if ((cmd->records[0].field_0x16 & lbl_eu_8066A5F0) != 0) {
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

} // namespace LOD

// ===== Dissolved monolibdata2 data owned by this TU =====
// [.data] 0x8056D980-0x8056DAF8 (376B): a 16-word record-draw dispatch table
// (15 retail function pointers + 1 zero word) followed by the assertion-string
// block.  Pointer words are emitted as relocs (retail carries them the same
// way -> zero bytes + matching reloc set); strings are mutable char arrays so
// MWCC places them in .data (retail keeps them in .data, not .rodata).
// __declspec(align(8)) matches the retail .data section alignment.
__declspec(align(8)) LodD980Fn sLodBatchDrawFuncTable[6] = { // name-guess: retail 0x8056D980 holds the six batch/draw entry points
    &LOD::UnkClass_80468434::renderLodBatch,
    &LOD::UnkClass_80468434::drawLodBillDual,
    &LOD::UnkClass_80468434::drawLodBillView1C,
    &LOD::UnkClass_80468434::renderLodBatchAlt,
    &LOD::UnkClass_80468434::drawLodBillNorm,
    &LOD::UnkClass_80468434::drawLodBillView48,
};

LodDispatchFn sLodCullFuncTable[6] = { // name-guess: retail 0x8056D998 holds the six cull entry points
    &LOD::UnkClass_80468434::cullLodRecordA,
    &LOD::UnkClass_80468434::cullLodEntry,
    &LOD::UnkClass_80468434::cullLodEntry,
    &LOD::UnkClass_80468434::cullLodRecordB,
    &LOD::UnkClass_80468434::cullLodEntryAlt,
    &LOD::UnkClass_80468434::cullLodEntryAlt,
};

LodD9B0Fn sLodBillboardPosFuncTable[4] = { // name-guess: retail 0x8056D9B0 holds spawn/billboard position entry points
    (LodD9B0Fn)&LOD::copySpawnPos,
    (LodD9B0Fn)&LOD::UnkClass_80468434::transformSpawnPos,
    (LodD9B0Fn)&LOD::UnkClass_80468434::transformSpawnPosAlt,
    0,
};

char sResTexPlttInfoOffsetStr[0x18] = {
    0x52,0x65,0x73,0x54,0x65,0x78,0x50,0x6C,0x74,0x74,0x49,0x6E,0x66,0x6F,0x4F,0x66,
    0x66,0x73,0x65,0x74,0x00,0x00,0x00,0x00,
};
char sLodMemPanicFuncName[0x20] = {
    0x25,0x73,0x3A,0x3A,0x25,0x73,0x3A,0x20,0x4F,0x62,0x6A,0x65,0x63,0x74,0x20,0x6E,
    0x6F,0x74,0x20,0x76,0x61,0x6C,0x69,0x64,0x2E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
};
char sG3dRestexplttinfoAcFileNameB[0x18] = {
    0x67,0x33,0x64,0x5F,0x72,0x65,0x73,0x74,0x65,0x78,0x70,0x6C,0x74,0x74,0x69,0x6E,
    0x66,0x6F,0x5F,0x61,0x63,0x2E,0x68,0x00,
};
char sLodObjectNotValidFmt[0x20] = {
    0x25,0x73,0x3A,0x3A,0x25,0x73,0x3A,0x20,0x4F,0x62,0x6A,0x65,0x63,0x74,0x20,0x6E,
    0x6F,0x74,0x20,0x76,0x61,0x6C,0x69,0x64,0x2E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
};
char sG3dRestexpltinfoAcFileName[0x18] = {
    0x67,0x33,0x64,0x5F,0x72,0x65,0x73,0x74,0x65,0x78,0x70,0x6C,0x74,0x74,0x69,0x6E,
    0x66,0x6F,0x5F,0x61,0x63,0x2E,0x68,0x00,
};
char sLodMemInfoNullMsg[0x30] = {
    0x4E,0x57,0x34,0x52,0x3A,0x46,0x61,0x69,0x6C,0x65,0x64,0x20,0x61,0x73,0x73,0x65,
    0x72,0x74,0x69,0x6F,0x6E,0x20,0x69,0x64,0x78,0x20,0x3C,0x20,0x47,0x65,0x74,0x4E,
    0x75,0x6D,0x4F,0x66,0x66,0x73,0x65,0x74,0x28,0x29,0x00,0x00,0x00,0x00,0x00,0x00,
};
char sG3dRestexplttinfoAcFileName[0x18] = {
    0x67,0x33,0x64,0x5F,0x72,0x65,0x73,0x74,0x65,0x78,0x70,0x6C,0x74,0x74,0x69,0x6E,
    0x66,0x6F,0x5F,0x61,0x63,0x2E,0x68,0x00,
};
char sLodMemManAlign4AssertMsg[0x28] = {
    0x4E,0x57,0x34,0x52,0x3A,0x46,0x61,0x69,0x6C,0x65,0x64,0x20,0x61,0x73,0x73,0x65,
    0x72,0x74,0x69,0x6F,0x6E,0x20,0x21,0x28,0x28,0x75,0x33,0x32,0x29,0x70,0x20,0x26,
    0x20,0x30,0x78,0x33,0x29,0x00,0x00,0x00,
};
char sG3dResmatAcFileName[0x10] = {
    0x67,0x33,0x64,0x5F,0x72,0x65,0x73,0x6D,0x61,0x74,0x5F,0x61,0x63,0x2E,0x68,0x00,
};
char sLodMemPanicMsgB[0x10] = {
    0x52,0x65,0x73,0x54,0x65,0x78,0x50,0x6C,0x74,0x74,0x49,0x6E,0x66,0x6F,0x00,0x00,
};
char sObjectNotValidFmt[0x20] = {
    0x25,0x73,0x3A,0x3A,0x25,0x73,0x3A,0x20,0x4F,0x62,0x6A,0x65,0x63,0x74,0x20,0x6E,
    0x6F,0x74,0x20,0x76,0x61,0x6C,0x69,0x64,0x2E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
};

// [.bss] 0x80657FD8-0x80658458 (0x480, align 8): work matrices + record tables.
__declspec(align(8)) ml::CMat34 sLodFixedViewMatrix;
ml::CMat34 LodViewMatrix; // (empty inline ctors -> empty TU static initializer)
f32 LodFadeScalars[4];
f32 LodMatrixWorkArea[8][3][4];
f32 LodBillboardMatrixTable[8][3][4];
f32 sAmbientScaleLut[4];
f32 sAmbientAltScaleLut[4];
int sLodAttnFnTable[3];
int sLodDiffuseFnTable[3];
f32 sLodFogRamp[12];
f32 sLodFixedTexMtx[3][4];
f32 LodFixedMatrixTable[3][4];
u32 sMpfProbeRefVec3[3];
u32 sColiProbeCoefVec[3];
f32 sBillboardViewMatrix[3][4];

// [.sbss] 0x8066576C-0x80665828 (0xBC, align 4): scalar/pointer state.
__declspec(align(4)) u8*  LodCurrentObject;
u8* LodTexCoordArray;
u8* LodColorArray;
u8*  LodDrawRecords18;
u8* LodDrawRecords48;
u8* LodCurrentResFile;
u8* LodObjectRecords;
u32  LodMatrixIndexTable;
u32  LodMatrixDataTable;
s32 LodTexcoordHighWater;
s32  LodObjectIndex;
s32 LodMatrixCacheSlot;
const Mtx* LodMatrixCachePtr;
s32  LodMatrixSlotBias;
f32  LodCachedDistance;
s32 LodFadeAlpha;
LodDirEntry* LodMatrixRecordBase;
u32  LodStateFlags;
u32  LodCurrentRecordId;
s32 LodDistanceLimit;
u32  LodFadeGroupA;
u32  LodFadeGroupB;
u32  LodFadeGroupValue;
s16  LodNormalStride;
u16  lbl_eu_806657C8_hi;
u32  lbl_eu_806657C8_x;
s32  sLastTexCoordSel;
u32  sLastStateRec;
u32  sLastBlendRec;
u32  sLastColorChanMode;
u32  sLastAlphaChanMode;
f32  sAmbientIntensityScale;
u32  sLodDrawFlags;
u32  sLodLightMask0;
u32  sLodLightMask1;
u32  sLodLightMask2;
u32  sLodTevStageMask;
u32  sLastFogIndex;
f32  sLastLodDistance;
u32  sLodTexCoordFnBase;
f32  sAmbientAlphaScale;
u32  sLodTexPlttInfo;
u32  sLodG3dMgr;
u32  sAmbientAlpha;
s32  sCachedCurrentMtx;
u8* LodStateRecords;
u8* LodTexSelRecords;
u8* LodIndTexMtxRecords;

