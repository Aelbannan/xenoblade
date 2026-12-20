// monolib/src/effect/code_804D3F60: effect node chains and the effect render
// dispatch (EffectInit/EffectNode walkers, RenderObj GX passes). Retail keeps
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

struct EffectScene;

// Entry points defined in code_804CC2B8.cpp.
void EffFxUpdateNodeToneLight(void* nodeptr, f32 f);
void EffFxResetPlacerColors();
void EffFxRenderSceneQuad(EffectScene* scene, void* res);
void EffFxRenderChainStrip(EffectScene* scene, s32 index);
void EffFxRenderType8Trail(EffectNode* node, void* arg);
void EffFxRenderTypeCWalk(EffectNode* node, void* res);
void EffFxRenderType6Walk(EffectNode* node, void* res);
void EffFxRenderType4Walk(EffectNode* node, void* res);
void EffFxRenderType7Walk(EffectNode* node, void* res);
void EffFxRenderType5Walk(EffectNode* node, void* res);
void EffFxAccumNodeWeight(EffectStruct* effectStruct);


// Target 5: us-804d80d4
void EffectInit::EffFxInitNodeHead() {
    this->field_0x06 = -1;
    this->field_0x08 = -1;
    this->field_0x0a = 0;
    this->field_0x00 = 0;
    this->field_0x02 = 0;
    this->field_0x04 = 0;
    this->field_0x0c = 0;
    this->field_0x10 = 0;
    this->field_0x14 = 0;
    this->field_0x18 = 0;
}

// Target 10: us-804d8108 - walk the node chain by index, releasing each node,
// then clear the head list. old is declared before idx so it takes the higher
// saved register (retail: old in r31, idx in r30).
void EffectNode::EffFxReleaseNodeChain() {
    s32 old = 0;
    s32 idx = this->field_0x06;
    while (idx >= 0) {
        old = idx;
        EffectNode* node = SchedNode_FetchByIndex(idx);
        idx = node->field_0x02;
        SchedNode_ReleaseHandle((s16)old);
    }
    this->field_0x06 = -1;
    this->field_0x08 = -1;
    this->field_0x0a = 0;
    this->field_0x0c = 0;
    this->field_0x18 = 0;
}


// Target 1: us-804d8184 - simple setter: stores two params at offsets 0x10/0x14
void EffectStruct::EffFxStoreNodeParams(u32 a, u32 b) {
    this->field_0x10 = a;
    this->field_0x14 = b;
}

// Effect head layout (EffectInit/EffectNode head as seen by the render passes):
// 0x10 holds the scene/matrix holder, 0x14 the render material/type record,
// 0x18 the TEV swap-table cache.
struct RenderMat {
    s32 field_0x00;             // render type id (switch in EffFxRenderDispatch)
    s32 field_0x04;             // sub-mode (selects the default render helper)
    u8 pad_0x08[0x1c - 0x08];
    u16 field_0x1c;             // flags bitfield
    u8 pad_0x1e[0x114 - 0x1e];
    u8* field_0x114;          // material data block (byte-read via u8* casts at -0x1c/-4)
};
struct MtxHolder {
    u8 pad_0x00[0x10];
    CScn* field_0x10;           // owning scene (camera + ambient-light source at +0x5C)
    u8 pad_0x14[0x5c - 0x14];
    s32 field_0x5c;             // tev swap index
};
struct RenderObj {
    u8 pad_0x00[0x10];
    MtxHolder* field_0x10;
    RenderMat* field_0x14;
    s32 field_0x18;
    void EffFxPushPolyPass();
    void EffFxPushPalettePass();
};

// pushEffectFog's retail reads only r3 (the fog toggle); the shared header
// declares a second unused param. Cast through a 1-arg pointer type so the
// call sites emit only `li r3, N` like retail.
typedef void (*FogPushFn)(int);

s32 EffFxFindLinkSlot(RenderObj* owner, const Vend* target);
void EffFxUnlinkChainNode(EffectNode* head);

// Target 4: walk the node chain updating each; advance via the step.
void func_804D401C(EffectNode* scene, f32 f) {
    EffectNode* node;
    if (scene->field_0x0a <= 0) return;
    EffectNode* head;
    if (scene->field_0x06 >= 0) {
        head = SchedNode_FetchByIndex(scene->field_0x06);
        scene->field_0x00 = -1;
        scene->field_0x02 = scene->field_0x06;
        scene->field_0x04 = head->field_0x02;
        scene->field_0x0c = 0;
    } else {
        head = 0;
    }
    node = head;
    f32 lim = 0.0f;
    while (node) {
        EffFxUpdateNodeToneLight(node, f);
        if (!(f <= lim)) {
            if (!((EffectSceneFlags*)&node->field_0x06)->b15) {
                if (EffFxFindLinkSlot((RenderObj*)scene, (Vend*)node)) {
                    EffFxUnlinkChainNode(scene);
                }
            }
        }
        EffectNode* next;
        if (scene->field_0x04 >= 0) {
            scene->field_0x00 = scene->field_0x02;
            scene->field_0x02 = scene->field_0x04;
            next = SchedNode_FetchByIndex(scene->field_0x04);
            scene->field_0x04 = next->field_0x02;
            scene->field_0x0c = (s16)(scene->field_0x0c + 1);
        } else {
            next = 0;
        }
        node = next;
    }
}

void EffectNode::EffFxProcessNodeChain() {
    if (this->field_0x0a <= 0) return;
    EffectNode* node;
    if (this->field_0x06 >= 0) {
        node = SchedNode_FetchByIndex(this->field_0x06);
        this->field_0x00 = -1;
        this->field_0x02 = this->field_0x06;
        this->field_0x04 = node->field_0x02;
        this->field_0x0c = 0;
    } else {
        node = 0;
    }
    f32 lim = 0.0f;
    while (node) {
        EffFxAccumNodeWeight((EffectStruct*)(void*)node);
        if (this->field_0x04 >= 0) {
            this->field_0x00 = this->field_0x02;
            this->field_0x02 = this->field_0x04;
            node = SchedNode_FetchByIndex(this->field_0x04);
            this->field_0x04 = node->field_0x02;
            this->field_0x0c += 1;
        } else {
            node = 0;
        }
    }
}

// Target 6: scan node slots for one matching the pattern in r28; return 0 if a
// candidate lacks the "linked" bit, else 1. Flag map: 0x2000 gate, 0x8000 slot
// busy, 0x0800 already-linked.
s32 EffFxFindLinkSlot(RenderObj* owner, const Vend* target) {
    if (!((owner->field_0x14->field_0x1c >> 13) & 1)) return 1;
    s32 result = 1;
    s16 i = 0;
    while ((s32)(s16)i < (s32)SchedNode_CountTotal()) {
        Vend* node = (Vend*)SchedNode_FetchByIndex(i);
        if (node) {
            u16 nf = node->field_0x06;
            if ((nf >> 15) & 1) {
                if (node->field_0x04 == target->field_0x00) {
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
void EffFxRenderDispatch(EffectInit* init, void* arg) {
    if (init->field_0x0a <= 0) return;
    GXClearVtxDesc();
    RenderMat* t = (RenderMat*)init->field_0x14;
    switch (t->field_0x00) {
    case 8: {
        ((RenderObj*)init)->EffFxPushPolyPass();
        EffectNode* node;
        if (init->field_0x06 >= 0) {
            node = SchedNode_FetchByIndex(init->field_0x06);
            init->field_0x00 = -1;
            init->field_0x02 = init->field_0x06;
            init->field_0x04 = node->field_0x02;
            init->field_0x0c = 0;
        } else {
            node = 0;
        }
        while (node) {
            EffFxRenderType8Trail(node, arg);
            if (init->field_0x04 >= 0) {
                init->field_0x00 = init->field_0x02;
                init->field_0x02 = init->field_0x04;
                node = SchedNode_FetchByIndex(init->field_0x04);
                init->field_0x04 = node->field_0x02;
                init->field_0x0c += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 0xc: {
        MtxHolder* mh = (MtxHolder*)init->field_0x10;
        s32 cache = init->field_0x18;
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
            init->field_0x18 = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectNode* node;
        if (init->field_0x06 >= 0) {
            node = SchedNode_FetchByIndex(init->field_0x06);
            init->field_0x00 = -1;
            init->field_0x02 = init->field_0x06;
            init->field_0x04 = node->field_0x02;
            init->field_0x0c = 0;
        } else {
            node = 0;
        }
        while (node) {
            EffFxRenderTypeCWalk(node, arg);
            if (init->field_0x04 >= 0) {
                init->field_0x00 = init->field_0x02;
                init->field_0x02 = init->field_0x04;
                node = SchedNode_FetchByIndex(init->field_0x04);
                init->field_0x04 = node->field_0x02;
                init->field_0x0c += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 5: {
        MtxHolder* mh = (MtxHolder*)init->field_0x10;
        s32 cache = init->field_0x18;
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
            init->field_0x18 = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectNode* node;
        if (init->field_0x06 >= 0) {
            node = SchedNode_FetchByIndex(init->field_0x06);
            init->field_0x00 = -1;
            init->field_0x02 = init->field_0x06;
            init->field_0x04 = node->field_0x02;
            init->field_0x0c = 0;
        } else {
            node = 0;
        }
        while (node) {
            EffFxRenderType5Walk(node, arg);
            if (init->field_0x04 >= 0) {
                init->field_0x00 = init->field_0x02;
                init->field_0x02 = init->field_0x04;
                node = SchedNode_FetchByIndex(init->field_0x04);
                init->field_0x04 = node->field_0x02;
                init->field_0x0c += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 6: {
        MtxHolder* mh = (MtxHolder*)init->field_0x10;
        s32 cache = init->field_0x18;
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
            init->field_0x18 = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectNode* node;
        if (init->field_0x06 >= 0) {
            node = SchedNode_FetchByIndex(init->field_0x06);
            init->field_0x00 = -1;
            init->field_0x02 = init->field_0x06;
            init->field_0x04 = node->field_0x02;
            init->field_0x0c = 0;
        } else {
            node = 0;
        }
        while (node) {
            EffFxRenderType6Walk(node, arg);
            if (init->field_0x04 >= 0) {
                init->field_0x00 = init->field_0x02;
                init->field_0x02 = init->field_0x04;
                node = SchedNode_FetchByIndex(init->field_0x04);
                init->field_0x04 = node->field_0x02;
                init->field_0x0c += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 4: {
        MtxHolder* mh = (MtxHolder*)init->field_0x10;
        s32 cache = init->field_0x18;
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
            init->field_0x18 = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectNode* node;
        if (init->field_0x06 >= 0) {
            node = SchedNode_FetchByIndex(init->field_0x06);
            init->field_0x00 = -1;
            init->field_0x02 = init->field_0x06;
            init->field_0x04 = node->field_0x02;
            init->field_0x0c = 0;
        } else {
            node = 0;
        }
        while (node) {
            EffFxRenderType4Walk(node, arg);
            if (init->field_0x04 >= 0) {
                init->field_0x00 = init->field_0x02;
                init->field_0x02 = init->field_0x04;
                node = SchedNode_FetchByIndex(init->field_0x04);
                init->field_0x04 = node->field_0x02;
                init->field_0x0c += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    case 7: {
        MtxHolder* mh = (MtxHolder*)init->field_0x10;
        s32 cache = init->field_0x18;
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
            init->field_0x18 = idx;
        }
        ((FogPushFn)pushEffectFog)(0);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
        EffFxResetPlacerColors();
        EffectNode* node;
        if (init->field_0x06 >= 0) {
            node = SchedNode_FetchByIndex(init->field_0x06);
            init->field_0x00 = -1;
            init->field_0x02 = init->field_0x06;
            init->field_0x04 = node->field_0x02;
            init->field_0x0c = 0;
        } else {
            node = 0;
        }
        while (node) {
            EffFxRenderType7Walk(node, arg);
            if (init->field_0x04 >= 0) {
                init->field_0x00 = init->field_0x02;
                init->field_0x02 = init->field_0x04;
                node = SchedNode_FetchByIndex(init->field_0x04);
                init->field_0x04 = node->field_0x02;
                init->field_0x0c += 1;
            } else {
                node = 0;
            }
        }
        break;
    }
    default: {
        if (t->field_0x04 == 5) {
            ((RenderObj*)init)->EffFxPushPolyPass();
            EffectNode* node;
            if (init->field_0x06 >= 0) {
                node = SchedNode_FetchByIndex(init->field_0x06);
                init->field_0x00 = -1;
                init->field_0x02 = init->field_0x06;
                init->field_0x04 = node->field_0x02;
                init->field_0x0c = 0;
            } else {
                node = 0;
            }
            if (node) {
                EffectNode* node2;
                if (init->field_0x06 >= 0) {
                    node2 = SchedNode_FetchByIndex(init->field_0x06);
                    init->field_0x00 = -1;
                    init->field_0x02 = init->field_0x06;
                    init->field_0x04 = node2->field_0x02;
                    init->field_0x0c = 0;
                } else {
                    node2 = 0;
                }
                EffFxRenderChainStrip((EffectScene*)(void*)node2, (s32)arg);
            }
        } else {
            ((RenderObj*)init)->EffFxPushPalettePass();
            EffectNode* node;
            if (init->field_0x06 >= 0) {
                node = SchedNode_FetchByIndex(init->field_0x06);
                init->field_0x00 = -1;
                init->field_0x02 = init->field_0x06;
                init->field_0x04 = node->field_0x02;
                init->field_0x0c = 0;
            } else {
                node = 0;
            }
            while (node) {
                EffFxRenderSceneQuad((EffectScene*)(void*)node, arg);
                if (init->field_0x04 >= 0) {
                    init->field_0x00 = init->field_0x02;
                    init->field_0x02 = init->field_0x04;
                    node = SchedNode_FetchByIndex(init->field_0x04);
                    init->field_0x04 = node->field_0x02;
                    init->field_0x0c += 1;
                } else {
                    node = 0;
                }
            }
        }
        break;
    }
    }
    if (init->field_0x18 != 0) {
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        init->field_0x18 = 0;
    }
    ((FogPushFn)pushEffectFog)(1);  // DEBT(callcast): retail name pushEffectFog__Fii has 2 params but callers set only r3; extra r4 is stale
}


// Target 2 (us-804d92b0): near-twin of EffFxPushPolyPass. Same GX pass but uses
// a palette array for POS vertex data, no position matrix load, and table
// based blends.
void RenderObj::EffFxPushPalettePass() {
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
    // Palette select: retail extracts bit 10 (0x0400) of the flag word and
    // materializes (bit != 0) as a 0/1 value before branching on it.
    u32 bit = (this->field_0x14->field_0x1c >> 10) & 1;
    u32 cond = bit != 0;
    const u8* arr;
    if (cond) {
        arr = sEffectPosPalette1;
    } else {
        arr = sEffectPosPalette0;
    }
    GXSetArray(GX_VA_POS, (void*)arr, 3);
    void* q = this->field_0x14->field_0x114;
    u8 b = q ? *(u8*)((u8*)q - 0x1c) : 0;
    if (b == 0) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient color: 4-word copy of the source block (retail uses lwz/stw),
        // scaled by the material factor then clamped into [B140, B14C].
        CScnVirtualLight* cs = this->field_0x10->field_0x10->mVirtualLight;
        ml::CCol4 s = *(ml::CCol4*)cs->field_0xAC;
        void* q2 = this->field_0x14->field_0x114;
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
    q = this->field_0x14->field_0x114;
    u16 b2 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    switch (b2) {
    case 0: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case 1: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case 2: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case 3: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    s32 swapMode = this->field_0x10->field_0x5c;
    if (this->field_0x18 != swapMode) {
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
        this->field_0x18 = swapMode;
    }
    q = this->field_0x14->field_0x114;
    u16 dd0 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    // Retail booleanizes each bit test (extrwi/neg/or/srwi.) before branching.
    // extrwi 1,20 = bit 10; extrwi 1,25 = bit 5.
    u32 b20 = (this->field_0x14->field_0x1c >> 10) & 1;
    u32 c20 = b20 != 0;
    s32 bfl = 0;
    if (dd0 == 0 && !c20) bfl = 1;
    u32 b25 = (this->field_0x14->field_0x1c >> 5) & 1;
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
void RenderObj::EffFxPushPolyPass() {
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    void* q = this->field_0x14->field_0x114;
    u8 b = q ? *(u8*)((u8*)q - 0x1c) : 0;
    if (b == 0) {
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanCtrl(GX_COLOR1A1, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
        // Ambient color: word-copy of the source RGBA block, scaled by the
        // material factor and the B148 gain, then clamped into [B140, B14C].
        CScnVirtualLight* cs = this->field_0x10->field_0x10->mVirtualLight;
        ml::CCol4 src = *(ml::CCol4*)cs->field_0xAC;
        void* q2 = this->field_0x14->field_0x114;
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
        (CScnCameraItem*)this->field_0x10->field_0x10->findCamera(-1);
    GXLoadPosMtxImm(m->mMtx, 0);
    q = this->field_0x14->field_0x114;
    u16 b2 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    switch (b2) {
    case 0: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); break;
    case 1: GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR); break;
    case 2: GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR); break;
    case 3: GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_CLEAR); break;
    }
    s32 swapMode = this->field_0x10->field_0x5c;
    if (this->field_0x18 != swapMode) {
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
        this->field_0x18 = swapMode;
    }
    RenderMat* mat = this->field_0x14;
    q = mat->field_0x114;
    s32 tp = 0;
    s32 bfl = 0;
    u16 dd0 = q ? *(u16*)((u8*)q - 0x1a) : 0;
    if (dd0 == 0 && !((mat->field_0x1c >> 11) & 1)) bfl = 1;
    if (bfl && !((mat->field_0x1c >> 6) & 1)) tp = 1;
    pushEffectFog(tp, bfl);
    EffFxResetPlacerColors();
}

// Target 8: us-804d9ebc - attach node list entry by index.
EffectNode* EffectNode::EffFxFetchHeadNode() {
    s32 idx = this->field_0x06;
    if (idx >= 0) {
        EffectNode* node = SchedNode_FetchByIndex(idx);
        this->field_0x00 = -1;
        this->field_0x02 = this->field_0x06;
        this->field_0x04 = node->field_0x02;
        this->field_0x0c = 0;
        return node;
    }
    return 0;
}

// Target 9: us-804d9f20 - step to next node slot.
EffectNode* EffectNode::EffFxStepNextNode() {
    s32 cur = this->field_0x04;
    if (cur >= 0) {
        this->field_0x00 = this->field_0x02;
        this->field_0x02 = cur;
        EffectNode* node = SchedNode_FetchByIndex(cur);
        this->field_0x04 = node->field_0x02;
        this->field_0x0c = this->field_0x0c + 1;
        return node;
    }
    return 0;
}

void EffectNode::EffFxAppendChainNode(const EffSrc3* src) {
    s32 v = SchedNode_ClaimActivate(src);
    if ((s16)v < 0) return;
    SchedNode_FetchByIndex((s16)v);
    if (this->field_0x06 >= 0) {
        EffectNode* last = SchedNode_FetchByIndex(this->field_0x08);
        last->field_0x02 = (s16)v;
        this->field_0x08 = (s16)v;
    } else {
        this->field_0x06 = (s16)v;
        this->field_0x08 = (s16)v;
    }
    this->field_0x0a += 1;
}

void EffFxUnlinkChainNode(EffectNode* head) {
    if (head->field_0x02 == head->field_0x08) {
        head->field_0x08 = head->field_0x00;
    }
    if (head->field_0x00 >= 0) {
        EffectNode* nodeA = SchedNode_FetchByIndex(head->field_0x00);
        EffectNode* nodeB = SchedNode_FetchByIndex(head->field_0x02);
        nodeA->field_0x02 = nodeB->field_0x02;
        head->field_0x04 = nodeB->field_0x02;
        SchedNode_ReleaseHandle(head->field_0x02);
        head->field_0x02 = head->field_0x00;
    } else {
        EffectNode* node = SchedNode_FetchByIndex(head->field_0x02);
        s16 next = node->field_0x02;
        head->field_0x04 = next;
        head->field_0x06 = next;
        SchedNode_ReleaseHandle(head->field_0x02);
        head->field_0x02 = -1;
    }
    if (head->field_0x0a > 0) head->field_0x0a -= 1;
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

