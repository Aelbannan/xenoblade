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
extern "C" void allocMoverTbl(CColiMoverState* res, CColiInEntry* input, int count);
u32* Coli_GetWorkBase_5A70(void);

// Vertex: 12 bytes (3 floats: x, y, z)
struct SceneVertex {
    f32 x, y, z;
};

// Triangle element: 20 bytes (0x14)
struct SceneTriElem {
    u16 field_0x00;
    u16 field_0x02;
    u16 indexA;   // 0x04
    u16 indexB;   // 0x06
    u16 indexC;   // 0x08
    u8 colorIdx;  // 0x0C
    u8 field_0x0D;
    u8 field_0x0E;
    u8 field_0x0F;
    u16 field_0x10;
    u16 flags;    // 0x12: bit 17 = red?, bit 22 = green?, bit 18 = blue?
};

// Type 0x0B sub-element: 4 bytes
struct SceneVisElem {
    u16 field_0x00;
    u16 field_0x02;  // visibility bitfield index
};

// Type 0x13 element: 0x3C bytes (bounding sphere + transform)
struct SceneCullElem {
    u16 index;       // 0x00: index into geometry data
    u16 visIdx;      // 0x02: visibility bitfield index
    u16 field_0x04;
    u16 field_0x06;
    u16 field_0x08;
    u16 field_0x0A;
    f32 sphereX;     // 0x0C
    f32 sphereY;     // 0x10
    f32 sphereZ;     // 0x14
    f32 sphereR;     // 0x18
    f32 field_0x1C;
    f32 field_0x20;
    f32 field_0x24;
    f32 field_0x28;
    f32 field_0x2C;
    f32 field_0x30;
    f32 field_0x34;
    f32 field_0x38;
};

// Float constants from SDA2
// extern const f32 0.33333334f;
extern const f32 lbl_eu_80663AD0;  // 50.0f (pass-A cull margin)
extern const f32 lbl_eu_80663AD4;  // 20.0f (pass-B/C cull margin) // 1/3
// extern const f32 0.0f; // 0.0f
// extern const f32 255.0f; // 255.0f

// String constants for warning

extern u32 lbl_eu_80665968[2];
extern u8 lbl_eu_8065F418[0x10];


void* getScnHandle() { return &lbl_eu_80665968; }

// Compiled without the IR optimizer (per-case entry address, lhzx switch,
// i + byte-offset induction pair): the aligned CColiMoverState::field_0x20
// written below is what turns it off.
int Coli_ParseChunks(void* outStruct, void* data) {
    *(u32*)outStruct = 0;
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
                    allocMoverTbl(&sColiMoverState, (CColiInEntry*)((u8*)file + entries[i].offset), entries[i].field_0x2);
                    break;
                }
            }

            return 1;
        }
    }

    return 0;
}

// tail calls with &sColiMoverState (retail: lis;addi;b callee)
void ScnData_FwdBC9A0() { sColiMoverState.hasTriTree(); }

void resetScnData(void* p) {
    *(u32*)p = 0;
    sColiMoverState.initColiMover();
}

extern "C" void ScnData_FwdB7D9C(void* unused, int a) { clrSeenBitTbl((int)(uintptr_t)&sColiMoverState, a); }

extern "C" void ScnData_FwdB7DD4() { setSeenBitTbl(&sColiMoverState); }

extern "C" void updateMoverSt(CColiMoverState* res);
extern "C" void ScnData_FwdB7E0C() { updateMoverSt(&sColiMoverState); }

void ScnData_FwdB80A4(void* unused, int a) { Coli_GetOutMatrix_80A4(&sColiMoverState, a); }

void ScnData_FwdB8078(void* unused, int a) { Coli_ClearOutFlag_8078(&sColiMoverState, a); }

extern "C" void ScnData_FwdB80CC() {
    getMoverEntry(&sColiMoverState);
}

// Retail saves/restores GPRs via _savegpr_14/_restgpr_14 helpers here while
// Coli_ParseChunks uses inline stmw/lmw - reproduce with a per-function pragma.
#pragma use_lmw_stmw off
extern "C" void Coli_RenderChunks(Mtx modelMtx, u8* viewData, u8* renderParams) {
    // Retail structure (fully decoded from build/us/asm reference; see
    // attempts.jsonl "Coli_RenderChunks ANALYZED"):
    //  - viewData (r4): view matrix, 12 f32 (cam pos at [3],[7],[11])
    //  - renderParams (r5): Mtx44 projection, 16 f32
    CColiMoverState* res = &sColiMoverState;
    u8* base = res->field_0x14;
    if (base == NULL) {
        return;
    }

    u32* projSrc = (u32*)renderParams;
    u32* viewSrc = (u32*)viewData;
    Mtx44 proj;
    Mtx mv;
    for (int i = 0; i < 16; i++) {
        ((u32*)proj)[i] = projSrc[i];
    }
    for (int i = 0; i < 12; i++) {
        ((u32*)mv)[i] = viewSrc[i];
    }
    f32* vf = (f32*)viewData;
#define CAMX vf[3]
#define CAMY vf[7]
#define CAMZ vf[11]

    PSMTXInverse(mv, mv);
    GXSetProjection(proj, GX_PERSPECTIVE);
    GXLoadPosMtxImm(mv, GX_PNMTX0);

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

    u16 entryCount = *(u16*)(base + 6);
    ScnResEntry* entries = (ScnResEntry*)(base + 8);
    SceneVertex* vertBase = (SceneVertex*)res->field_0x18;

    // Scan: type 0x10 -> color palette, type 8 -> per-triangle flag words.
    u8* colorData = NULL;
    u32* flagTable = NULL;
    for (int i = 0; i < entryCount; i++) {
        ScnResEntry* e = &entries[i];
        if (e->type == 0x10) {
            colorData = base + e->offset;
        } else if (e->type == 8) {
            flagTable = (u32*)(base + e->offset);
        }
    }

    // Pass A: type-1 entries - triangle soup with flag-word visibility and a
    // (radius + 50) camera-distance cull.
    for (int i = 0; i < entryCount; i++) {
        ScnResEntry* e = &entries[i];
        if (e->type != 1) continue;

        u16 triCount = e->field_0x2;
        SceneTriElem* tris = (SceneTriElem*)(base + e->offset + 0x20);

        for (int j = 0; j < triCount; j++) {
            SceneTriElem* tri = &tris[j];
            SceneVertex* va = &vertBase[tri->indexA];
            SceneVertex* vb = &vertBase[tri->indexB];
            SceneVertex* vc = &vertBase[tri->indexC];

            f32 vax = va->x, vay = va->y, vaz = va->z;
            f32 vbx = vb->x, vby = vb->y, vbz = vb->z;
            f32 vcx = vc->x, vcy = vc->y, vcz = vc->z;

            Vec cen;
            cen.x = (vax + vbx + vcx) * 0.33333334f;
            cen.y = (vay + vby + vcy) * 0.33333334f;
            cen.z = (vaz + vbz + vcz) * 0.33333334f;

            f32 dx0 = cen.x - vax, dy0 = cen.y - vay, dz0 = cen.z - vaz;
            f32 radiusSq = dx0 * dx0 + dy0 * dy0 + dz0 * dz0;

            f32 dx1 = cen.x - vbx, dy1 = cen.y - vby, dz1 = cen.z - vbz;
            f32 t2 = dx1 * dx1 + dy1 * dy1 + dz1 * dz1;
            if (t2 > radiusSq) radiusSq = t2;

            f32 dx2 = cen.x - vcx, dy2 = cen.y - vcy, dz2 = cen.z - vcz;
            t2 = dx2 * dx2 + dy2 * dy2 + dz2 * dz2;
            if (t2 > radiusSq) radiusSq = t2;

            f32 radius = nw4r::math::FSqrt(radiusSq);

            f32 dcamX = CAMX - cen.x, dcamY = CAMY - cen.y, dcamZ = CAMZ - cen.z;
            f32 dist2 = dcamX * dcamX + dcamY * dcamY + dcamZ * dcamZ;
            f32 thresh = radius + lbl_eu_80663AD0;  // 50.0f pool constant
            thresh = thresh * thresh;

            u32 flags = flagTable[tri->flags];
            if (dist2 > thresh && !(flags & 0x4000)) {
                continue;
            }

            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
            for (int k = 0; k < 3; k++) {
                SceneVertex* v = (k == 0) ? va : ((k == 1) ? vb : vc);
                f32* vf = &v->x;
                GXPosition3f32(vf[0], vf[1], vf[2]);
                if (flags & 0x4000) {
                    GXColor3u8(0xFF, 0, 0);
                } else if (flags & 0x200) {
                    GXColor3u8(0, 0xFF, 0);
                } else if (flags & 0x2000) {
                    GXColor3u8(0, 0, 0xFF);
                } else if (colorData != NULL) {
                    f32* colors = (f32*)(colorData + tri->colorIdx * 0xC);
                    GXColor3u8((u8)(colors[0] * 255.0f), (u8)(colors[1] * 255.0f), (u8)(colors[2] * 255.0f));
                }
            }
        }
    }

    // Scan B: type 2 -> geometry entries, type 0x0B -> u16 selector list,
    // type 0x0C -> 0x80-byte cull records.
    u8* geomBase = NULL;
    u16* visList = NULL;
    u16 visCount = 0;
    u8* cullBase = NULL;
    for (int i = 0; i < entryCount; i++) {
        ScnResEntry* e = &entries[i];
        if (e->type == 2) {
            geomBase = base + e->offset;
        } else if (e->type == 0x0B) {
            visCount = e->field_0x2;
            visList = (u16*)(base + e->offset);
        } else if (e->type == 0x0C) {
            cullBase = base + e->offset;
        }
    }

    // Pass B: per selected cull record - visibility-bit test, expanding
    // (20 + |record vector|) camera-distance cull, per-record matrix concat,
    // then triangle draw with flag-word colors.
    for (int i = 0; i < visCount; i++) {
        u8* rec = cullBase + visList[i] * 0x80;
        u16 visHdr = *(u16*)(rec + 2);
        u32* visBits = Coli_GetWorkBase_5A70();
        if (visBits[(visHdr >> 3) & 0x1FFC] & (1 << (visHdr & 0x1F))) {
            continue;
        }

        f32 dx = CAMX - *(f32*)(rec + 0x10);
        f32 dy = CAMY - *(f32*)(rec + 0x20);
        f32 dz = CAMZ - *(f32*)(rec + 0x30);
        f32 dist2 = dx * dx + dy * dy + dz * dz;
        Vec magIn;
        magIn.x = *(f32*)(rec + 0x64);
        magIn.y = *(f32*)(rec + 0x68);
        magIn.z = *(f32*)(rec + 0x6C);
        f32 mag = PSVECMag(&magIn);
        f32 thresh = lbl_eu_80663AD4 + mag;
        thresh = thresh * thresh;
        if (dist2 > thresh) {
            continue;
        }

        Mtx recMtx;
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 4; c++) {
                recMtx[r][c] = *(f32*)(rec + 4 + (r * 4 + c) * 4);
            }
        }
        Mtx concatMtx;
        PSMTXConcat(mv, recMtx, concatMtx);
        GXLoadPosMtxImm(concatMtx, GX_PNMTX0);

        u16 geomIdx = *(u16*)rec;
        u8* geomEntry = geomBase + geomIdx * 0xC;
        u16 triCount = *(u16*)(geomEntry + 2);
        u8* geomTris = base + *(u32*)(geomEntry + 8);

        GXBegin(GX_TRIANGLES, GX_VTXFMT0, triCount * 3);
        for (int j = 0; j < triCount; j++) {
            SceneTriElem* tri = (SceneTriElem*)(geomTris + j * 0x14);
            for (int k = 0; k < 3; k++) {
                SceneVertex* v = &vertBase[(k == 0) ? tri->indexA : ((k == 1) ? tri->indexB : tri->indexC)];
                f32* vf = &v->x;
                GXPosition3f32(vf[0], vf[1], vf[2]);
                u32 flags = flagTable[tri->flags];
                if (flags & 0x4000) {
                    GXColor3u8(0xFF, 0, 0);
                } else if (flags & 0x200) {
                    GXColor3u8(0, 0xFF, 0);
                } else if (flags & 0x2000) {
                    GXColor3u8(0, 0, 0xFF);
                } else if (colorData != NULL) {
                    f32* colors = (f32*)(colorData + tri->colorIdx * 0xC);
                    GXColor3u8((u8)(colors[0] * 255.0f), (u8)(colors[1] * 255.0f), (u8)(colors[2] * 255.0f));
                }
            }
        }
    }

    // Pass C: type-0x13 entries - 0x3C-byte sub-entries paired with 0xE0-byte
    // transform records from res->field_0x60; same visibility-bit test and
    // (20 + mag) cull; colors always from the palette.
    for (int i = 0; i < entryCount; i++) {
        ScnResEntry* e = &entries[i];
        if (e->type != 0x13) continue;

        u16 subCount = e->field_0x2;
        u8* sub = base + e->offset;
        u8* rec = (u8*)res->field_0x60;

        for (int j = 0; j < subCount; j++) {
            u16 visHdr = *(u16*)(sub + 2);
            u32* visBits = Coli_GetWorkBase_5A70();
            if (visBits[(visHdr >> 3) & 0x1FFC] & (1 << (visHdr & 0x1F))) {
                sub += 0x3C;
                rec += 0xE0;
                continue;
            }

            f32 dx = CAMX - *(f32*)(rec + 0x14);
            f32 dy = CAMY - *(f32*)(rec + 0x24);
            f32 dz = CAMZ - *(f32*)(rec + 0x34);
            f32 dist2 = dx * dx + dy * dy + dz * dz;
            Vec magIn;
            magIn.x = *(f32*)(rec + 0xC8);
            magIn.y = *(f32*)(rec + 0xD0);
            magIn.z = *(f32*)(rec + 0xDC);
            f32 mag = PSVECMag(&magIn);
            f32 thresh = lbl_eu_80663AD4 + mag;
            thresh = thresh * thresh;
            if (dist2 > thresh) {
                sub += 0x3C;
                rec += 0xE0;
                continue;
            }

            Mtx recMtx;
            for (int r = 0; r < 3; r++) {
                for (int c = 0; c < 4; c++) {
                    recMtx[r][c] = *(f32*)(rec + 8 + (r * 4 + c) * 4);
                }
            }
            Mtx concatMtx;
            PSMTXConcat(mv, recMtx, concatMtx);
            GXLoadPosMtxImm(concatMtx, GX_PNMTX0);

            u16 geomIdx = *(u16*)sub;
            u8* geomEntry = geomBase + geomIdx * 0xC;
            u16 triCount = *(u16*)(geomEntry + 2);
            u8* geomTris = base + *(u32*)(geomEntry + 8);

            GXBegin(GX_TRIANGLES, GX_VTXFMT0, triCount * 3);
            for (int j = 0; j < triCount; j++) {
                SceneTriElem* tri = (SceneTriElem*)(geomTris + j * 0x14);
                for (int k = 0; k < 3; k++) {
                    SceneVertex* v = &vertBase[(k == 0) ? tri->indexA : ((k == 1) ? tri->indexB : tri->indexC)];
                    GXPosition3f32(v->x, v->y, v->z);
                    if (colorData != NULL) {
                        f32* colors = (f32*)(colorData + tri->colorIdx * 0xC);
                        GXColor3u8((u8)(colors[0] * 255.0f), (u8)(colors[1] * 255.0f), (u8)(colors[2] * 255.0f));
                    }
                }
            }
            sub += 0x3C;
            rec += 0xE0;
        }
    }
}

#pragma use_lmw_stmw on

// --- hard-symbol stubs (scaffold_hard_symbols) ---
void sinit_804BD8A0() {
    lbl_eu_80665968[0] = 0;
    sColiMoverState.initColiMover();
    u32* const obj = lbl_eu_80665968;
    void* (*const dtor)(ScnRmObj*, s32) = &__dt__804BD8E8;
    u8* const reg = lbl_eu_8065F418;
    __register_global_object(obj, dtor, reg);
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.bss] 0x8065F32C-0x8065F418 (0xEC, align 4): the scene-resource data
// block and its two tail objects (retail spans 0xC4 / 0xC / 0x1C). The 0xC4
// block is the collision mover state (monolib/coli/CColiMoverState.hpp).
// NOTE: retail .bss section align is 4 but MWCC emits 8 here even with
// explicit align(4) on all three objects (probed 2026-10-03: still 2**3),
// so the align half of this section is currently unreachable from source;
// cf. kyoshin/cf/CfCam.o, whose retail .bss is likewise align 4.
CColiMoverState sColiMoverState;
ColiQueryVec lbl_eu_8065F3F0;
ColiQueryBounds sColiQueryBounds;

// [.sbss] 0x80665968-0x8066597C (0x14, align 8).
__declspec(align(8)) u32 lbl_eu_80665968[2];
extern "C" { u32 lbl_eu_80665970; u32 lbl_eu_80665974; u32 lbl_eu_80665978; }

// (.data 0x8056F940 onward: the falloff curve is code_804BF59C.cpp's, the
//  CLight vtable CLight.cpp's, the reslist<IScnEnvCtl*> tables CScnEnvLgtCtrl.cpp's.)
// data: retail sections verified via run.py data diff (no bypass)
