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

// Retail builds this TU without expanding the reslist and iterator members it
// uses: each is a call, emitted right after its first caller.
#pragma dont_inline on  // noinline-ok: retail calls every small helper of this TU out of line

// Defined after its first caller, registerOtherList.
u16 CScnItemPool_getItemKind(CScnItem* item);

CScnItemPool::CScnItemPool(CScn* scene, u32 cnt0C, u32 cnt2C, u32 cnt4C,
                           u32 cnt6C, u32 cnt8C)
    : mScene(scene) {
    mSubCountDC = 0;
    // Node-array init order matches retail: 0xC, 0x4C, 0x6C, 0x2C, 0x8C.
    mList0C.reserve(scene->getGroupHandle(), cnt0C);
    mList4C.reserve(scene->getGroupHandle(), cnt4C);
    mList6C.reserve(scene->getGroupHandle(), cnt6C);
    mList2C.reserve(scene->getGroupHandle(), cnt2C);
    mList8C.reserve(scene->getGroupHandle(), cnt8C);
    // Sub-pool 0xAC shares the 0xC node count.
    mListAC.reserve(scene->getGroupHandle(), cnt0C);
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
    mList0C.destroy();
    mList2C.destroy();
    mList4C.destroy();
    mList6C.destroy();
    mList8C.destroy();
    mListAC.destroy();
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

// CScnItemPool::allocSmallSlot: allocates a free anim slot, marks its flag and
// returns the slot, or null when the pool is full.
CScnItemAnim* CScnItemPool::allocSmallSlot() {
    u32 i = 0;
    while (i < mList2C.capacity()) {
        if (mFlagsCC[i] == 0) {
            mFlagsCC[i] = 1;
            return &mSlotsD0[i];
        }
        i++;
    }
    return 0;
}

// CScnItemPool::allocBigSlot: allocates a free camera slot (flags at 0xD4,
// 0x3A8-byte slots at 0xD8), marking its flag. Returns the slot, or null when
// the pool is full.
CScnItemCameraNw4r* CScnItemPool::allocBigSlot() {
    u32 i = 0;
    while (i < mList6C.capacity()) {
        if (mFlagsD4[i] == 0) {
            mFlagsD4[i] = 1;
            return &mSlotsD8[i];
        }
        i++;
    }
    return 0;
}

// CScnItemPool::pushToList: appends the item. `this` is unused.
void CScnItemPool::pushToList(CScnItemList* list, CScnItem* item) {
    list->push_back(item);
}

// CScnItemPool::hasFreeSlot: returns 1 when the sub-pool selected by `kind` still has
// free slots (mCapacity > current size). The comparison result is returned
// directly, so MWCC emits the branchless xor/cntlzw/slw/srwi test.
u32 CScnItemPool::hasFreeSlot(s32 kind) {
    CScnItemList* list = getSubPoolForKind(kind);
    u32 size = list->size();
    u32 cap = list->capacity();
    return cap > size;
}

// CScnItemPool::registerOtherList: links `item` into the sub-pool selected by its kind,
// then reports success. Every caller passes a key in r5; retail never reads it.
u32 CScnItemPool::registerOtherList(CScnItem* item, const void* key) {
    u16 kind = CScnItemPool_getItemKind(item);
    CScnItemList* slot = lookupSubPool(kind);
    pushToList(slot, item);
    return 1;
}

// Item kind accessor; retail calls it out of line.
u16 CScnItemPool_getItemKind(CScnItem* item) { return item->mType; }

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
//          vfuncCC(); model->setFlag2OnTree(0); recycle onto sub-pool 0xAC
//          (deleted by cleanupACList after the frame).
//  kind 2 (anim): destroy in place; clear small-slot flag at (item-mSlotsD0)/0x58.
//  kind 4 (camera): destroy in place; clear big-slot flag at (item-mSlotsD8)/0x3A8.
//  other:  delete item.
void CScnItemPool::releaseItemByKind(CScnItem* item) {
    if (CScnItemPool_getItemKind(item) == 1) {
        CScnItemPool_resolveScene(mScene)->RemoveId((u32)item);
        static_cast<CScnItemModel*>(item)->vfuncCC();
        static_cast<CScnItemModel*>(item)->setFlag2OnTree(0);
        mListAC.push_back(item);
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

// Scene root accessor; retail calls it out of line.
CScnRoot* CScnItemPool_resolveScene(CScn* scene) { return scene->mRoot; }

// CScnItemPool::unlinkAndReleaseItem: unlinks the node holding `item` from the
// sub-pool selected by the item's kind, then hands the item to
// releaseItemByKind. Returns whether the item was found.
bool CScnItemPool::unlinkAndReleaseItem(CScnItem* item) {
    u16 kind = CScnItemPool_getItemKind(item);
    CScnItemList* list = lookupSubPool(kind);
    CScnItemList::iterator found = std::find(list->begin(), list->end(), item);
    if (found == list->end()) {
        return false;
    }
    list->erase(found);
    releaseItemByKind(item);
    return true;
}

// CScnItemPool::drainSubPool: empties the sub-pool selected by `kind`
// (0 = none), handing each item to releaseItemByKind.
void CScnItemPool::drainSubPool(int kind) {
    if (kind != 0) {
        CScnItemList* list = lookupSubPool(kind);
        while (list->begin() != list->end()) {
            CScnItem* item = *list->begin();
            list->erase(list->begin());
            releaseItemByKind(item);
        }
    }
}

// CScnItemPool::releaseItemByKey: releases the model whose effect-act owner is
// `act`.
void CScnItemPool::releaseItemByKey(IEffectAct* act) {
    for (CScnItemList::iterator it = mList0C.begin(); it != mList0C.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        if (model->vfuncA8() == act) {
            unlinkAndReleaseItem(*it);
            break;
        }
    }
}

// CScnItemPool::forEachSetLeafAnimTag: tells every model about the anim item
// being destroyed.
void CScnItemPool::forEachSetLeafAnimTag(CScnItemAnim* anim) {
    for (CScnItemList::iterator it = mList0C.begin(); it != mList0C.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->setLeafAnimTag(anim);
    }
}

// CScnItemPool::forEachClearNodeRefs: tells every model about the model being
// destroyed.
void CScnItemPool::forEachClearNodeRefs(CScnItemModel* node) {
    for (CScnItemList::iterator it = mList0C.begin(); it != mList0C.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->ClearNodeRefs(node);
    }
}

// CScnItemPool::drainAllSubPools: drains the sub-pools of every kind.
void CScnItemPool::drainAllSubPools() {
    for (int i = 0; i < 6; i++) {
        drainSubPool((u16)i);
    }
}

// CScnItemPool::applyAll: calls apply() on each model. The next node is read
// before the call.
void CScnItemPool::applyAll() {
    CScnItemList::iterator next;
    for (CScnItemList::iterator it = mList0C.begin(); it != mList0C.end(); it = next) {
        next = it;
        ++next;
        CScnItem* item = *it;
        item->apply();
    }
}

// CScnItemPool::update: updates the cameras, then the lights, then the models.
void CScnItemPool::update() {
    for (CScnItemList::iterator it = mList6C.begin(); it != mList6C.end(); ++it) {
        CScnItem* item = *it;
        item->update();
    }
    for (CScnItemList::iterator it = mList4C.begin(); it != mList4C.end(); ++it) {
        CScnItem* item = *it;
        item->update();
    }
    for (CScnItemList::iterator it = mList0C.begin(); it != mList0C.end(); ++it) {
        CScnItem* item = *it;
        item->update();
    }
}

// CScnItemPool::updateItemD0: calls each model's vfuncD0.
void CScnItemPool::updateItemD0() {
    for (CScnItemList::iterator it = mList0C.begin(); it != mList0C.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->vfuncD0();
    }
}

// viAfterDrawDone: CDeviceVICb override; a 4-byte tail call to cleanupACList.
// Reached through the compiler's @4@ thunk in the CDeviceVICb sub-vtable.
void CScnItemPool::viAfterDrawDone() { cleanupACList(); }

// CScnItemPool::cleanupACList: deletes the items on the deferred-delete list.
void CScnItemPool::cleanupACList() {
    CScnItemList* list = &mListAC;
    while (list->begin() != list->end()) {
        CScnItem* item = *list->begin();
        list->erase(list->begin());
        if (item != nullptr) {
            delete item;
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
