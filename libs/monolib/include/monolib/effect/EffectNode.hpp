#pragma once

#include <types.h>

struct Vec;
struct EffSrc3; // effect spawn source (defined in effect/code_804CC2B8.cpp)

// Effect node chain head / node record used by the effect system. The first
// 0x1C bytes are shared by the embedded head in CEffectObj and the pooled
// nodes fetched by SchedNode_FetchByIndex.
struct EffectNode {
    s16 field_0x00;
    s16 field_0x02;
    s16 field_0x04;
    s16 field_0x06;
    s16 field_0x08;
    s16 field_0x0a;
    s16 field_0x0c;
    u8 pad_0x0e[0x10 - 0x0e];
    f32 mTime; // 0x10: name-guess: per-node accumulated time read by EffObj_EmitUpdate
    u8 pad_0x14[0x18 - 0x14];
    u32 field_0x18;
    void EffFxReleaseNodeChain();
    EffectNode* EffFxStepNextNode();
    EffectNode* EffFxFetchHeadNode();
    void EffFxProcessNodeChain();
    void EffFxAppendChainNode(const EffSrc3* src);
    void EffFxUnlinkChainNode();

    // Render-dispatch targets per render type (code_804CC2B8).
    void EffFxRenderType8Trail(void* arg);
    void EffFxRenderTypeCWalk(void* res);
    void EffFxRenderType5Walk(void* res);
    void EffFxRenderType6Walk(void* res);
    void EffFxRenderType4Walk(void* res);
    void EffFxRenderType7Walk(void* res);
    s32 EffFxProjectWorldToScreen(Vec* outA, Vec* outB);
};

// Target 5 initializer layout: 0x18 is written as a raw int here, though other
// functions read 0x18 as a float (type-punned offset).
struct EffectInit {
    s16 field_0x00;
    s16 field_0x02;
    s16 field_0x04;
    s16 field_0x06;
    s16 field_0x08;
    s16 field_0x0a;
    s16 field_0x0c;
    u8 pad_0x0e[0x10 - 0x0e];
    u32 field_0x10;
    u32 field_0x14;
    u32 field_0x18;
    void EffFxInitNodeHead();
};

// Effect struct - partial layout; only fields accessed by matching functions
// are declared. The struct is large (~0x338 bytes).
struct EffectStruct {
    s16 field_0x00;
    s16 field_0x02;
    s16 field_0x04;
    u16 field_0x06; // flags/bitfield
    u32 field_0x08; // pointer (signalled object)
    u32 field_0x0c;
    u32 field_0x10; // also used as float via type punning
    u32 field_0x14;
    f32 field_0x18;
    f32 field_0x1c;
    u8 pad_0x20[0x328 - 0x20];
    void* field_0x328;
    void* field_0x32c;
    void* field_0x330;
    void* field_0x334;
    void EffFxStoreNodeParams(u32 a, u32 b);
};

// Effect-scene flag word (0x06) view: bit 15 is the master enable.
struct EffectSceneFlags {
    u16 b15 : 1;   // 0x8000
    u16 : 15;
};

// Target 6: signed-ordered node view (same address as EffectNode but field_0x06
// read unsigned for the bit tests).
struct Vend {
    s16 field_0x00;
    s16 field_0x02;
    s16 field_0x04;
    u16 field_0x06;
};
