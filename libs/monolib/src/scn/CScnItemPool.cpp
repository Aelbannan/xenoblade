// Scene item pool (monolib/scn/CScnItemPool.hpp).
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnRoot.hpp"
#include <harness_catalog.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/CScnItemCameraNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/util/reslist.hpp"

// Emit the weak reslist<CScnItem*> dtors and vtables here (retail keeps them in
// this TU); the pool ctor calls the reslist ctor out of line.
template reslist<CScnItem*>::~reslist();

// The pool's list helpers below are the out-of-line reslist/iterator
// operations of this TU (-inline noauto keeps each one a call).

u32 CScnItemPool_getListCapacity(CScnItemList* list) { return list->mCapacity; }
u16 CScnItemPool_getItemKind(CScnItem* item) { return item->mType; }
// retail CALLS this from CScnItemPool::releaseItemByKind's kind-1 branch instead of
// folding the field load into the caller (-inline noauto).
CScnRoot* CScnItemPool_resolveScene(CScn* scene) { return scene->mRoot; }
CScnItem** CScnItemPool_getItemPtr(CScnItemNode** iter) { return &(*iter)->mItem; }
// CScnItemPool_pushItemToList: push an item pointer onto the reslist ring. Finds the first
// free slot (a node whose mNext is null), stores the item through the guarded
// setItem pattern, and links the node onto the ring. The setItem try/catch
// forces the retail frame marker (mr r31,r1 / stw r1) - same shape as
// ScheduleList.cpp SchedList_AddItem.
void CScnItemPool_pushItemToList(CScnItemList* list, CScnItem** item) {
    int i;
    int byteOff;
    CScnItemNode* temp;
    int capacity;
    CScnItemNode* sentinel;
    sentinel = list->mStartNodePtr;
    capacity = list->mCapacity;
    for (i = 0, byteOff = 0; i < capacity; i++) {
        if (*(CScnItemNode**)((u8*)list->mList + byteOff) == 0) {
            break;
        }
        byteOff += 12;
    }
    temp = &list->mList[i];
    {
        CScnItem** itemPtr = &temp->mItem;
        if (itemPtr != 0) {
            try {
                *itemPtr = *item;
            } catch (...) {
                throw;
            }
        }
    }
    temp->mNext = sentinel;
    temp->mPrev = sentinel->mPrev;
    sentinel->mPrev->mNext = temp;
    sentinel->mPrev = temp;
}
void CScnItemPool_getStartNode(CScnItemNode** dst, const CScnItemList* list) { *dst = list->mStartNodePtr; }
CScnItemList* CScnItemPool::lookupSubPool(int kind) {
    switch (kind) {
    case 1:
        return &mList0C;
    case 2:
        return &mList2C;
    case 3:
        return &mList4C;
    case 4:
        return &mList6C;
    case 5:
        return &mList8C;
    default:
        return nullptr;
    }
}
CScnItemList* CScnItemPool::getSubPoolForKind(s32 kind) {
    switch (kind) {
    case 1: return &mList0C;
    case 2: return &mList2C;
    case 3: return &mList4C;
    case 4: return &mList6C;
    case 5: return &mList8C;
    default: return nullptr;
    }
}

// CScnItemPool::releaseItemByKind: releases `item` from the pool per its kind.
//  kind 1 (model): the scene root (CScnItemPool_resolveScene) drops the item's id (RemoveId);
//          vfuncCC(); simSetFlag2OnTree(model, 0); recycle onto sub-pool 0xAC
//          via CScnItemPool_pushItemToList (deleted by cleanupACList after the frame).
//  kind 2 (anim): destroy in place; clear small-slot flag at (item-mSlotsD0)/0x58.
//  kind 4 (camera): destroy in place; clear big-slot flag at (item-mSlotsD8)/0x3A8.
//  other:  delete item.
void CScnItemPool::releaseItemByKind(CScnItem* item) {
    if (CScnItemPool_getItemKind(item) == 1) {
        CScnItemPool_resolveScene(mScene)->RemoveId((u32)item);
        static_cast<CScnItemModel*>(item)->vfuncCC();
        simSetFlag2OnTree(static_cast<CScnItemModel*>(item), 0);
        CScnItemPool_pushItemToList(&mListAC, &item);
    } else if (CScnItemPool_getItemKind(item) == 2) {
        item->~CScnItem();
        mFlagsCC[((u32)item - (u32)mSlotsD0) / 0x58] = 0;
    } else if (CScnItemPool_getItemKind(item) == 4) {
        item->~CScnItem();
        mFlagsD4[((u32)item - (u32)mSlotsD8) / 0x3A8] = 0;
    } else {
        if (item != nullptr) {
            delete item;
        }
    }
}
// us-80490a08: walks the singly-linked list, advancing *iter until a node
// equals *end or holds *item; returns it via *out.
void CScnItemPool_findNodeByKey(CScnItemNode** out, CScnItemNode** iter,
                   CScnItemNode** end, CScnItem** item) {
    CScnItemNode* node;
    while ((node = *iter) != *end && node->mItem != *item) {
        *iter = node->mNext;
    }
    *out = node;
}
void CScnItemPool_advanceIter(CScnItemNode** iter) { *iter = (*iter)->mNext; }
u32 CScnItemPool_nodesNotEqual(CScnItemNode** a, CScnItemNode** b) { return *a != *b; }
void CScnItemPool_getHeadNode(CScnItemNode** dst, const CScnItemList* list) { *dst = list->mStartNodePtr->mNext; }
u32 CScnItemPool_nodesEqual(CScnItemNode** a, CScnItemNode** b) { return *a == *b; }
CScnItemNode** CScnItemPool_copyNodePtr(CScnItemNode** dst, CScnItemNode** src) { *dst = *src; return dst; }
// us-80490aa8: unlinks the node at *iter from the list, clears its mNext,
// and returns the following node via *out.
void CScnItemPool_unlinkNode(CScnItemNode** out, CScnItemList* list, CScnItemNode** iter) {
    CScnItemNode* node = *iter;
    CScnItemNode* b = node->mNext;
    CScnItemNode* a = node->mPrev;
    a->mNext = b;
    b->mPrev = a;
    node = *iter;
    node->mNext = 0;
    *out = b;
}
// CScnItemPool::unlinkAndReleaseItem: unlinks the node holding `item` from the sub-pool selected by
// the item's kind, then hands the item to releaseItemByKind.
// Returns 1 when the item was found and unlinked, 0 otherwise.
// retail CALLS this from releaseItemByKey instead of inlining the whole
// sub-pool walk (C690/C698/CA34/C750 cascade) into the caller.
bool CScnItemPool::unlinkAndReleaseItem(CScnItem* item) {
    u16 kind = CScnItemPool_getItemKind(item);
    CScnItemList* list = lookupSubPool(kind);
    CScnItemNode* found;     // sp+0x20
    CScnItemNode* node;      // sp+0x1c
    CScnItemNode* sentinel;  // sp+0x18
    CScnItemNode* sentinel2; // sp+0x14
    CScnItemNode* out;       // sp+0x10
    CScnItemNode* tmp;       // sp+0x0c
    CScnItemPool_getStartNode(&sentinel, list);
    CScnItemPool_getHeadNode(&node, list);
    CScnItemPool_findNodeByKey(&found, &node, &sentinel, &item);
    CScnItemPool_getStartNode(&sentinel2, list);
    if (CScnItemPool_nodesEqual(&found, &sentinel2) != 0) {
        return 0;
    }
    CScnItemPool_unlinkNode(&out, list, CScnItemPool_copyNodePtr(&tmp, &found));
    releaseItemByKind(item);
    return 1;
}
// CScnItemPool::drainSubPool: drains the sub-pool selected by `kind` (0 = none), unlinking
// the head node and handing each item to releaseItemByKind.
void CScnItemPool::drainSubPool(int kind) {
    if (kind != 0) {
        CScnItemList* list = lookupSubPool(kind);
        CScnItemNode* itemNode;  // sp+0x18
        CScnItemNode* out;       // sp+0x14
        CScnItemNode* unlink;    // sp+0x10
        CScnItemNode* node;      // sp+0x0c
        CScnItemNode* sentinel;  // sp+0x08
        while ((CScnItemPool_getStartNode(&sentinel, list),
                CScnItemPool_getHeadNode(&node, list),
                CScnItemPool_nodesNotEqual(&node, &sentinel)) != 0) {
            CScnItemPool_getHeadNode(&itemNode, list);
            CScnItem* item = *CScnItemPool_getItemPtr(&itemNode);
            CScnItemPool_getHeadNode(&unlink, list);
            CScnItemPool_unlinkNode(&out, list, &unlink);
            releaseItemByKind(item);
        }
    }
}
// CScnItemPool::releaseItemByKey: walks the model list (mList0C) asking each model for its
// effect-act owner; the model whose owner is `act` goes to unlinkAndReleaseItem.
void CScnItemPool::releaseItemByKey(IEffectAct* act) {
    CScnItemNode* node;
    CScnItemNode* sentinel;
    CScnItemPool_getHeadNode(&node, &mList0C);
    while ((CScnItemPool_getStartNode(&sentinel, &mList0C),
            CScnItemPool_nodesNotEqual(&node, &sentinel)) != 0) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*CScnItemPool_getItemPtr(&node));
        IEffectAct* itemAct = model->vfuncA8();
        if (itemAct == act) {
            unlinkAndReleaseItem(*CScnItemPool_getItemPtr(&node));
            break;
        }
        CScnItemPool_advanceIter(&node);
    }
}
// CScnItemPool::forEachSetLeafAnimTag: iterates the model list and calls simSetLeafAnimTag
// on each model, forwarding the anim item being destroyed.
void CScnItemPool::forEachSetLeafAnimTag(CScnItemAnim* anim) {
    CScnItemNode* iter;
    CScnItemNode* sentinel;
    CScnItemPool_getHeadNode(&iter, &mList0C);
    while ((CScnItemPool_getStartNode(&sentinel, &mList0C),
            CScnItemPool_nodesNotEqual(&iter, &sentinel)) != 0) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*CScnItemPool_getItemPtr(&iter));
        simSetLeafAnimTag(model, anim);
        CScnItemPool_advanceIter(&iter);
    }
}
// CScnItemPool::forEachClearNodeRefs: iterates the model list and calls simClearNodeRefs on
// each model, forwarding the model being destroyed.
void CScnItemPool::forEachClearNodeRefs(CScnItemModel* node) {
    CScnItemNode* iter;
    CScnItemNode* sentinel;
    CScnItemPool_getHeadNode(&iter, &mList0C);
    while ((CScnItemPool_getStartNode(&sentinel, &mList0C),
            CScnItemPool_nodesNotEqual(&iter, &sentinel)) != 0) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*CScnItemPool_getItemPtr(&iter));
        simClearNodeRefs(model, node);
        CScnItemPool_advanceIter(&iter);
    }
}
// CScnItemPool::drainAllSubPools: drains the six sub-pools (kind 0..5).
// retail CALLS this from __dt__12CScnItemPoolFv instead of flattening its
// drain loop into the dtor.
void CScnItemPool::drainAllSubPools() {
    for (int i = 0; i < 6; i++) {
        drainSubPool((u16)i);
    }
}
// CScnItemPool_initIter: iterator default-construct helper (empty in retail).
// retail CALLS this empty function rather than folding it away.
void CScnItemPool_initIter(CScnItemNode** iter) {}
// CScnItemPool_copyIter: copy a node pointer through a stack slot.
// retail CALLS this from CScnItemPool::applyAll (twice) instead of
// inlining the load/store body into the caller.
void CScnItemPool_copyIter(CScnItemNode** dst, CScnItemNode** src) { *dst = *src; }

// CScnItemPool::applyAll: walks the model list and calls apply() on each
// item. The walk advances through a copied iterator so the item is read from
// the pre-advance node; the sentinel refresh stays in the loop condition
// (comma-operator form) to match the retail test-at-bottom shape.
void CScnItemPool::applyAll() {
    CScnItemNode* iter;
    CScnItemNode* node;
    CScnItemNode* sentinel;
    CScnItemPool_initIter(&iter);
    CScnItemPool_getHeadNode(&node, &mList0C);
    while ((CScnItemPool_getStartNode(&sentinel, &mList0C),
            CScnItemPool_nodesNotEqual(&node, &sentinel)) != 0) {
        CScnItemPool_copyIter(&iter, &node);
        CScnItemPool_advanceIter(&iter);
        CScnItem* item = *CScnItemPool_getItemPtr(&node);
        item->apply();
        CScnItemPool_copyIter(&node, &iter);
    }
}

// CScnItemPool_initNodeArray: (re)initializes a sub-pool's node array: allocates `count`
// nodes from MemManager, clears every node's mNext (the free marker used by
// CScnItemPool_pushItemToList), and records the capacity.
// retail CALLS this from __ct__12CScnItemPoolFP4CScnUlUlUlUlUl (x6) instead of
// flattening the allocation loop into the constructor.
void CScnItemPool_initNodeArray(CScnItemList* subPool, u32 handle, int count) {
    subPool->mList = (CScnItemNode*)mtl::MemManager::allocate_array((u32)count * 0xC, handle);
    for (int i = 0; i < count; i++) {
        subPool->mList[i].mNext = nullptr;
    }
    subPool->mCapacity = count;
}

// us-8049056c: forwards (list, &slot) to CScnItemPool_pushItemToList with the item stored
// in a stack slot. The pool argument is unused (retail copies r4 into r3 for the call).
// retail CALLS this forwarder from registerOtherList instead of
// inlining the body (and its CScnItemPool_pushItemToList tail call) into the caller.
void CScnItemPool_pushOtherToList(CScnItemPool* pool, CScnItemList* list, CScnItem* item) {
    CScnItem* slot = item;
    CScnItemPool_pushItemToList(list, &slot);
}
// CScnItemPool_countListNodes: node count of the list (sentinel walk).
// Declare cur BEFORE end so end's vreg is born after cur's -- the
// loop-invariant end takes the higher scratch r5 (retail lwz r5,4(r3)).
// retail CALLS this helper from hasFreeSlot instead of inlining
// the same-TU body into the caller (19-structural residual).
u32 CScnItemPool_countListNodes(CScnItemList* list) {
    CScnItemNode* cur;
    CScnItemNode* end = list->mStartNodePtr;
    cur = end->mNext;
    u32 count = 0;
    while (cur != end) {
        cur = cur->mNext;
        count++;
    }
    return count;
}
// CScnItemPool::hasFreeSlot: returns 1 when the sub-pool selected by `kind` still has
// free slots (mCapacity > current size). The comparison result is returned
// directly, so MWCC emits the branchless xor/cntlzw/slw/srwi test.
u32 CScnItemPool::hasFreeSlot(s32 kind) {
    CScnItemList* list = getSubPoolForKind(kind);
    u32 size = CScnItemPool_countListNodes(list);
    u32 cap = CScnItemPool_getListCapacity(list);
    return cap > size;
}
// CScnItemPool::registerOtherList: links `item` into the sub-pool selected by its kind,
// then reports success. Every caller passes a key in r5; retail never reads it.
u32 CScnItemPool::registerOtherList(CScnItem* item, u32 key) {
    u16 kind = CScnItemPool_getItemKind(item);
    CScnItemList* slot = lookupSubPool(kind);
    CScnItemPool_pushOtherToList(this, slot, item);
    return 1;
}
// CScnItemPool::allocBigSlot: allocates a free camera slot (flags at 0xD4,
// 0x3A8-byte slots at 0xD8), marking its flag. Returns the slot, or null when
// the pool is full.
CScnItemCameraNw4r* CScnItemPool::allocBigSlot() {
    u32 i = 0;
    while (i < CScnItemPool_getListCapacity(&mList6C)) {
        if (mFlagsD4[i] == 0) {
            mFlagsD4[i] = 1;
            return &mSlotsD8[i];
        }
        i++;
    }
    return 0;
}
// CScnItemPool::allocSmallSlot: allocates a free anim slot, marks its flag and
// returns the slot, or null when the pool is full.
CScnItemAnim* CScnItemPool::allocSmallSlot() {
    u32 i = 0;
    while (i < CScnItemPool_getListCapacity(&mList2C)) {
        if (mFlagsCC[i] == 0) {
            mFlagsCC[i] = 1;
            return &mSlotsD0[i];
        }
        i++;
    }
    return 0;
}
// CScnItemPool::updateItemD0 - iterates the model list and calls each
// model's vfuncD0. The comma-condition keeps the sentinel refresh
// (CScnItemPool_getStartNode) before the loop test (CScnItemPool_nodesNotEqual)
// at the bottom of the loop, matching the retail test-at-bottom shape.
void CScnItemPool::updateItemD0() {
    CScnItemNode* iter;
    CScnItemNode* sentinel;
    CScnItemPool_getHeadNode(&iter, &mList0C);
    while ((CScnItemPool_getStartNode(&sentinel, &mList0C),
            CScnItemPool_nodesNotEqual(&iter, &sentinel)) != 0) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*CScnItemPool_getItemPtr(&iter));
        model->vfuncD0();
        CScnItemPool_advanceIter(&iter);
    }
}

// CScnItemPool::update - calls update() on every item of sub-pools 0x6C
// (cameras), 0x4C (lights) and 0x0C (models), in that order.
void CScnItemPool::update() {
    CScnItemNode* node1;      // sp+0x1c
    CScnItemNode* node2;      // sp+0x18
    CScnItemNode* node3;      // sp+0x14
    CScnItemNode* sentinel1;  // sp+0x10
    CScnItemNode* sentinel2;  // sp+0x0c
    CScnItemNode* sentinel3;  // sp+0x08
    CScnItemPool_getHeadNode(&node1, &mList6C);
    while ((CScnItemPool_getStartNode(&sentinel1, &mList6C),
            CScnItemPool_nodesNotEqual(&node1, &sentinel1)) != 0) {
        CScnItem* item = *CScnItemPool_getItemPtr(&node1);
        item->update();
        CScnItemPool_advanceIter(&node1);
    }
    CScnItemPool_getHeadNode(&node2, &mList4C);
    while ((CScnItemPool_getStartNode(&sentinel2, &mList4C),
            CScnItemPool_nodesNotEqual(&node2, &sentinel2)) != 0) {
        CScnItem* item = *CScnItemPool_getItemPtr(&node2);
        item->update();
        CScnItemPool_advanceIter(&node2);
    }
    CScnItemPool_getHeadNode(&node3, &mList0C);
    while ((CScnItemPool_getStartNode(&sentinel3, &mList0C),
            CScnItemPool_nodesNotEqual(&node3, &sentinel3)) != 0) {
        CScnItem* item = *CScnItemPool_getItemPtr(&node3);
        item->update();
        CScnItemPool_advanceIter(&node3);
    }
}

// __dt__8048C378: non-virtual teardown of a reslist sub-pool - unlinks all
// nodes, frees the mList node array (unless externally owned), and resets the
// capacity. The retail symbol is address-named, so this is written as an
// extern "C" free function (repo convention for __dt__8048xxxx symbols).
// retail CALLS this from __dt__12CScnItemPoolFv (x6) instead of flattening
// six copies of the teardown into the dtor.
extern "C" void __dt__8048C378(CScnItemList* list) {
    CScnItemNode* node = list->mStartNodePtr->mNext;
    CScnItemNode* sentinel;
    while (node != (sentinel = list->mStartNodePtr)) {
        CScnItemNode* cur = node;
        node = node->mNext;
        cur->mNext = nullptr;
    }
    sentinel->mNext = sentinel;
    list->mStartNodePtr->mPrev = list->mStartNodePtr;
    if (list->unk1C == false && list->mList != nullptr) {
        delete[] list->mList;
        list->mList = nullptr;
    }
    list->mCapacity = 0;
}
// viAfterDrawDone: CDeviceVICb override; a 4-byte tail call to cleanupACList.
// Reached through the compiler's @4@ thunk in the CDeviceVICb sub-vtable.
void CScnItemPool::viAfterDrawDone() { cleanupACList(); }

// __ct__12CScnItemPoolFv: complete-object constructor. The compiler runs the
// IWorkEvent/CDeviceVICb base ctors, stores both vtable groups, then
// constructs the six reslist sub-pools; the body allocates the node arrays
// and the slot pools.
// Retail calls the implicit IWorkEvent ctor out of line here (bl to the weak
// 0x10 __ct__10IWorkEventFv, kept in CMenuUpdate.o) while the reslist
// template code around it is expanded; the dtor likewise calls the inline
// ~IWorkEvent out of line, so the ctor/dtor pair is non-inlining.
#pragma dont_inline on  // noinline-ok: retail ctor/dtor call the implicit __ct__10IWorkEventFv / inline __dt__10IWorkEventFv out of line
CScnItemPool::CScnItemPool(CScn* scene, u32 cnt0C, u32 cnt2C, u32 cnt4C,
                           u32 cnt6C, u32 cnt8C)
    : mScene(scene) {
    mSubCountDC = 0;
    // Node-array init order matches retail: 0xC, 0x4C, 0x6C, 0x2C, 0x8C.
    CScnItemPool_initNodeArray(&mList0C, scene->getGroupHandle(), cnt0C);
    CScnItemPool_initNodeArray(&mList4C, scene->getGroupHandle(), cnt4C);
    CScnItemPool_initNodeArray(&mList6C, scene->getGroupHandle(), cnt6C);
    CScnItemPool_initNodeArray(&mList2C, scene->getGroupHandle(), cnt2C);
    CScnItemPool_initNodeArray(&mList8C, scene->getGroupHandle(), cnt8C);
    // Sub-pool 0xAC shares the 0xC node count.
    CScnItemPool_initNodeArray(&mListAC, scene->getGroupHandle(), cnt0C);
    mFlagsCC = (u8*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt2C, 4);
    mSlotsD0 = (CScnItemAnim*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt2C * 0x58, 4);
    memset(mFlagsCC, 0, cnt2C);
    mFlagsD4 = (u8*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt6C, 4);
    mSlotsD8 = (CScnItemCameraNw4r*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt6C * 0x3A8, 4);
    memset(mFlagsD4, 0, cnt6C);
}

// ~CScnItemPool: drains the pools, tears down each sub-list's node array and
// frees the slot pools; the compiler then destroys the reslist members (in
// reverse) and both bases.
CScnItemPool::~CScnItemPool() {
    drainAllSubPools();
    cleanupACList();
    __dt__8048C378(&mList0C);
    __dt__8048C378(&mList2C);
    __dt__8048C378(&mList4C);
    __dt__8048C378(&mList6C);
    __dt__8048C378(&mList8C);
    __dt__8048C378(&mListAC);
    if (mFlagsCC != nullptr) {
        mtl::MemManager::deallocate(mFlagsCC);
        mFlagsCC = nullptr;
    }
    if (mSlotsD0 != nullptr) {
        mtl::MemManager::deallocate(mSlotsD0);
        mSlotsD0 = nullptr;
    }
    if (mFlagsD4 != nullptr) {
        mtl::MemManager::deallocate(mFlagsD4);
        mFlagsD4 = nullptr;
    }
    if (mSlotsD8 != nullptr) {
        mtl::MemManager::deallocate(mSlotsD8);
        mSlotsD8 = nullptr;
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
// CScnItemPool::cleanupACList: drains the deferred-delete list at 0xAC, unlinking each
// node and deleting its item.
void CScnItemPool::cleanupACList() {
    CScnItemList* list = &mListAC;
    CScnItemNode* itemNode;  // sp+0x18
    CScnItemNode* out;       // sp+0x14
    CScnItemNode* unlink;    // sp+0x10
    CScnItemNode* node;      // sp+0x0c
    CScnItemNode* sentinel;  // sp+0x08
    while ((CScnItemPool_getStartNode(&sentinel, list),
            CScnItemPool_getHeadNode(&node, list),
            CScnItemPool_nodesNotEqual(&node, &sentinel)) != 0) {
        CScnItemPool_getHeadNode(&itemNode, list);
        CScnItem* item = *CScnItemPool_getItemPtr(&itemNode);
        CScnItemPool_getHeadNode(&unlink, list);
        CScnItemPool_unlinkNode(&out, list, &unlink);
        if (item != 0) {
            delete item;
        }
    }
}
