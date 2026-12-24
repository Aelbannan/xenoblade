// monolib/src/effect/code_804D3F60: effect node chains and the effect render
// dispatch (EffectNode chain-head walkers and GX material passes). Retail keeps
// this in its own TU after code_804CC2B8: its .sdata2 pool restarts at
// 0x8066B140 with its own 0.0/0.9/2.0/1.0/255.0 literals.

#include <revolution/GX.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/CSchedule.hpp"


// Entry points defined in code_804CC2B8.cpp.
void EffFxUpdateNodeToneLight(EffectScene* node, f32 f);
void EffFxResetPlacerColors();
void EffFxAccumNodeWeight(EffectScene* scene);


// Target 5: us-804d80d4
void EffectNode::EffFxInitNodeHead() {
    this->mFirst = -1;
    this->mLast = -1;
    this->mCount = 0;
    this->mPrev = 0;
    this->mCur = 0;
    this->mNext = 0;
    this->mPos = 0;
    this->mSchedule = 0;
    this->mOwner = 0;
    this->mSwapCache = 0;
}

// Target 10: us-804d8108 - walk the node chain by index, releasing each node,
// then clear the head list. old is declared before idx so it takes the higher
// saved register (retail: old in r31, idx in r30).
void EffectNode::EffFxReleaseNodeChain() {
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


// Target 1: us-804d8184 - simple setter: stores two params at offsets 0x10/0x14
void EffectNode::EffFxStoreNodeParams(CSchedule* sched, CEffectObj* owner) {
    this->mSchedule = sched;
    this->mOwner = owner;
}

s32 EffFxFindLinkSlot(EffectNode* owner, const EffectScene* target);

// Target 4: walk the node chain updating each; advance via the step.
void func_804D401C(EffectNode* scene, f32 f) {
    if (scene->mCount <= 0) return;
    for (EffectScene* node = scene->EffFxFetchHeadNode(); node != 0; node = scene->EffFxStepNextNode()) {
        EffFxUpdateNodeToneLight(node, f);
        if (!(f <= 0.0f)) {
            if (!node->flags.b15) {
                if (EffFxFindLinkSlot(scene, node)) {
                    scene->EffFxUnlinkChainNode();
                }
            }
        }
    }
}

void EffectNode::EffFxProcessNodeChain() {
    if (this->mCount <= 0) return;
    for (EffectScene* node = this->EffFxFetchHeadNode(); node != 0; node = this->EffFxStepNextNode()) {
        EffFxAccumNodeWeight(node);
    }
}

// Target 6: scan node slots for one matching the pattern in r28; return 0 if a
// candidate lacks the "linked" bit, else 1. Flag map: 0x2000 gate, 0x8000 slot
// busy, 0x0800 already-linked.
s32 EffFxFindLinkSlot(EffectNode* owner, const EffectScene* target) {
    if (!((owner->mOwner->flags1 >> 13) & 1)) return 1;
    s32 result = 1;
    s16 i = 0;
    while ((s32)(s16)i < (s32)SchedNode_CountTotal()) {
        EffectScene* node = SchedNode_FetchByIndex(i);
        if (node) {
            u16 nf = node->field_0x06;
            if ((nf >> 15) & 1) {
                if (node->mParentIndex == target->mIndex) {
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

// Loads the TEV swap tables for a colour channel view: 0 all channels, 1 red,
// 2 green, 3 blue. Skipped while the mode is already set.
inline void EffectNode::setSwapMode(s32 mode) {
    if (mSwapCache != mode) {
        switch (mode) {
        case 0:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
            break;
        case 1:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
            break;
        case 2:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
            break;
        case 3:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            break;
        }
        mSwapCache = mode;
    }
}

// Target 1 (us-804d842c): render-dispatch for a linked effect node chain.
// Guards on the 0x0a frame counter, clears the GX vertex-descriptor state,
// then switches on the sub-object type at scene+0x14: types 8/0xc/5/6/4/7 run a
// per-type node walk (each with its own advance helper); the default runs one
// of two render helpers selected by the sub-mode at +4. Cases 0xc/5/6/4/7
// refresh the TEV swap tables from the 0x5c swap index when the 0x18 cache is
// stale. The final block resets the swap tables when the cache is non-zero and
// pushes the fog state.
void EffectNode::renderDispatch(CResEntry* res) {
    if (mCount <= 0) return;
    GXClearVtxDesc();
    CEffectObj* t = mOwner;
    switch (t->mType) {
    case 8: {
        EffFxPushPolyPass();
        for (EffectScene* node = EffFxFetchHeadNode(); node != 0; node = EffFxStepNextNode()) {
            node->EffFxRenderType8Trail(res);
        }
        break;
    }
    case 0xc: {
        setSwapMode(mSchedule->field_0x5c);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = EffFxFetchHeadNode(); node != 0; node = EffFxStepNextNode()) {
            node->EffFxRenderTypeCWalk(res);
        }
        break;
    }
    case 5: {
        setSwapMode(mSchedule->field_0x5c);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = EffFxFetchHeadNode(); node != 0; node = EffFxStepNextNode()) {
            node->EffFxRenderType5Walk(res);
        }
        break;
    }
    case 6: {
        setSwapMode(mSchedule->field_0x5c);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = EffFxFetchHeadNode(); node != 0; node = EffFxStepNextNode()) {
            node->EffFxRenderType6Walk(res);
        }
        break;
    }
    case 4: {
        setSwapMode(mSchedule->field_0x5c);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = EffFxFetchHeadNode(); node != 0; node = EffFxStepNextNode()) {
            node->EffFxRenderType4Walk(res);
        }
        break;
    }
    case 7: {
        setSwapMode(mSchedule->field_0x5c);
        pushEffectFog(0);
        EffFxResetPlacerColors();
        for (EffectScene* node = EffFxFetchHeadNode(); node != 0; node = EffFxStepNextNode()) {
            node->EffFxRenderType7Walk(res);
        }
        break;
    }
    default: {
        if (t->mBlendMode == 5) {
            EffFxPushPolyPass();
            if (EffFxFetchHeadNode() != 0) {
                EffFxFetchHeadNode()->EffFxRenderChainStrip(res);
            }
        } else {
            EffFxPushPalettePass();
            for (EffectScene* node = EffFxFetchHeadNode(); node != 0; node = EffFxStepNextNode()) {
                node->EffFxRenderSceneQuad(res);
            }
        }
        break;
    }
    }
    setSwapMode(0);
    pushEffectFog(1);
}


// Target 2 (us-804d92b0): near-twin of EffFxPushPolyPass. Same GX pass but uses
// a palette array for POS vertex data, no position matrix load, and table
// based blends.
void EffectNode::EffFxPushPalettePass() {
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
    const s8* arr;
    if (!this->mOwner->isEmitType()) {
        arr = sEffectPosPalette0;
    } else {
        arr = sEffectPosPalette1;
    }
    GXSetArray(GX_VA_POS, (void*)arr, 3);
    const u8* q = this->mOwner->mColorData;
    u8 b = q ? q[-0x1c] : 0;
    if (b == 0) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient light scaled by the colour item's factor.
        CScnVirtualLight* light = this->mSchedule->field_0x10->mVirtualLight;
        ml::CCol4 amb = light->field_0xAC;
        CEffectObj* owner = this->mOwner;
        const u8* data = owner->mColorData;
        f32 factor = data ? *(const f32*)(data - 4) : 0.9f;
        amb = amb * factor * 2.0f;
        amb.clamp(0.0f, 1.0f);
        GXColor col = amb;
        GXSetChanAmbColor(GX_COLOR0A0, col);
        GXSetChanAmbColor(GX_COLOR1A1, col);
    }
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x21, GX_FALSE, 0x7d);
    q = this->mOwner->mColorData;
    u16 b2 = q ? *(const u16*)(q - 0x1a) : 0;
    switch (b2) {
    case 0: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case 1: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case 2: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case 3: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    setSwapMode(this->mSchedule->field_0x5c);
    pushEffectFog((this->mOwner->mColorData ? *(const u16*)(this->mOwner->mColorData - 0x1a) : 0) == 0 && !this->mOwner->isEmitType() && !this->mOwner->isBlob0F());
    EffFxResetPlacerColors();
}

// Target 2 (us-804d98d8): push GX state for a polygon/material pass.
// Sets vertex descs + channel control + ambient color + tex coord gen + blend
// and TEV swap tables selected by the active sub-mode, then runs the shared
// texture/finalize helpers.
void EffectNode::EffFxPushPolyPass() {
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    const u8* q = this->mOwner->mColorData;
    u8 b = q ? q[-0x1c] : 0;
    if (b == 0) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient light scaled by the colour item's factor.
        CScnVirtualLight* light = this->mSchedule->field_0x10->mVirtualLight;
        ml::CCol4 amb = light->field_0xAC;
        const u8* data = this->mOwner->mColorData;
        f32 factor = data ? *(const f32*)(data - 4) : 0.9f;
        amb = amb * factor * 2.0f;
        amb.clamp(0.0f, 1.0f);
        GXColor col = amb;
        GXSetChanAmbColor(GX_COLOR0A0, col);
        GXSetChanAmbColor(GX_COLOR1A1, col);
    }
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x21, GX_FALSE, 0x7d);
    CScnItemCamera* m =
        this->mSchedule->field_0x10->findCamera(-1);
    GXLoadPosMtxImm(m->mTransform.mLocalMatInv.mtx, 0);
    q = this->mOwner->mColorData;
    u16 b2 = q ? *(const u16*)(q - 0x1a) : 0;
    switch (b2) {
    case 0: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case 1: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case 2: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case 3: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    setSwapMode(this->mSchedule->field_0x5c);
    CEffectObj* owner = this->mOwner;
    pushEffectFog((owner->mColorData ? *(const u16*)(owner->mColorData - 0x1a) : 0) == 0 && !owner->mObjFlags.mEmitType && !owner->mObjFlags.mBlob0F);
    EffFxResetPlacerColors();
}

// Target 8: us-804d9ebc - attach node list entry by index.
EffectScene* EffectNode::EffFxFetchHeadNode() {
    s32 idx = this->mFirst;
    if (idx >= 0) {
        EffectScene* node = SchedNode_FetchByIndex(idx);
        this->mPrev = -1;
        this->mCur = this->mFirst;
        this->mNext = node->mNextIndex;
        this->mPos = 0;
        return node;
    }
    return 0;
}

// Target 9: us-804d9f20 - step to next node slot.
EffectScene* EffectNode::EffFxStepNextNode() {
    s32 cur = this->mNext;
    if (cur >= 0) {
        this->mPrev = this->mCur;
        this->mCur = cur;
        EffectScene* node = SchedNode_FetchByIndex(cur);
        this->mNext = node->mNextIndex;
        this->mPos = this->mPos + 1;
        return node;
    }
    return 0;
}

void EffectNode::EffFxAppendChainNode(const EffSrc3* src) {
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
void EffectNode::EffFxUnlinkChainNode() {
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

