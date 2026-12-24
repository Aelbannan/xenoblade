// The part of the map-layer draw that walks the layers. Its own file in retail: the
// .sdata2 pool restarts at 0x8066A860, after the padding behind code_8047BB54's 4.0f.
#include "monolib/mpfsys/code_8047C034.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/mpfsys/MPFDrawBillboard.hpp"
#include "monolib/mpfsys/MPFDrawBillLayTex.hpp"
#include "monolib/mpfsys/MPFDrawCross.hpp"
#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/mpfsys/MPFDrawMdlColor.hpp"
#include "monolib/mpfsys/MPFDrawMdlNoColor.hpp"
#include "monolib/mpfsys/code_8047CA88.hpp"
#include <nw4r/math.h>

// Camera position and unit view direction of the current draw (code_804774D0.cpp).
extern ml::CVec3 sMpfProbeRefVec3;
extern ml::CVec3 sColiProbeCoefVec;

// A marked element of a fading layer.
struct MpfCullMark {
    u32 element;
    f32 height;
};

// One third: a fading layer's elements fade over its last three units. (name-guess)
f32 sMpfCullHeightScale = 1.0f / 3.0f;

// name-guess: retail reads the factor through an inline function (operand order of the fade multiplication).
static inline const f32& getCullHeightScale() { return sMpfCullHeightScale; }

// name-guess: six singleton MPF draw objects indexed by each layer entry's
// field_0x2.
mpfsys::MPFDraw* sMpfDrawObjects[6] = {
    mpfsys::MPFDrawBillboard::getInstance(),
    mpfsys::MPFDrawCross::getInstance(),
    mpfsys::MPFDrawDisplayList::getInstance(),
    mpfsys::MPFDrawMdlNoColor::getInstance(),
    mpfsys::MPFDrawMdlColor::getInstance(),
    mpfsys::MPFDrawBillLayTex::getInstance(),
};
// name-guess
UnkDrawObj sMpfDrawScratch;

UnkDrawObj* UnkDrawObj::getInstance() { return &sMpfDrawScratch; }

// Map-draw culling/marking pass. For each 8-byte layer-view record, resolve
// the layer entry, cull its VEC3 elements against a cone test (paired-single
// nw4r math), then walk the entry's sub-elements and append the surviving
// (layer, element) pairs to the mark array. When a slot fills, the matching
// draw-object virtual (slot 0 for the near branch, slot 1 otherwise) flushes
// it.
void UnkDrawObj::mpfCullMarkLayers(const UnkLayerRun* view, u32 count) {
    f32 layerScale = sMpfsysDrawState->mLayerScale;
    f32 foldedScale = sMpfsysDrawState->mFoldedLayerScale;

    for (int i = 0; i < (s32)count; i++) {
        UnkDrawEntry* entry = &field_0x10[view->field_0x0];
        u8 group = entry->field_0x1C;
        if (sMpfDispListBitMaskTable[group >> 5] & (1u << (group & 0x1F))) continue;

        const ml::CVec3* pos = (const ml::CVec3*)field_0xC + view->field_0x4;
        f32 nearDist;
        f32 invRange;
        f32 radiusSq = entry->field_0xC * entry->field_0xC;
        f32 farDist = entry->field_0x10;
        int n = entry->field_0x0;
        int numElems = view->field_0x2;
        if (layerScale > farDist) {
            farDist = layerScale;
            nearDist = foldedScale;
        } else {
            nearDist = entry->field_0x14;
        }
        f32 farDistSq = farDist * farDist;
        f32 nearDistSq = nearDist * nearDist;
        invRange = 1.0f / (farDist - nearDist);

        for (int j = 0; j < numElems; j++, pos++) {
            ml::CVec3 diff;
            nw4r::math::VEC3Sub(diff, *pos, sMpfProbeRefVec3);
            f32 dist2 = ml::CVec3::dot(diff, diff);
            if (dist2 > radiusSq) {
                f32 dot = sColiProbeCoefVec.dot(diff);
                if (dot < 0.0f) continue;
                ml::CVec3 offset;
                f32 spread;
                f32 t = getBillboardProbeScaleA() * dot;
                spread = t * sBillboardProbeScaleB;
                f32 radius = entry->field_0xC + spread;
                nw4r::math::VEC3Scale(offset, sColiProbeCoefVec, t);
                nw4r::math::VEC3Sub(offset, diff, offset);
                if (ml::CVec3::dot(offset, offset) > radius * radius) continue;
            }

            for (int k = 0; k <= n; k++) {
                if (!(entry[k].field_0x8 > dist2)) continue;
                if (dist2 < farDistSq) {
                    if (dist2 > nearDistSq) {
                        f32 fade = invRange * (nw4r::math::FSqrt(dist2) - nearDist);
                        u32* list = &field_0x4[field_0x4[0] * (view->field_0x0 + k + field_0x8) + 1];
                        MpfCullMark* mark = (MpfCullMark*)&list[list[0]];
                        mark->element = view->field_0x4 + j;
                        mark->height = fade;
                        list[0] += 2;
                        if (list[0] >= field_0x4[0] - 2) {
                            sMpfDrawObjects[entry[k].field_0x2]->drawPaired(
                                (u8*)field_0x0 + entry[k].field_0x18, list);
                            list[0] = 1;
                        }
                    }
                } else {
                    f32 fadeStart = entry[k].field_0x4 - 3.0f;
                    if (dist2 > fadeStart * fadeStart) {
                        f32 fade = (entry[k].field_0x4 - nw4r::math::FSqrt(dist2)) * getCullHeightScale();
                        u32* list = &field_0x4[field_0x4[0] * (view->field_0x0 + k + field_0x8) + 1];
                        MpfCullMark* mark = (MpfCullMark*)&list[list[0]];
                        mark->element = view->field_0x4 + j;
                        mark->height = fade;
                        list[0] += 2;
                        if (list[0] >= field_0x4[0] - 2) {
                            sMpfDrawObjects[entry[k].field_0x2]->drawPaired(
                                (u8*)field_0x0 + entry[k].field_0x18, list);
                            list[0] = 1;
                        }
                    } else {
                        u32* list = &field_0x4[field_0x4[0] * (view->field_0x0 + k) + 1];
                        list[list[0]] = view->field_0x4 + j;
                        list[0] += 1;
                        if (list[0] >= field_0x4[0]) {
                            sMpfDrawObjects[entry[k].field_0x2]->draw(
                                (u8*)field_0x0 + entry[k].field_0x18, list);
                            list[0] = 1;
                        }
                    }
                }
                break;
            }
        }
        view++; // retail does not advance past a hidden group's run
    }
}

// Draws the layers that have marked elements. (name-guess)
inline void UnkDrawObj::drawLayers(UnkDesc8047BB54* desc) {
    int count = desc->field_0xC;
    for (int i = 0; i < count; i++) {
        u32* list = getMarkList(i);
        if (list[0] > 1) {
            UnkDrawEntry* e = &field_0x10[i];
            if (!(e->field_0x1E & 1)) {
                sMpfDrawObjects[e->field_0x2]->draw((u8*)field_0x0 + e->field_0x18, list);
            }
        }
    }
}

// Same for the layers drawn after the plain display lists. (name-guess)
inline void UnkDrawObj::drawFlaggedLayers(UnkDesc8047BB54* desc) {
    int count = desc->field_0xC;
    for (int i = 0; i < count; i++) {
        u32* list = getMarkList(i);
        if (list[0] > 1) {
            UnkDrawEntry* e = &field_0x10[i];
            if (e->field_0x1E & 1) {
                sMpfDrawObjects[e->field_0x2]->draw((u8*)field_0x0 + e->field_0x18, list);
            }
        }
    }
}

// Same for the fading elements, whose lists follow the plain ones. (name-guess)
inline void UnkDrawObj::drawPairedLayers(UnkDesc8047BB54* desc) {
    int count = desc->field_0xC;
    for (int i = 0; i < count; i++) {
        u32* list = getMarkList(i + count);
        if (list[0] > 1) {
            UnkDrawEntry* e = &field_0x10[i];
            sMpfDrawObjects[e->field_0x2]->drawPaired((u8*)field_0x0 + e->field_0x18, list);
        }
    }
}

// Layer dispatch for the opa pass: like mpfDrawLayerXlu but also marks the
// per-element array, forwards the scale to the UnkClass_8047CA88 singleton,
// and splits the layers by the entry flag bit.
void UnkDrawObj::mpfDrawLayerOpa(
    UnkDesc8047BB54* desc, UnkSceneDataObj* slotChain, u8* drawCfg, u8* markBuf,
    nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale) {
    field_0x0 = desc;
    field_0x10 = (UnkDrawEntry*)((u8*)desc + desc->field_0x8);
    MpfsysVtxTables* tables = (MpfsysVtxTables*)((u8*)desc + desc->field_0x24);
    field_0xC = (u8*)desc + tables->ofsCorners;
    field_0x14 = (u8*)desc + *(u32*)((u8*)desc + desc->field_0x1C);
    mpfsys::UnkClass_80471EC8::drawMapLayer(
        desc, resFile, camera, slotChain, drawCfg, swapMode, fovScale);
    if (desc->field_0x28) {
        field_0x4 = (u32*)markBuf;
        int layerCount = desc->field_0xC;
        field_0x8 = (u16)layerCount;
        int count = layerCount * 2;
        for (int i = 0; i < count; i++) {
            field_0x4[field_0x4[0] * i + 1] = 1;
        }
        UnkClass_8047CA88::getInstance()->mpfRunDescQuery(
            (u8*)field_0x0,
            &sMpfProbeRefVec3, &sColiProbeCoefVec, tables->field_0x10);
        drawLayers(desc);
    }
    u32 dlNode = desc->field_0x10;
    if (dlNode) {
        mpfsys::MPFDrawDisplayList* dl = mpfsys::MPFDrawDisplayList::getInstance();
        dl->setPlainDrawNode((MPFDrawNode*)((u8*)field_0x0 + dlNode));
    }
    if (desc->field_0x28 && (desc->field_0x30 & 1)) {
        drawFlaggedLayers(desc);
    }
}

// Layer dispatch for the xlu pass: resolve the descriptor pointers into the
// scratch draw context, then walk the marked layers and invoke the draw
// table's second virtual slot for each live entry.
void UnkDrawObj::mpfDrawLayerXlu(
    UnkDesc8047BB54* desc, UnkSceneDataObj* slotChain, u8* drawCfg, u8* markBuf,
    nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale) {
    field_0x0 = desc;
    field_0x10 = (UnkDrawEntry*)((u8*)desc + desc->field_0x8);
    field_0xC = (u8*)desc + *(u32*)((u8*)desc + desc->field_0x24);
    field_0x14 = (u8*)desc + *(u32*)((u8*)desc + desc->field_0x1C);
    mpfsys::UnkClass_80471EC8::drawMapLayer(
        desc, resFile, camera, slotChain, drawCfg, swapMode, fovScale);
    if (desc->field_0x28) {
        drawPairedLayers(desc);
    }
    u32 dlNode = desc->field_0x10;
    if (dlNode) {
        mpfsys::MPFDrawDisplayList* dl = mpfsys::MPFDrawDisplayList::getInstance();
        dl->setColorDrawNode((MPFDrawNode*)((u8*)field_0x0 + dlNode));
    }
    mpfsys::UnkClass_80471EC8::resetTevSwap();
}
