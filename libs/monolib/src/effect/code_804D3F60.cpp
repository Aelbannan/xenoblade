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
        idx = node->field_0x02;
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

// pushEffectFog's retail reads only r3 (the fog toggle); the shared header
// declares a second unused param. Cast through a 1-arg pointer type so the
// call sites emit only `li r3, N` like retail.
typedef void (*FogPushFn)(int);

s32 EffFxFindLinkSlot(EffectNode* owner, const EffectScene* target);

// Target 4: walk the node chain updating each; advance via the step.
void func_804D401C(EffectNode* scene, f32 f) {
    EffectScene* node;
    if (scene->mCount <= 0) return;
    EffectScene* head;
    if (scene->mFirst >= 0) {
        head = SchedNode_FetchByIndex(scene->mFirst);
        scene->mPrev = -1;
        scene->mCur = scene->mFirst;
        scene->mNext = head->field_0x02;
        scene->mPos = 0;
    } else {
        head = 0;
    }
    node = head;
    f32 lim = 0.0f;
    while (node) {
        EffFxUpdateNodeToneLight(node, f);
        if (!(f <= lim)) {
            if (!node->flags.b15) {
                if (EffFxFindLinkSlot(scene, node)) {
                    scene->EffFxUnlinkChainNode();
                }
            }
        }
        EffectScene* next;
        if (scene->mNext >= 0) {
            scene->mPrev = scene->mCur;
            scene->mCur = scene->mNext;
            next = SchedNode_FetchByIndex(scene->mNext);
            scene->mNext = next->field_0x02;
            scene->mPos = (s16)(scene->mPos + 1);
        } else {
            next = 0;
        }
        node = next;
    }
}

void EffectNode::EffFxProcessNodeChain() {
    if (this->mCount <= 0) return;
    EffectScene* node;
    if (this->mFirst >= 0) {
        node = SchedNode_FetchByIndex(this->mFirst);
        this->mPrev = -1;
        this->mCur = this->mFirst;
        this->mNext = node->field_0x02;
        this->mPos = 0;
    } else {
        node = 0;
    }
    f32 lim = 0.0f;
    while (node) {
        EffFxAccumNodeWeight(node);
        if (this->mNext >= 0) {
            this->mPrev = this->mCur;
            this->mCur = this->mNext;
            node = SchedNode_FetchByIndex(this->mNext);
            this->mNext = node->field_0x02;
            this->mPos += 1;
        } else {
            node = 0;
        }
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
                if (node->field_0x04 == target->mIndex) {
                    if ((nf >> 11) & 1) {
                        node->field_0x04 = -1;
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

// Target 1 (us-804d842c): render-dispatch for a linked effect node chain.
// Guards on the 0x0a frame counter, clears the GX vertex-descriptor state,
// then switches on the sub-object type at scene+0x14: types 8/0xc/5/6/4/7 run a
// per-type node walk (each with its own advance helper); the default runs one
// of two render helpers selected by the sub-mode at +4. Cases 0xc/5/6/4/7
// refresh the TEV swap tables from the 0x5c swap index when the 0x18 cache is
// stale. The final block resets the swap tables when the cache is non-zero and
// pushes the fog state.
void EffFxRenderDispatch(EffectNode* init, void* arg) {
    if (init->mCount <= 0) return;
    GXClearVtxDesc();
    CEffectObj* t = init->mOwner;
    switch (t->mType) {
    case 8: {
        init->EffFxPushPolyPass();
        EffectScene* node;
        if (init->mFirst >= 0) {
            node = SchedNode_FetchByIndex(init->mFirst);
            init->mPrev = -1;
            init->mCur = init->mFirst;
            init->mNext = node->field_0x02;
            init->mPos = 0;
        } else {
            node = 0;
        }
        while (node) {
            node->EffFxRenderType8Trail(arg);
            if (init->mNext >= 0) {
                init->mPrev = init->mCur;
                init->mCur = init->mNext;
                node = SchedNode_FetchByIndex(init->mNext);
                init->mNext = node->field_0x02;
                init->mPos += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 0xc: {
        CSchedule* mh = init->mSchedule;
        s32 cache = init->mSwapCache;
        s32 idx = mh->field_0x5c;
        if (cache != idx) {
            switch (idx) {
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
            init->mSwapCache = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectScene* node;
        if (init->mFirst >= 0) {
            node = SchedNode_FetchByIndex(init->mFirst);
            init->mPrev = -1;
            init->mCur = init->mFirst;
            init->mNext = node->field_0x02;
            init->mPos = 0;
        } else {
            node = 0;
        }
        while (node) {
            node->EffFxRenderTypeCWalk(arg);
            if (init->mNext >= 0) {
                init->mPrev = init->mCur;
                init->mCur = init->mNext;
                node = SchedNode_FetchByIndex(init->mNext);
                init->mNext = node->field_0x02;
                init->mPos += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 5: {
        CSchedule* mh = init->mSchedule;
        s32 cache = init->mSwapCache;
        s32 idx = mh->field_0x5c;
        if (cache != idx) {
            switch (idx) {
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
            init->mSwapCache = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectScene* node;
        if (init->mFirst >= 0) {
            node = SchedNode_FetchByIndex(init->mFirst);
            init->mPrev = -1;
            init->mCur = init->mFirst;
            init->mNext = node->field_0x02;
            init->mPos = 0;
        } else {
            node = 0;
        }
        while (node) {
            node->EffFxRenderType5Walk(arg);
            if (init->mNext >= 0) {
                init->mPrev = init->mCur;
                init->mCur = init->mNext;
                node = SchedNode_FetchByIndex(init->mNext);
                init->mNext = node->field_0x02;
                init->mPos += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 6: {
        CSchedule* mh = init->mSchedule;
        s32 cache = init->mSwapCache;
        s32 idx = mh->field_0x5c;
        if (cache != idx) {
            switch (idx) {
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
            init->mSwapCache = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectScene* node;
        if (init->mFirst >= 0) {
            node = SchedNode_FetchByIndex(init->mFirst);
            init->mPrev = -1;
            init->mCur = init->mFirst;
            init->mNext = node->field_0x02;
            init->mPos = 0;
        } else {
            node = 0;
        }
        while (node) {
            node->EffFxRenderType6Walk(arg);
            if (init->mNext >= 0) {
                init->mPrev = init->mCur;
                init->mCur = init->mNext;
                node = SchedNode_FetchByIndex(init->mNext);
                init->mNext = node->field_0x02;
                init->mPos += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 4: {
        CSchedule* mh = init->mSchedule;
        s32 cache = init->mSwapCache;
        s32 idx = mh->field_0x5c;
        if (cache != idx) {
            switch (idx) {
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
            init->mSwapCache = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectScene* node;
        if (init->mFirst >= 0) {
            node = SchedNode_FetchByIndex(init->mFirst);
            init->mPrev = -1;
            init->mCur = init->mFirst;
            init->mNext = node->field_0x02;
            init->mPos = 0;
        } else {
            node = 0;
        }
        while (node) {
            node->EffFxRenderType4Walk(arg);
            if (init->mNext >= 0) {
                init->mPrev = init->mCur;
                init->mCur = init->mNext;
                node = SchedNode_FetchByIndex(init->mNext);
                init->mNext = node->field_0x02;
                init->mPos += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 7: {
        CSchedule* mh = init->mSchedule;
        s32 cache = init->mSwapCache;
        s32 idx = mh->field_0x5c;
        if (cache != idx) {
            switch (idx) {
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
            init->mSwapCache = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectScene* node;
        if (init->mFirst >= 0) {
            node = SchedNode_FetchByIndex(init->mFirst);
            init->mPrev = -1;
            init->mCur = init->mFirst;
            init->mNext = node->field_0x02;
            init->mPos = 0;
        } else {
            node = 0;
        }
        while (node) {
            node->EffFxRenderType7Walk(arg);
            if (init->mNext >= 0) {
                init->mPrev = init->mCur;
                init->mCur = init->mNext;
                node = SchedNode_FetchByIndex(init->mNext);
                init->mNext = node->field_0x02;
                init->mPos += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    default: {
        if (t->mBlendMode == 5) {
            init->EffFxPushPolyPass();
            EffectScene* node;
            if (init->mFirst >= 0) {
                node = SchedNode_FetchByIndex(init->mFirst);
                init->mPrev = -1;
                init->mCur = init->mFirst;
                init->mNext = node->field_0x02;
                init->mPos = 0;
            } else {
                node = 0;
            }
            if (node) {
                EffectScene* node2;
                if (init->mFirst >= 0) {
                    node2 = SchedNode_FetchByIndex(init->mFirst);
                    init->mPrev = -1;
                    init->mCur = init->mFirst;
                    init->mNext = node2->field_0x02;
                    init->mPos = 0;
                } else {
                    node2 = 0;
                }
                node2->EffFxRenderChainStrip((s32)arg);
            }
        } else {
            init->EffFxPushPalettePass();
            EffectScene* node;
            if (init->mFirst >= 0) {
                node = SchedNode_FetchByIndex(init->mFirst);
                init->mPrev = -1;
                init->mCur = init->mFirst;
                init->mNext = node->field_0x02;
                init->mPos = 0;
            } else {
                node = 0;
            }
            while (node) {
                ((EffectScene*)(void*)node)->EffFxRenderSceneQuad(arg);
                if (init->mNext >= 0) {
                    init->mPrev = init->mCur;
                    init->mCur = init->mNext;
                    node = SchedNode_FetchByIndex(init->mNext);
                    init->mNext = node->field_0x02;
                    init->mPos += 1;
                } else {
                    node = 0;
                }
            }
        }
        break;
    }
    }
    if (init->mSwapCache != 0) {
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        init->mSwapCache = 0;
    }
    ((FogPushFn)pushEffectFog)(1);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
}


// Target 2 (us-804d92b0): near-twin of EffFxPushPolyPass. Same GX pass but uses
// a palette array for POS vertex data, no position matrix load, and table
// based blends.
void EffectNode::EffFxPushPalettePass() {
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
    // Palette select: retail extracts bit 10 (0x0400) of the flag word and
    // materializes (bit != 0) as a 0/1 value before branching on it.
    u32 bit = (this->mOwner->flags1 >> 10) & 1;
    u32 cond = bit != 0;
    const u8* arr;
    if (cond) {
        arr = sEffectPosPalette1;
    } else {
        arr = sEffectPosPalette0;
    }
    GXSetArray(GX_VA_POS, (void*)arr, 3);
    void* q = this->mOwner->mColorData;
    u8 b = q ? *((u8*)q - 0x1c) : 0;
    if (b == 0) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient color: 4-word copy of the source block (retail uses lwz/stw),
        // scaled by the material factor then clamped into [B140, B14C].
        CScnVirtualLight* cs = this->mSchedule->field_0x10->mVirtualLight;
        ml::CCol4 s = *(ml::CCol4*)cs->field_0xAC;
        void* q2 = this->mOwner->mColorData;
        f32 f7 = q2 ? *(f32*)((u8*)q2 - 4) : 0.9f;
        f32 d[4];
        d[0] = s.r * f7;
        d[1] = s.g * f7;
        d[2] = s.b * f7;
        d[3] = s.a;
        f32 c[4];
        c[0] = d[0] * 2.0f;
        c[1] = d[1] * 2.0f;
        c[2] = d[2] * 2.0f;
        c[3] = d[3];
        if (c[0] > 1.0f) c[0] = 1.0f;
        else if (c[0] < 0.0f) c[0] = 0.0f;
        if (c[1] > 1.0f) c[1] = 1.0f;
        else if (c[1] < 0.0f) c[1] = 0.0f;
        if (c[2] > 1.0f) c[2] = 1.0f;
        else if (c[2] < 0.0f) c[2] = 0.0f;
        if (c[3] > 1.0f) c[3] = 1.0f;
        else if (c[3] < 0.0f) c[3] = 0.0f;
        GXColor col;
        col.r = (u8)(s32)(255.0f * c[0]);
        col.g = (u8)(s32)(255.0f * c[1]);
        col.b = (u8)(s32)(255.0f * c[2]);
        col.a = (u8)(s32)(255.0f * c[3]);
        GXSetChanAmbColor(GX_COLOR0A0, col);
        GXSetChanAmbColor(GX_COLOR1A1, col);
    }
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x21, GX_FALSE, 0x7d);
    q = this->mOwner->mColorData;
    u16 b2 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    switch (b2) {
    case 0: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case 1: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case 2: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case 3: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    s32 swapMode = this->mSchedule->field_0x5c;
    if (this->mSwapCache != swapMode) {
        switch (swapMode) {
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
        default:
            GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
            break;
        }
        this->mSwapCache = swapMode;
    }
    q = this->mOwner->mColorData;
    u16 dd0 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    // Retail booleanizes each bit test (extrwi/neg/or/srwi.) before branching.
    // extrwi 1,20 = bit 10; extrwi 1,25 = bit 5.
    u32 b20 = (this->mOwner->flags1 >> 10) & 1;
    u32 c20 = b20 != 0;
    s32 bfl = 0;
    if (dd0 == 0 && !c20) bfl = 1;
    u32 b25 = (this->mOwner->flags1 >> 5) & 1;
    u32 c25 = b25 != 0;
    s32 tp = 0;
    if (bfl && !c25) tp = 1;
    pushEffectFog(tp, bfl);
    EffFxResetPlacerColors();
}

// Target 2 (us-804d98d8): push GX state for a polygon/material pass.
// Sets vertex descs + channel control + ambient color + tex coord gen + blend
// and TEV swap tables selected by the active sub-mode, then runs the shared
// texture/finalize helpers.
void EffectNode::EffFxPushPolyPass() {
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    void* q = this->mOwner->mColorData;
    u8 b = q ? *((u8*)q - 0x1c) : 0;
    if (b == 0) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient color: word-copy of the source RGBA block, scaled by the
        // material factor and the B148 gain, then clamped into [B140, B14C].
        CScnVirtualLight* cs = this->mSchedule->field_0x10->mVirtualLight;
        ml::CCol4 src = *(ml::CCol4*)cs->field_0xAC;
        void* q2 = this->mOwner->mColorData;
        f32 factor = q2 ? *(f32*)((u8*)q2 - 4) : 0.9f;
        ml::CCol4 mult;
        ml::CCol4 scaled(src.r * factor, src.g * factor, src.b * factor, src.a);
        mult.set(scaled.r * 2.0f, scaled.g * 2.0f,
                 scaled.b * 2.0f, scaled.a);
        ml::CCol4 c = mult;
        c.clamp(0.0f, 1.0f);
        GXColor col;
        col.r = (u8)(s32)(255.0f * c.r);
        col.g = (u8)(s32)(255.0f * c.g);
        col.b = (u8)(s32)(255.0f * c.b);
        col.a = (u8)(s32)(255.0f * c.a);
        GXSetChanAmbColor(GX_COLOR0A0, col);
        GXSetChanAmbColor(GX_COLOR1A1, col);
    }
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1e, GX_FALSE, 0x7d);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, 0x21, GX_FALSE, 0x7d);
    CScnCameraItem* m =
        (CScnCameraItem*)this->mSchedule->field_0x10->findCamera(-1);
    GXLoadPosMtxImm(m->mMtx, 0);
    q = this->mOwner->mColorData;
    u16 b2 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    switch (b2) {
    case 0: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case 1: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case 2: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case 3: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    s32 swapMode = this->mSchedule->field_0x5c;
    if (this->mSwapCache != swapMode) {
        switch (swapMode) {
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
        this->mSwapCache = swapMode;
    }
    CEffectObj* mat = this->mOwner;
    q = mat->mColorData;
    s32 tp = 0;
    s32 bfl = 0;
    u16 dd0 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    if (dd0 == 0 && !((mat->flags1 >> 11) & 1)) bfl = 1;
    if (bfl && !((mat->flags1 >> 6) & 1)) tp = 1;
    pushEffectFog(tp, bfl);
    EffFxResetPlacerColors();
}

// Target 8: us-804d9ebc - attach node list entry by index.
EffectScene* EffectNode::EffFxFetchHeadNode() {
    s32 idx = this->mFirst;
    if (idx >= 0) {
        EffectScene* node = SchedNode_FetchByIndex(idx);
        this->mPrev = -1;
        this->mCur = this->mFirst;
        this->mNext = node->field_0x02;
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
        this->mNext = node->field_0x02;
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
        last->field_0x02 = (s16)v;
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
        nodeA->field_0x02 = nodeB->field_0x02;
        this->mNext = nodeB->field_0x02;
        SchedNode_ReleaseHandle(this->mCur);
        this->mCur = this->mPrev;
    } else {
        EffectScene* node = SchedNode_FetchByIndex(this->mCur);
        s16 next = node->field_0x02;
        this->mNext = next;
        this->mFirst = next;
        SchedNode_ReleaseHandle(this->mCur);
        this->mCur = -1;
    }
    if (this->mCount > 0) this->mCount -= 1;
}


// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.rodata] 0x80524500-0x80524530 (0x30): palette arrays (raw retail bytes).
extern "C" const u8 sEffectPosPalette0[32] = {
    0xFF,0x01,0x00,0x01, 0x01,0x00,0x01,0xFF, 0x00,0xFF,0xFF,0x00,
    0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,
};
extern "C" const u8 sEffectPosPalette1[16] = {
    0xFF,0xFF,0x00,0x01, 0xFF,0x00,0x01,0x01, 0x00,0xFF,0x01,0x00,
    0x00,0x00,0x00,0x00,
};

