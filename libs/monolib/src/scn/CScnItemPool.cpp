// Scene item pool (monolib/scn/CScnItemPool.hpp).
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnRoot.hpp"
#include <types.h>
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

CScnItemPool::CScnItemPool(CScn* scene, u32 modelMax, u32 animMax, u32 lightMax,
                           u32 cameraMax, u32 idMax)
    : mScene(scene) {
    mSubCountDC = 0;
    mModels.reserve(scene->getGroupHandle(), modelMax);
    mLights.reserve(scene->getGroupHandle(), lightMax);
    mCameras.reserve(scene->getGroupHandle(), cameraMax);
    mAnims.reserve(scene->getGroupHandle(), animMax);
    mIdItems.reserve(scene->getGroupHandle(), idMax);
    mReleasedModels.reserve(scene->getGroupHandle(), modelMax);
    mAnimSlotUsed = (u8*)mtl::MemManager::allocate_head(scene->getGroupHandle(), animMax, 4);
    mAnimSlots = (CScnItemAnim*)mtl::MemManager::allocate_head(
        scene->getGroupHandle(), animMax * sizeof(CScnItemAnim), 4);
    memset(mAnimSlotUsed, 0, animMax);
    mCameraSlotUsed = (u8*)mtl::MemManager::allocate_head(scene->getGroupHandle(), cameraMax, 4);
    mCameraSlots = (CScnItemCameraNw4r*)mtl::MemManager::allocate_head(
        scene->getGroupHandle(), cameraMax * sizeof(CScnItemCameraNw4r), 4);
    memset(mCameraSlotUsed, 0, cameraMax);
}

// Drains the pools, tears down each sub-list's node array and frees the slot pools.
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

// Memory for an animation, null when the pool is full.
CScnItemAnim* CScnItemPool::allocAnimSlot() {
    u32 i = 0;
    while (i < mAnims.capacity()) {
        if (mAnimSlotUsed[i] == 0) {
            mAnimSlotUsed[i] = 1;
            return &mAnimSlots[i];
        }
        i++;
    }
    return nullptr;
}

// Memory for a camera, null when the pool is full.
CScnItemCameraNw4r* CScnItemPool::allocCameraSlot() {
    u32 i = 0;
    while (i < mCameras.capacity()) {
        if (mCameraSlotUsed[i] == 0) {
            mCameraSlotUsed[i] = 1;
            return &mCameraSlots[i];
        }
        i++;
    }
    return nullptr;
}

void CScnItemPool::pushToList(CScnItemList* list, CScnItem* item) {
    list->push_back(item);
}

bool CScnItemPool::hasFreeSlot(s32 kind) {
    CScnItemList* list = getSubPoolForKind(kind);
    u32 size = list->size();
    u32 cap = list->capacity();
    return cap > size;
}

// Puts the item into the list of its kind. Every caller passes a key, but nothing reads it.
u32 CScnItemPool::registerItem(CScnItem* item, const void* key) {
    u16 kind = item->getType();
    CScnItemList* slot = lookupSubPool(kind);
    pushToList(slot, item);
    return 1;
}

CScnItemList* CScnItemPool::lookupSubPool(int kind) {
    switch (kind) {
    case CScnItem::ITEM_MODEL:
        return &mModels;
    case CScnItem::ITEM_ANIM:
        return &mAnims;
    case CScnItem::ITEM_LIGHT:
        return &mLights;
    case CScnItem::ITEM_CAMERA:
        return &mCameras;
    case CScnItem::ITEM_ID:
        return &mIdItems;
    default:
        return nullptr;
    }
}

CScnItemList* CScnItemPool::getSubPoolForKind(s32 kind) {
    switch (kind) {
    case CScnItem::ITEM_MODEL: return &mModels;
    case CScnItem::ITEM_ANIM: return &mAnims;
    case CScnItem::ITEM_LIGHT: return &mLights;
    case CScnItem::ITEM_CAMERA: return &mCameras;
    case CScnItem::ITEM_ID: return &mIdItems;
    default: return nullptr;
    }
}

// Deletes an item that is out of its list. A model waits in mReleasedModels until the frame is drawn;
// animations and cameras give their slot back.
void CScnItemPool::releaseItemByKind(CScnItem* item) {
    if (item->getType() == CScnItem::ITEM_MODEL) {
        mScene->getRoot()->unqueueModel(static_cast<CScnItemModel*>(item));
        static_cast<CScnItemModel*>(item)->releaseParts();
        static_cast<CScnItemModel*>(item)->setVisible(0);
        mReleasedModels.push_back(item);
    } else if (item->getType() == CScnItem::ITEM_ANIM) {
        item->~CScnItem();
        mAnimSlotUsed[((u32)item - (u32)mAnimSlots) / sizeof(CScnItemAnim)] = 0;
    } else if (item->getType() == CScnItem::ITEM_CAMERA) {
        item->~CScnItem();
        mCameraSlotUsed[((u32)item - (u32)mCameraSlots) / sizeof(CScnItemCameraNw4r)] = 0;
    } else {
        if (item != nullptr) {
            delete item;
        }
    }
}

// Takes the item out of the list of its kind and deletes it. Returns whether it was there.
bool CScnItemPool::unlinkAndReleaseItem(CScnItem* item) {
    u16 kind = item->getType();
    CScnItemList* list = lookupSubPool(kind);
    CScnItemList::iterator found = std::find(list->begin(), list->end(), item);
    if (found == list->end()) {
        return false;
    }
    list->erase(found);
    releaseItemByKind(item);
    return true;
}

// Deletes all items of a kind (0: none).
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

// Deletes the model that `act` belongs to.
void CScnItemPool::releaseModelByEffectAct(IEffectAct* act) {
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        if (model->getEffectAct() == act) {
            unlinkAndReleaseItem(*it);
            break;
        }
    }
}

// Tells every model that an animation goes away.
void CScnItemPool::releaseChrAnims(CScnItemAnim* anim) {
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->releaseChrAnim(anim);
    }
}

// Tells every model that the model `gone` goes away.
void CScnItemPool::clearModelRefs(CScnItemModel* gone) {
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); ++it) {
        CScnItemModel* model = static_cast<CScnItemModel*>(*it);
        model->clearModelRefs(gone);
    }
}

void CScnItemPool::drainAllSubPools() {
    for (int i = 0; i < 6; i++) {
        drainSubPool((u16)i);
    }
}

// Applies every model. The next one is looked up before, as a model may take itself out.
void CScnItemPool::applyAll() {
    CScnItemList::iterator next;
    for (CScnItemList::iterator it = mModels.begin(); it != mModels.end(); it = next) {
        next = it;
        ++next;
        CScnItem* item = *it;
        item->apply();
    }
}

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

void CScnItemPool::viAfterDrawDone() { deleteReleasedModels(); }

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
