#include "monolib/mpfsys/MPFDrawBillboard.hpp"
#include "monolib/mpfsys/MPFDrawCross.hpp"
#include "monolib/mpfsys/MPFDrawBillLayTex.hpp"
#include "monolib/mpfsys/MpfDrawState.hpp"
#include "monolib/coli/ColiQueryState.hpp"

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>

struct MPFDrawBillData {
    enum Flags {
        FLAG_TRANSLUCENT = 1 << 0,
        FLAG_SWAYS = 1 << 1, // with the chains of layerIndex
        FLAG_FLIP = 1 << 2,  // upside down
        FLAG_SECOND_AMBIENT = 1 << 3
    };

    f32 halfWidth;             // 0x00
    f32 height;                // 0x04
    u8 gap08[4];               // 0x08
    s16 texIndex;              // 0x0C
    u8 fogIndex;               // 0x0E see MpfDrawState::setFogIndex
    u8 layerIndex;             // 0x0F
    u8 texCoords[4];           // 0x10 texture coordinate index of each corner
    u32 flags;                 // 0x14
    f32 lodBias;               // 0x18
    f32 heightSpread;          // 0x1C how much the variants differ in height, as a fraction of it
};

struct MPFDrawBillIndexList {
    u32 entries[1];            // 0x00: number of entries (itself included), then the elements
};

struct MPFDrawBillPair {
    u32 index;
    f32 alpha;
};

struct MPFDrawBillPairList {
    u32 count;
    MPFDrawBillPair pairs[1];
};

// Texture coordinates of the corners; every second billboard is mirrored.
const u32 sBillCornerOrder[4] = {0, 1, 2, 3}; // name-guess
const u32 sBillCornerOrderFlipped[4] = {3, 2, 1, 0}; // name-guess

namespace mpfsys {

MPFDrawBillLayTex* MPFDrawBillLayTex::getInstance() {
    static MPFDrawBillLayTex instance;
    return &instance;
}

} // namespace mpfsys

// Fog and ambient light of a billboard.
static inline void setupBillLight(const MPFDrawBillData* billboard) { // name-guess
    mpfsys::MpfDrawState::setFogIndex(billboard->fogIndex);
    if (billboard->flags & MPFDrawBillData::FLAG_SECOND_AMBIENT) {
        mpfsys::MpfDrawState::applyAmbient();
    } else {
        mpfsys::MpfDrawState::resetAmbient();
    }
}

// The billboard is drawn a second time, with texture map 1 and added to the first.
static inline void setupSecondPass() { // name-guess
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    mpfsys::MpfDrawState::setFogIndex(0);
}

// Corner offsets of a billboard facing the camera: the two at the ground, then the two at the top. When it sways or
// its height varies there is a pair at the top for every variant.
void calcBillCorners(MPFDrawBillData* billboard, ml::CVec3* positions) {
    f32 height = billboard->height;
    if (billboard->flags & MPFDrawBillData::FLAG_FLIP) {
        height = -height;
    }

    if (billboard->flags & MPFDrawBillData::FLAG_SWAYS) {
        ml::CVec3 layerRight;
        ml::CVec3 layerLeft;
        ml::CVec3 right;
        ml::CVec3 left;
        left.set(-billboard->halfWidth, 0.0f, 0.0f);
        right.set(billboard->halfWidth, 0.0f, 0.0f);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, left, positions[0]);
        PSMTXMultVec(sMpfCameraRotMatrix.mtx, right, positions[1]);

        if (billboard->heightSpread) {
            MpfsysLayerRec* layers = sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            f32 v = 1.0f;
            f32 step = billboard->heightSpread * getVariantInvCount();
            v = v - 0.5f * billboard->heightSpread + 0.5f * step;
            for (int i = 0; i < getVariantCount(); i++) {
                layerLeft.set(-billboard->halfWidth, height * v, 0.0f);
                layerRight.set(billboard->halfWidth, height * v, 0.0f);
                PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerLeft, layerLeft);
                PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerRight, layerRight);
                PSMTXMultVec(layers[i].mTipMtx.mtx, layerLeft, positions[2 + i * 2]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, layerRight, positions[3 + i * 2]);
                v += step;
            }
        } else {
            layerLeft.set(-billboard->halfWidth, height, 0.0f);
            layerRight.set(billboard->halfWidth, height, 0.0f);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerLeft, layerLeft);
            PSMTXMultVec(sMpfCameraRotMatrix.mtx, layerRight, layerRight);
            MpfsysLayerRec* layers = sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            for (int i = 0; i < getVariantCount(); i++) {
                PSMTXMultVec(layers[i].mTipMtx.mtx, layerLeft, positions[2 + i * 2]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, layerRight, positions[3 + i * 2]);
            }
        }
    } else if (billboard->heightSpread) {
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
        f32 step = billboard->heightSpread * getVariantInvCount();
        v = v - 0.5f * billboard->heightSpread + 0.5f * step;
        for (int i = 0; i < getVariantCount(); i++) {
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

void drawBillIndexed(MPFDrawBillData* billboard, ml::CVec3* positions, MPFDrawBillIndexList* list) {
    s32 mask = -1;
    s32 i;
    const u32* entry;
    if (!(billboard->flags & MPFDrawBillData::FLAG_SWAYS)) {
        bool flat = !billboard->heightSpread;
        if (flat) {
            mask = 0;
        }
    }

    GXBegin(GX_QUADS, GX_VTXFMT0, (list->entries[0] - 1) * 4);
    s32 count = list->entries[0];
    entry = &list->entries[1];
    for (i = 1; i < count; i++, entry++) {
        u32 value = *entry;
        const u16* color = &sMpfElementColors[value];
        const ml::CVec3* elementPos = &sMpfElementPositions[value];
        u32 first = ((value & MpfVariantIndexMask) << 1 & mask) + 2;
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, *elementPos, positions[0]);
        nw4r::math::VEC3Add(&vertex1, *elementPos, positions[1]);
        nw4r::math::VEC3Add(&vertex2, *elementPos, (const nw4r::math::VEC3*)&positions[first]);
        nw4r::math::VEC3Add(&vertex3, *elementPos, (const nw4r::math::VEC3*)&positions[first + 1]);

        const u32* order = value & 1 ? sBillCornerOrderFlipped : sBillCornerOrder;
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[0]]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[1]]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[2]]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[3]]);
    }
}

void drawBillPaired(MPFDrawBillData* billboard, ml::CVec3* positions, MPFDrawBillPairList* list) {
    s32 mask = -1;
    if (!(billboard->flags & MPFDrawBillData::FLAG_SWAYS)) {
        bool flat = !billboard->heightSpread;
        if (flat) {
            mask = 0;
        }
    }

    s32 count = (s32)(list->count >> 1);
    MPFDrawBillPair* pair = list->pairs;
    for (s32 i = 0; i < count; i++, pair++) {
        mpfsys::MpfDrawState::setKeyAlpha(pair->alpha);

        u32 value = pair->index;
        const u16* color = &sMpfElementColors[value];
        const ml::CVec3* elementPos = &sMpfElementPositions[value];
        u32 first = ((value & MpfVariantIndexMask) << 1 & mask) + 2;
        const u32* order = value & 1 ? sBillCornerOrderFlipped : sBillCornerOrder;
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, *elementPos, positions[0]);
        nw4r::math::VEC3Add(&vertex1, *elementPos, positions[1]);
        nw4r::math::VEC3Add(&vertex2, *elementPos, (const nw4r::math::VEC3*)&positions[first]);
        nw4r::math::VEC3Add(&vertex3, *elementPos, (const nw4r::math::VEC3*)&positions[first + 1]);

        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[0]]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[1]]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[2]]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[order[3]]);
    }
}

void mpfsys::MPFDrawBillboard::draw(void* billboardRaw, void* listRaw) {
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    ml::CVec3* positions = (ml::CVec3*)Coli_GetWorkArea();
    MPFDrawBillIndexList* list = static_cast<MPFDrawBillIndexList*>(listRaw);
    if (sLastBillDrawData != billboardRaw) {
        mpfsys::MpfDrawState::setupGfxMode0();
        mpfsys::MpfDrawState::bindTexture(billboard->texIndex, billboard->lodBias);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboardRaw;
    }
    if (billboard->flags & MPFDrawBillData::FLAG_TRANSLUCENT) {
        mpfsys::MpfDrawState::enableAlphaBlend();
    } else {
        mpfsys::MpfDrawState::disableAlphaBlend();
    }
    mpfsys::MpfDrawState::enableZWrite();
    setupBillLight(billboard);
    drawBillIndexed(billboard, positions, list);
}

void mpfsys::MPFDrawBillboard::drawPaired(void* billboardRaw, void* listRaw) {
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    ml::CVec3* positions = (ml::CVec3*)Coli_GetWorkArea();
    MPFDrawBillPairList* list = static_cast<MPFDrawBillPairList*>(listRaw);
    if (sLastBillDrawData != billboardRaw) {
        mpfsys::MpfDrawState::setupGfxMode0();
        mpfsys::MpfDrawState::bindTexture(billboard->texIndex, billboard->lodBias);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboardRaw;
    }
    setupBillLight(billboard);
    mpfsys::MpfDrawState::disableZWrite();
    mpfsys::MpfDrawState::enableAlphaBlend();
    drawBillPaired(billboard, positions, list);
    mpfsys::MpfDrawState::resetKeyAlpha();
}

void mpfsys::MPFDrawCross::setupBillDraw(MPFDrawBillData* billboard, ml::CVec3* positions) {
    mpfsys::MpfDrawState::bindTexture(billboard->texIndex, billboard->lodBias);
    mpfsys::MpfDrawState::setupGfxMode0();

    if (billboard->flags & MPFDrawBillData::FLAG_SWAYS) {
        ml::CVec3 vertex3;
        ml::CVec3 vertex2;
        ml::CVec3 vertex1;
        ml::CVec3 vertex0;
        ml::CVec3* out = positions;
        if (billboard->heightSpread) {
            MpfsysLayerRec* layers = sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            f32 v = 1.0f;
            f32 step = billboard->heightSpread * getVariantInvCount();
            v = v - 0.5f * billboard->heightSpread + 0.5f * step;
            for (int i = 0; i < getVariantCount(); i++, out += 4) {
                vertex0.set(-billboard->halfWidth, billboard->height * v, 0.0f);
                vertex1.set(billboard->halfWidth, billboard->height * v, 0.0f);
                vertex2.set(0.0f, billboard->height * v, -billboard->halfWidth);
                vertex3.set(0.0f, billboard->height * v, billboard->halfWidth);
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex0, out[0]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex1, out[1]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex2, out[2]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex3, out[3]);
                v += step;
            }
        } else {
            vertex0.set(-billboard->halfWidth, billboard->height, 0.0f);
            vertex1.set(billboard->halfWidth, billboard->height, 0.0f);
            vertex2.set(0.0f, billboard->height, -billboard->halfWidth);
            vertex3.set(0.0f, billboard->height, billboard->halfWidth);
            MpfsysLayerRec* layers = sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
            for (int i = 0; i < getVariantCount(); i++) {
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex0, out[0]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex1, out[1]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex2, out[2]);
                PSMTXMultVec(layers[i].mTipMtx.mtx, vertex3, out[3]);
                out += 4;
            }
        }
        if (billboard->flags & MPFDrawBillData::FLAG_FLIP) {
            for (int i = 0; i < getVariantCount(); i++) {
                positions[0].y = -positions[0].y;
                positions[1].y = -positions[1].y;
                positions[2].y = -positions[2].y;
                positions[3].y = -positions[3].y;
                positions += 4;
            }
        }
    } else if (billboard->heightSpread) {
        ml::CVec3* out = positions;
        sMpfsysDrawState->getLayerRecord(billboard->layerIndex);
        f32 v = 1.0f;
        f32 step = billboard->heightSpread * getVariantInvCount();
        v = v - 0.5f * billboard->heightSpread + 0.5f * step;
        for (int i = 0; i < getVariantCount(); i++) {
            out[0].set(-billboard->halfWidth, billboard->height * v, 0.0f);
            out[1].set(billboard->halfWidth, billboard->height * v, 0.0f);
            out[2].set(0.0f, billboard->height * v, -billboard->halfWidth);
            out[3].set(0.0f, billboard->height * v, billboard->halfWidth);
            v += step;
            out += 4;
        }
        if (billboard->flags & MPFDrawBillData::FLAG_FLIP) {
            for (int i = 0; i < getVariantCount(); i++) {
                positions[0].y = -positions[0].y;
                positions[1].y = -positions[1].y;
                positions[2].y = -positions[2].y;
                positions[3].y = -positions[3].y;
                positions += 4;
            }
        }
    } else {
        positions[0].set(-billboard->halfWidth, billboard->height, 0.0f);
        positions[1].set(billboard->halfWidth, billboard->height, 0.0f);
        positions[2].set(0.0f, billboard->height, -billboard->halfWidth);
        positions[3].set(0.0f, billboard->height, billboard->halfWidth);
        if (billboard->flags & MPFDrawBillData::FLAG_FLIP) {
            positions[0].y = -positions[0].y;
            positions[1].y = -positions[1].y;
            positions[2].y = -positions[2].y;
            positions[3].y = -positions[3].y;
        }
    }
}

void mpfsys::MPFDrawCross::draw(void* billboardRaw, void* listRaw) {
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    ml::CVec3* positions = (ml::CVec3*)Coli_GetWorkArea();
    MPFDrawBillIndexList* list = static_cast<MPFDrawBillIndexList*>(listRaw);
    if (sLastBillDrawData != billboardRaw) {
        setupBillDraw(billboard, positions);
        sLastBillDrawData = billboardRaw;
    }

    s32 mask = -1;
    if (!(billboard->flags & MPFDrawBillData::FLAG_SWAYS)) {
        bool flat = !billboard->heightSpread;
        if (flat) {
            mask = 0;
        }
    }
    setupBillLight(billboard);
    mpfsys::MpfDrawState::enableZWrite();
    if (billboard->flags & MPFDrawBillData::FLAG_TRANSLUCENT) {
        mpfsys::MpfDrawState::enableAlphaBlend();
    } else {
        mpfsys::MpfDrawState::disableAlphaBlend();
    }

    GXBegin(GX_QUADS, GX_VTXFMT0, (list->entries[0] - 1) * 8);
    for (u32 i = 1; i < list->entries[0]; i++) {
        u32 value = list->entries[i];
        const u16* color = &sMpfElementColors[value];
        const ml::CVec3* elementPos = &sMpfElementPositions[value];
        u32 first = (value & MpfVariantIndexMask) << 2 & mask;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, (const nw4r::math::VEC3*)elementPos, (const nw4r::math::VEC3*)&positions[first]);
        nw4r::math::VEC3Add(&vertex1, (const nw4r::math::VEC3*)elementPos, (const nw4r::math::VEC3*)&positions[first + 1]);
        nw4r::math::VEC3Add(&vertex2, (const nw4r::math::VEC3*)elementPos, (const nw4r::math::VEC3*)&positions[first + 2]);
        nw4r::math::VEC3Add(&vertex3, (const nw4r::math::VEC3*)elementPos, (const nw4r::math::VEC3*)&positions[first + 3]);

        GXPosition3f32(elementPos->x - billboard->halfWidth, elementPos->y, elementPos->z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[0]);
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[1]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[2]);
        GXPosition3f32(elementPos->x + billboard->halfWidth, elementPos->y, elementPos->z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[3]);
        GXPosition3f32(elementPos->x, elementPos->y, elementPos->z - billboard->halfWidth);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[0]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[1]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[2]);
        GXPosition3f32(elementPos->x, elementPos->y, elementPos->z + billboard->halfWidth);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[3]);
    }
}

void mpfsys::MPFDrawCross::drawPaired(void* billboardRaw, void* listRaw) {
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    ml::CVec3* positions = (ml::CVec3*)Coli_GetWorkArea();
    MPFDrawBillPairList* list = static_cast<MPFDrawBillPairList*>(listRaw);
    if (sLastBillDrawData != billboardRaw) {
        setupBillDraw(billboard, positions);
        sLastBillDrawData = billboardRaw;
    }

    s32 mask = -1;
    if (!(billboard->flags & MPFDrawBillData::FLAG_SWAYS)) {
        bool flat = !billboard->heightSpread;
        if (flat) {
            mask = 0;
        }
    }
    setupBillLight(billboard);
    mpfsys::MpfDrawState::disableZWrite();
    mpfsys::MpfDrawState::enableAlphaBlend();

    s32 count = (s32)(list->count >> 1);
    MPFDrawBillPair* pair = list->pairs;
    for (s32 i = 0; i < count; i++, pair++) {
        mpfsys::MpfDrawState::setKeyAlpha(pair->alpha);
        u32 value = pair->index;
        const u16* color = &sMpfElementColors[value];
        const ml::CVec3* elementPos = &sMpfElementPositions[value];
        u32 first = (value & MpfVariantIndexMask) << 2 & mask;
        nw4r::math::VEC3 vertex3;
        nw4r::math::VEC3 vertex2;
        nw4r::math::VEC3 vertex1;
        nw4r::math::VEC3 vertex0;
        nw4r::math::VEC3Add(&vertex0, *elementPos, (const nw4r::math::VEC3*)&positions[first]);
        nw4r::math::VEC3Add(&vertex1, *elementPos, (const nw4r::math::VEC3*)&positions[first + 1]);
        nw4r::math::VEC3Add(&vertex2, *elementPos, (const nw4r::math::VEC3*)&positions[first + 2]);
        nw4r::math::VEC3Add(&vertex3, *elementPos, (const nw4r::math::VEC3*)&positions[first + 3]);

        GXBegin(GX_QUADS, GX_VTXFMT0, 8);
        GXPosition3f32(elementPos->x - billboard->halfWidth, elementPos->y, elementPos->z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[0]);
        GXPosition3f32(vertex0.x, vertex0.y, vertex0.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[1]);
        GXPosition3f32(vertex1.x, vertex1.y, vertex1.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[2]);
        GXPosition3f32(elementPos->x + billboard->halfWidth, elementPos->y, elementPos->z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[3]);
        GXPosition3f32(elementPos->x, elementPos->y, elementPos->z - billboard->halfWidth);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[0]);
        GXPosition3f32(vertex2.x, vertex2.y, vertex2.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[1]);
        GXPosition3f32(vertex3.x, vertex3.y, vertex3.z);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[2]);
        GXPosition3f32(elementPos->x, elementPos->y, elementPos->z + billboard->halfWidth);
        GXColor1u16(*color);
        GXTexCoord1x8(billboard->texCoords[3]);
    }
    mpfsys::MpfDrawState::resetKeyAlpha();
}

void mpfsys::MPFDrawBillLayTex::draw(void* billboardRaw, void* listRaw) {
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    ml::CVec3* positions = (ml::CVec3*)Coli_GetWorkArea();
    MPFDrawBillIndexList* list = static_cast<MPFDrawBillIndexList*>(listRaw);
    if (sLastBillDrawData != billboardRaw) {
        mpfsys::MpfDrawState::bindTextureList(billboard->texIndex, billboard->lodBias);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboardRaw;
    }
    if (billboard->flags & MPFDrawBillData::FLAG_TRANSLUCENT) {
        mpfsys::MpfDrawState::enableAlphaBlend();
    } else {
        mpfsys::MpfDrawState::disableAlphaBlend();
    }
    mpfsys::MpfDrawState::enableZWrite();
    setupBillLight(billboard);
    drawBillIndexed(billboard, positions, list);
    mpfsys::MpfDrawState::disableZWrite();
    mpfsys::MpfDrawState::enableAlphaBlend();
    setupSecondPass();
    drawBillIndexed(billboard, positions, list);
    mpfsys::MpfDrawState::disableAlphaBlend();
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
}

void mpfsys::MPFDrawBillLayTex::drawPaired(void* billboardRaw, void* listRaw) {
    MPFDrawBillData* billboard = static_cast<MPFDrawBillData*>(billboardRaw);
    ml::CVec3* positions = (ml::CVec3*)Coli_GetWorkArea();
    MPFDrawBillPairList* list = static_cast<MPFDrawBillPairList*>(listRaw);
    if (sLastBillDrawData != billboardRaw) {
        mpfsys::MpfDrawState::bindTextureList(billboard->texIndex, billboard->lodBias);
        calcBillCorners(billboard, positions);
        sLastBillDrawData = billboardRaw;
    }
    setupBillLight(billboard);
    mpfsys::MpfDrawState::disableZWrite();
    mpfsys::MpfDrawState::enableAlphaBlend();
    drawBillPaired(billboard, positions, list);
    setupSecondPass();
    drawBillPaired(billboard, positions, list);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_4, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    mpfsys::MpfDrawState::resetKeyAlpha();
}
