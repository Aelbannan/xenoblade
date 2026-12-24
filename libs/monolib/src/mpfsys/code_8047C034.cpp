// The part of the map drawing that walks the layers.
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

// name-guess
static inline const f32& getCullHeightScale() { return sMpfCullHeightScale; }

// The draw objects by UnkDrawEntry::mDrawType. (name-guess)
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

// Marks the visible elements of the runs of a leaf in the list of their layer, or in its fading list. A full list
// is drawn at once.
void UnkDrawObj::mpfCullMarkLayers(const UnkLayerRun* view, u32 count) {
    f32 layerScale = sMpfsysDrawState->mLayerScale;
    f32 foldedScale = sMpfsysDrawState->mFoldedLayerScale;

    for (int i = 0; i < (s32)count; i++) {
        UnkDrawEntry* entry = &mLayers[view->mLayer];
        u8 group = entry->mGroup;
        if (sMpfDispListBitMaskTable[group >> 5] & (1u << (group & 0x1F))) continue;

        const ml::CVec3* pos = mCorners + view->mFirst;
        f32 nearDist;
        f32 invRange;
        f32 radiusSq = entry->mRadius * entry->mRadius;
        f32 farDist = entry->mFadeEnd;
        int n = entry->mLevelCount;
        int numElems = view->mCount;
        if (layerScale > farDist) {
            farDist = layerScale;
            nearDist = foldedScale;
        } else {
            nearDist = entry->mFadeStart;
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
                f32 radius = entry->mRadius + spread;
                nw4r::math::VEC3Scale(offset, sColiProbeCoefVec, t);
                nw4r::math::VEC3Sub(offset, diff, offset);
                if (ml::CVec3::dot(offset, offset) > radius * radius) continue;
            }

            for (int k = 0; k <= n; k++) {
                if (!(entry[k].mMaxDistanceSq > dist2)) continue;
                if (dist2 < farDistSq) {
                    if (dist2 > nearDistSq) {
                        f32 fade = invRange * (nw4r::math::FSqrt(dist2) - nearDist);
                        u32* list = &mMarks[mMarks[0] * (view->mLayer + k + mLayerCount) + 1];
                        MpfCullMark* mark = (MpfCullMark*)&list[list[0]];
                        mark->element = view->mFirst + j;
                        mark->height = fade;
                        list[0] += 2;
                        if (list[0] >= mMarks[0] - 2) {
                            sMpfDrawObjects[entry[k].mDrawType]->drawPaired(
                                mDesc->getData<u8>(entry[k].mDataOffset), list);
                            list[0] = 1;
                        }
                    }
                } else {
                    f32 fadeStart = entry[k].mMaxDistance - 3.0f;
                    if (dist2 > fadeStart * fadeStart) {
                        f32 fade = (entry[k].mMaxDistance - nw4r::math::FSqrt(dist2)) * getCullHeightScale();
                        u32* list = &mMarks[mMarks[0] * (view->mLayer + k + mLayerCount) + 1];
                        MpfCullMark* mark = (MpfCullMark*)&list[list[0]];
                        mark->element = view->mFirst + j;
                        mark->height = fade;
                        list[0] += 2;
                        if (list[0] >= mMarks[0] - 2) {
                            sMpfDrawObjects[entry[k].mDrawType]->drawPaired(
                                mDesc->getData<u8>(entry[k].mDataOffset), list);
                            list[0] = 1;
                        }
                    } else {
                        u32* list = &mMarks[mMarks[0] * (view->mLayer + k) + 1];
                        list[list[0]] = view->mFirst + j;
                        list[0] += 1;
                        if (list[0] >= mMarks[0]) {
                            sMpfDrawObjects[entry[k].mDrawType]->draw(
                                mDesc->getData<u8>(entry[k].mDataOffset), list);
                            list[0] = 1;
                        }
                    }
                }
                break;
            }
        }
        view++; // a hidden group is not skipped
    }
}

// Draws the layers that have marked elements. (name-guess)
inline void UnkDrawObj::drawLayers(UnkDesc8047BB54* desc) {
    int count = desc->field_0xC;
    for (int i = 0; i < count; i++) {
        u32* list = getMarkList(i);
        if (list[0] > 1) {
            UnkDrawEntry* e = &mLayers[i];
            if (!(e->mFlags & 1)) {
                sMpfDrawObjects[e->mDrawType]->draw(mDesc->getData<u8>(e->mDataOffset), list);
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
            UnkDrawEntry* e = &mLayers[i];
            if (e->mFlags & 1) {
                sMpfDrawObjects[e->mDrawType]->draw(mDesc->getData<u8>(e->mDataOffset), list);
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
            UnkDrawEntry* e = &mLayers[i];
            sMpfDrawObjects[e->mDrawType]->drawPaired(mDesc->getData<u8>(e->mDataOffset), list);
        }
    }
}

// Opaque pass. Fills the mark lists that the translucent pass uses too.
void UnkDrawObj::mpfDrawLayerOpa(
    UnkDesc8047BB54* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
    nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale) {
    mDesc = desc;
    mLayers = desc->getData<UnkDrawEntry>(desc->field_0x8);
    MpfsysVtxTables* tables = (MpfsysVtxTables*)((u8*)desc + desc->field_0x24);
    mCorners = desc->getData<ml::CVec3>(tables->ofsCorners);
    mTexCoords = desc->getData<u8>(*desc->getData<u32>(desc->field_0x1C));
    mpfsys::UnkClass_80471EC8::drawMapLayer(
        desc, resFile, camera, slotChain, drawCfg, swapMode, fovScale);
    if (desc->field_0x28) {
        mMarks = marks;
        int layerCount = desc->field_0xC;
        mLayerCount = (u16)layerCount;
        int count = layerCount * 2;
        for (int i = 0; i < count; i++) {
            mMarks[mMarks[0] * i + 1] = 1;
        }
        UnkClass_8047CA88::getInstance()->mpfRunDescQuery(
            mDesc,
            &sMpfProbeRefVec3, &sColiProbeCoefVec, tables->mViewDistance);
        drawLayers(desc);
    }
    u32 dlNode = desc->field_0x10;
    if (dlNode) {
        mpfsys::MPFDrawDisplayList* dl = mpfsys::MPFDrawDisplayList::getInstance();
        dl->setPlainDrawNode(mDesc->getData<MPFDrawNode>(dlNode));
    }
    if (desc->field_0x28 && (desc->field_0x30 & 1)) {
        drawFlaggedLayers(desc);
    }
}

// Translucent pass: the fading elements.
void UnkDrawObj::mpfDrawLayerXlu(
    UnkDesc8047BB54* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
    nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale) {
    mDesc = desc;
    mLayers = desc->getData<UnkDrawEntry>(desc->field_0x8);
    mCorners = desc->getData<ml::CVec3>(desc->getData<MpfsysVtxTables>(desc->field_0x24)->ofsCorners);
    mTexCoords = desc->getData<u8>(*desc->getData<u32>(desc->field_0x1C));
    mpfsys::UnkClass_80471EC8::drawMapLayer(
        desc, resFile, camera, slotChain, drawCfg, swapMode, fovScale);
    if (desc->field_0x28) {
        drawPairedLayers(desc);
    }
    u32 dlNode = desc->field_0x10;
    if (dlNode) {
        mpfsys::MPFDrawDisplayList* dl = mpfsys::MPFDrawDisplayList::getInstance();
        dl->setColorDrawNode(mDesc->getData<MPFDrawNode>(dlNode));
    }
    mpfsys::UnkClass_80471EC8::resetTevSwap();
}
