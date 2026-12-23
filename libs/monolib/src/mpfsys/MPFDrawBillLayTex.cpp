#include "monolib/mpfsys/MPFDrawBillboard.hpp"
#include "monolib/mpfsys/MPFDrawCross.hpp"
#include "monolib/mpfsys/MPFDrawBillLayTex.hpp"
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>

struct MPFDrawBillData {
    f32 halfWidth;             // 0x00
    f32 halfHeight;            // 0x04
    u8 gap08[4];               // 0x08
    s16 texIndex;              // 0x0C
    u8 texMap;                 // 0x0E
    u8 layerIndex;             // 0x0F
    u8 colors[4];              // 0x10
    u32 flags;                 // 0x14
    f32 texScale;              // 0x18
    f32 layerDepth;            // 0x1C
};

struct MPFDrawBillLayer {
    u8 gap00[0x54];
    Mtx matrix;
    u8 gap84[0x30];
};

struct MPFDrawBillIndexList {
    u32 entries[1];            // 0x00: number of entries (itself included), then the billboard indices
};

struct MPFDrawBillPair {
    u32 index;
    f32 parameter;
};

struct MPFDrawBillPairList {
    u32 count;
    MPFDrawBillPair pairs[1];
};

extern "C" {
    extern MPFDrawBillData* sLastBillDrawData;

    extern const u32 sBillBlendOrderAsc[4];
    extern const u32 sBillBlendOrderDesc[4];

    ml::CVec3* Coli_GetBitTable_5A68(void);
}

namespace mpfsys {

MPFDrawBillLayTex* MPFDrawBillLayTex::getInstance() {
    static MPFDrawBillLayTex instance;
    return &instance;
}

} // namespace mpfsys

// name-guess: depth step between two billboard slots, as a fraction of the layer depth.
static inline f32 getBillboardInvCount() {
    return MpfBillboardInvCount;
}

// Computes the 4 corner positions of a billboard (plus layered copies) by
// transforming local-space offsets through the view matrix (and per-layer
// matrices for depth-layered billboards).
void calcBillCorners(MPFDrawBillData* billboard, ml::CVec3* positions) {
    f32 height = billboard->halfHeight;
    if (billboard->flags & 4) {
        height = -height;
    }

    if (billboard->flags & 2) {
        ml::CVec3 layerRight;
        ml::CVec3 layerLeft;
        ml::CVec3 right;
        ml::CVec3 left;
        left.set(-billboard->halfWidth, 0.0f, 0.0f);
        right.set(billboard->halfWidth, 0.0f, 0.0f);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, left, positions[0]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, right, positions[1]);

        if (billboard->layerDepth) {
            MPFDrawBillLayer* layers = (MPFDrawBillLayer*)sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            f32 v = 1.0f;
            f32 step = billboard->layerDepth * getBillboardInvCount();
            v = v - 0.5f * billboard->layerDepth + 0.5f * step;
            for (s32 i = 0; i < MpfBillboardCount; i++) {
                layerLeft.set(-billboard->halfWidth, height * v, 0.0f);
                layerRight.set(billboard->halfWidth, height * v, 0.0f);
                PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerLeft, layerLeft);
                PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerRight, layerRight);
                PSMTXMultVec(layers[i].matrix, layerLeft, positions[2 + i * 2]);
                PSMTXMultVec(layers[i].matrix, layerRight, positions[3 + i * 2]);
                v += step;
            }
        } else {
            layerLeft.set(-billboard->halfWidth, height, 0.0f);
            layerRight.set(billboard->halfWidth, height, 0.0f);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerLeft, layerLeft);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerRight, layerRight);
            MPFDrawBillLayer* layers = (MPFDrawBillLayer*)sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            for (s32 i = 0; i < MpfBillboardCount; i++) {
                PSMTXMultVec(layers[i].matrix, layerLeft, positions[2 + i * 2]);
                PSMTXMultVec(layers[i].matrix, layerRight, positions[3 + i * 2]);
            }
        }
    } else if (billboard->layerDepth) {
        ml::CVec3 layerRight;
        ml::CVec3 layerLeft;
        ml::CVec3 right;
        ml::CVec3 left;
        left.set(-billboard->halfWidth, 0.0f, 0.0f);
        right.set(billboard->halfWidth, 0.0f, 0.0f);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, left, positions[0]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, right, positions[1]);
        sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
        f32 v = 1.0f;
        f32 step = billboard->layerDepth * getBillboardInvCount();
        v = v - 0.5f * billboard->layerDepth + 0.5f * step;
        for (s32 i = 0; i < MpfBillboardCount; i++) {
            layerLeft.set(-billboard->halfWidth, height * v, 0.0f);
            layerRight.set(billboard->halfWidth, height * v, 0.0f);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerLeft, positions[2 + i * 2]);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerRight, positions[3 + i * 2]);
            v += step;
        }
    } else {
        positions[0].x = -billboard->halfWidth;
        positions[0].y = 0.0f;
        positions[0].z = 0.0f;
        positions[1].x = billboard->halfWidth;
        positions[1].y = 0.0f;
        positions[1].z = 0.0f;
        positions[2].x = -billboard->halfWidth;
        positions[2].y = height;
        positions[2].z = 0.0f;
        positions[3].x = billboard->halfWidth;
        positions[3].y = height;
        positions[3].z = 0.0f;
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, positions[0], positions[0]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, positions[1], positions[1]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, positions[2], positions[2]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, positions[3], positions[3]);
    }
}

// Picks the corner colour order for a billboard: odd items use the reversed one.
static inline const u32* getBlendOrder(u32 value) {
    const u32* order = sBillBlendOrderAsc;
    if (value & 1) {
        order = sBillBlendOrderDesc;
    }
    return order;
}

void drawBillIndexed(MPFDrawBillData* billboard, ml::CVec3* positions, MPFDrawBillIndexList* list) {
    s32 mask = -1;
    s32 i;
    const u32* entry;
    if (!(billboard->flags & 2)) {
        bool flat = !billboard->layerDepth;
        if (flat) {
            mask = 0;
        }
    }

    GXBegin(GX_QUADS, GX_VTXFMT0, (list->entries[0] - 1) * 4);
    s32 count = list->entries[0];
    entry = &list->entries[1];
    for (i = 1; i < count; i++, entry++) {
        u32 value = *entry;
        const u16* texCoord = &sBillboardTexCoordTable[value];
        const ml::CVec3* corner = &sBillboardCornerTable[value];
        u32 first = ((value & MpfBillboardIndexMask) << 1 & mask) + 2;
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, *corner, positions[0]);
        nw4r::math::VEC3Add(&vertex1, *corner, positions[1]);
        nw4r::math::VEC3Add(&vertex2, *corner, positions[first]);
        nw4r::math::VEC3Add(&vertex3, *corner, positions[first + 1]);

        const u32* order = getBlendOrder(value);
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[0]]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[1]]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[2]]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[3]]);
    }
}

void drawBillPaired(MPFDrawBillData* billboard, ml::CVec3* positions, MPFDrawBillPairList* list) {
    s32 mask = -1;
    if (!(billboard->flags & 2)) {
        bool flat = !billboard->layerDepth;
        if (flat) {
            mask = 0;
        }
    }

    s32 count = (s32)(list->count >> 1);
    MPFDrawBillPair* pair = list->pairs;
    for (s32 i = 0; i < count; i++, pair++) {
        mpfsys::UnkClass_80471EC8::setKeyAlpha(pair->parameter);

        u32 value = pair->index;
        const u16* texCoord = &sBillboardTexCoordTable[value];
        const ml::CVec3* corner = &sBillboardCornerTable[value];
        u32 first = ((value & MpfBillboardIndexMask) << 1 & mask) + 2;
        const u32* order = getBlendOrder(value);
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, *corner, positions[0]);
        nw4r::math::VEC3Add(&vertex1, *corner, positions[1]);
        nw4r::math::VEC3Add(&vertex2, *corner, positions[first]);
        nw4r::math::VEC3Add(&vertex3, *corner, positions[first + 1]);

        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[0]]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[1]]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[2]]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[order[3]]);
    }
}

void mpfsys::MPFDrawBillboard::draw(void* billboardRaw, void* listRaw) {
    ml::CVec3* positions = Coli_GetBitTable_5A68();
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    MPFDrawBillIndexList* list = static_cast<MPFDrawBillIndexList*>(listRaw);
    if (sLastBillDrawData != billboard) {
        mpfsys::UnkClass_80471EC8::setupGfxMode0();
        mpfsys::UnkClass_80471EC8::bindTexture(billboard->texIndex, billboard->texScale);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboard;
    }
    if (billboard->flags & 1) {
        mpfsys::UnkClass_80471EC8::enableAlphaBlend();
    } else {
        mpfsys::UnkClass_80471EC8::disableAlphaBlend();
    }
    mpfsys::UnkClass_80471EC8::disableZMode();
    mpfsys::UnkClass_80471EC8::setFogIndex(billboard->texMap);
    if (billboard->flags & 8) {
        mpfsys::UnkClass_80471EC8::applyAmbient();
    } else {
        mpfsys::UnkClass_80471EC8::resetAmbient();
    }
    drawBillIndexed(billboard, positions, list);
}

void mpfsys::MPFDrawBillboard::drawPaired(void* billboardRaw, void* listRaw) {
    ml::CVec3* positions = Coli_GetBitTable_5A68();
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    MPFDrawBillPairList* list = static_cast<MPFDrawBillPairList*>(listRaw);
    if (sLastBillDrawData != billboard) {
        mpfsys::UnkClass_80471EC8::setupGfxMode0();
        mpfsys::UnkClass_80471EC8::bindTexture(billboard->texIndex, billboard->texScale);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboard;
    }
    mpfsys::UnkClass_80471EC8::setFogIndex(billboard->texMap);
    if (billboard->flags & 8) {
        mpfsys::UnkClass_80471EC8::applyAmbient();
    } else {
        mpfsys::UnkClass_80471EC8::resetAmbient();
    }
    mpfsys::UnkClass_80471EC8::enableZMode();
    mpfsys::UnkClass_80471EC8::enableAlphaBlend();
    drawBillPaired(billboard, positions, list);
    mpfsys::UnkClass_80471EC8::loadTevKColor();
}

void setupBillDraw(mpfsys::MPFDrawCross*, MPFDrawBillData* billboard, ml::CVec3* positions) {
    mpfsys::UnkClass_80471EC8::bindTexture(billboard->texIndex, billboard->texScale);
    mpfsys::UnkClass_80471EC8::setupGfxMode0();

    if (billboard->flags & 2) {
        ml::CVec3 vertex3;
        ml::CVec3 vertex2;
        ml::CVec3 vertex1;
        ml::CVec3 vertex0;
        ml::CVec3* out = positions;
        if (billboard->layerDepth) {
            MPFDrawBillLayer* layers = (MPFDrawBillLayer*)sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            f32 v = 1.0f;
            f32 step = billboard->layerDepth * getBillboardInvCount();
            v = v - 0.5f * billboard->layerDepth + 0.5f * step;
            for (s32 i = 0; i < MpfBillboardCount; i++, out += 4) {
                vertex0.set(-billboard->halfWidth, billboard->halfHeight * v, 0.0f);
                vertex1.set(billboard->halfWidth, billboard->halfHeight * v, 0.0f);
                vertex2.set(0.0f, billboard->halfHeight * v, -billboard->halfWidth);
                vertex3.set(0.0f, billboard->halfHeight * v, billboard->halfWidth);
                PSMTXMultVec(layers[i].matrix, vertex0, out[0]);
                PSMTXMultVec(layers[i].matrix, vertex1, out[1]);
                PSMTXMultVec(layers[i].matrix, vertex2, out[2]);
                PSMTXMultVec(layers[i].matrix, vertex3, out[3]);
                v += step;
            }
        } else {
            vertex0.set(-billboard->halfWidth, billboard->halfHeight, 0.0f);
            vertex1.set(billboard->halfWidth, billboard->halfHeight, 0.0f);
            vertex2.set(0.0f, billboard->halfHeight, -billboard->halfWidth);
            vertex3.set(0.0f, billboard->halfHeight, billboard->halfWidth);
            MPFDrawBillLayer* layers = (MPFDrawBillLayer*)sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            for (s32 i = 0; i < MpfBillboardCount; i++) {
                PSMTXMultVec(layers[i].matrix, vertex0, out[0]);
                PSMTXMultVec(layers[i].matrix, vertex1, out[1]);
                PSMTXMultVec(layers[i].matrix, vertex2, out[2]);
                PSMTXMultVec(layers[i].matrix, vertex3, out[3]);
                out += 4;
            }
        }
        if (billboard->flags & 4) {
            for (s32 i = 0; i < MpfBillboardCount; i++) {
                positions[0].y = -positions[0].y;
                positions[1].y = -positions[1].y;
                positions[2].y = -positions[2].y;
                positions[3].y = -positions[3].y;
                positions += 4;
            }
        }
    } else if (billboard->layerDepth) {
        ml::CVec3* out = positions;
        sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
        f32 v = 1.0f;
        f32 step = billboard->layerDepth * getBillboardInvCount();
        v = v - 0.5f * billboard->layerDepth + 0.5f * step;
        for (s32 i = 0; i < MpfBillboardCount; i++) {
            out[0].set(-billboard->halfWidth, billboard->halfHeight * v, 0.0f);
            out[1].set(billboard->halfWidth, billboard->halfHeight * v, 0.0f);
            out[2].set(0.0f, billboard->halfHeight * v, -billboard->halfWidth);
            out[3].set(0.0f, billboard->halfHeight * v, billboard->halfWidth);
            v += step;
            out += 4;
        }
        if (billboard->flags & 4) {
            for (s32 i = 0; i < MpfBillboardCount; i++) {
                positions[0].y = -positions[0].y;
                positions[1].y = -positions[1].y;
                positions[2].y = -positions[2].y;
                positions[3].y = -positions[3].y;
                positions += 4;
            }
        }
    } else {
        positions[0].set(-billboard->halfWidth, billboard->halfHeight, 0.0f);
        positions[1].set(billboard->halfWidth, billboard->halfHeight, 0.0f);
        positions[2].set(0.0f, billboard->halfHeight, -billboard->halfWidth);
        positions[3].set(0.0f, billboard->halfHeight, billboard->halfWidth);
        if (billboard->flags & 4) {
            positions[0].y = -positions[0].y;
            positions[1].y = -positions[1].y;
            positions[2].y = -positions[2].y;
            positions[3].y = -positions[3].y;
        }
    }
}

void mpfsys::MPFDrawCross::draw(void* billboardRaw, void* listRaw) {
    ml::CVec3* positions = Coli_GetBitTable_5A68();
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    MPFDrawBillIndexList* list = static_cast<MPFDrawBillIndexList*>(listRaw);
    if (sLastBillDrawData != billboard) {
        setupBillDraw(this, billboard, positions);
        sLastBillDrawData = billboard;
    }

    s32 mask = -1;
    if (!(billboard->flags & 2)) {
        bool flat = !billboard->layerDepth;
        if (flat) {
            mask = 0;
        }
    }
    mpfsys::UnkClass_80471EC8::setFogIndex(billboard->texMap);
    if (billboard->flags & 8) {
        mpfsys::UnkClass_80471EC8::applyAmbient();
    } else {
        mpfsys::UnkClass_80471EC8::resetAmbient();
    }
    mpfsys::UnkClass_80471EC8::disableZMode();
    if (billboard->flags & 1) {
        mpfsys::UnkClass_80471EC8::enableAlphaBlend();
    } else {
        mpfsys::UnkClass_80471EC8::disableAlphaBlend();
    }

    GXBegin(GX_QUADS, GX_VTXFMT0, (list->entries[0] - 1) * 8);
    for (u32 i = 1; i < list->entries[0]; i++) {
        u32 value = list->entries[i];
        const u16* texCoord = &sBillboardTexCoordTable[value];
        const ml::CVec3* corner = &sBillboardCornerTable[value];
        u32 first = (value & MpfBillboardIndexMask) << 2 & mask;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, (const nw4r::math::VEC3*)corner, (const nw4r::math::VEC3*)&positions[first]);
        nw4r::math::VEC3Add(&vertex1, (const nw4r::math::VEC3*)corner, (const nw4r::math::VEC3*)&positions[first + 1]);
        nw4r::math::VEC3Add(&vertex2, (const nw4r::math::VEC3*)corner, (const nw4r::math::VEC3*)&positions[first + 2]);
        nw4r::math::VEC3Add(&vertex3, (const nw4r::math::VEC3*)corner, (const nw4r::math::VEC3*)&positions[first + 3]);

        GXPosition3f32(corner->x - billboard->halfWidth, corner->y, corner->z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[0]);
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[1]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[2]);
        GXPosition3f32(corner->x + billboard->halfWidth, corner->y, corner->z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[3]);
        GXPosition3f32(corner->x, corner->y, corner->z - billboard->halfWidth);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[0]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[1]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[2]);
        GXPosition3f32(corner->x, corner->y, corner->z + billboard->halfWidth);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[3]);
    }
}

void mpfsys::MPFDrawCross::drawPaired(void* billboardRaw, void* listRaw) {
    ml::CVec3* positions = Coli_GetBitTable_5A68();
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    MPFDrawBillPairList* list = static_cast<MPFDrawBillPairList*>(listRaw);
    if (sLastBillDrawData != billboard) {
        setupBillDraw(this, billboard, positions);
        sLastBillDrawData = billboard;
    }

    s32 mask = -1;
    if (!(billboard->flags & 2)) {
        bool flat = !billboard->layerDepth;
        if (flat) {
            mask = 0;
        }
    }
    mpfsys::UnkClass_80471EC8::setFogIndex(billboard->texMap);
    if (billboard->flags & 8) {
        mpfsys::UnkClass_80471EC8::applyAmbient();
    } else {
        mpfsys::UnkClass_80471EC8::resetAmbient();
    }
    mpfsys::UnkClass_80471EC8::enableZMode();
    mpfsys::UnkClass_80471EC8::enableAlphaBlend();

    s32 count = (s32)(list->count >> 1);
    MPFDrawBillPair* pair = list->pairs;
    for (s32 i = 0; i < count; i++, pair++) {
        mpfsys::UnkClass_80471EC8::setKeyAlpha(pair->parameter);
        u32 value = pair->index;
        const u16* texCoord = &sBillboardTexCoordTable[value];
        const ml::CVec3* corner = &sBillboardCornerTable[value];
        u32 first = (value & MpfBillboardIndexMask) << 2 & mask;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, *corner, positions[first]);
        nw4r::math::VEC3Add(&vertex1, *corner, positions[first + 1]);
        nw4r::math::VEC3Add(&vertex2, *corner, positions[first + 2]);
        nw4r::math::VEC3Add(&vertex3, *corner, positions[first + 3]);

        GXBegin(GX_QUADS, GX_VTXFMT0, 8);
        GXPosition3f32(corner->x - billboard->halfWidth, corner->y, corner->z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[0]);
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[1]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[2]);
        GXPosition3f32(corner->x + billboard->halfWidth, corner->y, corner->z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[3]);
        GXPosition3f32(corner->x, corner->y, corner->z - billboard->halfWidth);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[0]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[1]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[2]);
        GXPosition3f32(corner->x, corner->y, corner->z + billboard->halfWidth);
        GXTexCoord1u16(*texCoord);
        GXColor1x8(billboard->colors[3]);
    }
    mpfsys::UnkClass_80471EC8::loadTevKColor();
}

void mpfsys::MPFDrawBillLayTex::draw(void* billboardRaw, void* listRaw) {
    ml::CVec3* positions = Coli_GetBitTable_5A68();
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    MPFDrawBillIndexList* list = static_cast<MPFDrawBillIndexList*>(listRaw);
    if (sLastBillDrawData != billboard) {
        mpfsys::UnkClass_80471EC8::setupLayerDraw(billboard->texIndex, billboard->texScale);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboard;
    }
    if (billboard->flags & 1) {
        mpfsys::UnkClass_80471EC8::enableAlphaBlend();
    } else {
        mpfsys::UnkClass_80471EC8::disableAlphaBlend();
    }
    mpfsys::UnkClass_80471EC8::disableZMode();
    mpfsys::UnkClass_80471EC8::setFogIndex(billboard->texMap);
    if (billboard->flags & 8) {
        mpfsys::UnkClass_80471EC8::applyAmbient();
    } else {
        mpfsys::UnkClass_80471EC8::resetAmbient();
    }
    drawBillIndexed(billboard, positions, list);
    mpfsys::UnkClass_80471EC8::enableZMode();
    mpfsys::UnkClass_80471EC8::enableAlphaBlend();
    GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)1, (GXLogicOp)5);
    GXSetTevOrder((GXTevStageID)0, (GXTexCoordID)0, (GXTexMapID)1, (GXChannelID)4);
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xC, (GXTevColorArg)8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)1, (GXBool)1, (GXTevRegID)0);
    mpfsys::UnkClass_80471EC8::setFogIndex(0);
    drawBillIndexed(billboard, positions, list);
    mpfsys::UnkClass_80471EC8::disableAlphaBlend();
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevOrder((GXTevStageID)0, (GXTexCoordID)0, (GXTexMapID)0, (GXChannelID)4);
}

void mpfsys::MPFDrawBillLayTex::drawPaired(void* billboardRaw, void* listRaw) {
    ml::CVec3* positions = Coli_GetBitTable_5A68();
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    MPFDrawBillPairList* list = static_cast<MPFDrawBillPairList*>(listRaw);
    if (sLastBillDrawData != billboard) {
        mpfsys::UnkClass_80471EC8::setupLayerDraw(billboard->texIndex, billboard->texScale);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboard;
    }
    mpfsys::UnkClass_80471EC8::setFogIndex(billboard->texMap);
    if (billboard->flags & 8) {
        mpfsys::UnkClass_80471EC8::applyAmbient();
    } else {
        mpfsys::UnkClass_80471EC8::resetAmbient();
    }
    mpfsys::UnkClass_80471EC8::enableZMode();
    mpfsys::UnkClass_80471EC8::enableAlphaBlend();
    drawBillPaired(billboard, positions, list);
    GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)1, (GXLogicOp)5);
    GXSetTevOrder((GXTevStageID)0, (GXTexCoordID)0, (GXTexMapID)1, (GXChannelID)4);
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xC, (GXTevColorArg)8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)1, (GXBool)1, (GXTevRegID)0);
    mpfsys::UnkClass_80471EC8::setFogIndex(0);
    drawBillPaired(billboard, positions, list);
    GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)5, (GXLogicOp)0);
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)0xF, (GXTevColorArg)0xA, (GXTevColorArg)8, (GXTevColorArg)0xF);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)2, (GXBool)1, (GXTevRegID)0);
    GXSetTevOrder((GXTevStageID)0, (GXTexCoordID)0, (GXTexMapID)0, (GXChannelID)4);
    mpfsys::UnkClass_80471EC8::loadTevKColor();
}

// [.rodata] 0x80523E00-0x80523E20: blend-order tables.  The RTTI name strings
// that follow in retail are emitted by MWCC from the real dispatcher classes.
extern "C" __declspec(align(4)) const u32 sBillBlendOrderAsc[4] = { 0x00000000, 0x00000001, 0x00000002, 0x00000003 };
extern "C" __declspec(align(4)) const u32 sBillBlendOrderDesc[4] = { 0x00000003, 0x00000002, 0x00000001, 0x00000000 };

