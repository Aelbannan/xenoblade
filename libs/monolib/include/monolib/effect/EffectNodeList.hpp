#pragma once

#include <types.h>

struct CResEntry;
struct EffectNode; // pooled chain element (EffectNode.hpp)
struct CSchedule;
struct CEffectObj;

// What a new node is made from (EffectNode::init). (name-guess)
struct EffectNodeInit {
    CSchedule* mSchedule;
    CEffectObj* mOwner; // effect object the node belongs to
    s16 mParentIndex; // pool index of the node to spawn from (-1 = none)
    u8 mIsSecond;  // 1: second node of a pair
};

// Effect node-chain head embedded in CEffectObj (+0x24): an index-linked list
// of pooled EffectNode elements (SchedNode_FetchByIndex) plus a cursor.
struct EffectNodeList {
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
    void initNodeHead();
    void storeNodeParams(CSchedule* sched, CEffectObj* owner);
    void releaseNodeChain();
    EffectNode* stepNextNode();
    EffectNode* fetchHeadNode();
    void setSwapMode(s32 mode);
    // Steps the curves of the nodes and drops those that have ended, then in a second pass their times.
    void stepAnims(f32 delta);
    void stepTimes();
    s32 detachChildren(const EffectNode* target);
    void appendChainNode(const EffectNodeInit* src);
    void unlinkChainNode();

    // GX material passes run by the render dispatch before a chain is drawn.
    void pushPolyPass();
    void pushPalettePass();
    void renderDispatch(CResEntry* res);
};
