// Loads the collision data of the map and draws it for debugging.

#include <harness_catalog.h>
#include <monolib/scn/CScnColiHandle.hpp>
#include <monolib/coli/ColiQueryState.hpp>
#include <monolib/scn/ScnIdFile.hpp>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_arithmetic.h>

CScnColiHandle* getScnHandle() { return &sScnHandleObj; }

int CScnColiHandle::parseChunks(void* data) {
    this->field_0x00 = 0;
    sColiMoverState.initColiMover();

    ScnIdFile* file = (ScnIdFile*)data;
    if (file != nullptr) {
        // Optional "WPOI" wrapper: its header gives the offset of the inner
        // "IDDE" file.
        if (((ScnWpoiHeader*)file)->magic == 'WPOI') {
            file = (ScnIdFile*)((u8*)file + ((ScnWpoiHeader*)file)->idFileOffset);
        }

        if (file->magic == 'IDDE' && file->version == 0x3EA) {
            sColiMoverState.mFile = file;

            u16 entryCount = file->numEntries;
            ScnResEntry* entries = file->entries;
            for (int i = 0; i < entryCount; i++) {
                switch (entries[i].type) {
                case COLI_CHUNK_FACES: {
                    ColiFaceChunk* chunk = file->getData<ColiFaceChunk>(entries[i].offset);
                    sColiMoverState.mStaticFaces = chunk->faces;
                    sColiMoverState.mFaces = chunk->faces;
                    sColiMoverState.mFaceCount = entries[i].count;
                    sColiMoverState.mFaceChunk = chunk;
                    break;
                }
                case COLI_CHUNK_VERTS:
                    sColiMoverState.mVerts = file->getData<ml::CVec3>(entries[i].offset);
                    break;
                case COLI_CHUNK_EDGE_NORMALS:
                    sColiMoverState.mEdgeNormals = file->getData<s16[3][3]>(entries[i].offset);
                    break;
                case COLI_CHUNK_NORMALS:
                    sColiMoverState.mNormals = file->getData<s16[3]>(entries[i].offset);
                    break;
                case COLI_CHUNK_CATEGORIES:
                    sColiMoverState.mCategoryFlags = file->getData<u32>(entries[i].offset);
                    break;
                case COLI_CHUNK_PALETTE:
                    sColiMoverState.mPalette = file->getData<ml::CVec3>(entries[i].offset);
                    break;
                case COLI_CHUNK_MESHES:
                    sColiMoverState.mMeshes = file->getData<CColiMesh>(entries[i].offset);
                    break;
                case COLI_CHUNK_VOLUME_REFS:
                    sColiMoverState.mVolumeRefs = file->getData<CColiVolumeRef>(entries[i].offset);
                    sColiMoverState.mVolumeRefCount = entries[i].count;
                    break;
                case COLI_CHUNK_VOLUMES:
                    sColiMoverState.mVolumes = file->getData<CColiVolume>(entries[i].offset);
                    break;
                case COLI_CHUNK_UNUSED:
                    sColiMoverState.mUnusedChunk = file->getData<void>(entries[i].offset);
                    break;
                case COLI_CHUNK_TREE:
                    sColiMoverState.setTriTree(file, file->getData<ColiTreeChunk>(entries[i].offset));
                    break;
                case COLI_CHUNK_SIGHT:
                    sColiMoverState.setRayTables(file->getData<ColiRayChunk>(entries[i].offset));
                    break;
                case COLI_CHUNK_SCROLLS:
                    sColiMoverState.mScrolls = file->getData<f32>(entries[i].offset);
                    break;
                case COLI_CHUNK_MOVERS:
                    sColiMoverState.setMovers(file->getData<CColiMoverDef>(entries[i].offset), entries[i].count);
                    break;
                }
            }

            return 1;
        }
    }

    return 0;
}

bool CScnColiHandle::hasTriTree() { return sColiMoverState.hasTriTree(); }

void CScnColiHandle::reset() {
    this->field_0x00 = 0;
    sColiMoverState.initColiMover();
}

void CScnColiHandle::enableVolume(int id) { sColiMoverState.enableVolume(id); }

void CScnColiHandle::disableVolume(int id) { sColiMoverState.disableVolume(id); }

void CScnColiHandle::setMoverMatrix(int index, const CColiMtx* mtx) {
    sColiMoverState.setMoverMatrix(index, mtx);
}

CColiMtx* CScnColiHandle::getMoverMatrix(int index) { return sColiMoverState.getMoverMatrix(index); }

void CScnColiHandle::clearMoverMoved(int index) { sColiMoverState.clearMoverMoved(index); }

int CScnColiHandle::findMover(int id) {
    return sColiMoverState.findMover(id);
}

void CScnColiHandle::render(const ml::CMat34& viewMtx, const ml::CMat44& projMtx) {
    // Debug view of the collision data: every chunk-1 triangle near the camera,
    // then the chunk-0xB/0xC volumes and the chunk-0x13 movers that are not
    // clear, coloured by category flag or the chunk-0x10 palette.
    ml::CVec3* verts;
    ScnResEntry* entry;
    ScnIdFile* file = sColiMoverState.mFile;
    if (file == nullptr) {
        return;
    }

    int entryCount = file->numEntries;
    ScnResEntry* entries = file->entries;
    ml::CMat34 view = viewMtx;
    ml::CMat44 proj = projMtx;
    verts = sColiMoverState.mVerts;

    PSMTXInverse(view.m, view.m);
    GXSetProjection(proj.mtx, GX_PERSPECTIVE);
    GXLoadPosMtxImm(view.m, GX_PNMTX0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetZMode(GX_TRUE, GX_LESS, GX_TRUE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE, GX_AF_NONE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetAlphaCompare(GX_GEQUAL, 0xFF, GX_AOP_AND, GX_LEQUAL, 0xFF);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

    ml::CVec3 camPos(viewMtx.m[0][3], viewMtx.m[1][3], viewMtx.m[2][3]);
    ml::CVec3 center;
    ml::CVec3 delta;
    ml::CVec3 pos;

    // Vertex colours and category flags.
    ml::CVec3* palette;
    u32* flagTable;
    for (int i = 0; i < entryCount; i++) {
        if (entries[i].type == COLI_CHUNK_PALETTE) {
            palette = file->getData<ml::CVec3>(entries[i].offset);
        } else if (entries[i].type == COLI_CHUNK_CATEGORIES) {
            flagTable = file->getData<u32>(entries[i].offset);
        }
    }

    // Chunk 1: static triangles within (radius + 50) of the camera, plus every
    // triangle flagged 0x4000.
    for (int i = 0; i < entryCount; i++) {
        entry = &entries[i];
        if (entry->type != COLI_CHUNK_FACES) {
            continue;
        }

        CColiFace* tris = ((ColiFaceChunk*)((u8*)file + entry->offset))->faces;
        for (int j = 0; j < entry->count; j++) {
            nw4r::math::VEC3Add(center, (const nw4r::math::VEC3*)&verts[tris[j].vertIdx[1]],
                                (const nw4r::math::VEC3*)&verts[tris[j].vertIdx[0]]);
            nw4r::math::VEC3Add(center, center, (const nw4r::math::VEC3*)&verts[tris[j].vertIdx[2]]);
            nw4r::math::VEC3Scale(center, center, 0.33333334f);

            f32 radiusSq = nw4r::math::VEC3LenSq(nw4r::math::VEC3Sub(delta, center, (const nw4r::math::VEC3*)&verts[tris[j].vertIdx[0]]));
            f32 lenSq = nw4r::math::VEC3LenSq(nw4r::math::VEC3Sub(delta, center, (const nw4r::math::VEC3*)&verts[tris[j].vertIdx[1]]));
            if (radiusSq < lenSq) {
                radiusSq = lenSq;
            }
            lenSq = nw4r::math::VEC3LenSq(nw4r::math::VEC3Sub(delta, center, (const nw4r::math::VEC3*)&verts[tris[j].vertIdx[2]]));
            if (radiusSq < lenSq) {
                radiusSq = lenSq;
            }

            f32 radius = nw4r::math::FSqrt(radiusSq);
            f32 cullDist = sScnCullMarginA + radius;
            nw4r::math::VEC3Sub(center, camPos, center);
            if (center.dot(center) <= cullDist * cullDist || (flagTable[tris[j].category] & 0x4000) != 0) {
                GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
                for (int k = 0; k < 3; k++) {
                    GXPosition3f32(verts[tris[j].vertIdx[k]].x, verts[tris[j].vertIdx[k]].y, verts[tris[j].vertIdx[k]].z);
                    if (flagTable[tris[j].category] & 0x4000) {
                        GXColor3u8(0xFF, 0, 0);
                    } else if (flagTable[tris[j].category] & 0x200) {
                        GXColor3u8(0, 0xFF, 0);
                    } else if (flagTable[tris[j].category] & 0x2000) {
                        GXColor3u8(0, 0, 0xFF);
                    } else {
                        GXColor3u8(255.0f * palette[tris[j].colorIdx[k]].x, 255.0f * palette[tris[j].colorIdx[k]].y, 255.0f * palette[tris[j].colorIdx[k]].z);
                    }
                }
            }
        }
    }

    // Meshes, volume list and volumes.
    CColiMesh* meshes = nullptr;
    u16 refCount = 0;
    CColiVolumeRef* refs = nullptr;
    CColiVolume* volumes = nullptr;
    for (int i = 0; i < entryCount; i++) {
        u16 type = entries[i].type;
        if (type == COLI_CHUNK_MESHES) {
            meshes = file->getData<CColiMesh>(entries[i].offset);
        }
        if (type == COLI_CHUNK_VOLUME_REFS) {
            refCount = entries[i].count;
            refs = file->getData<CColiVolumeRef>(entries[i].offset);
        }
        if (type == COLI_CHUNK_VOLUMES) {
            volumes = file->getData<CColiVolume>(entries[i].offset);
        }
    }

    // Volumes: enabled ones within (20 + segment length) of the camera.
    for (int i = 0; i < refCount; i++) {
        if (refs[i].type != 0) {
            continue;
        }
        CColiVolume* vol = &volumes[refs[i].index];
        if (Coli_GetDisabledVolumes()[vol->idFlags >> 5] & (1 << (vol->idFlags & 0x1F))) {
            continue;
        }

        pos.x = vol->mtx[0][3];
        pos.y = vol->mtx[1][3];
        pos.z = vol->mtx[2][3];
        nw4r::math::VEC3Sub(pos, camPos, pos);
        ml::CVec3 seg = ml::CVec3(vol->aabbMax.x, vol->aabbMax.y, vol->aabbMax.z) - ml::CVec3(vol->aabbMin.x, vol->aabbMin.y, vol->aabbMin.z);
        f32 length = seg.length();
        f32 cullDist = sScnCullMarginB + length;
        if (pos.dot(pos) <= cullDist * cullDist) {
            Mtx world;
            PSMTXConcat(view.m, vol->mtx, world);
            GXLoadPosMtxImm(world, GX_PNMTX0);
            CColiMesh* mesh = &meshes[vol->meshIndex];
            CColiFace* tris = file->getData<CColiFace>(mesh->facesOffset);
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, mesh->faceCount * 3);
            for (int j = 0; j < mesh->faceCount; j++, tris++) {
                for (int k = 0; k < 3; k++) {
                    GXPosition3f32(verts[tris->vertIdx[k]].x, verts[tris->vertIdx[k]].y, verts[tris->vertIdx[k]].z);
                    if (flagTable[tris->category] & 0x4000) {
                        GXColor3u8(0xFF, 0, 0);
                    } else if (flagTable[tris->category] & 0x200) {
                        GXColor3u8(0, 0xFF, 0);
                    } else if (flagTable[tris->category] & 0x2000) {
                        GXColor3u8(0, 0, 0xFF);
                    } else {
                        GXColor3u8(255.0f * palette[tris->colorIdx[k]].x, 255.0f * palette[tris->colorIdx[k]].y, 255.0f * palette[tris->colorIdx[k]].z);
                    }
                }
            }
        }
    }

    // Movers: enabled ones within (20 + AABB diagonal) of the
    // camera, drawn at their current matrix in palette colours.
    for (int i = 0; i < entryCount; i++) {
        if (entries[i].type != COLI_CHUNK_MOVERS) {
            continue;
        }

        CColiMoverDef* def = file->getData<CColiMoverDef>(entries[i].offset);
        CColiMover* mover = sColiMoverState.mMovers;
        u16 moverCount = entries[i].count;
        for (int j = 0; j < moverCount; j++, def++, mover++) {
            u16 id = def->id;
            if (Coli_GetDisabledVolumes()[id >> 5] & (1 << (id & 0x1F))) {
                continue;
            }

            pos.x = mover->mtx.m[0][3];
            pos.y = mover->mtx.m[1][3];
            pos.z = mover->mtx.m[2][3];
            nw4r::math::VEC3Sub(pos, camPos, pos);
            f32 cullDist = sScnCullMarginB + ml::CVec3::difference(mover->aabbMax, mover->aabbMin).length();
            if (pos.dot(pos) <= cullDist * cullDist) {
                Mtx world;
                PSMTXConcat(view.m, mover->mtx.m, world);
                GXLoadPosMtxImm(world, GX_PNMTX0);
                CColiMesh* mesh = &meshes[def->meshIndex];
                CColiFace* tris = file->getData<CColiFace>(mesh->facesOffset);
                GXBegin(GX_TRIANGLES, GX_VTXFMT0, mesh->faceCount * 3);
                for (int k = 0; k < mesh->faceCount; k++, tris++) {
                    for (int n = 0; n < 3; n++) {
                        GXPosition3f32(verts[tris->vertIdx[n]].x, verts[tris->vertIdx[n]].y, verts[tris->vertIdx[n]].z);
                        GXColor3u8(255.0f * palette[tris->colorIdx[n]].x, 255.0f * palette[tris->colorIdx[n]].y, 255.0f * palette[tris->colorIdx[n]].z);
                    }
                }
            }
        }
        break;
    }
}

CScnColiHandle sScnHandleObj;
