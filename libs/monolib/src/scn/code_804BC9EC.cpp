// Auto-scaffolded catalog TU for monolib/src/scn/code_804BC9EC
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <monolib/scn/code_804BC9EC.hpp>
#include <monolib/scn/ScnIdFile.hpp>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_arithmetic.h>
namespace nw4r {
namespace math { f32 FrSqrt(f32 x); }
namespace db { void Warning(const char*, int, const char*, ...); }
}

// Additional extern function declarations (retail symbols are plain C
// names - no C++ mangling suffix on the retail reloc targets).
void Coli_RebiasIndices(int* dest, int baseOffset, int* src);
u32* Coli_GetWorkBase_5A70(void);

// Float constants from SDA2
// extern const f32 0.33333334f;
extern const f32 sScnCullMarginA;  // 50.0f (pass-A cull margin)
extern const f32 sScnCullMarginB;  // 20.0f (pass-B/C cull margin) // 1/3
// extern const f32 0.0f; // 0.0f
// extern const f32 255.0f; // 255.0f

// String constants for warning

CScnColiHandle* getScnHandle() { return &sScnHandleObj; }

// Compiled without the IR optimizer (per-case entry address, lhzx switch,
// i + byte-offset induction pair): the aligned CColiMoverState::field_0x20
// written below is what turns it off.
int CScnColiHandle::parseChunks(void* data) {
    this->field_0x00 = 0;
    sColiMoverState.initColiMover();

    ScnIdFile* file = (ScnIdFile*)data;
    if (file != NULL) {
        // Optional "WPOI" wrapper: its header gives the offset of the inner
        // "IDDE" file.
        if (((ScnWpoiHeader*)file)->magic == 'WPOI') {
            file = (ScnIdFile*)((u8*)file + ((ScnWpoiHeader*)file)->idFileOffset);
        }

        if (file->magic == 'IDDE' && file->version == 0x3EA) {
            sColiMoverState.field_0x14 = (u8*)file;

            u16 entryCount = file->numEntries;
            ScnResEntry* entries = file->entries;
            for (int i = 0; i < entryCount; i++) {
                switch (entries[i].type) {
                case 1: {
                    u8* dataPtr = (u8*)file + entries[i].offset;
                    sColiMoverState.field_0x2C = (CColiMover*)(dataPtr + 0x20);
                    sColiMoverState.field_0x30 = (CColiMover*)(dataPtr + 0x20);
                    sColiMoverState.field_0x6C = entries[i].field_0x2;
                    sColiMoverState.field_0x34 = (CColiLink*)dataPtr;
                    break;
                }
                case 5:
                    sColiMoverState.field_0x18 = (ml::CVec3*)((u8*)file + entries[i].offset);
                    break;
                case 6:
                    sColiMoverState.field_0x20 = (u8*)file + entries[i].offset;
                    break;
                case 7:
                    sColiMoverState.field_0x1C = (s16 (*)[3])((u8*)file + entries[i].offset);
                    break;
                case 8:
                    sColiMoverState.field_0x28 = (u32*)((u8*)file + entries[i].offset);
                    break;
                case 0x10:
                    sColiMoverState.field_0x24 = (ml::CVec3*)((u8*)file + entries[i].offset);
                    break;
                case 2:
                    sColiMoverState.field_0x38 = (CColiEntry12*)((u8*)file + entries[i].offset);
                    break;
                case 0xB:
                    sColiMoverState.field_0x3C = (CColiQuery*)((u8*)file + entries[i].offset);
                    sColiMoverState.field_0x70 = entries[i].field_0x2;
                    break;
                case 0xC:
                    sColiMoverState.field_0x40 = (CColiVolEntry*)((u8*)file + entries[i].offset);
                    break;
                case 0xD:
                    sColiMoverState.field_0x48 = (u8*)file + entries[i].offset;
                    break;
                case 0xA:
                    Coli_RebiasIndices((int*)&sColiMoverState, (int)file, (int*)((u8*)file + entries[i].offset));
                    break;
                case 0x11:
                    sColiMoverState.installRayTables((u8*)file + entries[i].offset);
                    break;
                case 0x12:
                    sColiMoverState.field_0x4C = (f32*)((u8*)file + entries[i].offset);
                    break;
                case 0x13:
                    sColiMoverState.allocMoverTbl((CColiInEntry*)((u8*)file + entries[i].offset), entries[i].field_0x2);
                    break;
                }
            }

            return 1;
        }
    }

    return 0;
}

// tail calls with &sColiMoverState (retail: lis;addi;b callee)
u32 CScnColiHandle::hasTriTree() { return sColiMoverState.hasTriTree(); }

void CScnColiHandle::reset() {
    this->field_0x00 = 0;
    sColiMoverState.initColiMover();
}

void CScnColiHandle::clrSeenBit(int idx) { sColiMoverState.clrSeenBitTbl(idx); }

void CScnColiHandle::setSeenBit(int idx) { sColiMoverState.setSeenBitTbl(idx); }

void CScnColiHandle::updateMover(int idx, const CColiMtx* data) {
    sColiMoverState.updateMoverSt(idx, data);
}

CColiMtx* CScnColiHandle::getOutMatrix(int idx) { return sColiMoverState.getOutMatrix(idx); }

void CScnColiHandle::clearOutFlag(int idx) { sColiMoverState.clearOutFlag(idx); }

int CScnColiHandle::getMoverEntry(int idx) {
    return sColiMoverState.getMoverEntry(idx);
}

// Retail saves/restores GPRs via _savegpr_14/_restgpr_14 helpers here while
// CScnColiHandle::parseChunks uses inline stmw/lmw - reproduce with a per-function pragma.
#pragma use_lmw_stmw off
void CScnColiHandle::render(ml::CMat34* viewMtx, ml::CMat44* projMtx) {
    // Debug view of the collision data: every chunk-1 triangle near the camera,
    // then the chunk-0xB/0xC volumes and the chunk-0x13 movers whose seen bit is
    // clear, coloured by category flag or the chunk-0x10 palette.
    CColiMoverState* res = &sColiMoverState;
    ScnIdFile* file = (ScnIdFile*)res->field_0x14;
    if (file == NULL) {
        return;
    }

    u16 entryCount = file->numEntries;
    ScnResEntry* entries = file->entries;
    ml::CMat44 proj = *projMtx;
    ml::CMat34 view = *viewMtx;
    ml::CVec3* verts = res->field_0x18;

    PSMTXInverse(view.m, view.m);
    GXSetProjection(proj.mtx, GX_PERSPECTIVE);
    GXLoadPosMtxImm(view.m, GX_PNMTX0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetZMode(GX_TRUE, GX_LESS, GX_TRUE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_NONE, GX_AF_SPOT);
    GXSetCullMode(GX_CULL_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetAlphaCompare(GX_ALWAYS, 0xFF, GX_AOP_AND, GX_GREATER, 0xFF);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

    ml::CVec3 camPos(viewMtx->m[0][3], viewMtx->m[1][3], viewMtx->m[2][3]);

    // Palette (chunk 0x10) and category flag table (chunk 8).
    ml::CVec3* palette;
    u32* flagTable;
    for (int i = 0; i < entryCount; i++) {
        if (entries[i].type == 0x10) {
            palette = (ml::CVec3*)((u8*)file + entries[i].offset);
        } else if (entries[i].type == 8) {
            flagTable = (u32*)((u8*)file + entries[i].offset);
        }
    }

    // Chunk 1: static triangles within (radius + 50) of the camera, plus every
    // triangle flagged 0x4000.
    for (int i = 0; i < entryCount; i++) {
        ScnResEntry* entry = &entries[i];
        if (entry->type != 1) {
            continue;
        }

        CColiMover* tris = (CColiMover*)((u8*)file + entry->offset + 0x20);
        for (int j = 0; j < entry->field_0x2; j++) {
            CColiMover* tri = &tris[j];
            ml::CVec3* v0 = &verts[tri->field_0x04[0]];
            ml::CVec3* v1 = &verts[tri->field_0x04[1]];
            ml::CVec3* v2 = &verts[tri->field_0x04[2]];

            ml::CVec3 center;
            ml::CVec3 delta;
            nw4r::math::VEC3Add(center, *v1, *v0);
            nw4r::math::VEC3Add(center, center, *v2);
            nw4r::math::VEC3Scale(center, center, 0.33333334f);

            f32 radiusSq = nw4r::math::VEC3LenSq(nw4r::math::VEC3Sub(delta, center, *v0));
            f32 lenSq = nw4r::math::VEC3LenSq(nw4r::math::VEC3Sub(delta, center, *v1));
            if (radiusSq < lenSq) {
                radiusSq = lenSq;
            }
            lenSq = nw4r::math::VEC3LenSq(nw4r::math::VEC3Sub(delta, center, *v2));
            if (radiusSq < lenSq) {
                radiusSq = lenSq;
            }

            f32 radius = nw4r::math::FSqrt(radiusSq);
            f32 cullDist = sScnCullMarginA + radius;
            cullDist *= cullDist;
            nw4r::math::VEC3Sub(center, camPos, center);
            if (nw4r::math::VEC3Dot(center, center) > cullDist && (flagTable[tri->field_0x12] & 0x4000) == 0) {
                continue;
            }

            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
            for (int k = 0; k < 3; k++) {
                ml::CVec3* v = &verts[tri->field_0x04[k]];
                GXPosition3f32(v->x, v->y, v->z);
                u32 flags = flagTable[tri->field_0x12];
                if (flags & 0x4000) {
                    GXColor3u8(0xFF, 0, 0);
                } else if (flags & 0x200) {
                    GXColor3u8(0, 0xFF, 0);
                } else if (flags & 0x2000) {
                    GXColor3u8(0, 0, 0xFF);
                } else {
                    ml::CVec3* color = &palette[tri->colorIdx[k]];
                    GXColor3u8(255.0f * color->x, 255.0f * color->y, 255.0f * color->z);
                }
            }
        }
    }

    // Entry runs (chunk 2), active-volume list (chunk 0xB) and volumes (chunk 0xC).
    CColiEntry12* runs = NULL;
    u16 queryCount = 0;
    CColiQuery* queries = NULL;
    CColiVolEntry* volumes = NULL;
    for (int i = 0; i < entryCount; i++) {
        u16 type = entries[i].type;
        if (type == 2) {
            runs = (CColiEntry12*)((u8*)file + entries[i].offset);
        }
        if (type == 0xB) {
            queryCount = entries[i].field_0x2;
            queries = (CColiQuery*)((u8*)file + entries[i].offset);
        }
        if (type == 0xC) {
            volumes = (CColiVolEntry*)((u8*)file + entries[i].offset);
        }
    }

    // Volumes: unseen ones within (20 + segment length) of the camera.
    for (int i = 0; i < queryCount; i++) {
        if (queries[i].field_0x00 != 0) {
            continue;
        }
        CColiVolEntry* vol = &volumes[queries[i].field_0x02];
        u16 seenIdx = vol->field_0x02;
        if (Coli_GetWorkBase_5A70()[seenIdx >> 5] & (1 << (seenIdx & 0x1F))) {
            continue;
        }

        ml::CVec3 segEnd(vol->field_0x70[0], vol->field_0x70[1], vol->field_0x70[2]);
        ml::CVec3 segStart(vol->field_0x64[0], vol->field_0x64[1], vol->field_0x64[2]);
        ml::CVec3 pos(vol->m[0][3], vol->m[1][3], vol->m[2][3]);
        ml::CVec3 seg = segStart - segEnd;
        nw4r::math::VEC3Sub(pos, camPos, pos);
        f32 cullDist = sScnCullMarginB + PSVECMag(seg);
        cullDist *= cullDist;
        if (nw4r::math::VEC3Dot(pos, pos) > cullDist) {
            continue;
        }

        Mtx world;
        PSMTXConcat(view.m, vol->m, world);
        GXLoadPosMtxImm(world, GX_PNMTX0);
        CColiEntry12* run = &runs[vol->field_0x00];
        CColiMover* tris = (CColiMover*)((u8*)file + run->field_0x08);
        GXBegin(GX_TRIANGLES, GX_VTXFMT0, run->field_0x02 * 3);
        for (int j = 0; j < run->field_0x02; j++) {
            for (int k = 0; k < 3; k++) {
                ml::CVec3* v = &verts[tris->field_0x04[k]];
                GXPosition3f32(v->x, v->y, v->z);
                u32 flags = flagTable[tris->field_0x12];
                if (flags & 0x4000) {
                    GXColor3u8(0xFF, 0, 0);
                } else if (flags & 0x200) {
                    GXColor3u8(0, 0xFF, 0);
                } else if (flags & 0x2000) {
                    GXColor3u8(0, 0, 0xFF);
                } else {
                    ml::CVec3* color = &palette[tris->colorIdx[k]];
                    GXColor3u8(255.0f * color->x, 255.0f * color->y, 255.0f * color->z);
                }
            }
            tris++;
        }
    }

    // Movers (first chunk 0x13): unseen ones within (20 + AABB diagonal) of the
    // camera, drawn at their current matrix in palette colours.
    for (int i = 0; i < entryCount; i++) {
        if (entries[i].type != 0x13) {
            continue;
        }

        u16 moverCount = entries[i].field_0x2;
        CColiInEntry* in = (CColiInEntry*)((u8*)file + entries[i].offset);
        CColiOutEntry* out = sColiMoverState.field_0x60;
        for (int j = 0; j < moverCount; j++, in++, out++) {
            u16 seenIdx = in->field_0x02;
            if (Coli_GetWorkBase_5A70()[seenIdx >> 5] & (1 << (seenIdx & 0x1F))) {
                continue;
            }

            ml::CVec3 pos(out->mtx.m[0][3], out->mtx.m[1][3], out->mtx.m[2][3]);
            ml::CVec3 diag = out->aabbMax - out->aabbMin;
            nw4r::math::VEC3Sub(pos, camPos, pos);
            f32 cullDist = sScnCullMarginB + PSVECMag(diag);
            cullDist *= cullDist;
            if (nw4r::math::VEC3Dot(pos, pos) > cullDist) {
                continue;
            }

            Mtx world;
            PSMTXConcat(view.m, out->mtx.m, world);
            GXLoadPosMtxImm(world, GX_PNMTX0);
            CColiEntry12* run = &runs[in->field_0x00];
            CColiMover* tris = (CColiMover*)((u8*)file + run->field_0x08);
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, run->field_0x02 * 3);
            for (int k = 0; k < run->field_0x02; k++) {
                for (int n = 0; n < 3; n++) {
                    ml::CVec3* v = &verts[tris->field_0x04[n]];
                    GXPosition3f32(v->x, v->y, v->z);
                    ml::CVec3* color = &palette[tris->colorIdx[n]];
                    GXColor3u8(255.0f * color->x, 255.0f * color->y, 255.0f * color->z);
                }
                tris++;
            }
        }
        break;
    }
}

#pragma use_lmw_stmw on

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.bss] 0x8065F3F0-0x8065F418 (0x28, align 4): the collision query vector
// and bounds (retail spans 0xC / 0x1C).
// NOTE: retail .bss section align is 4 but MWCC emits 8 here even with
// explicit align(4) on the objects (probed 2026-10-03: still 2**3),
// so the align half of this section is currently unreachable from source;
// cf. kyoshin/cf/CfCam.o, whose retail .bss is likewise align 4.
ColiQueryVec sColiQueryVec;
ColiQueryBounds sColiQueryBounds;

// [.sbss] 0x80665968-0x8066597C (0x14, align 8).
__declspec(align(8)) CScnColiHandle sScnHandleObj;
u32 sScnResRefPosPtr;
u32 sScnIndexCount;
u32 sScnRmObjCounter;

// (.data 0x8056F940 onward: the falloff curve is code_804BF59C.cpp's, the
//  CLight vtable CLight.cpp's, the reslist<IScnEnvCtl*> tables CScnEnvLgtCtrl.cpp's.)
// data: retail sections verified via run.py data diff (no bypass)
