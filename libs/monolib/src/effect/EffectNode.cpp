// EffectNode: the nodes of an effect object as a list, and the GX setup before they are drawn.

#include <revolution/GX.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectDrawCtx.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/CSchedule.hpp"


// Entry points defined in EffectScene.cpp.
void EffFxResetPlacerColors();


void EffectNode::initNodeHead() {
    this->mFirst = -1;
    this->mLast = -1;
    this->mCount = 0;
    this->mPrev = 0;
    this->mCur = 0;
    this->mNext = 0;
    this->mPos = 0;
    this->mSchedule = nullptr;
    this->mOwner = nullptr;
    this->mSwapCache = 0;
}

void EffectNode::releaseNodeChain() {
    s32 old = 0;
    s32 idx = this->mFirst;
    while (idx >= 0) {
        old = idx;
        EffectScene* node = SchedNode_FetchByIndex(idx);
        idx = node->mNextIndex;
        SchedNode_ReleaseHandle((s16)old);
    }
    this->mFirst = -1;
    this->mLast = -1;
    this->mCount = 0;
    this->mPos = 0;
    this->mSwapCache = 0;
}


void EffectNode::storeNodeParams(CSchedule* sched, CEffectObj* owner) {
    this->mSchedule = sched;
    this->mOwner = owner;
}


// Target 4: walk the node chain updating each; advance via the step.
void EffectNode::updateNodeChain(f32 f) {
    if (mCount <= 0) return;
    for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
        node->updateNodeToneLight(f);
        if (!(f <= 0.0f)) {
            if (!node->flags.mAlive) {
                if (findLinkSlot(node)) {
                    unlinkChainNode();
                }
            }
        }
    }
}

void EffectNode::processNodeChain() {
    if (this->mCount <= 0) return;
    for (EffectScene* node = this->fetchHeadNode(); node != nullptr; node = this->stepNextNode()) {
        node->accumNodeWeight();
    }
}

// 0 while a node in use still has `target` as its parent; nodes with flag 0x800 are detached
// from it instead.
s32 EffectNode::findLinkSlot(const EffectScene* target) {
    if (!((mOwner->flags1 >> 13) & 1)) return 1;
    s32 result = 1;
    s16 i = 0;
    while ((s32)(s16)i < (s32)SchedNode_CountTotal()) {
        EffectScene* node = SchedNode_FetchByIndex(i);
        if (node) {
            u16 nf = node->mStateFlags;
            if ((nf >> 15) & 1) {
                if (node->mParentIndex == target->mPoolIndex) {
                    if ((nf >> 11) & 1) {
                        node->mParentIndex = -1;
                    } else {
                        result = 0;
                    }
                }
            }
        }
        i++;
    }
    return result;
}

// Loads the TEV swap tables for a ColorChannel. Skipped while the mode is already set.
inline void EffectNode::setSwapMode(s32 mode) {
    if (mSwapCache != mode) {
        switch (mode) {
        case COLOR_CHANNEL_ALL:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            break;
        case COLOR_CHANNEL_RED:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            break;
        case COLOR_CHANNEL_GREEN:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            break;
        case COLOR_CHANNEL_BLUE:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            break;
        }
        mSwapCache = mode;
    }
}

// Draws the nodes with the function of their type.
void EffectNode::renderDispatch(CResEntry* res) {
    if (mCount <= 0) return;
    GXClearVtxDesc();
    CEffectObj* t = mOwner;
    switch (t->mType) {
    case CEffectObj::TYPE_TRAIL: {
        pushPolyPass();
        for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
            node->renderTrail(res);
        }
        break;
    }
    case CEffectObj::TYPE_MARKER: {
        setSwapMode(mSchedule->mColorChannel);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
            node->renderMarker(res);
        }
        break;
    }
    case CEffectObj::TYPE_VIEW_BANDS: {
        setSwapMode(mSchedule->mColorChannel);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
            node->renderViewBands(res);
        }
        break;
    }
    case CEffectObj::TYPE_VIEW_FAN: {
        setSwapMode(mSchedule->mColorChannel);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
            node->renderViewFan(res);
        }
        break;
    }
    case CEffectObj::TYPE_VIEW_COPIES: {
        setSwapMode(mSchedule->mColorChannel);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
            node->renderViewCopies(res);
        }
        break;
    }
    case CEffectObj::TYPE_SCREEN_TINT: {
        setSwapMode(mSchedule->mColorChannel);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
            node->renderScreenTint(res);
        }
        break;
    }
    default: {
        if (t->mNodeStyle == CEffectObj::NODE_STRIP) {
            pushPolyPass();
            if (fetchHeadNode() != nullptr) {
                fetchHeadNode()->renderChainStrip(res);
            }
        } else {
            pushPalettePass();
            for (EffectScene* node = fetchHeadNode(); node != nullptr; node = stepNextNode()) {
                node->renderSceneQuad(res);
            }
        }
        break;
    }
    }
    setSwapMode(COLOR_CHANNEL_ALL);
    pushEffectFog(1);
}


// Vertex setup for nodes drawn from the shared position palette.
void EffectNode::pushPalettePass() {
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
    const s8* arr;
    if (!this->mOwner->isEmitType()) {
        arr = sEffectPosPalette0;
    } else {
        arr = sEffectPosPalette1;
    }
    GXSetArray(GX_VA_POS, arr, 3);
    if (!CSchedColorParams::isLit(this->mOwner->mColorData)) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient light scaled by the colour item's factor.
        CScnVirtualLight* light = this->mSchedule->mScene->mVirtualLight;
        ml::CCol4 amb = light->mAmbient;
        CEffectObj* owner = this->mOwner;
        const CSchedColorParams* data = owner->mColorData;
        f32 factor = CSchedColorParams::getAmbientFactor(data);
        amb = amb * factor * 2.0f;
        amb.clamp(0.0f, 1.0f);
        GXColor col = amb;
        GXSetChanAmbColor(GX_COLOR0A0, col);
        GXSetChanAmbColor(GX_COLOR1A1, col);
    }
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    switch (this->mOwner->getColorBlendMode()) {
    case CSchedColorParams::BLEND_NORMAL: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case CSchedColorParams::BLEND_ADD: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case CSchedColorParams::BLEND_SUBTRACT: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case CSchedColorParams::BLEND_MULTIPLY: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    setSwapMode(this->mSchedule->mColorChannel);
    pushEffectFog(this->mOwner->getColorBlendMode() == CSchedColorParams::BLEND_NORMAL &&
                  !this->mOwner->isEmitType() && !this->mOwner->hasNoFog());
    EffFxResetPlacerColors();
}

// Vertex setup for nodes with their own vertices.
void EffectNode::pushPolyPass() {
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    if (!CSchedColorParams::isLit(this->mOwner->mColorData)) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient light scaled by the colour item's factor.
        CScnVirtualLight* light = this->mSchedule->mScene->mVirtualLight;
        ml::CCol4 amb = light->mAmbient;
        f32 factor = CSchedColorParams::getAmbientFactor(this->mOwner->mColorData);
        amb = amb * factor * 2.0f;
        amb.clamp(0.0f, 1.0f);
        GXColor col = amb;
        GXSetChanAmbColor(GX_COLOR0A0, col);
        GXSetChanAmbColor(GX_COLOR1A1, col);
    }
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    CScnItemCamera* m = this->mSchedule->mScene->findCamera(-1);
    GXLoadPosMtxImm(m->mTransform.mLocalMatInv.mtx, GX_PNMTX0);
    switch (this->mOwner->getColorBlendMode()) {
    case CSchedColorParams::BLEND_NORMAL: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case CSchedColorParams::BLEND_ADD: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case CSchedColorParams::BLEND_SUBTRACT: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case CSchedColorParams::BLEND_MULTIPLY: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    setSwapMode(this->mSchedule->mColorChannel);
    pushEffectFog(this->mOwner->getColorBlendMode() == CSchedColorParams::BLEND_NORMAL &&
                  !this->mOwner->isEmitType() && !this->mOwner->hasNoFog());
    EffFxResetPlacerColors();
}

EffectScene* EffectNode::fetchHeadNode() {
    s32 idx = this->mFirst;
    if (idx >= 0) {
        EffectScene* node = SchedNode_FetchByIndex(idx);
        this->mPrev = -1;
        this->mCur = this->mFirst;
        this->mNext = node->mNextIndex;
        this->mPos = 0;
        return node;
    }
    return nullptr;
}

EffectScene* EffectNode::stepNextNode() {
    s32 cur = this->mNext;
    if (cur >= 0) {
        this->mPrev = this->mCur;
        this->mCur = cur;
        EffectScene* node = SchedNode_FetchByIndex(cur);
        this->mNext = node->mNextIndex;
        this->mPos = this->mPos + 1;
        return node;
    }
    return nullptr;
}

void EffectNode::appendChainNode(const EffSrc3* src) {
    s32 v = SchedNode_ClaimActivate(src);
    if ((s16)v < 0) return;
    SchedNode_FetchByIndex((s16)v);
    if (this->mFirst >= 0) {
        EffectScene* last = SchedNode_FetchByIndex(this->mLast);
        last->mNextIndex = (s16)v;
        this->mLast = (s16)v;
    } else {
        this->mFirst = (s16)v;
        this->mLast = (s16)v;
    }
    this->mCount += 1;
}
void EffectNode::unlinkChainNode() {
    if (this->mCur == this->mLast) {
        this->mLast = this->mPrev;
    }
    if (this->mPrev >= 0) {
        EffectScene* nodeA = SchedNode_FetchByIndex(this->mPrev);
        EffectScene* nodeB = SchedNode_FetchByIndex(this->mCur);
        nodeA->mNextIndex = nodeB->mNextIndex;
        this->mNext = nodeB->mNextIndex;
        SchedNode_ReleaseHandle(this->mCur);
        this->mCur = this->mPrev;
    } else {
        EffectScene* node = SchedNode_FetchByIndex(this->mCur);
        s16 next = node->mNextIndex;
        this->mNext = next;
        this->mFirst = next;
        SchedNode_ReleaseHandle(this->mCur);
        this->mCur = -1;
    }
    if (this->mCount > 0) this->mCount -= 1;
}


// Corner positions (x, y, z) of the node quad; Palette1 has the opposite winding.
const s8 sEffectPosPalette0[12] ALIGN(32) = {
    -1, 1, 0,
    1, 1, 0,
    1, -1, 0,
    -1, -1, 0,
};
const s8 sEffectPosPalette1[12] ALIGN(32) = {
    -1, -1, 0,
    1, -1, 0,
    1, 1, 0,
    -1, 1, 0,
};

