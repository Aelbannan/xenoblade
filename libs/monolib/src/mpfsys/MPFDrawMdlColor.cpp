// Drawing of the small models of a map, such as grass: once for every corner in a list. The paired versions
// draw the first half of the list, faded.

#include "monolib/mpfsys/MPFDrawMdlNoColor.hpp"
#include "monolib/mpfsys/MPFDrawMdlColor.hpp"
#include "monolib/mpfsys/MpfDrawState.hpp"

#include <revolution/GX.h>

// Model to draw. Offsets are relative to sMpfDrawDataBase.
struct MPFDrawMdlData {
    u32 polyListOff; // +0x00: polygon list
    u32 matListOff;  // +0x04: material table
    u16 polyCount;   // +0x08: polygons drawn per group
    u8 gap0A[4];     // +0x0A
    u8 mtxSelect;    // +0x0E: position-matrix select for the group setup
    u8 gap0F;        // +0x0F
    u32 flags;       // +0x10: bit1 selects the tev stage, bit0 the alpha mode
    f32 scale;       // +0x14: group setup scale
};

// Material table entry (0x10 bytes) at arena + matListOff.
struct MPFDrawMdlMat {
    u16 texIdx;    // +0x00: texture coordinate / matrix index
    u8 texMapId;   // +0x02: texture map id
    u8 texFlags;   // +0x03: bit3 selects the texture wrap mode
    f32 lodBias;   // +0x04
    u8 gap08[8];   // +0x08
};

// Polygon descriptor used by the no-color draws (0x10 bytes).
struct MPFDrawMdlPolyNoColor {
    u32 posOff; // +0x00: position array
    u32 texOff; // +0x04: texcoord array
    u32 dlOff;  // +0x08: display list
    u16 matIdx; // +0x0C
    u16 dlSize; // +0x0E: display list size in bytes
};

// Polygon descriptor used by the vertex-color draws (0x14 bytes).
struct MPFDrawMdlPolyColor {
    u32 posOff; // +0x00
    u32 texOff; // +0x04
    u32 clrOff; // +0x08: color array
    u32 dlOff;  // +0x0C
    u16 matIdx; // +0x10
    u16 dlSize; // +0x12
};

// Corners to draw at; `count` is one more than their number.
struct MPFDrawMdlGroupList {
    u32 count;     // +0x00
    int slots[1];  // +0x04
};

// Corner with the alpha to draw with.
struct MPFDrawMdlGroupPair {
    int slot;   // +0x00
    f32 alpha;  // +0x04
};

struct MPFDrawMdlGroupPairList {
    u32 count;                     // +0x00
    MPFDrawMdlGroupPair pairs[1];  // +0x04
};


namespace mpfsys {

MPFDrawMdlColor* MPFDrawMdlColor::getInstance(){
    static MPFDrawMdlColor instance;
    return &instance;
}

} // namespace mpfsys

void mpfsys::MPFDrawMdlNoColor::draw(void* dataRaw, void* listRaw) {
    MPFDrawMdlData* data = static_cast<MPFDrawMdlData*>(dataRaw);
    const MPFDrawMdlGroupList* list = static_cast<const MPFDrawMdlGroupList*>(listRaw);
    const int* slot;
    const MPFDrawMdlPolyNoColor* poly;
    const MPFDrawMdlPolyNoColor* polys;
    const MPFDrawMdlMat* mats;
    s32 tevStage;
    u32 i;
    s32 j;

    polys = sMpfDrawDataBase->getData<const MPFDrawMdlPolyNoColor>(data->polyListOff);
    mats = sMpfDrawDataBase->getData<const MPFDrawMdlMat>(data->matListOff);
    sLastBillDrawData = data;
    GXSetCurrentMtx(GX_PNMTX1);

    if (data->flags & 2) {
        mpfsys::MpfDrawState::setupGfxMode3();
        tevStage = 3;
    } else {
        mpfsys::MpfDrawState::setupGfxMode1();
        tevStage = 0;
    }

    if (data->flags & 1) {
        mpfsys::MpfDrawState::enableAlphaBlend();
    } else {
        mpfsys::MpfDrawState::disableAlphaBlend();
    }

    mpfsys::MpfDrawState::disableZMode();

    slot = list->slots;
    for (i = 1; i < list->count; slot++, i++) {
        mpfsys::MpfDrawState::loadLayerMatrix(*slot, tevStage, data->scale, data->mtxSelect);
        mpfsys::MpfDrawState::applyMatColor(*slot);

        poly = polys;
        for (j = 0; j < data->polyCount; poly++, j++) {
            mpfsys::MpfDrawState::setFogIndex(mats[poly->matIdx].texMapId);
            if (mats[poly->matIdx].texFlags & 8) {
                mpfsys::MpfDrawState::applyAmbient();
            } else {
                mpfsys::MpfDrawState::resetAmbient();
            }
            mpfsys::MpfDrawState::bindTexture(mats[poly->matIdx].texIdx, mats[poly->matIdx].lodBias);
            GXSetArray(GX_VA_POS, sMpfDrawDataBase->getData<u8>(poly->posOff), 12);
            GXSetArray(GX_VA_TEX0, sMpfDrawDataBase->getData<u8>(poly->texOff), 8);
            GXCallDisplayList(sMpfDrawDataBase->getData<u8>(poly->dlOff), poly->dlSize);
        }
    }

    GXSetCurrentMtx(GX_PNMTX0);
}

void mpfsys::MPFDrawMdlNoColor::drawPaired(void* dataRaw, void* listRaw) {
    MPFDrawMdlData* data = static_cast<MPFDrawMdlData*>(dataRaw);
    const MPFDrawMdlGroupPairList* list = static_cast<const MPFDrawMdlGroupPairList*>(listRaw);
    const MPFDrawMdlPolyNoColor* poly;
    const MPFDrawMdlPolyNoColor* polys;
    const MPFDrawMdlMat* mats;
    s32 tevStage;
    s32 pairCount;
    const MPFDrawMdlGroupPair* pair;
    s32 i;
    s32 j;

    polys = sMpfDrawDataBase->getData<const MPFDrawMdlPolyNoColor>(data->polyListOff);
    mats = sMpfDrawDataBase->getData<const MPFDrawMdlMat>(data->matListOff);
    GXSetCurrentMtx(GX_PNMTX1);
    sLastBillDrawData = data;

    if (data->flags & 2) {
        mpfsys::MpfDrawState::setupGfxMode3();
        tevStage = 3;
    } else {
        mpfsys::MpfDrawState::setupGfxMode1();
        tevStage = 0;
    }

    mpfsys::MpfDrawState::enableZMode();
    mpfsys::MpfDrawState::enableAlphaBlend();

    pair = list->pairs;
    pairCount = list->count / 2;
    for (i = 0; i < pairCount; i++, pair++) {
        mpfsys::MpfDrawState::setKeyAlpha(pair->alpha);
        mpfsys::MpfDrawState::loadLayerMatrix(pair->slot, tevStage, data->scale, data->mtxSelect);
        mpfsys::MpfDrawState::applyMatColor(pair->slot);

        poly = polys;
        for (j = 0; j < data->polyCount; poly++, j++) {
            mpfsys::MpfDrawState::setFogIndex(mats[poly->matIdx].texMapId);
            if (mats[poly->matIdx].texFlags & 8) {
                mpfsys::MpfDrawState::applyAmbient();
            } else {
                mpfsys::MpfDrawState::resetAmbient();
            }
            mpfsys::MpfDrawState::bindTexture(mats[poly->matIdx].texIdx, mats[poly->matIdx].lodBias);
            GXSetArray(GX_VA_POS, sMpfDrawDataBase->getData<u8>(poly->posOff), 12);
            GXSetArray(GX_VA_TEX0, sMpfDrawDataBase->getData<u8>(poly->texOff), 8);
            GXCallDisplayList(sMpfDrawDataBase->getData<u8>(poly->dlOff), poly->dlSize);
        }
    }

    mpfsys::MpfDrawState::loadTevKColor();
    GXSetCurrentMtx(GX_PNMTX0);
}

void mpfsys::MPFDrawMdlColor::draw(void* dataRaw, void* listRaw) {
    MPFDrawMdlData* data = static_cast<MPFDrawMdlData*>(dataRaw);
    const MPFDrawMdlGroupList* list = static_cast<const MPFDrawMdlGroupList*>(listRaw);
    const int* slot;
    const MPFDrawMdlPolyColor* poly;
    const MPFDrawMdlPolyColor* polys;
    const MPFDrawMdlMat* mats;
    s32 tevStage;
    u32 i;
    s32 j;

    polys = sMpfDrawDataBase->getData<const MPFDrawMdlPolyColor>(data->polyListOff);
    mats = sMpfDrawDataBase->getData<const MPFDrawMdlMat>(data->matListOff);
    sLastBillDrawData = data;
    GXSetCurrentMtx(GX_PNMTX1);

    if (data->flags & 2) {
        mpfsys::MpfDrawState::setupGfxMode4();
        tevStage = 3;
    } else {
        mpfsys::MpfDrawState::setupGfxMode2();
        tevStage = 0;
    }

    mpfsys::MpfDrawState::disableZMode();

    if (data->flags & 1) {
        mpfsys::MpfDrawState::enableAlphaBlend();
    } else {
        mpfsys::MpfDrawState::disableAlphaBlend();
    }

    slot = list->slots;
    for (i = 1; i < list->count; slot++, i++) {
        mpfsys::MpfDrawState::loadLayerMatrix(*slot, tevStage, data->scale, data->mtxSelect);
        mpfsys::MpfDrawState::applyTevColor(*slot);

        poly = polys;
        for (j = 0; j < data->polyCount; poly++, j++) {
            mpfsys::MpfDrawState::setFogIndex(mats[poly->matIdx].texMapId);
            if (mats[poly->matIdx].texFlags & 8) {
                mpfsys::MpfDrawState::applyAmbient();
            } else {
                mpfsys::MpfDrawState::resetAmbient();
            }
            mpfsys::MpfDrawState::bindTexture(mats[poly->matIdx].texIdx, mats[poly->matIdx].lodBias);
            GXSetArray(GX_VA_POS, sMpfDrawDataBase->getData<u8>(poly->posOff), 12);
            GXSetArray(GX_VA_CLR0, sMpfDrawDataBase->getData<u8>(poly->clrOff), 3);
            GXSetArray(GX_VA_TEX0, sMpfDrawDataBase->getData<u8>(poly->texOff), 8);
            GXCallDisplayList(sMpfDrawDataBase->getData<u8>(poly->dlOff), poly->dlSize);
        }
    }

    GXSetCurrentMtx(GX_PNMTX0);
}

void mpfsys::MPFDrawMdlColor::drawPaired(void* dataRaw, void* listRaw) {
    MPFDrawMdlData* data = static_cast<MPFDrawMdlData*>(dataRaw);
    const MPFDrawMdlGroupPairList* list = static_cast<const MPFDrawMdlGroupPairList*>(listRaw);
    const MPFDrawMdlPolyColor* poly;
    const MPFDrawMdlPolyColor* polys;
    const MPFDrawMdlMat* mats;
    s32 tevStage;
    s32 pairCount;
    const MPFDrawMdlGroupPair* pair;
    s32 i;
    s32 j;

    polys = sMpfDrawDataBase->getData<const MPFDrawMdlPolyColor>(data->polyListOff);
    mats = sMpfDrawDataBase->getData<const MPFDrawMdlMat>(data->matListOff);
    sLastBillDrawData = data;
    GXSetCurrentMtx(GX_PNMTX1);

    if (data->flags & 2) {
        mpfsys::MpfDrawState::setupGfxMode4();
        tevStage = 3;
    } else {
        mpfsys::MpfDrawState::setupGfxMode2();
        tevStage = 0;
    }

    mpfsys::MpfDrawState::enableZMode();
    mpfsys::MpfDrawState::enableAlphaBlend();

    pair = list->pairs;
    pairCount = list->count / 2;
    for (i = 0; i < pairCount; i++, pair++) {
        mpfsys::MpfDrawState::setKeyAlpha(pair->alpha);
        mpfsys::MpfDrawState::loadLayerMatrix(pair->slot, tevStage, data->scale, data->mtxSelect);
        mpfsys::MpfDrawState::applyTevColor(pair->slot);

        poly = polys;
        for (j = 0; j < data->polyCount; poly++, j++) {
            mpfsys::MpfDrawState::setFogIndex(mats[poly->matIdx].texMapId);
            if (mats[poly->matIdx].texFlags & 8) {
                mpfsys::MpfDrawState::applyAmbient();
            } else {
                mpfsys::MpfDrawState::resetAmbient();
            }
            mpfsys::MpfDrawState::bindTexture(mats[poly->matIdx].texIdx, mats[poly->matIdx].lodBias);
            GXSetArray(GX_VA_POS, sMpfDrawDataBase->getData<u8>(poly->posOff), 12);
            GXSetArray(GX_VA_CLR0, sMpfDrawDataBase->getData<u8>(poly->clrOff), 3);
            GXSetArray(GX_VA_TEX0, sMpfDrawDataBase->getData<u8>(poly->texOff), 8);
            GXCallDisplayList(sMpfDrawDataBase->getData<u8>(poly->dlOff), poly->dlSize);
        }
    }

    mpfsys::MpfDrawState::loadTevKColor();
    GXSetCurrentMtx(GX_PNMTX0);
}
