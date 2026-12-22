#pragma once

#include <types.h>

struct Vec;
struct EffectScene; // pooled chain element (EffectScene.hpp)
struct EffSrc3; // effect spawn source (defined in effect/code_804CC2B8.cpp)
struct CSchedule;
struct CEffectObj;

// Effect node-chain head embedded in CEffectObj (+0x24): an index-linked list
// of pooled EffectScene elements (SchedNode_FetchByIndex) plus a cursor.
struct EffectNode {
    s16 mPrev;             // 0x00: cursor: element before mCur (-1 at the head)
    s16 mCur;              // 0x02: cursor: current element
    s16 mNext;             // 0x04: cursor: element after mCur (-1 at the end)
    s16 mFirst;            // 0x06: first element (-1 = empty)
    s16 mLast;             // 0x08: last element
    s16 mCount;            // 0x0a: element count
    s16 mPos;              // 0x0c: cursor position
    CSchedule* mSchedule;  // 0x10: owning schedule (render scene + TEV swap index)
    CEffectObj* mOwner;    // 0x14: effect object that embeds this head
    s32 mSwapCache;        // 0x18: TEV swap index last loaded by the render dispatch
    void EffFxInitNodeHead();
    void EffFxStoreNodeParams(CSchedule* sched, CEffectObj* owner);
    void EffFxReleaseNodeChain();
    EffectScene* EffFxStepNextNode();
    EffectScene* EffFxFetchHeadNode();
    void EffFxProcessNodeChain();
    void EffFxAppendChainNode(const EffSrc3* src);
    void EffFxUnlinkChainNode();

    // GX material passes run by the render dispatch before a chain is drawn.
    void EffFxPushPolyPass();
    void EffFxPushPalettePass();
    void renderDispatch(void* arg);
};
