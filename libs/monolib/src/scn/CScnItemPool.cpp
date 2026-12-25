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
    mModels.reserve(scene->getGroupHandle(), cnt0C);
    mLights.reserve(scene->getGroupHandle(), cnt4C);
    mCameras.reserve(scene->getGroupHandle(), cnt6C);
    mAnims.reserve(scene->getGroupHandle(), cnt2C);
    mIdItems.reserve(scene->getGroupHandle(), cnt8C);
    // Sub-pool 0xAC shares the 0xC node count.
    mReleasedModels.reserve(scene->getGroupHandle(), cnt0C);
    mAnimSlotUsed = (u8*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt2C, 4);
    mAnimSlots = (CScnItemAnim*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt2C * 0x58, 4);
    memset(mAnimSlotUsed, 0, cnt2C);
    mCameraSlotUsed = (u8*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt6C, 4);
    mCameraSlots = (CScnItemCameraNw4r*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cnt6C * 0x3A8, 4);
    memset(mCameraSlotUsed, 0, cnt6C);
}

// ~CScnItemPool: drains the pools, tears down each sub-list's node array and
// frees the slot pools; the compiler then destroys the reslist members (in
// reverse) and both bases.
CScnItemPool::~CScnItemPool() {
    drainAllSubPools();
    deleteReleasedModels();
    mModels.destroy();
    mAnims.destroy();
    mLights.destroy();
    mCameras.destroy();
    mIdItems.destroy();
    mReleasedModels.destroy();
    if (mAnimSlotUsed != nullptr) {
        mtl::MemManager::deallocate(mAnimSlotUsed);
        mAnimSlotUsed = nullptr;
    }
    if (mAnimSlots != nullptr) {
        mtl::MemManager::deallocate(mAnimSlots);
        mAnimSlots = nullptr;
    }
    if (mCameraSlotUsed != nullptr) {
        mtl::MemManager::deallocate(mCameraSlotUsed);
        mCameraSlotUsed = nullptr;
    }
    if (mCameraSlots != nullptr) {
        mtl::MemManager::deallocate(mCameraSlots);
        mCameraSlots = nullptr;
    }
}

// CScnItemPool::allocSmallSlot: allocates a free anim slot, marks its flag and
// returns the slot, or null when the pool is full.
CScnItemAnim* CScnItemPool::allocSmallSlot() {
    u32 i = 0;
    while (i < mAnims.capacity()) {
        if (mAnimSlotUsed[i] == 0) {
            mAnimSlotUsed[i] = 1;
            return &mAnimSlots[i];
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
    while (i < mCameras.capacity()) {
        if (mCameraSlotUsed[i] == 0) {
            mCameraSlotUsed[i] = 1;
            return &mCameraSlots[i];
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
        return &mModels;
    case 2:
        return &mAnims;
    case 3:
        return &mLights;
    case 4:
        return &mCameras;
    case 5:
        return &mIdItems;
    default:
        return nullptr;
    }
}

CScnItemList* CScnItemPool::getSubPoolForKind(s32 kind) {
    switch (kind) {
    case 1: return &mModels;
    case 2: return &mAnims;
    case 3: return &mLights;
    case 4: return &mCameras;
    case 5: return &mIdItems;
    default: return nullptr;
    }
}

// CScnItemPool::releaseItemByKind: releases `item` from the pool per its kind.
//  kind 1 (model): the scene root drops the model from its attach queue (unqueueModel);
//          vfuncCC(); model->setVisible(0); recycle onto sub-pool 0xAC
//          (deleted by deleteReleasedModels after the frame).
//  kind 2 (anim): destroy in place; clear small-slot flag at (item-mAnimSlots)/0x58.
//  kind 4 (camera): destroy in place; clear big-slot flag at (item-mCameraSlots)/0x3A8.
//  other:  delete item.
void CScnItemPool::releaseItemByKind(CScnItem* item) {
    if (CScnItemPool_getItemKind(item) == 1) {
        mScene->getRoot()->unqueueModel(static_cast<CScnItemModel*>(item));
        static_cast<CScnItemModel*>(item)->releaseParts();
        static_cast<CScnItemModel*>(item)->setVisible(0);
        mReleasedModels.push_back(item);
    } else if (CScnItemPool_getItemKind(item) == 2) {
        item->~CScnItem();
        mAnimSlotUsed[((u32)item - (u32)mAnimSlots) / 0x58] = 0;
    } else if (CScnItemPool_getItemKind(item) == 4) {
        item->~CScnItem();
        mCameraSlotUsed[((u32)item - (u32)mCameraSlots) / 0x3A8] = 0;
    } else {
        if (item != nullptr) {
            delete item;
        }
    }
}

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
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        if (model->getEffectAct() == act) {
            unlinkAndReleaseItem(*it);
            break;
        }
    }
}

// CScnItemPool::releaseChrAnims: tells every model about the anim item
// being destroyed.
void CScnItemPool::releaseChrAnims(CScnItemAnim* anim) {
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->releaseChrAnim(anim);
    }
}

// CScnItemPool::clearModelRefs: tells every model about the model being
// destroyed.
void CScnItemPool::clearModelRefs(CScnItemModel* node) {
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->clearModelRefs(node);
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
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); it = next) {
        next = it;
        ++next;
        CScnItem* item = *it;
        item->apply();
    }
}

// CScnItemPool::update: updates the cameras, then the lights, then the models.
void CScnItemPool::update() {
    for (CScnItemList::iterator it = mCameras.begin(); it != mCameras.end(); ++it) {
        CScnItem* item = *it;
        item->update();
    }
    for (CScnItemList::iterator it = mLights.begin(); it != mLights.end(); ++it) {
        CScnItem* item = *it;
        item->update();
    }
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItem* item = *it;
        item->update();
    }
}

void CScnItemPool::lateUpdateModels() {
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->lateUpdate();
    }
}

// viAfterDrawDone: CDeviceVICb override; a 4-byte tail call to deleteReleasedModels.
// Reached through the compiler's @4@ thunk in the CDeviceVICb sub-vtable.
void CScnItemPool::viAfterDrawDone() { deleteReleasedModels(); }

// CScnItemPool::deleteReleasedModels: deletes the items on the deferred-delete list.
void CScnItemPool::deleteReleasedModels() {
    CScnItemList* list = &mReleasedModels;
    while (list->begin() != list->end()) {
        CScnItem* item = *list->begin();
        list->erase(list->begin());
        if (item != nullptr) {
            delete item;
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
