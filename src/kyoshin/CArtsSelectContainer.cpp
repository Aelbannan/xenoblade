#include "kyoshin/CArtsSelectContainer.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

CArtsSelectContainer sArtsContainerStorage;
s8 sArtsContainerInitFlag;

CArtsSelectContainer* CArtsSelectContainer::getInstance() {
    if (sArtsContainerInitFlag == 0) {
        sArtsContainerInitFlag = 1;
    }
    return &sArtsContainerStorage;
}

void CArtsSelectContainer::clear() {
    CArtsSelectBucket* bucket = buckets;
    for (int i = 0; i < 16; i++, bucket++) {
        for (int j = 0; j < 46; j++) {
            bucket->slots[j].mObjectId = 0;
            bucket->slots[j].mObject = nullptr;
        }
    }
    mCachedId = 0;
    mCachedObject = nullptr;
    // Clears in place; there is no result to hand back.
}

// The original takes the id as a signed number here.
u32 CArtsSelectContainer::insert(cf::CfObject* obj) {
    u32 id = obj->getObjectId();
    for (int i = 0; i < 46; i++) {
        CArtsSelectSlot* slot = &buckets[(s32)id % 16].slots[i];
        if (slot->mObjectId == 0) {
            buckets[(s32)id % 16].slots[i].mObjectId = id;
            buckets[(s32)id % 16].slots[i].mObject = obj;
            return id;
        }
    }
    return id;
}

u32 CArtsSelectContainer::cacheEntry(cf::CfObject* obj) {
    u32 id = obj->getObjectId();
    mCachedId = id;
    mCachedObject = obj;
    return id;
}

void CArtsSelectContainer::remove(cf::CfObject* obj) {
    s32 id = obj->getObjectId();
    for (int i = 0; i < 46; i++) {
        CArtsSelectSlot* slot = &buckets[id % 16].slots[i];
        if (slot->mObjectId == id) {
            buckets[id % 16].slots[i].mObjectId = 0;
            buckets[id % 16].slots[i].mObject = nullptr;
            return;
        }
    }
}

// The object found last is remembered. An object that is not registered is looked for with findObjectById.
cf::CfObject* CArtsSelectContainer::lookup(int slot) {
    if (mCachedId == slot) {
        return mCachedObject;
    }
    for (int j = 0; j < 46; j++) {
        CArtsSelectSlot* e = &buckets[slot % 16].slots[j];
        if (e->mObjectId == slot) {
            return buckets[slot % 16].slots[j].mObject;
        }
    }
    cf::CfObject* r = findObjectById(slot);
    if (r) {
        return r;
    }
    return nullptr;
}
