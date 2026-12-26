// The part of the map drawing that walks the layers.
#include "monolib/mpfsys/MpfLayerDrawer.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/mpfsys/MPFDrawBillboard.hpp"
#include "monolib/mpfsys/MPFDrawBillLayTex.hpp"
#include "monolib/mpfsys/MPFDrawCross.hpp"
#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/mpfsys/MPFDrawMdlColor.hpp"
#include "monolib/mpfsys/MPFDrawMdlNoColor.hpp"
#include "monolib/mpfsys/MpfCullQuery.hpp"
#include <nw4r/math.h>

// A marked element of a fading layer.
struct MpfCullMark {
    u32 element;
    f32 alpha;
};

// One third: a fading layer's elements fade over its last three units. (name-guess)
f32 sMpfCullFadeScale = 1.0f / 3.0f; // name-guess

// name-guess
static inline const f32& getCullFadeScale() { return sMpfCullFadeScale; }

// The draw objects by MpfLayer::mDrawType. (name-guess)
mpfsys::MPFDraw* sMpfDrawObjects[6] = {
    mpfsys::MPFDrawBillboard::getInstance(),
    mpfsys::MPFDrawCross::getInstance(),
    mpfsys::MPFDrawDisplayList::getInstance(),
    mpfsys::MPFDrawMdlNoColor::getInstance(),
    mpfsys::MPFDrawMdlColor::getInstance(),
    mpfsys::MPFDrawBillLayTex::getInstance(),
};
// name-guess
MpfLayerDrawer sMpfLayerDrawer;

MpfLayerDrawer* MpfLayerDrawer::getInstance() { return &sMpfLayerDrawer; }

// Marks the visible elements of the runs of a leaf in the list of their layer, or in its fading list. A full list
// is drawn at once.
void MpfLayerDrawer::mpfCullMarkLayers(const MpfLayerRun* run, u32 count) {
    f32 nearFadeEnd = sMpfsysDrawState->mNearFadeEnd;
    f32 nearFadeStart = sMpfsysDrawState->mNearFadeStart;

    for (int i = 0; i < (s32)count; i++) {
        MpfLayer* entry = &mLayers[run->mLayer];
        u8 part = entry->mPart;
        if (sMpfHiddenParts[part >> 5] & (1u << (part & 0x1F))) continue;

        const ml::CVec3* pos = mPositions + run->mFirst;
        f32 nearDist;
        f32 invRange;
        f32 radiusSq = entry->mRadius * entry->mRadius;
        f32 farDist = entry->mFadeEnd;
        int n = entry->mLevelCount;
        int numElems = run->mCount;
        if (nearFadeEnd > farDist) {
            farDist = nearFadeEnd;
            nearDist = nearFadeStart;
        } else {
            nearDist = entry->mFadeStart;
        }
        f32 farDistSq = farDist * farDist;
        f32 nearDistSq = nearDist * nearDist;
        invRange = 1.0f / (farDist - nearDist);

        for (int j = 0; j < numElems; j++, pos++) {
            ml::CVec3 diff;
            nw4r::math::VEC3Sub(diff, *pos, sMpfViewPos);
            f32 dist2 = ml::CVec3::dot(diff, diff);
            if (dist2 > radiusSq) {
                f32 dot = sMpfViewAxis.dot(diff);
                if (dot < 0.0f) continue;
                ml::CVec3 offset;
                f32 spread;
                f32 t = getViewAxisInvLenSq() * dot;
                spread = t * sMpfViewHeightScale;
                f32 radius = entry->mRadius + spread;
                nw4r::math::VEC3Scale(offset, sMpfViewAxis, t);
                nw4r::math::VEC3Sub(offset, diff, offset);
                if (ml::CVec3::dot(offset, offset) > radius * radius) continue;
            }

            for (int k = 0; k <= n; k++) {
                if (!(entry[k].mMaxDistanceSq > dist2)) continue;
                if (dist2 < farDistSq) {
                    if (dist2 > nearDistSq) {
                        f32 fade = invRange * (nw4r::math::FSqrt(dist2) - nearDist);
                        u32* list = &mMarks[mMarks[0] * (run->mLayer + k + mLayerCount) + 1];
                        MpfCullMark* mark = (MpfCullMark*)&list[list[0]];
                        mark->element = run->mFirst + j;
                        mark->alpha = fade;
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
                        f32 fade = (entry[k].mMaxDistance - nw4r::math::FSqrt(dist2)) * getCullFadeScale();
                        u32* list = &mMarks[mMarks[0] * (run->mLayer + k + mLayerCount) + 1];
                        MpfCullMark* mark = (MpfCullMark*)&list[list[0]];
                        mark->element = run->mFirst + j;
                        mark->alpha = fade;
                        list[0] += 2;
                        if (list[0] >= mMarks[0] - 2) {
                            sMpfDrawObjects[entry[k].mDrawType]->drawPaired(
                                mDesc->getData<u8>(entry[k].mDataOffset), list);
                            list[0] = 1;
                        }
                    } else {
                        u32* list = &mMarks[mMarks[0] * (run->mLayer + k) + 1];
                        list[list[0]] = run->mFirst + j;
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
        run++; // not reached for a hidden part: the walk then stays on its run, and the later ones are not marked
    }
}

// Draws the layers that have marked elements. (name-guess)
inline void MpfLayerDrawer::drawLayers(MpfFileHeader* desc) {
    int count = desc->layerCount;
    for (int i = 0; i < count; i++) {
        u32* list = getMarkList(i);
        if (list[0] > 1) {
            MpfLayer* e = &mLayers[i];
            if (!(e->mFlags & 1)) {
                sMpfDrawObjects[e->mDrawType]->draw(mDesc->getData<u8>(e->mDataOffset), list);
            }
        }
    }
}

// Same for the layers drawn after the opaque scatter billboards. (name-guess)
inline void MpfLayerDrawer::drawFlaggedLayers(MpfFileHeader* desc) {
    int count = desc->layerCount;
    for (int i = 0; i < count; i++) {
        u32* list = getMarkList(i);
        if (list[0] > 1) {
            MpfLayer* e = &mLayers[i];
            if (e->mFlags & 1) {
                sMpfDrawObjects[e->mDrawType]->draw(mDesc->getData<u8>(e->mDataOffset), list);
            }
        }
    }
}

// Same for the fading elements, whose lists follow the plain ones. (name-guess)
inline void MpfLayerDrawer::drawPairedLayers(MpfFileHeader* desc) {
    int count = desc->layerCount;
    for (int i = 0; i < count; i++) {
        u32* list = getMarkList(i + count);
        if (list[0] > 1) {
            MpfLayer* e = &mLayers[i];
            sMpfDrawObjects[e->mDrawType]->drawPaired(mDesc->getData<u8>(e->mDataOffset), list);
        }
    }
}

// Opaque pass. Fills the mark lists that the translucent pass uses too.
void MpfLayerDrawer::mpfDrawLayerOpa(
    MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
    nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 grey, f32 fovY) {
    mDesc = desc;
    mLayers = desc->getData<MpfLayer>(desc->ofsLayers);
    MpfElementTables* tables = (MpfElementTables*)((u8*)desc + desc->ofsElementTables);
    mPositions = desc->getData<ml::CVec3>(tables->ofsPositions);
    mTexCoords = desc->getData<u8>(*desc->getData<u32>(desc->ofsTexCoords));
    mpfsys::MpfDrawState::setupMapDraw(
        desc, resFile, camera, slotChain, drawCfg, grey, fovY);
    if (desc->hasLayers) {
        mMarks = marks;
        int layerCount = desc->layerCount;
        mLayerCount = (u16)layerCount;
        int count = layerCount * 2;
        for (int i = 0; i < count; i++) {
            mMarks[mMarks[0] * i + 1] = 1;
        }
        MpfCullQuery::getInstance()->mpfRunDescQuery(
            mDesc,
            &sMpfViewPos, &sMpfViewAxis, tables->mViewDistance);
        drawLayers(desc);
    }
    u32 dlNode = desc->ofsBillboards;
    if (dlNode) {
        mpfsys::MPFDrawDisplayList* dl = mpfsys::MPFDrawDisplayList::getInstance();
        dl->drawOpaque(mDesc->getData<MPFDrawHeader>(dlNode));
    }
    if (desc->hasLayers && (desc->flags & 1)) {
        drawFlaggedLayers(desc);
    }
}

// Translucent pass: the fading elements.
void MpfLayerDrawer::mpfDrawLayerXlu(
    MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
    nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 grey, f32 fovY) {
    mDesc = desc;
    mLayers = desc->getData<MpfLayer>(desc->ofsLayers);
    mPositions = desc->getData<ml::CVec3>(desc->getData<MpfElementTables>(desc->ofsElementTables)->ofsPositions);
    mTexCoords = desc->getData<u8>(*desc->getData<u32>(desc->ofsTexCoords));
    mpfsys::MpfDrawState::setupMapDraw(
        desc, resFile, camera, slotChain, drawCfg, grey, fovY);
    if (desc->hasLayers) {
        drawPairedLayers(desc);
    }
    u32 dlNode = desc->ofsBillboards;
    if (dlNode) {
        mpfsys::MPFDrawDisplayList* dl = mpfsys::MPFDrawDisplayList::getInstance();
        dl->drawTranslucent(mDesc->getData<MPFDrawHeader>(dlNode));
    }
    mpfsys::MpfDrawState::resetTevSwap();
}
